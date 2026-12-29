// SPDX-License-Identifier: GPL-3.0-only
#include "rectilinear_partition.hpp"
#include "implicit_logic_detail.hpp"
#include <algorithm>
#include <numeric>

namespace algoplasma::geometry::implicit::detail {
namespace rectilinear {
namespace {
constexpr std::size_t absent=std::numeric_limits<std::size_t>::max();
void limit(std::size_t amount,std::size_t capacity,const char* code){
    if(amount>capacity)fail(code,"rectilinear partition exceeds the topology request","connectivity");
}

class Components {
    std::vector<std::size_t> parent;
public:
    Components(std::size_t n,Work& w){
        w.record(n);
        parent.resize(n);
        std::iota(parent.begin(),parent.end(),0);
    }
    std::size_t root(std::size_t i){
        while(parent[i]!=i){
            charge_node();
            parent[i]=parent[parent[i]];
            i=parent[i];
        }
        return i;
    }
    void join(std::size_t a,std::size_t b){
        a=root(a);b=root(b);
        parent[std::max(a,b)]=std::min(a,b);
    }
};

struct Tile {
    RectilinearTile support;
    FaceRole role;
    std::array<std::size_t,2> owners; // Negative then positive, atom IDs until publication.
    std::size_t surface=0;
    bool reversed=false; // Only a physical grid wall can swap the incident cells.
};
using Walls=std::map<SectionFaceKey,std::vector<Tile>>;

// A zero or a sign change hidden by the rule may pass through the interior
// of a volume. A pair of equal side labels is insufficient: the original
// three-valued interpretation must also be definite on the seam itself.
struct Builder {
    const CheckedDefinition& definition;
    const MaterialTopologyLimits& limits;
    Partition field;
    Work& w;
    ConnectivityData& data;
    RectilinearGeometry& geometry;
    LocalIndex shape{};
    Walls walls;
    std::size_t pieces=0,bindings=0;

    std::size_t id(LocalIndex p)const{
        return (p[0]*shape[1]+p[1])*shape[2]+p[2];
    }
    template<class Visit> void each(const Visit& visit)const{
        for(std::size_t i=0;i<shape[0];++i)
            for(std::size_t j=0;j<shape[1];++j)
                for(std::size_t k=0;k<shape[2];++k)visit(LocalIndex{i,j,k});
    }
    std::size_t surface(std::size_t source,std::size_t negative,std::size_t positive){
        const auto& id=field.sources.at(source).id;
        const std::array labels{negative,positive};
        for(std::size_t i=0;i<data.surfaces.size();++i){
            w.comparison();
            if(geometry.sources[i]==id&&data.surfaces[i].labels==labels)return i;
        }
        const auto& a=*field.labels[negative].material;
        const auto& b=*field.labels[positive].material;
        auto chosen=surfaces_with_work(definition,id,a,b,w.work);
        mother_check(w.work);
        if(!chosen||!chosen.value->complete)throw Uncertified{};
        w.record(2+id.value.size()+chosen.value->tags.size());
        for(const auto& tag:chosen.value->tags)w.record(tag.value.size());
        geometry.sources.push_back(id);
        data.surfaces.push_back({false,labels,std::move(chosen.value->tags)});
        return data.surfaces.size()-1;
    }
    bool seam(LocalIndex p,unsigned axis,Tile& tile){
        auto low=p;--low[axis];
        const auto& a=field.interior(low,definition,w);
        const auto& b=field.interior(p,definition,w);
        const auto l=*a.label,r=*b.label;
        const auto& sector=field.axes[axis].sector;
        if(sector[p[axis]-1]==sector[p[axis]])return false;
        const auto& trace=field.classify(p,axis,w).signs;
        if(field.labels[l].material==field.labels[r].material){
            if(l!=r)throw Uncertified{};
            if(std::none_of(trace.begin(),trace.end(),[](const auto& v){return v.sign==Sign::Zero;}))
                return false;
            auto at=interpret_with_work(definition,trace,w.work);
            mother_check(w.work);
            if(!at||!at.value->complete)throw Uncertified{};
            const auto& q=at.value->query;
            if(q.state!=MaterialState::Interior||q.material!=field.labels[l].material||
               q.confirmed_regions!=field.labels[l].confirmed_regions)throw Uncertified{};
            return false;
        }
        std::size_t active=absent;
        for(std::size_t j=0;j<trace.size();++j){
            w.node();
            if(trace[j].sign!=Sign::Zero)continue;
            if(active!=absent||a.signs[j].sign==b.signs[j].sign)throw Uncertified{};
            active=j;
        }
        if(active==absent)throw Uncertified{};
        // Strictly signed open neighbors certify a transverse original
        // branch on this tile. At a crease each tile retains its own ray.
        const bool flip=a.signs[active].sign==Sign::Positive;
        tile.support.direction=flip?-1:1;
        tile.role=FaceRole::MaterialInterface;
        tile.surface=surface(active,flip?r:l,flip?l:r);
        if(flip)std::swap(tile.owners[0],tile.owners[1]);
        return true;
    }
    void boundary(LocalIndex p,unsigned a,Components& volumes){
        w.node();
        const auto knot=p[a];
        const bool left=knot>0,right=knot<shape[a];
        auto low=p;
        if(left)--low[a];
        auto owner=field.host(left?low:p);
        const bool internal=left&&right&&owner==field.host(p);
        Tile tile{{p,a,1},left&&right?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior,
                  {left?id(low):absent,right?id(p):absent}};
        if(left&&right&&!seam(p,a,tile)&&internal){
            volumes.join(id(low),id(p));
            return;
        }
        if(!internal){
            if(left)++owner[a];
            tile.reversed=tile.support.direction<0;
        }
        w.record(2);
        walls[{owner,internal?3:int(a)}].push_back(tile);
    }

    // Unite bricks only across positive-area internal seams. Two pieces
    // meeting solely at an edge or point stay distinct, including when the
    // same material can walk around the obstacle outside this physical cell.
    void publish_bodies(Components& volumes,std::size_t count){
        const auto cells=data.stats.cells;
        w.record(w.sum(cells,w.product(count,2)));
        std::vector<std::size_t> local(count,absent);
        std::vector<std::vector<std::size_t>> labels(cells);
        each([&](LocalIndex p){
            w.node();
            const auto root=volumes.root(id(p));
            if(local[root]!=absent)return;
            auto& row=labels[data.row(field.host(p))];
            local[root]=row.size();
            limit(++data.stats.fragments,limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
            row.push_back(*field.interior(p,definition,w).label);
        });
        data.labels=std::move(field.labels);
        w.record(cells);
        data.cells.resize(cells);
        for(std::size_t row=0;row<cells;++row){
            const auto& regions=labels[row];
            auto& cell=data.cells[row];
            cell.count=regions.size();
            cell.derived=63;
            if(cell.count==1)cell.first=regions.front();
            else{
                cell.first=data.multiple.size();
                w.record(cell.count+1);
                data.multiple.insert(data.multiple.end(),regions.begin(),regions.end());
            }
        }
        each([&](LocalIndex p){
            const auto row=data.row(field.host(p));
            if(data.cells[row].count>1){
                w.record();
                geometry.cuts[row].push_back({p,local[volumes.root(id(p))]});
            }
        });
        for(auto& [key,tiles]:walls)for(auto& tile:tiles){
            w.node();
            for(auto& owner:tile.owners)
                if(owner!=absent)owner=local[volumes.root(owner)];
        }
    }

    void publish_wall(const SectionFaceKey& key,const std::vector<Tile>& tiles);
    void build(){
        const auto cells=data.stats.cells;
        limit(cells,limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
        auto& runs=data.runs;
        const auto n=data.grid.cell_shape[0];
        w.record(w.product(n+1,4));
        runs.axis=0;
        runs.cells.resize(n);runs.knots.resize(n+1);
        std::iota(runs.cells.begin(),runs.cells.end(),0);
        std::iota(runs.knots.begin(),runs.knots.end(),0);
        runs.cell_repeats.assign(n,1);
        runs.knot_repeats.assign(n+1,1);
        data.stats.template_cells=cells;
        std::size_t count=1;
        for(unsigned a=0;a<3;++a){
            const auto& axis=field.axes[a];
            shape[a]=axis.host.size();
            count=w.product(count,shape[a]);
            w.record(axis.knots.size());
            for(const auto& q:axis.knots)geometry.knots[a].push_back(w.text(q));
        }
        Components volumes(count,w);
        each([&](LocalIndex p){
            field.interior(p,definition,w);
            for(unsigned a=0;a<3;++a){
                boundary(p,a,volumes);
                if(p[a]+1==shape[a]){auto end=p;++end[a];boundary(end,a,volumes);}
            }
        });
        publish_bodies(volumes,count);
        for(const auto& [key,tiles]:walls)publish_wall(key,tiles);
    }
};

// Merge tiles by common open edges on this actual host wall/EB. The key
// includes both fragment owners and source evidence, so equal material pairs
// cannot collapse separate openings or erase a change of effective source.
void Builder::publish_wall(const SectionFaceKey& key,const std::vector<Tile>& tiles){
    const auto& [anchor,axis]=key;
    const auto& first=tiles.front();
    const bool derived=axis<3&&std::all_of(tiles.begin(),tiles.end(),[&](const Tile& t){
        w.node();
        return t.role!=FaceRole::MaterialInterface&&t.owners==first.owners&&
               (t.owners[0]==absent||t.owners[0]==0)&&(t.owners[1]==absent||t.owners[1]==0);
    });
    if(derived){
        count_connectivity_face(data,limits,anchor,axis,first.role,true);
        return;
    }
    if(axis==3)data.cells[data.row(anchor)].special|=64;
    else{
        if(anchor[axis]){
            auto lo=anchor;--lo[axis];
            data.cells[data.row(lo)].derived&=~(1u<<(2*axis+1));
        }
        if(anchor[axis]<data.grid.cell_shape[axis])
            data.cells[data.row(anchor)].derived&=~(1u<<(2*axis));
    }
    pieces=mother_sum(pieces,tiles.size());
    limit(pieces,limits.maximum_pieces,"TOPOLOGY_PIECE_BUDGET");
    Components groups(tiles.size(),w);
    using Edge=std::tuple<LocalIndex,unsigned,std::array<std::size_t,2>,FaceRole,std::size_t>;
    std::map<Edge,std::size_t> edges;
    w.record(w.product(tiles.size(),4));
    for(std::size_t i=0;i<tiles.size();++i){
        const auto& tile=tiles[i];
        if(tile.role==FaceRole::MaterialInterface)
            limit(++bindings,limits.maximum_source_bindings,"TOPOLOGY_SOURCE_BINDING_BUDGET");
        for(unsigned a=0;a<3;++a)if(a!=tile.support.axis){
            const auto tangent=3-a-tile.support.axis;
            for(unsigned high=0;high<2;++high){
                auto corner=tile.support.corner;
                corner[a]+=high;
                w.comparison();
                const auto entry=edges.emplace(Edge{corner,tangent,tile.owners,tile.role,tile.surface},i);
                if(!entry.second){
                    if(entry.first->second==absent)throw Uncertified{};
                    groups.join(i,entry.first->second);
                    entry.first->second=absent;
                }
            }
        }
    }
    w.record(w.product(tiles.size(),3));
    std::vector<std::size_t> slot(tiles.size(),absent);
    auto& faces=data.exceptions[key];
    for(std::size_t i=0;i<tiles.size();++i){
        const auto& tile=tiles[i];
        auto& local=slot[groups.root(i)];
        if(local==absent){
            count_connectivity_face(data,limits,anchor,axis,tile.role,false);
            limit(mother_sum(data.stats.cells,data.stats.stored_faces),limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
            auto owners=tile.owners;
            for(auto& id:owners)if(id==absent)id=0;
            local=faces.size();
            faces.push_back({tile.role,owners,tile.reversed,tile.surface,{}});
        }
        faces[local].patches.push_back(geometry.tiles.size());
        geometry.tiles.push_back(tile.support);
    }
}
}
}

bool try_rectilinear_connectivity(const CheckedDefinition& definition,const std::vector<SourceId>& sources,
        const MaterialTopologyRequest& request,ConnectivityData& data,AnalysisWork& work){
    using namespace rectilinear;
    geometry_internal::Ledger ledger(work);
    auto& w=ledger.w;
    Partition field;
    // Publish only a complete, owner-consistent partition. A rejected
    // attempt has spent its work, but cannot leak cells into another route.
    auto geometry=std::make_shared<RectilinearGeometry>();
    try{
        if(!field.refine(definition,sources,data.grid,w))return false;
        Builder builder{definition,request.limits,std::move(field),w,data,*geometry,{},{}};
        builder.build();
    }catch(const Uncertified&){
        auto grid=std::move(data.grid);
        data=ConnectivityData{};
        data.grid=std::move(grid);
        data.stats.cells=data.grid.cell_count;
        return false;
    }
    data.rectilinear=std::move(geometry);
    return true;
}
}

// 2026-12-26 17:13 +0800 | Kunpeng Zhong | create (Codex-assisted)

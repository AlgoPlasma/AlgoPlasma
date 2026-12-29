// SPDX-License-Identifier: GPL-3.0-only
#include "nodal_complex.hpp"
#include "nodal_contract.hpp"
#include "material_shared_face_detail.hpp"
#include <algorithm>
#include <numeric>

namespace algoplasma::geometry::implicit::detail::nodal {
namespace {
using Index=std::size_t;
using Edge=std::array<Index,2>;
using Owners=std::array<Index,2>;
using Marks=std::array<unsigned,8>;
using Grid=std::array<std::vector<Number>,3>;
using Faces=std::vector<SectionFace>;

void limit(Index value,Index maximum,const char* code){
    if(value>maximum)fail(code,"nodal topology exceeds the requested limit","level_set");
}
[[noreturn]] void ambiguous(){
    fail("LEVEL_SET_ZERO_REGION","a zero simplex or a nonseparating zero sheet has no two-sided material assignment","level_set");
}
int polarity(double v){return (v>0)-(v<0);}

struct Components {
    std::vector<unsigned> parent;
    explicit Components(unsigned n):parent(n){std::iota(parent.begin(),parent.end(),0);}
    unsigned root(unsigned i){
        while(parent[i]!=i){
            parent[i]=parent[parent[i]];
            i=parent[i];
        }
        return i;
    }
    void join(unsigned i,unsigned j){
        i=root(i);j=root(j);
        if(i!=j)parent[std::max(i,j)]=std::min(i,j);
    }
};

// Chain vertices form the Freudenthal simplices. Two strict vertices
// lie on one simplex edge iff their bit sets are comparable. Each affine
// half of a simplex is convex and contains a strict vertex. This gives
// precisely the positive-volume components, even for alternating signs.
struct Cube {
    std::array<Index,8> id;
    std::array<int,8> sign;
    Marks local{};
    void partition(ConnectivityData& data,ConnectivityCell& cell){
        Components sets(8);
        for(unsigned i=0;i<8;++i)if(sign[i])
            for(unsigned j=i+1;j<8;++j)
                if((i&j)==i&&sign[i]==sign[j])sets.join(i,j);
        Marks phase{};
        local.fill(absent);
        for(unsigned i=0;i<8;++i)if(sign[i]){
            if(sets.root(i)==i){
                phase[cell.count]=sign[i]>0;
                local[i]=static_cast<unsigned>(cell.count++);
            }else local[i]=local[sets.root(i)];
        }
        if(!cell.count)ambiguous();
        if(cell.count==1)cell.first=phase[0];
        else{
            cell.first=data.multiple.size();
            charge_record(cell.count);
            data.multiple.insert(data.multiple.end(),phase.begin(),phase.begin()+cell.count);
        }
    }
};

class Assembly {
    const NodalLevelSet& field;
    const MaterialTopologyLimits& limits;
    ConnectivityData& data;
    NodalComplex& mesh;
    const LocalIndex& n;
    Grid grid;
    std::map<Edge,Index> vertices;
    std::map<Index,Marks> labels;
    Index bindings=0;

    Index id(LocalIndex p)const{return (p[0]*(n[1]+1)+p[1])*(n[2]+1)+p[2];}
    Point node(Index i)const{
        const Index z=i%(n[2]+1);
        i/=n[2]+1;
        return {grid[0][i/(n[1]+1)],grid[1][i%(n[1]+1)],grid[2][z]};
    }
    // Nodes are binary64 rationals. An edge cut is shared by its pair of
    // global node indices. Neither a tolerance nor a position hash is used.
    Index vertex(Index i,Index j){
        if(j<i)std::swap(i,j);
        const Edge key{i,j};
        if(const auto it=vertices.find(key);it!=vertices.end())return it->second;
        charge_record(6);
        Point p=node(i);
        if(i!=j){
            const Number a(field.values[i]),b(field.values[j]),u=a/(a-b);
            const Point q=node(j);
            for(unsigned k=0;k<3;++k)p[k]+=u*(q[k]-p[k]);
        }
        const Index next=mesh.vertices.size();
        mesh.vertices.push_back(std::move(p));
        vertices.emplace(key,next);
        return next;
    }
    using Ring=std::vector<Index>;
    // Orient each triangle by a positive witness or by the physical
    // coordinate direction. The stored ordering also defines G.M's ray.
    Index append(Faces& out,const Ring& ring,Owners owners,FaceRole role,int axis,
                 bool reversed=false,Index positive=0){
        const auto first=mesh.triangles.size();
        if(ring.size()<3||ring.size()>4)
            fail("LEVEL_SET_POLYGON","invalid finite simplex section","level_set");
        SectionFace f{role,owners,reversed,0,{}};
        charge_record(1+4*(ring.size()-2));
        for(Index k=2;k<ring.size();++k){
            limit(mesh.triangles.size()+1,limits.maximum_pieces,"TOPOLOGY_PIECE_BUDGET");
            Triangle t{ring[0],ring[k-1],ring[k]};
            const auto& a=mesh.vertices[t[0]];
            const auto ray=cross(difference(mesh.vertices[t[1]],a),difference(mesh.vertices[t[2]],a));
            const Number test=axis==3?dot(ray,difference(node(positive),a)):ray[axis];
            if(test==0)fail("LEVEL_SET_POLYGON","degenerate oriented facet","level_set");
            if((test<0)!=reversed)std::swap(t[1],t[2]);
            f.patches.push_back(mesh.triangles.size());
            mesh.triangles.push_back(t);
        }
        out.push_back(std::move(f));
        return first;
    }
    // Walks meeting at a lone vertex are separate. At a multiple edge
    // retain the distinct sheets. A shared triangulation edge with two
    // identical owner pairs, on the other hand, is internal to one face.
    void publish(const LocalIndex& p,int axis,Faces& panels,bool separate_traces=false){
        if(panels.empty())return;
        struct Use {unsigned first=0,second=0,count=0;};
        std::map<Edge,Use> edges;
        Components groups(static_cast<unsigned>(panels.size()));
        for(unsigned i=0;i<panels.size();++i)for(auto k:panels[i].patches){
            const auto& t=mesh.triangles[k];
            for(unsigned j=0;j<3;++j){
                const Index a=t[j],b=t[(j+1)%3];
                auto& u=edges[{std::min(a,b),std::max(a,b)}];
                if(!u.count)u.first=i;
                else u.second=i;
                ++u.count;
            }
        }
        for(const auto& entry:edges){
            const auto& u=entry.second;
            if(u.count!=2||u.first==u.second)continue;
            // A wall's only inter-triangle seam is the original diagonal.
            // A zero trace there does not connect two strict openings.
            if(separate_traces)continue;
            const auto& a=panels[u.first];
            const auto& b=panels[u.second];
            if(a.role==b.role&&a.local==b.local&&a.reversed==b.reversed)
                groups.join(u.first,u.second);
        }
        for(unsigned i=0;i<panels.size();++i)if(groups.root(i)!=i){
            auto& dst=panels[groups.root(i)].patches;
            dst.insert(dst.end(),panels[i].patches.begin(),panels[i].patches.end());
        }
        auto& store=data.exceptions[{p,axis}];
        for(unsigned i=0;i<panels.size();++i)if(groups.root(i)==i){
            auto& f=panels[i];
            if(f.role==FaceRole::MaterialInterface)
                limit(++bindings,limits.maximum_source_bindings,"TOPOLOGY_SOURCE_BUDGET");
            limit(mother_sum(data.stats.cells,mother_sum(data.stats.stored_faces,1)),
                  limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
            count_connectivity_face(data,limits,p,axis,f.role,false);
            store.push_back(std::move(f));
        }
    }

    void inside(const LocalIndex& p,Index row,Cube& c){
        auto& cell=data.cells[row];
        c.partition(data,cell);
        Split* split=nullptr;
        if(cell.count>1){
            charge_record(16);
            labels.emplace(row,c.local);
            split=&mesh.split[row];
        }
        Faces panels;
        for(unsigned index=0;index<order.size();++index){
            const auto& perm=order[index];
            const std::array<unsigned,4> v{0,1u<<perm[0],7u^(1u<<perm[2]),7};
            std::array<unsigned,4> neg{},pos{},zero{};
            unsigned nn=0,np=0,nz=0;
            for(auto i:v){
                if(c.sign[i]<0)neg[nn++]=i;
                else if(c.sign[i]>0)pos[np++]=i;
                else zero[nz++]=i;
            }
            if(nz==4)ambiguous();
            if(split){
                auto& s=(*split)[index];
                if(nn)s.body[0]=c.local[neg[0]];
                if(np)s.body[1]=c.local[pos[0]];
            }
            Ring ring;
            if(nn&&np){
                for(unsigned k=0;k<nz;++k)ring.push_back(vertex(c.id[zero[k]],c.id[zero[k]]));
                for(unsigned i=0;i<nn;++i)for(unsigned j=0;j<np;++j)
                    ring.push_back(vertex(c.id[neg[i]],c.id[pos[i?np-1-j:j]]));
                auto& simplex=(*split)[index];
                simplex.plane=append(panels,ring,{simplex.body[0],simplex.body[1]},
                                     FaceRole::MaterialInterface,3,false,c.id[pos[0]]);
            }else if(nz==3){
                // An internal all-zero triangle belongs to the two adjacent
                // orderings, which differ by swapping consecutive steps.
                const auto apex=nn?neg[0]:pos[0];
                if(apex==0||apex==7)continue; // processed at a host wall
                const unsigned a=apex==v[1]?0:1;
                if(perm[a]>perm[a+1])continue;
                const auto opposite=v[a]|(1u<<perm[a+1]);
                if(c.sign[opposite]!=-c.sign[apex])ambiguous();
                const auto low=nn?apex:opposite,high=nn?opposite:apex;
                for(unsigned j=0;j<3;++j)ring.push_back(vertex(c.id[zero[j]],c.id[zero[j]]));
                append(panels,ring,{c.local[low],c.local[high]},FaceRole::MaterialInterface,3,false,c.id[high]);
            }
        }
        if(!panels.empty())cell.special|=64;
        publish(p,3,panels);
    }

    void wall(LocalIndex p,int axis){
        const bool left=p[axis]>0,right=p[axis]<n[axis];
        const bool both=left&&right;
        auto low=p;
        if(left)--low[axis];
        const auto a=left?data.row(low):0,b=right?data.row(p):0;
        const unsigned bit=1u<<axis;
        const unsigned u=1u<<((axis+1)%3),v=1u<<((axis+2)%3);
        const auto index=[&](unsigned mask){
            LocalIndex q=p;
            for(int j=0;j<3;++j)q[j]+=(mask>>j)&1;
            return id(q);
        };
        const auto sign=[&](unsigned mask){return mesh.signs[index(mask)];};
        const auto role=both?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior;
        if((!left||data.cells[a].count==1)&&(!right||data.cells[b].count==1)&&
           (sign(0)||sign(u|v))){
            if(left)data.cells[a].derived|=1u<<(2*axis+1);
            if(right)data.cells[b].derived|=1u<<(2*axis);
            count_connectivity_face(data,limits,p,axis,role,true);
            return;
        }
        const auto owner=[&](Index row,unsigned mask){
            return data.cells[row].count==1?0u:labels.at(row)[mask];
        };
        Faces panels;
        for(unsigned m:{u,v}){
            const std::array<unsigned,3> t{0,m,u|v};
            if(!sign(0)&&!sign(m)&&!sign(u|v)){
                const int l=left?polarity(field.values[id(low)]):0;
                auto top=p;
                if(right)for(auto& q:top)++q;
                const int r=right?polarity(field.values[id(top)]):0;
                if((left&&!l)||(right&&!r)||(both&&l==r))ambiguous();
                Owners side{left?owner(a,0):0,right?owner(b,7):0};
                if(both&&l>0)std::swap(side[0],side[1]);
                Ring ring;
                for(auto j:t)ring.push_back(vertex(index(j),index(j)));
                append(panels,ring,side,both?FaceRole::MaterialInterface:role,axis,both&&l>0);
                continue;
            }
            for(int phase:{-1,1}){
                Ring ring;
                unsigned witness=absent;
                for(unsigned j=0;j<3;++j){
                    const auto i=t[j],k=t[(j+1)%3];
                    if(sign(i)==phase)witness=i;
                    if(sign(i)*phase>=0)ring.push_back(vertex(index(i),index(i)));
                    if(sign(i)*sign(k)<0)ring.push_back(vertex(index(i),index(k)));
                }
                if(witness==absent)continue;
                Owners side{left?owner(a,witness|bit):0,right?owner(b,witness):0};
                append(panels,ring,side,role,axis);
            }
        }
        publish(p,axis,panels,!sign(0)&&!sign(u|v)&&(sign(u)||sign(v)));
    }
public:
    Assembly(const NodalLevelSet& f,const MaterialTopologyLimits& lim,ConnectivityData& d,NodalComplex& m)
        :field(f),limits(lim),data(d),mesh(m),n(data.grid.cell_shape){}
    void run(geometry_internal::Work& work){
        charge_record(field.values.size());
        mesh.signs.reserve(field.values.size());
        for(double value:field.values)mesh.signs.push_back(static_cast<signed char>(polarity(value)));
        for(int a=0;a<3;++a)
            for(const auto& token:data.grid.exact_edges[a])grid[a].push_back(work.derived(token));
        auto& r=data.runs;
        r.cells.resize(n[0]);r.knots.resize(n[0]+1);
        std::iota(r.cells.begin(),r.cells.end(),Index(0));
        std::iota(r.knots.begin(),r.knots.end(),Index(0));
        r.cell_repeats.assign(n[0],1);r.knot_repeats.assign(n[0]+1,1);
        auto& stats=data.stats;
        stats.cells=stats.template_cells=data.grid.cell_count;
        charge_record(stats.cells);
        data.cells.resize(stats.cells);
        for(Index row=0;row<stats.cells;++row){
            charge_node();
            const auto p=data.index(row);
            Cube c{};
            int total=0;
            for(unsigned i=0;i<8;++i){
                auto q=p;
                for(int a=0;a<3;++a)q[a]+=(i>>a)&1;
                c.id[i]=id(q);
                c.sign[i]=mesh.signs[c.id[i]];
                total+=c.sign[i];
            }
            if(std::abs(total)==8)data.cells[row]={Index(total>0),1,0,0};
            else inside(p,row,c);
            stats.fragments=mother_sum(stats.fragments,data.cells[row].count);
            limit(stats.fragments,limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
        }
        for(Index row=0;row<stats.cells;++row){
            charge_node();
            const auto p=data.index(row);
            for(int a=0;a<3;++a){
                wall(p,a);
                if(p[a]+1==n[a]){
                    auto last=p;++last[a];
                    wall(last,a);
                }
            }
        }
        for(const auto& [edge,vertex]:vertices)if(edge[0]!=edge[1]){
            charge_record(3);
            mesh.cuts.emplace_back(edge,vertex);
        }
    }
};
} // namespace

std::shared_ptr<const ConnectivityData> build(const NodalLevelSet& f,
        const MaterialTopologyRequest& request,AnalysisWork& work){
    AnalysisScope scope(work);
    const auto& grid=request.grid;
    if(request.version.empty()||request.version.size()>256||request.geometry_version.size()>256||!request.worker_count)
        fail("TOPOLOGY_INPUT_VERSION","bounded versions and positive worker count required","level_set");
    if(grid.halo||grid.periodic||grid.layer.ml||grid.layer.mg)
        fail("MATERIAL_TOPOLOGY_SCOPE_UNSUPPORTED","nonperiodic Cartesian base grid required","level_set");
    auto physical=shared_face_grid_with_work(grid,work);
    rethrow_numeric_environment_failure(physical.diagnostics);
    if(!physical)throw Failure{physical.diagnostics.at(0).code,physical.diagnostics.at(0).message,
                               physical.diagnostics.at(0).location};
    const auto& shape=physical.value->cell_shape;
    const auto& limits=request.limits;
    limit(physical.value->cell_count,limits.maximum_cells,"TOPOLOGY_CELL_BUDGET");
    limit(physical.value->cell_count,limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
    limit(physical.value->cell_count,limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
    limit(physical.value->face_count,limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");
    limit(physical.value->cell_count,limits.maximum_incidences/6,"TOPOLOGY_INCIDENCE_BUDGET");
    geometry_internal::Ledger ledger(work);
    Index count=1;
    for(unsigned i=0;i<3;++i){
        if(request.roi&&(request.roi->lower[i]!=grid.first_cell[i]||
           request.roi->upper[i]!=grid.first_cell[i]+static_cast<std::int64_t>(shape[i])))
            fail("MATERIAL_TOPOLOGY_ROI_UNSUPPORTED","full physical domain required","level_set");
        count=ledger.w.product(count,shape[i]+1);
    }
    validate_nodal(f,grid.id,grid.version,grid.layer,request.geometry_version,count,work);
    check_lattice(f,grid.first_cell,0,{&grid.edges[0],&grid.edges[1],&grid.edges[2]});
    auto data=std::make_shared<ConnectivityData>();
    data->grid=std::move(*physical.value);
    for(unsigned phase=0;phase<2;++phase){
        MaterialQuery label;
        label.state=MaterialState::Interior;
        label.material=phase?f.positive:f.negative;
        label.confirmed_regions={phase?f.positive_region:f.negative_region};
        data->labels.push_back(std::move(label));
    }
    data->surfaces.push_back({false,{0,1},f.tags});
    auto mesh=std::make_shared<NodalComplex>();
    mesh->source=f.source;
    mesh->geometry_version=request.geometry_version;
    mesh->version=request.version;
    Assembly{f,limits,*data,*mesh}.run(ledger.w);
    data->nodal=std::move(mesh);
    data->stats.work=work.used;
    return data;
}
} // namespace algoplasma::geometry::implicit::detail::nodal

namespace algoplasma::geometry::implicit {
Result<MaterialConnectivity> build_material_topology(const NodalLevelSet& f,
        const MaterialTopologyRequest& request,ConnectivityOnly){
    detail::AnalysisWork work{request.budget,{}};
    try{
        return detail::success(MaterialConnectivity(detail::nodal::build(f,request,work)));
    }catch(const detail::support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const detail::Failure& e){return {std::nullopt,{work.failure?*work.failure:e.diagnostic}};}
}
} // namespace algoplasma::geometry::implicit

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)

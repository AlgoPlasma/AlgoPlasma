// SPDX-License-Identifier: GPL-3.0-only
#include "convex_connectivity.hpp"
#include "mother_geometry_detail.hpp"
#include <algorithm>
#include <numeric>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
void require(bool ok,const char* why){
    if(!ok)fail("CONVEX_CONNECTIVITY_UNRESOLVED",why,"quadratic graph");
}
void limit(std::size_t amount,std::size_t capacity,const char* code){
    if(amount>capacity)fail(code,"finite support exceeds the topology request","quadratic graph");
}
// The tangent plane bounds a convex quadratic from below. The absolute
// sum of the quadratic remainder gives a conservative upper bound.
std::optional<unsigned> strict_box(const Field& field,const Box& box,Work& w){
    Point center,radius;
    Q error=0;
    for(unsigned i=0;i<3;++i){
        center[i]=w.div(w.add(box.lower[i],box.upper[i]),2);
        radius[i]=w.div(w.add(box.upper[i],-box.lower[i]),2);
    }
    const auto magnitude=[](const Q& x){return x<0?-x:x;};
    for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)
        error=w.add(error,w.mul(magnitude(field.quadratic[i][j]),w.mul(radius[i],radius[j])));
    bool all_negative=true,all_positive=true;
    for(std::size_t i=0;i<field.terms.size();++i){
        const auto g=gradient(field,i,center,w);
        const auto value=polynomial_part(field,i,center,w);
        Q span=0;
        for(unsigned j=0;j<3;++j)span=w.add(span,w.mul(magnitude(g[j]),radius[j]));
        w.comparison();
        const bool negative=w.add(w.add(value,span),error)<0,positive=w.add(value,-span)>0;
        if(negative&&!field.maximum)return 0;
        if(positive&&field.maximum)return 1;
        all_negative=all_negative&&negative;
        all_positive=all_positive&&positive;
    }
    if(all_negative)return 0;
    if(all_positive)return 1;
    return {};
}
struct Builder {
    ConnectivityData& data;
    Geometry& geometry;
    const MaterialTopologyLimits& limits;
    Work& w;
    std::size_t pieces=0,bindings=0;
    void reserve(std::size_t count,bool source){
        pieces=mother_sum(pieces,count);
        limit(pieces,limits.maximum_pieces,"TOPOLOGY_PIECE_BUDGET");
        if(source){
            bindings=mother_sum(bindings,count);
            limit(bindings,limits.maximum_source_bindings,"TOPOLOGY_SOURCE_BINDING_BUDGET");
        }
    }
    const Region* region(std::size_t row)const{
        if(!(geometry.cells[row]&Geometry::divided))return nullptr;
        w.comparison();
        return &geometry.regions.at(row);
    }
    void regular(std::size_t row,unsigned sign){
        geometry.cells[row]=Geometry::whole|(sign?Geometry::positive:0);
    }
    void cell(std::size_t row,const Box& box,bool screened){
        if(!screened&&!geometry.field.profiles){
            if(auto s=strict_box(geometry.field,box,w)){regular(row,*s);return;}
        }
        auto support=partition(geometry.field,box,w);
        bool negative=false,positive=false;
        for(const auto& entry:support.values){
            w.comparison();
            // An exact zero on a flag vertex needs a separate link proof.
            require(entry.second.sign!=0,"a flag vertex on the level needs an incident-sector proof");
            negative=negative||entry.second.sign<0;
            positive=positive||entry.second.sign>0;
        }
        if(!negative||!positive){regular(row,positive);return;}
        auto layout=components(support,w);
        trace_boundaries(geometry.field,box,support,layout,w);
        const auto count=layout.volumes.size();
        require(count>=2&&layout.negative&&layout.negative<count&&!layout.surfaces.empty(),"missing open sector");
        auto& stats=data.stats;
        stats.fragments=mother_sum(stats.fragments,count-1);
        limit(stats.fragments,limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
        w.record(count+1);
        const auto first=data.multiple.size();
        geometry.cells[row]=Geometry::whole|Geometry::divided;
        for(std::size_t i=0;i<count;++i)data.multiple.push_back(i>=layout.negative);
        // Volume flags are charged by the partition ledger. Only actual
        // finite faces own pieces, and only EB pieces bind the source.
        geometry.regions.emplace(row,Region{std::move(support),std::move(layout),first});
    }
    // Keep a paired wall once. If there is just one whole face and the
    // incident bodies use the default local address, derive it by index.
    void wall(LocalIndex key,unsigned axis,bool publish){
        const auto knot=key[axis];
        const bool left=knot>0,right=knot<data.grid.cell_shape[axis];
        auto low=key;
        if(left)--low[axis];
        const auto lr=left?data.row(low):0,rr=right?data.row(key):0;
        const auto* a=left?region(lr):nullptr;
        const auto* b=right?region(rr):nullptr;
        const unsigned lo=2*axis+1,hi=2*axis;
        if(!publish&&a&&b)compatible(a->support,a->layout,b->support,b->layout,axis,w);
        const auto n=a?a->layout.openings[lo].size():b?b->layout.openings[hi].size():1;
        if(left&&right&&(!a||!b))require(n==1,"a strict neighbor cannot border a divided wall");
        const auto role=left&&right?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior;
        if(!publish){
            // Replace exactly one implicit wall, even for several openings.
            --data.stats.derived_faces;--data.stats.faces;
            data.stats.incidences-=left&&right?2:1;
        }
        for(std::size_t k=0;k<n;++k){
            const auto l=a?a->layout.openings[lo][k].volume:0;
            const auto r=b?b->layout.openings[hi][k].volume:0;
            const bool derived=n==1&&!l&&!r;
            if(publish){
                // The grouped flag addresses stay in the cell layout. The
                // connectivity row needs only the two true local owners.
                if(!derived)data.exceptions[{key,int(axis)}].push_back({role,{l,r},false,0,{}});
                continue;
            }
            if(left&&right){
                const auto ls=a?std::size_t(l>=a->layout.negative):geometry.cell(lr).first;
                const auto rs=b?std::size_t(r>=b->layout.negative):geometry.cell(rr).first;
                require(ls==rs,"different materials across a strict channel");
            }
            count_connectivity_face(data,limits,key,axis,role,derived);
            const auto mark=[&](std::size_t row,unsigned side){
                if(!derived)geometry.cells[row]&=~(1u<<side);
            };
            if(left)mark(lr,lo);
            if(right)mark(rr,hi);
            if(!derived){
                const auto& pieces_on_wall=a?a->layout.openings[lo][k].flags:b->layout.openings[hi][k].flags;
                reserve(pieces_on_wall.size(),false);
            }
        }
    }
    void faces(std::size_t row,const Region& local,bool publish){
        const auto p=data.index(row);
        for(unsigned a=0;a<3;++a){
            // Shared irregular walls are visited by the low cell only.
            auto previous=p;
            if(p[a])--previous[a];
            if(!p[a]||!(geometry.cells[data.row(previous)]&Geometry::divided))wall(p,a,publish);
            auto q=p;++q[a];wall(q,a,publish);
        }
        for(const auto& eb:local.layout.surfaces){
            if(publish){
                data.exceptions[{p,3}].push_back({FaceRole::MaterialInterface,eb.volumes,false,0,{}});
                continue;
            }
            count_connectivity_face(data,limits,p,3,FaceRole::MaterialInterface,false);
            reserve(eb.flags.size(),true);
        }
    }
};
}
ConnectivityCell Geometry::cell(std::size_t row)const{
    const auto bits=cells[row];
    const auto derived=static_cast<unsigned char>(bits&whole);
    if(!(bits&divided))return {std::size_t(bool(bits&positive)),1,derived,0};
    const auto& region=regions.at(row);
    return {region.first,region.layout.volumes.size(),derived,64};
}
void assemble(const CheckedDefinition& definition,const SourceId& source,Field field,
              const MaterialTopologyRequest& request,ConnectivityData& data,Work& w,const StrictCellSign& prior){
    // No fast-path state has been published when this certificate is tried.
    const auto n=data.grid.cell_shape;
    const auto cells=data.grid.cell_count;
    const auto& limits=request.limits;
    limit(cells,limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
    w.record(w.product(4,n[0]+1));w.record(cells);
    auto& runs=data.runs;
    runs.cells.resize(n[0]);runs.knots.resize(n[0]+1);
    std::iota(runs.cells.begin(),runs.cells.end(),0);
    std::iota(runs.knots.begin(),runs.knots.end(),0);
    runs.cell_repeats.assign(n[0],1);runs.knot_repeats.assign(n[0]+1,1);
    data.stats={};
    data.stats.template_cells=data.stats.fragments=data.stats.cells=cells;
    data.stats.faces=data.stats.derived_faces=data.grid.face_count;
    data.stats.incidences=w.product(cells,6);
    w.record(4);
    auto geometry=std::make_shared<Geometry>(Geometry{definition,source,std::move(field),{},{}});
    geometry->cells.resize(cells);
    Builder builder{data,*geometry,limits,w};
    std::array<std::vector<Q>,3> edges;
    for(unsigned a=0;a<3;++a)for(const auto& x:data.grid.exact_edges[a])edges[a].push_back(w.derived(x));
    for(std::size_t row=0;row<cells;++row){
        const auto p=data.index(row);
        if(prior){
            w.node();
            if(const auto s=prior(p)){builder.regular(row,*s);continue;}
        }
        Box box;
        for(unsigned a=0;a<3;++a){
            box.lower[a]=edges[a][p[a]];
            box.upper[a]=edges[a][p[a]+1];
        }
        builder.cell(row,box,bool(prior));
    }
    // All logical capacities precede allocation of permanent face rows.
    for(const auto& [row,local]:geometry->regions)builder.faces(row,local,false);
    limit(mother_sum(cells,data.stats.stored_faces),limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
    w.record(w.product(3,data.stats.stored_faces));
    for(const auto& [row,local]:geometry->regions)builder.faces(row,local,true);
    data.convex=std::move(geometry);
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-19 23:50 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-19 23:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:13 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)

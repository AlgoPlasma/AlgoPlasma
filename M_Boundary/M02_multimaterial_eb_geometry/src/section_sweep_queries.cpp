// SPDX-License-Identifier: GPL-3.0-only
#include "section_sweep_detail.hpp"
#include "connectivity_location.hpp"
#include "coupled_section_transport.hpp"
#include "independent_section_queries.hpp"
#include "planar_algebraic_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {
using namespace finite_internal;

template<class T>T take(Result<T> value){
    rethrow_numeric_environment_failure(value.diagnostics);
    if(!value){const auto& d=value.diagnostics.front();fail(d.code,d.message,d.location);}
    return std::move(*value.value);
}
void require(bool value,const char* message){mother_require(value,"SECTION_SWEEP_QUERY_UNRESOLVED",message);}
const AlgebraicData& data(const SectionSweepGeometry& ctx,std::size_t footprint){
    return *AlgebraicAccess::owned(ctx.atlas.atlases[footprint].partition);
}
const AlgebraicPointSupport& native_point(const SectionSweepGeometry& s,std::size_t point){
    const auto& n=s.atlas.points[point].native;
    return *data(s,n.footprint).supports[n.stratum].point;
}
Q level(const SectionSweepGeometry& ctx,std::size_t at,Work& w){
    return w.derived(ctx.levels.at(at));
}
std::optional<bool> in_box(const ExactGridDescriptor& grid,const CellKey* cell,const P3& p,Work& w){
    bool boundary=false;
    for(int a=0;a<3;++a){
        w.comparison();
        const auto& knots=grid.exact_edges[a];
        const auto first=cell?static_cast<std::size_t>(cell->index[a]-grid.original.first_cell[a]):0;
        const auto last=cell?first+1:knots.size()-1;
        const auto lo=w.derived(knots[first]),hi=w.derived(knots[last]);
        if(p[a]<lo||p[a]>hi)return {};
        boundary|=p[a]==lo||p[a]==hi;
    }
    return boundary;
}
std::array<std::string,2> local(const SectionSweepGeometry& s,const P3& p,Work& w){
    const auto axes=s.atlas.axes;
    return {w.text(p[axes[0]]),w.text(p[axes[1]])};
}
struct ProjectedHit {
    StratifiedPointState state=StratifiedPointState::Outside;
    std::optional<std::size_t> point,arc;
    const SectionAreaIncidence* membership=nullptr;
    std::vector<Diagnostic> diagnostics;
};
std::optional<std::size_t> footprint_axis(const std::vector<std::string>& knots,const Q& value,Work& w){
    const auto below=[&](std::size_t index){
        w.comparison();return w.derived(knots[index])<value;
    };
    if(below(knots.size()-1)){return {};}
    w.comparison();if(value<w.derived(knots.front()))return {};
    // Choose the lower footprint on shared knots. Matched wall arcs and corner
    // endpoints give the same physical identities from any incident atlas.
    std::size_t first=1,last=knots.size()-1;
    while(first<last){
        w.node();const auto mid=first+(last-first)/2;
        if(below(mid))first=mid+1;else last=mid;
    }
    return first-1;
}
std::size_t index_in_footprint(const SectionGrid& atlas,std::size_t footprint,int axis){
    return atlas.axes[0]==axis?footprint/atlas.shape[1]:footprint%atlas.shape[1];
}
std::optional<std::array<Q,2>> coupled_root_walls(const SectionSweepGeometry& s,const ExactGridDescriptor& grid,
    std::size_t footprint,Work& w){
    if(!s.coupled)return {};
    const auto root=s.coupled->axes[0];
    const auto& knots=grid.exact_edges[root];
    const auto cell=index_in_footprint(s.atlas,footprint,root);
    std::array<Q,2> walls{w.derived(knots[cell]),w.derived(knots[cell+1])};
    if(knots.size()==2)return walls;
    const auto& range=s.coupled->root_bounds;
    w.comparison();w.comparison();
    if(w.derived(range[0])<=walls[0]||w.derived(range[1])>=walls[1])return {};
    return walls;
}
ProjectedHit projected(const SectionSweepGeometry& s,const ExactGridDescriptor& grid,const P3& p,Work& w,
    std::optional<std::size_t> preferred={}){
    std::array<std::size_t,2> box;
    if(preferred){
        box={*preferred/s.atlas.shape[1],*preferred%s.atlas.shape[1]};
        for(int i=0;i<2;++i){
            const auto axis=s.atlas.axes[i];const auto& knots=grid.exact_edges[axis];
            const auto lo=w.derived(knots[box[i]]),hi=w.derived(knots[box[i]+1]);
            w.comparison();if(p[axis]<lo||p[axis]>hi)return {};
        }
    }else{
        for(int i=0;i<2;++i){
            const auto axis=s.atlas.axes[i];
            const auto cell=footprint_axis(grid.exact_edges[axis],p[axis],w);
            if(!cell)return {};
            box[i]=*cell;
        }
    }
    const auto footprint=box[0]*s.atlas.shape[1]+box[1];
    const auto& atlas=s.atlas.atlases[footprint];
    const auto reference=[&]{
        const auto walls=coupled_root_walls(s,grid,footprint,w);
        if(!walls)return local(s,p,w);
        const auto [root,profile,axial]=s.coupled->axes;
        const auto x=coupled_section_transport_x(*s.coupled,*walls,p[root],p[profile],p[axial],false,w);
        auto x_token=w.text(x),y_token=w.text(p[profile]);
        if(s.atlas.axes[0]==root)return std::array<std::string,2>{std::move(x_token),std::move(y_token)};
        return std::array<std::string,2>{std::move(y_token),std::move(x_token)};
    }();
    auto found=algebraic_query(data(s,footprint),reference,w.work);
    ProjectedHit hit;hit.state=found.state;hit.diagnostics=std::move(found.diagnostics);
    if(found.stratum){
        hit.point=atlas.points.at(*found.stratum);
        hit.arc=atlas.arcs.at(*found.stratum);
        hit.membership=&atlas.membership.at(*found.stratum);
    }
    return hit;
}
std::size_t footprint(const SectionSweepGeometry& s,const ExactGridDescriptor& grid,const FragmentCellScope& scope){
    const auto a=s.atlas.axes[0],b=s.atlas.axes[1];
    const auto i=static_cast<std::size_t>(scope.cell.index[a]-grid.original.first_cell[a]);
    const auto j=static_cast<std::size_t>(scope.cell.index[b]-grid.original.first_cell[b]);
    return i*s.atlas.shape[1]+j;
}
AreaPointState area(const ProjectedHit& hit,std::size_t a,Work& w){
    if(hit.membership){
        w.comparison();if(hit.membership->interior==a)return AreaPointState::Interior;
        for(auto id:hit.membership->closure){
            w.comparison();if(id==a)return AreaPointState::Boundary;
        }
    }
    return AreaPointState::Outside;
}
bool on_point(const SectionSweepGeometry& s,SweepPoint at,const ProjectedHit& at_section,const Q& z,Work& w){
    w.comparison();return at.stratum==at_section.point&&level(s,at.level,w)==z;
}
int edge_hit(const SectionSweepGeometry& s,const SweepEdge& edge,const ProjectedHit& at_section,const Q& z,Work& w){
    w.comparison();
    if(edge.kind==SweepEdgeKind::Horizontal){
        if(level(s,edge.level,w)!=z)return -1;
        if(edge.stratum==at_section.arc)return 1;
        for(const auto& end:sweep_edge_endpoints(s,edge))if(end.stratum==at_section.point)return 0;
        return -1;
    }
    if(at_section.point!=edge.stratum)return -1;
    const auto a=level(s,edge.level,w),b=level(s,edge.level+1,w);
    if(z<a||z>b)return -1;
    return z==a||z==b?0:1;
}
int feature_hit(const MotherFeatureAddress& object,const ProjectedHit& at_section,const Q& z,Work& w){
    const auto& s=*object.owner->section_sweep;
    const auto& face=s.features[object.feature];
    if(face.point)return on_point(s,*face.point,at_section,z,w)?0:-1;
    for(const auto& span:face.spans)if(edge_hit(s,span.edge,at_section,z,w)>=0){
        for(auto endpoint:object.owner->features[object.feature].finite.endpoints)
            if(on_point(s,*s.features[endpoint].point,at_section,z,w))return 0;
        return 1;
    }
    return -1;
}
SupportRelation patch_hit(const SectionSweepGeometry& s,const SweepPatch& patch,const ProjectedHit& at_section,
    const P3& p,Work& w,bool& hit){
    hit=false;const auto& z=p[s.proof->axis];w.comparison();
    if(patch.kind==SweepPatchKind::Area){
        if(z!=level(s,patch.level,w))return SupportRelation::ClosureOnly;
        const auto at=area(at_section,patch.stratum,w);hit=at!=AreaPointState::Outside;
        return at==AreaPointState::Interior?SupportRelation::RelativeDomain:SupportRelation::ClosureOnly;
    }
    const auto lo=level(s,patch.level,w),hi=level(s,patch.level+1,w);
    if(z<lo||z>hi)return SupportRelation::ClosureOnly;
    const auto& arc=s.atlas.arcs[patch.stratum];
    if(at_section.arc!=patch.stratum){
        hit=at_section.point==arc.ends[0]||at_section.point==arc.ends[1];
        return SupportRelation::ClosureOnly;
    }
    hit=true;return z==lo||z==hi?SupportRelation::ClosureOnly:SupportRelation::RelativeDomain;
}
Q coupled_chart_parameter(const SectionSweepGeometry& s,const ExactGridDescriptor& grid,const ProjectedArc& arc,
    const Q& x,const Q& axial,bool to_physical,Work& w){
    const auto& chart=*s.coupled;
    if(arc.branch){
        const auto offset=coupled_section_shift(chart,axial,w);
        return w.add(x,to_physical?offset:-offset);
    }
    const auto walls=coupled_root_walls(s,grid,arc.native.footprint,w);
    if(!walls)return x;
    const auto profile=chart.axes[1];
    const auto& knots=grid.exact_edges[profile];
    require(arc.wall&&s.atlas.axes[arc.wall->normal]==profile&&arc.wall->knot<knots.size(),
        "an edge parametrized by the root coordinate needs its actual fixed profile grid edge");
    const auto fixed=w.derived(knots[arc.wall->knot]);
    return coupled_section_transport_x(chart,*walls,x,fixed,axial,to_physical,w);
}

BoundaryPosition position(const SectionSweepGeometry& s,const ExactGridDescriptor& grid,const ProjectedAddress& address,
    const std::optional<std::string>& parameter,const std::string& width,const Q& axial,bool graph,Work& w){
    auto reference_width=width;
    const auto walls=coupled_root_walls(s,grid,address.footprint,w);
    const bool moving=walls&&axial!=w.derived(s.coupled->plane.cut);
    if(moving&&!graph){
        // A horizontal wall trace can stretch when mapped about its fixed
        // corner. The certified extrema bound both affine segment slopes.
        const auto& chart=*s.coupled;
        const auto& lo=(*walls)[0];const auto& hi=(*walls)[1];
        const auto left=w.add(w.derived(chart.root_bounds[0]),-lo);
        const auto right=w.add(hi,-w.derived(chart.root_bounds[1]));
        const auto target=curve_view_internal::parameter(width,w);
        reference_width=w.text(w.div(w.mul(target,std::min(left,right)),w.add(hi,-lo)));
    }
    auto planar=algebraic_locate(data(s,address.footprint),address.stratum,parameter,reference_width,w.work);
    BoundaryPosition out;out.target_reached=planar.target_reached;out.diagnostics=std::move(planar.diagnostics);
    if(planar.lower[0].empty()||planar.upper[0].empty())return out;
    auto bounds=std::array<RationalInterval,3>{};const auto& axes=s.atlas.axes;
    const auto fixed=w.text(axial);bounds[s.proof->axis]={fixed,fixed};
    for(int i=0;i<2;++i)bounds[axes[i]]={std::move(planar.lower[i]),std::move(planar.upper[i])};
    if(moving){
        const auto& chart=*s.coupled;
        const auto root=chart.axes[0],profile=chart.axes[1];
        const auto lo=w.derived(bounds[root].lower),hi=w.derived(bounds[root].upper);
        if(graph){
            const auto offset=coupled_section_shift(chart,axial,w);
            bounds[root]={w.text(w.add(lo,offset)),w.text(w.add(hi,offset))};
        }else if(lo!=hi||(lo!=(*walls)[0]&&lo!=(*walls)[1])){
            const auto y=w.derived(bounds[profile].lower);
            const auto cell=index_in_footprint(s.atlas,address.footprint,profile);
            const auto& knots=grid.exact_edges[profile];
            require(bounds[profile].lower==bounds[profile].upper&&
                (y==w.derived(knots[cell])||y==w.derived(knots[cell+1])),
                "a non-source swept curve or point must lie on a fixed wall of its own physical footprint");
            bounds[root]={w.text(coupled_section_transport_x(chart,*walls,lo,y,axial,true,w)),
                w.text(coupled_section_transport_x(chart,*walls,hi,y,axial,true,w))};
        }
    }
    for(int a=0;a<3;++a){
        w.record(w.sum(bounds[a].lower.size(),bounds[a].upper.size()));
        const Rational lo(bounds[a].lower),hi(bounds[a].upper);out.enclosure[a]=outward(lo,hi);
        if(lo==hi)out.exact[a]=bounds[a].lower;
    }
    out.exact_bounds=std::move(bounds);return out;
}
BoundaryPosition point_position(const SectionSweepGeometry& s,const ExactGridDescriptor& grid,SweepPoint p,const std::string& width,Work& w){
    const auto& point=s.atlas.points[p.stratum];
    return position(s,grid,point.native,{},width,level(s,p.level,w),point.sign==Sign::Zero,w);
}
}

namespace {
FiniteNormalValue patch_normal(const FiniteSourceQuery& actual,const NormalQueryRequest& request,Work& w,
                              const ConnectivityLocation* at=nullptr){
    FiniteNormalValue normal;normal.state=CertifiedNormalState::Unresolved;
    if(actual.gradient){
        if(actual.exact_gradient){
            P3 ray;for(int a=0;a<3;++a)ray[a]=w.derived((*actual.exact_gradient)[a]);
            normal=at?at->normal(ray):normal_value(geometry_internal::normalize(ray,request,w),w);
        }else normal=interval_normal_with_work(*actual.gradient,request,w);
    }
    return normal;
}
void check_projection(const ProjectedHit& hit,Work& w){
    mother_check(w.work);
    rethrow_numeric_environment_failure(hit.diagnostics);
    if(!hit.diagnostics.empty()){
        const auto& e=hit.diagnostics.front();fail(e.code,e.message,e.location);
    }
    require(hit.state!=StratifiedPointState::Unresolved&&hit.state!=StratifiedPointState::Outside,
            "no exact projected stratum in the physical box");
}
} // namespace

// Representative slabs span whole runs of actual cells. Their transverse
// atlas is physical. Each repeated axial wall uses its actual knot for
// containment and its representative only to address the projected pieces.
void locate_section(ConnectivityLocation& at){
    auto& w=at.w;
    const auto& d=at.data;
    const auto& s=*d.geometry;
    const auto axis=d.runs.axis;
    auto rep=at.index;
    rep[axis]=d.runs.cells[rep[axis]];
    const auto row=d.row(rep);
    const auto& cell=d.cells[row];
    auto volumes=d.volumes.find(row);
    if(volumes==d.volumes.end()&&cell.count==1&&!(cell.special&64)){
        bool whole=true;
        for(unsigned side=0;side<6;++side)if(at.walls&(1u<<side))
            whole&=d.face_slot(at.index,rep,cell.derived,side/2,side%2).implicit;
        if(whole){at.whole();return;}
    }
    const auto footprint=rep[s.atlas.axes[0]]*s.atlas.shape[1]+rep[s.atlas.axes[1]];
    const auto projected_here=projected(s,d.grid,at.point,w,footprint);
    check_projection(projected_here,w);
    const auto& z=at.point[axis];
    if(volumes==d.volumes.end()){
        require(cell.count==1,"an implicit section volume must fill the box");
        at.volume(0);
    }else for(std::size_t j=0;j<volumes->second.size();++j){
        for(const auto& atom:volumes->second[j]){
            w.node();
            if(z>=level(s,atom.slab,w)&&z<=level(s,atom.slab+1,w)&&
               area(projected_here,atom.area,w)!=AreaPointState::Outside){at.volume(j);break;}
        }
    }
    for(unsigned side=0;side<=6;++side){
        if(side==6?!(cell.special&64):!(at.walls&(1u<<side)))continue;
        const int a=side/2;
        const auto slot=d.face_slot(at.index,rep,cell.derived,a,side%2);
        if(slot.implicit){at.face(side,0);continue;}
        const auto group=d.exceptions.find({slot.key,a});
        require(group!=d.exceptions.end(),"missing finite section wall");
        for(std::size_t k=0;k<group->second.size();++k){
            const auto& face=group->second[k];
            const bool eb=face.role==FaceRole::MaterialInterface;
            ConnectivityFaceHit* hit=nullptr;
            std::vector<std::pair<SweepPatchKind,std::size_t>> emitted;
            for(const auto index:face.patches){
                w.node();
                const auto& patch=s.patches[index];
                bool found=false;
                if(a==axis&&patch.kind==SweepPatchKind::Area&&!eb){
                    found=area(projected_here,patch.stratum,w)!=AreaPointState::Outside;
                }else patch_hit(s,patch,projected_here,at.point,w,found);
                if(!found)continue;
                if(!hit)hit=&at.face(side,k,eb?&sweep_patch_source(s,patch):nullptr);
                if(!eb||(!hit->reference_normals.empty()&&s.independent))break;
                require(patch.independent_axis||patch.branch.has_value(),"real source branch required");
                if(!s.independent){
                    const auto branch=std::make_pair(patch.kind,*patch.branch);
                    if(std::find(emitted.begin(),emitted.end(),branch)!=emitted.end())continue;
                    w.record();emitted.push_back(branch);
                }
                const auto actual=s.independent?
                    take(independent_section_source_with_work(s,d.grid,sweep_patch_source(s,patch),at.point,w.work)):
                    take(sweep_branch_with_work(*s.proof,patch.kind==SweepPatchKind::Area,*patch.branch,at.point,w.work));
                mother_check(w.work);
                rethrow_numeric_environment_failure(actual.diagnostics);
                if(!actual.diagnostics.empty()){
                    const auto& e=actual.diagnostics.front();fail(e.code,e.message,e.location);
                }
                w.record();
                hit->reference_normals.push_back(patch_normal(actual,at.request,w,&at));
            }
        }
    }
}

Result<FiniteFaceQuery> sweep_face_query(const FiniteFaceSupportRef& support,const MotherFaceAddress& address,
    const MotherP3& p,AnalysisWork& work){
    const auto before=work.used;
    if(geometry_internal::stopped(work))return success(stopped<FiniteFaceQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        const auto& c=*address.owner;const auto& s=*c.section_sweep;
        const auto& face=c.faces[address.face];FiniteFaceQuery out;
        out.state=GeometryQueryState::Complete;out.location=FacePointState::Outside;out.boundary_provenance=FiniteCapability::Complete;
        const auto box=in_box(c.grid,support.cell(),p,w);
        if(box){
            // An owning face cannot mix projected footprints. A transverse
            // channel uses the single canonical wall trace of its two cells.
            const auto& patch=s.patches[face.children.front()];
            const auto owner=patch.kind==SweepPatchKind::Area?s.atlas.areas[patch.stratum].footprint:
                s.atlas.arcs[patch.stratum].native.footprint;
            const auto at=projected(s,c.grid,p,w,owner);
            if(at.state==StratifiedPointState::Unresolved){
                out.state=GeometryQueryState::Unresolved;out.location.reset();out.diagnostics=at.diagnostics;
            }else if(at.state!=StratifiedPointState::Outside){
                bool relative=false;
                for(std::size_t i=0;i<face.children.size();++i){
                    w.node();bool hit=false;
                    const auto relation=patch_hit(s,s.patches[face.children[i]],at,p,w,hit);
                    if(!hit)continue;
                    auto piece=support.piece(i);w.record(2);out.pieces.push_back({piece,relation,{piece.source(0)}});
                    relative|=relation==SupportRelation::RelativeDomain;
                }
                if(!out.pieces.empty()){
                    const auto& z=p[s.proof->axis];out.lowest_atom_dimension=2;
                    for(std::size_t i=0;i<face.internal.size();++i){
                        w.node();const auto dim=feature_hit({address.owner,face.internal[i]},at,z,w);
                        if(dim>=0){w.record();out.internal_features.push_back(support.internal_feature(i));out.lowest_atom_dimension=std::min(dim,out.lowest_atom_dimension);}
                    }
                    for(std::size_t i=0;i<face.finite.cycles.size();++i)for(std::size_t j=0;j<face.finite.cycles[i].size();++j){
                        w.node();const auto feature=c.occurrences[face.finite.cycles[i][j]].feature;
                        const auto dim=feature_hit({address.owner,feature},at,z,w);
                        if(dim>=0){w.record();out.boundary_occurrences.push_back(support.cycle_use(i,j));out.lowest_atom_dimension=std::min(dim,out.lowest_atom_dimension);}
                    }
                    out.crease=!out.internal_features.empty();out.boundary=!out.boundary_occurrences.empty();
                    out.artificial_seam=!relative&&!out.boundary&&!out.crease;
                    out.location=out.boundary?FacePointState::Boundary:FacePointState::Interior;
                }
            }
        }else out.outside_scope=true;
        if(geometry_internal::stopped(work))return success(stopped<FiniteFaceQuery>(work,before));
        w.record();out.owner=support;out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteFaceQuery>(e);
        return success(stopped<FiniteFaceQuery>(work,before));
    }
}

Result<FragmentPointQuery> sweep_volume_query(const MotherVolumeAddress& address,const MotherP3& p,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        const auto& s=*address.owner->section_sweep;
        const auto cell=s.body_cells[address.volume];
        const auto scope_box=in_box(address.owner->grid,&s.scopes[cell].cell,p,w);
        FragmentPointQuery out;out.state=FragmentPointState::Outside;
        if(scope_box){
            const auto& grid=address.owner->grid;
            const auto at=projected(s,grid,p,w,footprint(s,grid,s.scopes[cell]));
            if(at.state==StratifiedPointState::Unresolved){
                out.state=FragmentPointState::Unresolved;out.diagnostics=at.diagnostics;
            }else{
                bool own=false,other=false;const auto& z=p[s.proof->axis];
                for(const auto body:s.cell_bodies[cell]){
                    w.node();
                    for(const auto& row:s.bodies[body]){
                        w.node();if(z<level(s,row.slab,w)||z>level(s,row.slab+1,w))continue;
                        if(area(at,row.area,w)==AreaPointState::Outside)continue;
                        if(body==address.volume)own=true;else other=true;
                    }
                }
                if(own)out.state=*scope_box||other?FragmentPointState::Boundary:FragmentPointState::Interior;
            }
        }
        if(geometry_internal::stopped(work))return success(stopped<FragmentPointQuery>(work,before));
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FragmentPointQuery>(e);
        return success(stopped<FragmentPointQuery>(work,before));
    }
}

Result<PiecewiseFeatureQuery> sweep_feature_query(const MotherFeatureAddress& address,const MotherP3& p,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        const auto& s=*address.owner->section_sweep;PiecewiseFeatureQuery out;
        out.state=GeometryQueryState::Complete;
        if(in_box(address.owner->grid,nullptr,p,w)){
            auto at=projected(s,address.owner->grid,p,w);
            if(at.state==StratifiedPointState::Unresolved){out.state=GeometryQueryState::Unresolved;out.diagnostics=std::move(at.diagnostics);}
            else if(at.state!=StratifiedPointState::Outside){
                const auto dim=feature_hit(address,at,p[s.proof->axis],w);
                out.hit=dim>=0;out.boundary=dim==0&&address.owner->features[address.feature].finite.dimension==1;
                if(out.hit){out.position.exact=geometry_internal::point(p,w);out.position.target_reached=true;}
            }
        }
        if(geometry_internal::stopped(work))return success(stopped<PiecewiseFeatureQuery>(work,before));
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<PiecewiseFeatureQuery>(e);
        return success(stopped<PiecewiseFeatureQuery>(work,before));
    }
}

Result<BoundaryPosition> sweep_point_position(const MotherFeatureAddress& address,const std::string& width,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);curve_view_internal::Ledger ledger(work);auto& w=ledger.w;
        curve_view_internal::positive_width(width,w);const auto& s=*address.owner->section_sweep;
        const auto p=s.features[address.feature].point;
        require(p.has_value(),"exact swept vertex owns one actual projected point and finite axial level");
        auto out=point_position(s,address.owner->grid,*p,width,w);out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){return failure<BoundaryPosition>(e);}
}

void sweep_build_curve_view(CurveViewData& out,const MotherFeatureAddress& address,AnalysisWork& work){
    curve_view_internal::Ledger ledger(work);auto& w=ledger.w;const auto& s=*address.owner->section_sweep;
    const auto& feature=s.features[address.feature];const auto& actual=address.owner->features[address.feature];
    if(actual.finite.dimension!=1){out.capability=CurveViewCapability::Unavailable;return;}
    require(!feature.spans.empty(),"finite swept curve owns at least one exact chart");
    AlgebraicJointWorkspace kernel(work,s.atlas.atlases.front().partition.request());
    for(std::size_t i=0;i<feature.spans.size();++i){
        w.node();w.record(10);const auto& span=feature.spans[i];const auto& edge=span.edge;
        CurveViewChartData chart;
        chart.address_kind=CurveViewChartAddressKind::MotherNative;chart.mother_chart=MotherViewChartAddress{i,0};
        chart.original=i;chart.direction=span.direction;chart.backing={0};
        const auto ends=sweep_edge_endpoints(s,edge);
        if(edge.kind==SweepEdgeKind::Vertical){
            chart.axis=s.proof->axis;
            for(int j=0;j<2;++j)chart.rational[j]=w.text(level(s,ends[j].level,w));
        }else{
            const auto& arc=s.atlas.arcs[edge.stratum];
            const auto& n=arc.native;
            const auto& native=data(s,n.footprint).supports[n.stratum].arc;
            const auto coordinate=native->vertical?1:0;chart.axis=s.atlas.axes[coordinate];
            for(std::size_t j=0;j<2;++j){
                const auto& point=native_point(s,ends[j].stratum);
                auto coordinate_address=curve_view_internal::accept(kernel.coordinate_address(point,coordinate));
                if(coordinate_address.lower==coordinate_address.upper){
                    if(s.coupled&&chart.axis==s.coupled->axes[0]){
                        const auto axial=level(s,edge.level,w);
                        chart.rational[j]=w.text(coupled_chart_parameter(s,address.owner->grid,arc,w.derived(coordinate_address.lower),axial,true,w));
                    }else chart.rational[j]=std::move(coordinate_address.lower);
                }
            }
        }
        out.charts.push_back(std::move(chart));
    }
    out.topology=actual.closed?CurveTopology::Closed:CurveTopology::Open;
    if(!actual.closed){
        const auto first=out.charts.front().direction>0?ChartEnd::Lower:ChartEnd::Upper;
        const auto last=out.charts.back().direction>0?ChartEnd::Upper:ChartEnd::Lower;
        out.ends=std::array<CurveViewEndOccurrence,2>{{{0,first},{out.charts.size()-1,last}}};
    }
    out.capability=CurveViewCapability::Complete;
}

void sweep_chart_location(CurveChartLocation& out,const MotherFeatureAddress& address,std::size_t i,const std::string* parameter,
    ChartEnd end,const std::string& width,AnalysisWork& work){
    curve_view_internal::Ledger ledger(work);auto& w=ledger.w;
    const auto& s=*address.owner->section_sweep;const auto& grid=address.owner->grid;const auto& edge=s.features[address.feature].spans.at(i).edge;
    const auto bounds=sweep_edge_endpoints(s,edge);
    const auto finish=[&](std::size_t j){
        out.membership=j?ChartMembership::UpperLimit:ChartMembership::LowerLimit;
        auto position=point_position(s,grid,bounds[j],width,w);out.diagnostics=position.diagnostics;out.position=std::move(position);
    };
    if(!parameter){finish(end==ChartEnd::Lower?0:1);return;}
    auto x=curve_view_internal::parameter(*parameter,w);
    if(edge.kind==SweepEdgeKind::Vertical){
        const auto lo=level(s,bounds[0].level,w),hi=level(s,bounds[1].level,w);
        if(x<lo||x>hi){out.membership=ChartMembership::Outside;return;}
        if(x==lo||x==hi){finish(x==lo?0:1);return;}
        out.membership=ChartMembership::Interior;
        const auto& point=s.atlas.points[edge.stratum];
        auto placed=position(s,grid,point.native,{},width,x,point.sign==Sign::Zero,w);
        out.diagnostics=placed.diagnostics;out.position=std::move(placed);return;
    }
    const auto& projected_arc=s.atlas.arcs[edge.stratum];
    const auto& n=projected_arc.native;
    const auto& arc=*data(s,n.footprint).supports[n.stratum].arc;
    const auto axis=arc.vertical?1:0;
    const auto axial=level(s,edge.level,w);
    if(s.coupled&&s.atlas.axes[axis]==s.coupled->axes[0])
        x=coupled_chart_parameter(s,grid,projected_arc,x,axial,false,w);
    AlgebraicJointWorkspace kernel(work,s.atlas.atlases.front().partition.request());
    const auto exact=w.text(x);
    const AlgebraicRootAddress value{{w.text(-Q(x.numerator())),w.text(Q(x.denominator()))},exact,exact};
    const auto relative=[&](std::size_t j){
        return curve_view_internal::accept(kernel.compare_coordinate_to_root(native_point(s,bounds[j].stratum),axis,value));
    };
    const auto lo=relative(0),hi=relative(1);
    if(lo>0||hi<0){out.membership=ChartMembership::Outside;return;}
    if(lo==0||hi==0){finish(lo==0?0:1);return;}
    out.membership=ChartMembership::Interior;
    auto placed=position(s,grid,n,exact,width,axial,projected_arc.branch.has_value(),w);
    out.diagnostics=placed.diagnostics;out.position=std::move(placed);
}

Result<FiniteOriginalNormalQuery> sweep_normals_with_work(const FiniteFaceSupportRef& support,const MotherFaceAddress& address,
    const MotherP3& p,const NormalQueryRequest& request,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        geometry_internal::validate_normal_request(request,w);
        auto hit=take(sweep_face_query(support,address,p,work));
        if(hit.state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
        FiniteOriginalNormalQuery out;out.owner=support;out.state=hit.state;out.diagnostics=std::move(hit.diagnostics);
        const auto& c=*address.owner;const auto& s=*c.section_sweep;const auto& face=c.faces[address.face];
        if(hit.state==GeometryQueryState::Complete&&face.source_zero)for(const auto& h:hit.pieces){
            w.node();const auto& patch=s.patches[face.children[h.piece.index()]];
            require(patch.independent_axis||patch.branch.has_value(),"a true finite sweep EB piece needs an actual original comparison");
            auto source=h.piece.source(0);
            if(s.independent&&!out.uses.empty()){
                // Coincident chart endpoints of one original function share
                // the same derivative, with one source use per true piece.
                const auto& first=out.uses.front();
                require(source.source()==first.source.source(),"independent finite face pieces need the same original source");
                const auto& normal=first.normal;
                std::size_t size=4;
                if(normal.exact_ray)for(const auto& x:*normal.exact_ray)size=w.sum(size,x.size());
                if(normal.unit_components)for(const auto& x:*normal.unit_components)size=w.sum(size,w.sum(x.lower.size(),x.upper.size()));
                w.record(size);
                out.uses.push_back({h.piece,std::move(source),normal,first.differentiability});
                continue;
            }
            auto actual=s.independent?take(independent_section_source_with_work(c,sweep_patch_source(s,patch),p,work)):
                take(sweep_branch_with_work(*s.proof,patch.kind==SweepPatchKind::Area,*patch.branch,p,work));
            if(actual.state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
            auto normal=patch_normal(actual,request,w);
            if(normal.state!=CertifiedNormalState::Certified){out.state=GeometryQueryState::Unresolved;out.diagnostics=std::move(actual.diagnostics);}
            w.record();out.uses.push_back({h.piece,std::move(source),std::move(normal),source_differentiability(actual.smoothness)});
        }
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteOriginalNormalQuery>(e);
        return success(stopped<FiniteOriginalNormalQuery>(work,before));
    }
}
}

// 2026-12-01 22:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 17:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)

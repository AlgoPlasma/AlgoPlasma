// SPDX-License-Identifier: GPL-3.0-only
#include "coupled_fiber_queries.hpp"
#include "coupled_section_transport.hpp"
#include "mother_geometry_detail.hpp"
#include "planar_algebraic_detail.hpp"
#include "planar_algebraic_lookup.hpp"
#include "numeric_execution.hpp"
#include "scoped_mpfr_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {

using geometry_internal::P3;
using geometry_internal::Q;
using geometry_internal::Work;
using Range=std::array<Q,2>;
using curve_view_internal::accept;

void require(bool ok,const char* message){
    if(!ok)fail("COUPLED_FIBER_QUERY_UNRESOLVED",message,"coupled fiber geometry");
}
const auto& root_knots(const CoupledFiberGeometry& g){return g.topology.grid.exact_edges[g.topology.proof.axes[0]];}
const AlgebraicPartition& projected_partition(const CoupledFiberGeometry& g,std::size_t global){
    return g.topology.partition(g.topology.mosaic.representatives[global].strip);
}
const AlgebraicCellSupport& projected_support(const CoupledFiberGeometry& g,std::size_t global){
    return projected_partition(g,global).supports()[g.topology.mosaic.representatives[global].stratum];
}
Q fixed_level(const CoupledFiberGeometry& g,FiberLevel level,Work& w){
    return w.derived(root_knots(g)[level]);
}
Q root_at(const CoupledFiberGeometry& g,const Q& profile,const Q& axial,Work& w){
    const auto& proof=g.topology.proof;
    P3 at{};
    at[proof.axes[1]]=profile;at[proof.axes[2]]=axial;
    const auto jet=coupled_section_source_jet(proof,at,w);
    return w.div(-jet.value,jet.gradient[proof.axes[0]]);
}
bool inside(const Q& x,const Q& low,const Q& high,Work& w){
    w.comparison();w.comparison();return low<=x&&x<=high;
}
bool has_stratum(const std::vector<std::size_t>& strata,std::size_t id,Work& w){
    return std::binary_search(strata.begin(),strata.end(),id,[&](auto a,auto b){w.comparison();return a<b;});
}
bool in_host(const CoupledFiberGeometry& g,std::size_t host,const P3& point,Work& w){
    const auto& topology=g.topology;
    for(unsigned axis=0;axis<3;++axis){
        if(topology.grid.cell_shape[axis]==1)continue; // locate() already checks the full rectangle.
        const auto& edges=topology.grid.exact_edges[axis];
        const auto cell=topology.hosts[host].index[axis]-topology.grid.original.first_cell[axis];
        if(!inside(point[axis],w.derived(edges[cell]),w.derived(edges[cell+1]),w))return false;
    }
    return true;
}

struct FiberPoint {
    std::size_t native,stratum; ///< Local selection address and canonical physical projection.
    Q x,root_x;
    bool projected_boundary;
    Q level(const CoupledFiberGeometry& g,FiberLevel l,Work& w)const{
        return l==g.root_level()?root_x:fixed_level(g,l,w);
    }
};
struct Location {
    std::optional<FiberPoint> point;
    std::vector<Diagnostic> diagnostics;
    bool unresolved=false,outside_scope=false;
};
Location locate(const CoupledFiberGeometry& g,const P3& p,std::size_t strip,Work& w){
    const auto& proof=g.topology.proof;
    for(int a=0;a<3;++a)if(!inside(p[a],w.derived(proof.lower[a]),w.derived(proof.upper[a]),w))
        return {{},{},false,true};
    const auto [root,profile,axial]=proof.axes;
    const auto data=AlgebraicAccess::owned(g.topology.partition(strip));
    auto hit=algebraic_query_stratum(*data,{w.text(p[profile]),w.text(p[axial])},w.work);
    rethrow_numeric_environment_failure(hit.diagnostics);
    if(hit.state==StratifiedPointState::Unresolved)return {{},std::move(hit.diagnostics),true};
    if(!hit.stratum)return {};
    return {FiberPoint{*hit.stratum,g.topology.projected_id(strip,*hit.stratum),p[root],root_at(g,p[profile],p[axial],w),
        hit.state==StratifiedPointState::RequestBoundary},{},false};
}
Location locate_feature(const CoupledFiberGeometry& g,const P3& p,Work& w){
    const auto slot=[&](int axis){
        const auto& knots=g.topology.grid.exact_edges[axis];
        const auto upper=std::upper_bound(knots.begin()+1,knots.end()-1,p[axis],[&](const auto& coordinate,const auto& knot){
            w.comparison();return coordinate<w.derived(knot);
        });
        return static_cast<std::size_t>(upper-knots.begin()-1);
    };
    const auto columns=g.topology.mosaic.shape[1];
    const auto window=slot(g.topology.proof.axes[1])*columns+(columns>1?slot(g.topology.proof.axes[2]):0);
    return locate(g,p,window,w);
}
bool vertex_hit(const CoupledFiberGeometry& g,const FiberVertex& vertex,const FiberPoint& at,Work& w){
    w.comparison();return vertex.stratum==at.stratum&&at.x==at.level(g,vertex.level,w);
}
int curve_hit(const CoupledFiberGeometry& g,const CoupledFiberCurve& curve,const FiberPoint& at,Work& w){
    for(auto vertex:curve.vertices)if(vertex_hit(g,g.vertices[vertex],at,w))return 0;
    for(const auto& span:curve.spans){
        w.node();
        const auto& edge=span.edge;
        for(const auto& end:coupled_edge_ends(g,edge))if(vertex_hit(g,end,at,w))return 1;
        if(at.stratum==edge.stratum&&inside(at.x,at.level(g,edge.levels[0],w),at.level(g,edge.levels[1],w),w))return 1;
    }
    return -1;
}
bool strict_volume(const CoupledFiberProjection& projection,std::size_t component,std::size_t stratum,Work& w){
    return has_stratum(projection.selection.components()[component].strata,stratum,w);
}
bool closed_volume(const CoupledFiberProjection& projection,std::size_t component,std::size_t stratum,Work& w){
    const auto& boundary=projection.selection.boundary();
    const auto at=std::lower_bound(boundary.begin(),boundary.end(),stratum,[&](const auto& row,auto id){
        w.comparison();return row.stratum<id;
    });
    if(at==boundary.end()||at->stratum!=stratum)return false;
    for(auto id:at->components){w.comparison();if(id==component)return true;}
    return false;
}
bool face_relative(const CoupledFiberGeometry& g,const CoupledFiberFace& face,const FiberPoint& point,Work& w){
    if(!has_stratum(face.strata,point.native,w))return false;
    const auto& proof=g.topology.proof;
    w.comparison();
    if(face.source==proof.source)return point.x==point.root_x;
    if(face.grid_face&&face.grid_face->axis==proof.axes[0]){
        const auto level=static_cast<FiberLevel>(face.grid_face->fixed_index-g.topology.grid.original.first_cell[proof.axes[0]]);
        return point.x==point.level(g,level,w);
    }
    const auto& body=g.topology.bodies[face.bodies[0]?*face.bodies[0]:*face.bodies[1]];
    const auto range=coupled_body_interval(g,body,point.stratum);
    w.comparison();w.comparison();
    return point.level(g,range[0],w)<point.x&&point.x<point.level(g,range[1],w);
}

bool uncut_root_face_interior(const CoupledFiberGeometry& g,const CoupledFiberFace& face,
    const CoupledFiberBody& body,const P3& p,Work& w){
    const auto& topology=g.topology;
    const auto& proof=topology.proof;
    const auto [root,profile,axial]=proof.axes;
    if(face.role!=FaceRole::OrdinaryChannel||!face.grid_face||face.grid_face->axis!=root)return false;
    const auto& first=topology.grid.original.first_cell;
    const auto level=static_cast<FiberLevel>(face.grid_face->fixed_index-first[root]);
    const auto& knot=topology.mosaic.root_knots[level];
    if(knot.trace||knot.certified_sign!=(body.phase%2?Sign::Positive:Sign::Negative))return false;
    w.comparison();
    if(p[root]!=fixed_level(g,level,w))return false;
    const auto& host=topology.hosts[body.host].index;
    for(auto axis:{profile,axial}){
        const auto& edges=topology.grid.exact_edges[axis];
        const auto cell=host[axis]-first[axis];
        w.comparison();w.comparison();
        if(!(w.derived(edges[cell])<p[axis]&&p[axis]<w.derived(edges[cell+1])))return false;
    }
    // At a certified constant-q wall each p half of this physical rectangle
    // is connected. Its closed boundary still needs the actual finite trace.
    const auto cut=w.derived(proof.plane.cut),slope=w.derived(proof.plane.slope);
    w.comparison();w.comparison();w.comparison();
    return p[axial]!=cut&&((p[axial]>cut)==(slope>0))==(body.phase>=2);
}

Q magnitude(const Q& a){return a<0?-a:a;}
Q native_width(const CoupledFiberGeometry& g,FiberLevel level,const Q& width,Work& w){
    if(level!=g.root_level())return width;
    const auto& p=g.topology.proof;
    const auto y=std::max(magnitude(w.derived(p.lower[p.axes[1]])),magnitude(w.derived(p.upper[p.axes[1]])));
    const auto profile=w.add(magnitude(w.derived(p.profile[1])),w.mul(w.mul(2,magnitude(w.derived(p.profile[2]))),y));
    const auto slope=w.div(w.add(profile,magnitude(w.derived(p.axial_slope))),magnitude(w.derived(p.root_slope)));
    return w.div(width,w.add(1,slope));
}
Range lifted_range(const CoupledFiberGeometry& g,const Range& y,const Range& z,Work& w){
    const auto start=root_at(g,y[0],z[0],w);
    Range bounds{start,start};
    const auto include=[&](const Q& profile,const Q& axial){
        const auto x=root_at(g,profile,axial,w);
        w.comparison();w.comparison();
        bounds[0]=std::min(bounds[0],x);bounds[1]=std::max(bounds[1],x);
    };
    if(z[1]!=z[0])include(y[0],z[1]);
    if(y[1]!=y[0]){
        include(y[1],z[0]);if(z[1]!=z[0])include(y[1],z[1]);
        const auto quadratic=w.derived(g.topology.proof.profile[2]);
        if(quadratic!=0){
            const auto critical=w.div(-w.derived(g.topology.proof.profile[1]),w.mul(2,quadratic));
            if(inside(critical,y[0],y[1],w)){include(critical,z[0]);if(z[1]!=z[0])include(critical,z[1]);}
        }
    }
    return bounds;
}
AlgebraicPosition projected_position(const CoupledFiberGeometry& g,std::size_t stratum,
    const std::optional<std::string>& parameter,const std::string& width,Work& w){
    const auto& partition=projected_partition(g,stratum);
    const auto& support=projected_support(g,stratum);
    AlgebraicJointWorkspace kernel(w.work,partition.request());
    std::optional<AlgebraicPointSupport> interior;
    if(parameter){
        const auto& arc=support.arc.value();
        const auto& first=partition.supports()[arc.endpoints[0]].point.value();
        const auto& last=partition.supports()[arc.endpoints[1]].point.value();
        const auto account=[&](const AlgebraicPolynomial& poly){
            for(const auto& t:poly.terms)w.record(t.coefficient.size()+3);
        };
        account(arc.carrier);
        for(const auto* end:{&first,&last}){
            account(end->carrier);w.record(end->x.lower.size()+end->x.upper.size()+4);
            for(const auto& c:end->x.polynomial)w.record(c.size()+1);
        }
        w.record(8);
        const JointArcSupport donor{arc.carrier,{first,last},arc.vertical,arc.interior_branch,arc.endpoint_branches};
        auto point=kernel.point_on_arc_at_parameter(donor,*parameter);
        rethrow_numeric_environment_failure(point.diagnostics);
        if(!point){AlgebraicPosition unresolved;unresolved.diagnostics=std::move(point.diagnostics);return unresolved;}
        interior=std::move(*point.value);
    }
    auto located=kernel.locate_point(interior?*interior:support.point.value(),width);
    rethrow_numeric_environment_failure(located.diagnostics);
    if(located)return std::move(*located.value);
    AlgebraicPosition unresolved;unresolved.diagnostics=std::move(located.diagnostics);return unresolved;
}
BoundaryPosition position(const CoupledFiberGeometry& g,std::size_t stratum,const std::optional<std::string>& parameter,
    FiberLevel level,const std::optional<Q>& free_x,const Q& width,Work& w){
    auto native=projected_position(g,stratum,parameter,w.text(native_width(g,level,width,w)),w);
    BoundaryPosition out;out.diagnostics=std::move(native.diagnostics);
    if(native.lower[0].empty())return out;
    const auto [root,profile,axial]=g.topology.proof.axes;
    std::array<Range,3> ranges;
    ranges[profile]={w.derived(native.lower[0]),w.derived(native.upper[0])};
    ranges[axial]={w.derived(native.lower[1]),w.derived(native.upper[1])};
    if(free_x)ranges[root]={*free_x,*free_x};
    else if(level==g.root_level())ranges[root]=lifted_range(g,ranges[profile],ranges[axial],w);
    else{const auto x=fixed_level(g,level,w);ranges[root]={x,x};}
    NumericExecutionScope numeric;
    ScopedMpfrEnvironment environment("coupled fiber physical position");
    std::array<RationalInterval,3> bounds;
    out.target_reached=true;
    for(unsigned a=0;a<3;++a){
        const auto& row=ranges[a];
        out.target_reached&=w.add(row[1],-row[0])<=width;
        Rational lo,hi;mpq_set(lo.get_mp(),row[0].mpq());mpq_set(hi.get_mp(),row[1].mpq());
        out.enclosure[a]=outward(lo,hi);
        bounds[a]={w.text(row[0]),w.text(row[1])};
        if(row[0]==row[1])out.exact[a]=bounds[a].lower;
    }
    out.exact_bounds=std::move(bounds);
    return out;
}
const AlgebraicPointSupport& projected_vertex(const CoupledFiberGeometry& g,FiberVertex vertex){
    return projected_support(g,vertex.stratum).point.value();
}
Q fiber_endpoint(const CoupledFiberGeometry& g,FiberVertex vertex,AlgebraicJointWorkspace& kernel,Work& w){
    if(vertex.level!=g.root_level())return fixed_level(g,vertex.level,w);
    const auto& raw=projected_vertex(g,vertex);
    const auto profile=accept(kernel.coordinate_address(raw,0)),axial=accept(kernel.coordinate_address(raw,1));
    require(profile.lower==profile.upper&&axial.lower==axial.upper,
        "a non-wall root endpoint of a fixed physical fiber needs two exact base coordinates");
    return root_at(g,w.derived(profile.lower),w.derived(axial.lower),w);
}
CoupledSourceJet fiber_source_jet(const CoupledSectionProof& proof,const SourceId& source,const P3& point,Work& w){
    if(source==proof.plane.source){
        CoupledSourceJet jet;
        const auto axis=proof.axes[2];
        jet.gradient[axis]=w.derived(proof.plane.slope);
        jet.value=w.mul(jet.gradient[axis],w.add(point[axis],-w.derived(proof.plane.cut)));
        return jet;
    }
    require(source==proof.source,"each finite face binds its own checked original source");
    return coupled_section_source_jet(proof,point,w);
}

} // namespace

Result<FiniteOriginalNormalQuery> fiber_original_normals(const FiniteFaceSupportRef& ref,const MotherFaceAddress& address,
    const P3& point,const NormalQueryRequest& request,int sigma,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        geometry_internal::validate_normal_request(request,w);
        auto hit=accept(fiber_face_query(ref,address,point,work));
        if(hit.state==GeometryQueryState::Stopped)return success(finite_internal::stopped<FiniteOriginalNormalQuery>(work,before));
        require(sigma==1||sigma==-1,"a finite physical normal needs an actual signed incidence");
        FiniteOriginalNormalQuery out;
        out.owner=ref;out.state=hit.state;out.diagnostics=std::move(hit.diagnostics);w.record();
        const auto& owner=*address.owner;
        if(hit.state==GeometryQueryState::Complete&&owner.faces[address.face].source_zero)for(const auto& h:hit.pieces){
            const auto source=h.piece.source(0);
            // The finite hit has already certified the original smooth box.
            // Apply the actual outward sign before encoding the exact ray and unit bounds.
            auto ray=fiber_source_jet(owner.coupled_fiber->topology.proof,source.source(),point,w).gradient;
            if(sigma<0)for(auto& component:ray)component=-component;
            auto normal=geometry_internal::normalize(ray,request,w);
            if(!normal.target_reached)out.state=GeometryQueryState::Unresolved;
            w.record(5);
            FiniteNormalValue value{normal.state,std::move(normal.exact_ray),std::move(normal.unit_components),
                std::move(normal.binary64_enclosure),normal.target_reached};
            out.uses.push_back({h.piece,source,std::move(value),PiecewiseDifferentiability::Differentiable});
        }
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteOriginalNormalQuery>(e);
        return success(finite_internal::stopped<FiniteOriginalNormalQuery>(work,before));
    }
}

Result<FiniteSourceQuery> fiber_source_query(const CoupledFiberGeometry& g,const SourceSupportRef& source,
    const P3& point,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        if(work.failure)return success(finite_internal::stopped<FiniteSourceQuery>(work,before));
        NumericExecutionScope numeric;
        ScopedMpfrEnvironment environment("coupled fiber original source");
        const auto& proof=g.topology.proof;
        for(int axis=0;axis<3;++axis)if(!inside(point[axis],w.derived(proof.lower[axis]),w.derived(proof.upper[axis]),w)){
            auto original=finite_internal::original_point_with_work(source.definition(),source.source(),point,work);
            if(original&&original.value->state!=GeometryQueryState::Stopped)original.value->owner=source;
            return original;
        }
        const auto original=fiber_source_jet(proof,source.source(),point,w);
        const auto binary=[](const Q& q){Rational value;mpq_set(value.get_mp(),q.mpq());return outward(value,value);};
        w.record(7);
        FiniteSourceQuery out;
        out.owner=source;out.state=GeometryQueryState::Complete;out.domain=Domain::Valid;out.smoothness=Smoothness::Smooth;
        out.exact_value=w.text(original.value);out.value=binary(original.value);out.exact_gradient=w.codec(original.gradient);
        const auto& ray=original.gradient;
        out.gradient=std::array<Bounds,3>{binary(ray[0]),binary(ray[1]),binary(ray[2])};
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteSourceQuery>(e);
        return success(finite_internal::stopped<FiniteSourceQuery>(work,before));
    }
}

Result<FragmentPointQuery> fiber_volume_query(const MotherVolumeAddress& address,const P3& p,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        if(work.failure)return success(finite_internal::stopped<FragmentPointQuery>(work,before));
        const auto& g=*address.owner->coupled_fiber;
        const auto& body=g.topology.bodies[address.volume];
        FragmentPointQuery out;out.state=FragmentPointState::Outside;
        if(in_host(g,body.host,p,w)){
            auto hit=locate(g,p,g.topology.window_for_host(body.host),w);
            if(hit.unresolved){
                out.state=FragmentPointState::Unresolved;out.diagnostics=std::move(hit.diagnostics);
            }else if(hit.point){
                const auto& point=*hit.point;
                const auto& projection=*g.topology.projections[body.host][body.phase];
                const bool strict=strict_volume(projection,body.component,point.native,w);
                if(strict||closed_volume(projection,body.component,point.native,w)){
                    const auto interval=coupled_body_interval(g,body,point.stratum);
                    const auto lo=point.level(g,interval[0],w),hi=point.level(g,interval[1],w);
                    if(inside(point.x,lo,hi,w))
                        out.state=strict&&!point.projected_boundary&&point.x!=lo&&point.x!=hi?
                            FragmentPointState::Interior:FragmentPointState::Boundary;
                }
            }
        }
        if(work.failure)return success(finite_internal::stopped<FragmentPointQuery>(work,before));
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FragmentPointQuery>(e);
        return success(finite_internal::stopped<FragmentPointQuery>(work,before));
    }
}

Result<FiniteFaceQuery> fiber_face_query(const FiniteFaceSupportRef& support,const MotherFaceAddress& address,const P3& p,
    AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        if(work.failure)return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
        const auto& g=*address.owner->coupled_fiber;
        const auto& face=g.topology.faces[address.face];
        FiniteFaceQuery out;out.state=GeometryQueryState::Complete;out.location=FacePointState::Outside;
        out.boundary_provenance=FiniteCapability::Complete;
        const auto& body=g.topology.bodies[face.bodies[0]?*face.bodies[0]:*face.bodies[1]];
        if(uncut_root_face_interior(g,face,body,p,w)){
            out.location=FacePointState::Interior;out.lowest_atom_dimension=2;
        }else{
            const bool in_scope=face.role==FaceRole::OrdinaryChannel||in_host(g,body.host,p,w);
            auto hit=in_scope?locate(g,p,face.strip,w):Location{{},{},false,true};
            if(hit.unresolved){
                out.state=GeometryQueryState::Unresolved;out.location.reset();out.diagnostics=std::move(hit.diagnostics);
            }else if(hit.point){
                const auto& point=*hit.point;
                if(face_relative(g,face,point,w)){
                    out.location=FacePointState::Interior;out.lowest_atom_dimension=2;
                }else{
                    const auto& cycle=g.cycles[address.face];
                    for(std::size_t i=0;i<cycle.size();++i){
                        w.node();const auto dim=curve_hit(g,g.curves[cycle[i].curve],point,w);
                        if(dim<0)continue;
                        w.record();out.boundary_occurrences.push_back(support.cycle_use(0,i));
                        out.lowest_atom_dimension=out.lowest_atom_dimension<0?dim:std::min(dim,out.lowest_atom_dimension);
                    }
                    if(!out.boundary_occurrences.empty()){
                        out.location=FacePointState::Boundary;out.boundary=true;
                    }
                }
            }else out.outside_scope=hit.outside_scope;
        }
        if(out.location&&*out.location!=FacePointState::Outside){
            auto piece=support.piece(0);w.record(2);
            out.pieces.push_back({piece,out.boundary?SupportRelation::ClosureOnly:SupportRelation::RelativeDomain,{}});
            if(face.source){w.record();out.pieces.back().sources.push_back(piece.source(0));}
        }
        if(work.failure)return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
        w.record();out.owner=support;out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteFaceQuery>(e);
        return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
    }
}

Result<PiecewiseFeatureQuery> fiber_feature_query(const MotherFeatureAddress& address,const P3& p,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        if(work.failure)return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
        const auto& g=*address.owner->coupled_fiber;
        PiecewiseFeatureQuery out;out.state=GeometryQueryState::Complete;
        auto hit=locate_feature(g,p,w);
        if(hit.unresolved){out.state=GeometryQueryState::Unresolved;out.diagnostics=std::move(hit.diagnostics);}
        else if(hit.point){
            if(address.feature<g.vertices.size())out.hit=vertex_hit(g,g.vertices[address.feature],*hit.point,w);
            else{
                const auto dim=curve_hit(g,g.curves.at(address.feature-g.vertices.size()),*hit.point,w);
                out.hit=dim>=0;out.boundary=dim==0;
            }
            if(out.hit){out.position.exact=geometry_internal::point(p,w);out.position.target_reached=true;}
        }
        if(work.failure)return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<PiecewiseFeatureQuery>(e);
        return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
    }
}

Result<BoundaryPosition> fiber_vertex_position(const MotherFeatureAddress& address,const std::string& width,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);curve_view_internal::Ledger ledger(work);auto& w=ledger.w;
        if(work.failure)return success(finite_internal::stopped<BoundaryPosition>(work,before));
        const auto target=curve_view_internal::parameter(width,w);
        if(target<=0)support_internal::reject("CURVE_VIEW_WIDTH","maximum width must be positive");
        const auto& g=*address.owner->coupled_fiber;
        require(address.feature<g.vertices.size(),"a finite vertex address is required");
        const auto& at=g.vertices[address.feature];
        auto out=position(g,at.stratum,{},at.level,{},target,w);
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){return failure<BoundaryPosition>(e);}
}

void fiber_build_curve_view(CurveViewData& out,const MotherFeatureAddress& address,AnalysisWork& work){
    curve_view_internal::Ledger ledger(work);auto& w=ledger.w;
    const auto& g=*address.owner->coupled_fiber;
    const auto& curve=g.curves.at(address.feature-g.vertices.size());
    for(const auto& span:curve.spans){
        w.node();w.record(9);
        AlgebraicJointWorkspace kernel(work,projected_partition(g,span.edge.stratum).request());
        CurveViewChartData chart;
        chart.address_kind=CurveViewChartAddressKind::MotherNative;
        chart.original=out.charts.size();chart.mother_chart=MotherViewChartAddress{chart.original,0};
        chart.direction=span.direction;chart.backing={0};
        const auto ends=coupled_edge_ends(g,span.edge);
        if(span.edge.projected()){
            const auto& arc=projected_support(g,span.edge.stratum).arc.value();
            const auto local=arc.vertical?1:0;
            chart.axis=g.topology.proof.axes[1+local];
            for(unsigned end=0;end<2;++end){
                auto at=accept(kernel.coordinate_address(projected_vertex(g,ends[end]),local));
                if(at.lower==at.upper)chart.rational[end]=std::move(at.lower);
            }
        }else{
            chart.axis=g.topology.proof.axes[0];
            for(unsigned end=0;end<2;++end)chart.rational[end]=w.text(fiber_endpoint(g,ends[end],kernel,w));
        }
        out.charts.push_back(std::move(chart));
    }
    out.topology=CurveTopology::Open;
    const auto first=out.charts.front().direction>0?ChartEnd::Lower:ChartEnd::Upper;
    const auto last=out.charts.back().direction>0?ChartEnd::Upper:ChartEnd::Lower;
    out.ends=std::array<CurveViewEndOccurrence,2>{{{0,first},{out.charts.size()-1,last}}};
    out.capability=CurveViewCapability::Complete;
}

void fiber_chart_location(CurveChartLocation& out,const MotherFeatureAddress& address,std::size_t chart,
    const std::string* parameter,ChartEnd end,const std::string& width,AnalysisWork& work){
    curve_view_internal::Ledger ledger(work);auto& w=ledger.w;
    const auto& g=*address.owner->coupled_fiber;
    const auto& span=g.curves.at(address.feature-g.vertices.size()).spans.at(chart);
    const auto endpoints=coupled_edge_ends(g,span.edge);
    const auto target=curve_view_internal::parameter(width,w);
    const auto finish=[&](unsigned index){
        const auto& at=endpoints[index];
        out.membership=index?ChartMembership::UpperLimit:ChartMembership::LowerLimit;
        out.position=position(g,at.stratum,{},at.level,{},target,w);
    };
    if(!parameter)finish(end==ChartEnd::Lower?0:1);
    else{
        const auto x=curve_view_internal::parameter(*parameter,w);
        const auto exact=w.text(x);
        AlgebraicJointWorkspace kernel(work,projected_partition(g,span.edge.stratum).request());
        int order0,order1;
        if(span.edge.projected()){
            const auto local=projected_support(g,span.edge.stratum).arc->vertical?1:0;
            const AlgebraicRootAddress root{{w.text(-Q(x.numerator())),w.text(Q(x.denominator()))},exact,exact};
            order0=accept(kernel.compare_coordinate_to_root(projected_vertex(g,endpoints[0]),local,root));
            order1=accept(kernel.compare_coordinate_to_root(projected_vertex(g,endpoints[1]),local,root));
        }else{
            const auto lo=fiber_endpoint(g,endpoints[0],kernel,w),hi=fiber_endpoint(g,endpoints[1],kernel,w);
            order0=lo<x?-1:lo==x?0:1;
            order1=hi<x?-1:hi==x?0:1;
        }
        if(order0>0||order1<0)out.membership=ChartMembership::Outside;
        else if(order0==0||order1==0)finish(order0==0?0:1);
        else{
            out.membership=ChartMembership::Interior;
            out.position=span.edge.projected()?position(g,span.edge.stratum,exact,span.edge.levels[0],{},target,w):
                position(g,span.edge.stratum,{},0,x,target,w);
        }
    }
    if(out.position)out.diagnostics=out.position->diagnostics;
}

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 18:25 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 18:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:43 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

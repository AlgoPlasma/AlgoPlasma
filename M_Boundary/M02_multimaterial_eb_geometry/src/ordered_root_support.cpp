// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_root_support_detail.hpp"
#include "ordered_clip_detail.hpp"
#include "transverse_detail.hpp"
#include "transverse_union_detail.hpp"
#include "mother_geometry_detail.hpp"
#include "curved_rim_topology.hpp"
#include "section_sweep_detail.hpp"
#include "coupled_fiber_queries.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::P3;using geometry_internal::Q;
template<class T>T require(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){const auto& e=result.diagnostics.at(0);fail(e.code,e.message,e.location);}
    return std::move(*result.value);
}
bool in_box(const OrderedRootContext& c,const P3& p,geometry_internal::Work& w,bool& boundary){
    boundary=false;
    for(unsigned a=0;a<3;++a){auto lo=geometry_internal::decimal_number(c.lower[a],w),hi=geometry_internal::decimal_number(c.upper[a],w);w.comparison();if(p[a]<lo||p[a]>hi)return false;boundary|=p[a]==lo||p[a]==hi;}
    return true;
}
Sign point_sign(const FiniteSourceQuery& q,geometry_internal::Work& w){
    if(q.domain!=Domain::Valid)return Sign::Unresolved;
    if(q.exact_value){auto v=w.derived(*q.exact_value);return v<0?Sign::Negative:v>0?Sign::Positive:Sign::Zero;}
    if(q.value){const auto& b=*q.value;return b.lower>0?Sign::Positive:b.upper<0?Sign::Negative:b.lower==0&&b.upper==0?Sign::Zero:Sign::Unresolved;}
    return Sign::Unresolved;
}
AlgebraicPointQuery plane_point(const OrderedPlane& plane,const P3& p,AnalysisWork& work,geometry_internal::Work& w){
    if(p[plane.chart.normal_axis]!=geometry_internal::decimal_number(plane.chart.fixed,w)){AlgebraicPointQuery out;out.state=StratifiedPointState::Outside;return out;}
    return algebraic_query(*AlgebraicAccess::owned(plane.partition),{w.text(p[plane.chart.axes[0]]),w.text(p[plane.chart.axes[1]])},work);
}
BoundaryPosition physical_position(const OrderedPlane& plane,AlgebraicPosition local,geometry_internal::Work& w){
    BoundaryPosition out;out.target_reached=local.target_reached;
    auto fixed=geometry_internal::decimal_number(plane.chart.fixed,w);out.exact[plane.chart.normal_axis]=w.text(fixed);Rational scalar;mpq_set(scalar.get_mp(),fixed.mpq());out.enclosure[plane.chart.normal_axis]=outward(scalar,scalar);
    for(unsigned a=0;a<2;++a){auto lo=w.derived(local.lower[a]),hi=w.derived(local.upper[a]);if(lo==hi)out.exact[plane.chart.axes[a]]=w.text(lo);Rational l,h;mpq_set(l.get_mp(),lo.mpq());mpq_set(h.get_mp(),hi.mpq());out.enclosure[plane.chart.axes[a]]=outward(l,h);}
    out.diagnostics=std::move(local.diagnostics);return out;
}
}
const OrderedFaceRef* ordered_face(const GeometricFaceRef& g)noexcept{return std::get_if<OrderedFaceRef>(&BoundaryAccess::get(g).support);}
OrderedFaceRef ordered_piece_face(const OrderedFaceRef& r,std::size_t piece){if(auto u=r.material_union())return transverse_union_piece(*u,piece);return r;}
const OrderedFace& ordered_face_record(const OrderedFaceRef& r)noexcept{if(auto m=r.mother())return m->owner->faces[m->face].finite;if(auto u=r.material_union())return u->owner->faces[u->face].finite;if(auto p=r.transverse())return p->owner->faces[p->face].finite;if(auto p=r.clipped())return p->owner->faces[p->piece].finite;return r.full().owner->faces[r.full().index];}
const OrderedFeature& ordered_feature_record(const OrderedFeatureRef& r)noexcept{if(auto m=r.mother())return m->owner->features[m->feature].finite;if(auto u=r.material_union())return u->owner->features[u->feature].geometry.finite;if(auto p=r.transverse())return p->owner->features[p->feature].finite;if(auto p=r.clipped())return p->owner->features[p->feature].finite;return r.full().owner->features[r.full().index];}
const std::vector<OrderedOccurrence>& ordered_occurrences(const OrderedFaceRef& r)noexcept{if(auto u=r.material_union())return u->owner->occurrences;if(auto p=r.transverse())return p->owner->occurrences;if(auto p=r.clipped())return p->owner->occurrences;return r.full().owner->occurrences;}
const CheckedDefinition& ordered_definition(const OrderedFaceRef& r)noexcept{if(auto m=r.mother())return m->owner->definition;if(auto u=r.material_union())return u->owner->atomic->definition;if(auto p=r.transverse())return p->owner->definition;if(auto p=r.clipped())return p->owner->definition;return r.full().owner->definition;}
std::shared_ptr<const void> ordered_owner(const OrderedFaceRef& r)noexcept{if(auto m=r.mother())return m->owner;if(auto u=r.material_union())return u->owner;if(auto p=r.transverse())return p->owner;if(auto p=r.clipped())return p->owner;return r.full().owner;}
std::shared_ptr<const void> ordered_owner(const OrderedFeatureRef& r)noexcept{if(auto m=r.mother())return m->owner;if(auto u=r.material_union())return u->owner;if(auto p=r.transverse())return p->owner;if(auto p=r.clipped())return p->owner;return r.full().owner;}
OrderedFeatureRef ordered_feature_ref(const OrderedFaceRef& r,std::size_t i){if(auto m=r.mother())return OrderedFeatureRef(MotherFeatureAddress{m->owner,i});if(auto u=r.material_union())return OrderedFeatureRef(TransverseUnionFeatureAddress{u->owner,i});if(auto p=r.transverse())return OrderedFeatureRef(TransverseFeatureAddress{p->owner,i});if(auto p=r.clipped())return OrderedFeatureRef(ClipFeatureAddress{p->owner,i});return {r.full().owner,i};}
bool ordered_closed(const OrderedFeatureRef& r)noexcept{if(auto m=r.mother())return m->owner->features[m->feature].closed;if(auto u=r.material_union())return u->owner->features[u->feature].geometry.closed;if(auto p=r.transverse())return p->owner->features[p->feature].closed;if(auto p=r.clipped())return p->owner->features[p->feature].closed;return false;}
std::size_t ordered_source_index(const OrderedFaceRef& r,std::size_t slot){if(auto p=r.transverse())return p->owner->faces[p->face].source_slots[slot];if(auto p=r.clipped())return p->owner->faces[p->piece].source_slots[slot];const auto& face=ordered_face_record(r);if(!face.source_indices.empty())return face.source_indices[slot];return face.source?(slot==0?*face.source:1-*face.source):slot;}
const OrderedSource& ordered_source(const OrderedFaceRef& r,std::size_t slot)noexcept{auto index=ordered_source_index(r,slot);if(auto p=r.transverse())return p->owner->proof->sources[index];if(auto p=r.clipped())return p->owner->proof->sources[index];return r.full().owner->sources[index];}
bool ordered_source_effective(const OrderedFaceRef& r,std::size_t slot)noexcept{if(auto p=r.transverse())return p->owner->faces[p->face].effective_sources[slot];if(auto p=r.clipped())return p->owner->faces[p->piece].effective_sources[slot];return ordered_face_record(r).source&&slot==0;}
std::size_t ordered_occurrence_index(const FiniteBoundaryOccurrenceRef& ref){auto original=ordered_face(FiniteAccess::geometry(ref.face()));const auto& face=ordered_face_record(*original);auto kind=FiniteAccess::kind(ref);auto use=FiniteAccess::use(ref);if(kind==3)return use;if(kind==0)return face.cycles.at(FiniteAccess::cycle(ref)).at(use);if(kind==1)return face.isolated.at(use);for(const auto& cycle:face.cycles){if(use<cycle.size())return cycle[use];use-=cycle.size();}return face.isolated.at(use);}
Result<FragmentPointQuery> ordered_volume_query(const OrderedVolumeRef& address,const P3& p,AnalysisWork& work){
    if(auto mother=address.mother()){
        if(mother->owner->section_sweep)return sweep_volume_query(*mother,p,work);
        if(mother->owner->coupled_fiber)return fiber_volume_query(*mother,p,work);
        if(mother->owner->curved_rim)return curved_rim_volume_with_work(*mother,p,work);
        if(mother->owner->adaptive)return adaptive_mother_volume_query(*mother,p,work);
        return {std::nullopt,{{"TOPOLOGY_EXACT_UNSUPPORTED","mother volume preserves the original finite-decimal source query contract","mother volume"}}};
    }
    if(auto u=address.material_union())return transverse_union_volume_query(*u,p,work);
    if(auto value=address.transverse())return transverse_volume_query(*value,p,work);
    if(auto clipped=address.clipped())return clipped_volume_query(*clipped,p,work);
    const auto& ref=address.full();
    if(ref.cell)return ordered_grid_volume_query(address,p,work);
    auto before=work.used;FragmentPointQuery out;
    if(geometry_internal::stopped(work)){if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;bool boundary;
        if(!in_box(c,p,w,boundary))out.state=FragmentPointState::Outside;
        else{
            bool outside=false,unresolved=false;
            for(unsigned s=0;s<2;++s){auto q=require(finite_internal::original_point_with_work(c.definition,c.sources[s].id,p,work));auto sign=point_sign(q,w);unresolved|=sign==Sign::Unresolved;outside|=sign!=Sign::Unresolved&&sign!=Sign::Zero&&sign!=c.layers[ref.layer].signs[s];boundary|=sign==Sign::Zero;}
            out.state=outside?FragmentPointState::Outside:unresolved?FragmentPointState::Unresolved:boundary?FragmentPointState::Boundary:FragmentPointState::Interior;
        }
        if(geometry_internal::stopped(work)){out=FragmentPointQuery{};if(work.failure)out.diagnostics.push_back(*work.failure);}
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=FragmentPointQuery{};out.diagnostics.push_back(*work.failure);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<FiniteFaceQuery> ordered_face_query(const FiniteFaceSupportRef& support,const OrderedFaceRef& address,const P3& p,AnalysisWork& work){
    if(auto m=address.mother())return mother_face_query(support,*m,p,work);
    if(auto u=address.material_union())return transverse_union_face_query(support,*u,p,work);
    if(auto value=address.transverse())return transverse_face_query(support,*value,p,work);
    if(auto clipped=address.clipped())return clipped_face_query(support,*clipped,p,work);
    const auto& ref=address.full();
    auto before=work.used;FiniteFaceQuery out;
    if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;const auto& face=c.faces[ref.index];bool edge=false;
        out.state=GeometryQueryState::Complete;out.boundary_provenance=FiniteCapability::Complete;
        bool inside=true;
        if(face.lower[0].empty())inside=in_box(c,p,w,edge);
        else for(unsigned axis=0;axis<3;++axis){auto lo=geometry_internal::decimal_number(face.lower[axis],w),hi=geometry_internal::decimal_number(face.upper[axis],w);w.comparison();inside&=p[axis]>=lo&&p[axis]<=hi;edge|=p[axis]==lo||p[axis]==hi;}
        if(!inside){out.location=FacePointState::Outside;out.outside_scope=true;}
        else if(face.plane){const auto& plane=c.planes[*face.plane];
            if(p[plane.chart.normal_axis]!=geometry_internal::decimal_number(plane.chart.fixed,w)){out.location=FacePointState::Outside;out.outside_scope=true;}
            else{auto hit=require(finite_internal::area_exact(*face.area,{p[plane.chart.axes[0]],p[plane.chart.axes[1]]},work));
                if(hit.state==AreaPointState::Unresolved){out.state=GeometryQueryState::Unresolved;out.diagnostics=std::move(hit.diagnostics);}
                else{out.location=hit.state==AreaPointState::Outside?FacePointState::Outside:hit.state==AreaPointState::Boundary?FacePointState::Boundary:FacePointState::Interior;out.boundary=hit.state==AreaPointState::Boundary;out.lowest_atom_dimension=hit.dimension;}
            }
        }else{
            auto q=require(finite_internal::original_point_with_work(c.definition,c.sources[*face.source].id,p,work));auto sign=point_sign(q,w);
            if(sign==Sign::Unresolved){out.state=GeometryQueryState::Unresolved;out.diagnostics=std::move(q.diagnostics);}
            else if(sign!=Sign::Zero)out.location=FacePointState::Outside;
            else{int edges=0;for(auto a:c.axes)edges+=p[a]==geometry_internal::decimal_number(face.lower[0].empty()?c.lower[a]:face.lower[a],w)||p[a]==geometry_internal::decimal_number(face.upper[0].empty()?c.upper[a]:face.upper[a],w);out.boundary=edges>0;out.location=edges?FacePointState::Boundary:FacePointState::Interior;out.lowest_atom_dimension=2-edges;}
        }
        if(out.state==GeometryQueryState::Complete&&out.location!=FacePointState::Outside){
            auto piece=support.piece(0);w.record(2+piece.source_count());std::vector<SourceSupportRef> sources;for(std::size_t si=0;si<piece.source_count();++si)sources.push_back(piece.source(si));out.pieces.push_back({piece,out.boundary?SupportRelation::ClosureOnly:SupportRelation::RelativeDomain,std::move(sources)});
            for(std::size_t cy=0;cy<face.cycles.size();++cy)for(std::size_t ui=0;ui<face.cycles[cy].size();++ui){const auto& occurrence=c.occurrences[face.cycles[cy][ui]];auto q=plane_point(c.planes[occurrence.plane],p,work,w);if(q.state==StratifiedPointState::Unresolved){out.state=GeometryQueryState::Unresolved;out.diagnostics=q.diagnostics;continue;}bool hit=q.stratum&&*q.stratum==occurrence.strata[0];if(q.stratum)for(auto endpoint:c.planes[occurrence.plane].partition.strata()[occurrence.strata[0]].boundary)hit|=endpoint==*q.stratum;if(hit){w.record();out.boundary_occurrences.push_back(support.cycle_use(cy,ui));}}
            for(std::size_t oi=0;oi<face.original_occurrences.size();++oi){const auto& occurrence=c.occurrences[face.original_occurrences[oi]];auto q=plane_point(c.planes[occurrence.plane],p,work,w);if(q.state==StratifiedPointState::Unresolved){out.state=GeometryQueryState::Unresolved;out.diagnostics=q.diagnostics;continue;}bool hit=q.stratum&&*q.stratum==occurrence.strata[0];if(q.stratum)for(auto endpoint:c.planes[occurrence.plane].partition.strata()[occurrence.strata[0]].boundary)hit|=endpoint==*q.stratum;if(hit){auto use=support.original_boundary(oi);bool present=false;for(const auto& old:out.boundary_occurrences){w.comparison();present|=use.same_object(old);}if(!present){w.record();out.boundary_occurrences.push_back(std::move(use));}}}
        }
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
        w.record();out.owner=support;
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=finite_internal::stopped<FiniteFaceQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<PiecewiseFeatureQuery> ordered_feature_query(const OrderedFeatureRef& address,const P3& p,AnalysisWork& work){
    if(auto m=address.mother())return mother_feature_query(*m,p,work);
    if(auto u=address.material_union())return transverse_union_feature_query(*u,p,work);
    if(auto value=address.transverse())return transverse_feature_query(*value,p,work);
    if(auto clipped=address.clipped())return clipped_feature_query(*clipped,p,work);
    const auto& ref=address.full();
    auto before=work.used;PiecewiseFeatureQuery out;
    if(geometry_internal::stopped(work))return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;const auto& feature=c.features[ref.index];out.state=GeometryQueryState::Complete;
        for(const auto& origin:feature.points){auto q=plane_point(c.planes[origin.plane],p,work,w);if(q.state==StratifiedPointState::Unresolved){out.state=GeometryQueryState::Unresolved;out.diagnostics=q.diagnostics;}if(q.stratum&&*q.stratum==origin.stratum)out.hit=true;}
        for(const auto& origin:feature.arcs){auto q=plane_point(c.planes[origin.plane],p,work,w);if(q.state==StratifiedPointState::Unresolved){out.state=GeometryQueryState::Unresolved;out.diagnostics=q.diagnostics;}if(q.stratum){out.hit|=*q.stratum==origin.stratum;const auto& arc=*c.planes[origin.plane].partition.supports()[origin.stratum].arc;out.hit|=*q.stratum==arc.endpoints[0]||*q.stratum==arc.endpoints[1];}}
        if(out.hit){
            for(auto endpoint:feature.endpoints){auto q=ordered_feature_query({ref.owner,endpoint},p,work);if(!q)return q;out.boundary|=q.value->hit;if(q.value->state!=GeometryQueryState::Complete){out.state=q.value->state;out.diagnostics=q.value->diagnostics;}}
            w.record(4);out.position.exact=geometry_internal::point(p,w);out.position.target_reached=true;
        }
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=finite_internal::stopped<PiecewiseFeatureQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<BoundaryPosition> ordered_vertex_position(const OrderedFeatureRef& address,const std::string& width,AnalysisWork& work){
    if(auto m=address.mother())return mother_point_position(*m,width,work);
    if(auto u=address.material_union())return transverse_union_point_position(*u,width,work);
    if(auto value=address.transverse())return transverse_point_position(*value,width,work);
    if(auto clipped=address.clipped())return clipped_point_position(*clipped,width,work);
    const auto& ref=address.full();
    auto before=work.used;const auto& c=*ref.owner;const auto& feature=c.features[ref.index];
    if(geometry_internal::stopped(work)){BoundaryPosition out;if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{AnalysisScope scope(work);geometry_internal::Ledger ledger(work);support_internal::require(feature.dimension==0&&!feature.points.empty(),"ORDERED_POINT_QUERY","actual original vertex required");const auto& origin=feature.points[0];const auto& plane=c.planes[origin.plane];auto local=algebraic_locate(*AlgebraicAccess::owned(plane.partition),origin.stratum,{},width,work);if(local.lower[0].empty()){BoundaryPosition out;out.diagnostics=std::move(local.diagnostics);out.consumption=difference(work.used,before);return success(std::move(out));}auto out=physical_position(plane,std::move(local),ledger.w);out.consumption=difference(work.used,before);return success(std::move(out));}
    catch(const Failure& e){if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<BoundaryPosition>(e);BoundaryPosition out;out.diagnostics.push_back(*work.failure);out.consumption=difference(work.used,before);return success(std::move(out));}
}
Result<BoundaryCurveLocation> ordered_curve_position(const OrderedFeatureRef& address,std::size_t chart,const std::string& parameter,const std::string& width,AnalysisWork& work){
    if(auto m=address.mother())return mother_curve_position(*m,chart,&parameter,ChartEnd::Lower,width,work);
    if(auto u=address.material_union())return transverse_union_curve_position(*u,chart,parameter,width,work);
    if(auto value=address.transverse())return transverse_curve_position(*value,chart,parameter,width,work);
    if(auto clipped=address.clipped())return clipped_curve_position(*clipped,chart,parameter,width,work);
    const auto& ref=address.full();
    auto before=work.used;const auto& c=*ref.owner;const auto& feature=c.features[ref.index];
    if(geometry_internal::stopped(work)){BoundaryCurveLocation out;if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        support_internal::require(feature.dimension==1&&chart<feature.arcs.size(),"ORDERED_CURVE_CHART","actual complete curve chart index required");
        const auto& origin=feature.arcs[chart];const auto& plane=c.planes[origin.plane];const auto& raw=*plane.partition.supports()[origin.stratum].arc;
        const auto& first=*plane.partition.supports()[raw.endpoints[0]].point;const auto& second=*plane.partition.supports()[raw.endpoints[1]].point;
        int local=plane.chart.axes[0]==feature.parameter_axis?0:1;
        auto q=geometry_internal::decimal_number(parameter,w);auto text=w.text(q);w.record(4);
        AlgebraicRootAddress value{{w.text(-Q(q.numerator())),w.text(Q(q.denominator()))},text,text};
        AlgebraicJointWorkspace kernel(work,plane.partition.request());
        auto joint=[&](auto result){rethrow_numeric_environment_failure(result.diagnostics);if(!result.value){if(result.diagnostics.empty())fail("ORDERED_JOINT_UNRESOLVED","original joint operation returned no proof","ordered curve");const auto& e=result.diagnostics[0];fail(e.code,e.message,e.location);}return std::move(*result.value);};
        int a=joint(kernel.compare_coordinate_to_root(first,local,value)),z=joint(kernel.compare_coordinate_to_root(second,local,value));
        BoundaryCurveLocation out;out.chart=chart;out.backing_piece=chart;
        if(a&&z&&((a<0)==(z<0))){out.membership=CurveMembership::Outside;out.state=BoundaryCurveState::Outside;out.consumption=difference(work.used,before);return success(std::move(out));}
        std::optional<AlgebraicPointSupport> point;std::optional<unsigned> endpoint;
        if(!a||!z){endpoint=!a?0u:1u;w.record(16+first.carrier.terms.size()+second.carrier.terms.size());point=*endpoint==0?first:second;}
        else{
            w.record(16+raw.carrier.terms.size()+first.carrier.terms.size()+second.carrier.terms.size());
            JointArcSupport arc{raw.carrier,{first,second},raw.vertical,raw.interior_branch,raw.endpoint_branches};
            bool native_parameter=(raw.vertical?1:0)==local;
            if(native_parameter)point=joint(kernel.point_on_arc_at_parameter(arc,text));
            else{auto converted=joint(kernel.swap_arc(arc));
                if(auto transport=std::get_if<JointArcTransport>(&converted)){auto swapped=joint(kernel.point_on_arc_at_parameter(transport->swapped,text));point=joint(kernel.swap_point(swapped)).swapped;}
                else{out.diagnostics.push_back({"ORDERED_CHART_UNRESOLVED","existing native chart transport requires additional subdivision","ordered curve"});out.consumption=difference(work.used,before);return success(std::move(out));}
            }
        }
        auto location=joint(kernel.locate_point(*point,width));
        if(!location.lower[0].empty())out.position=physical_position(plane,std::move(location),w);
        bool physical_endpoint=endpoint&&c.features[origin.endpoints[*endpoint]].physical;
        out.membership=physical_endpoint?CurveMembership::Endpoint:CurveMembership::Interior;
        if(physical_endpoint){auto id=origin.endpoints[*endpoint];out.endpoint=id==feature.endpoints[0]?0:1;}
        out.state=out.position&&out.position->target_reached?(physical_endpoint?BoundaryCurveState::Endpoint:BoundaryCurveState::Interior):BoundaryCurveState::Unresolved;
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<BoundaryCurveLocation>(e);BoundaryCurveLocation out;out.diagnostics.push_back(*work.failure);out.consumption=difference(work.used,before);return success(std::move(out));}
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

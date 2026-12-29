// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_side_binding_detail.hpp"
#include "boundary_atlas_detail.hpp"
#include "boundary_handoff_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
bool endpoint(const BoundaryAtomRef& atom){
    return (atom.lift()==BoundaryLiftKind::MinimumEndpoint||atom.lift()==BoundaryLiftKind::MaximumEndpoint)&&
        atom.area_boundary()&&atom.area_boundary()->algebraic_partition();
}
bool same_rectangle(const FaceChart& a,const FaceChart& c){
    if(a.normal_axis!=c.normal_axis||a.axes!=c.axes||!same_coordinate(a.fixed,c.fixed))return false;
    for(int i=0;i<2;++i)if(!same_coordinate(a.lower[i],c.lower[i])||!same_coordinate(a.upper[i],c.upper[i]))return false;
    return true;
}
std::optional<AtomMatch> endpoint_match(ComplexBuilder& b,const PhysicalArcBinding& source,
    const FaceAnalysis& physical,const ArcClass& arc){
    if(!physical.ordinary_partition()||physical.ordinary_partition()->completeness()!=LineCompleteness::Complete||
       !physical.ordinary_partition()->monotonicity())
        fail("HANDOFF_ENDPOINT_FIBER","canonical target needs its complete closed-domain strict fiber evidence","endpoint binding");
    const auto& atom=source->atom;const auto& ordinary=*physical.ordinary_partition();
    if(!arc.query.face||!arc.query.ordinary||arc.query.kind!=CurveQueryKind::Ordinary||
       arc.query.face->ordinary_partition()!=physical.ordinary_partition()||
       !same_rectangle(arc.query.chart,physical.chart())||
       PlanarAccess::get(*arc.query.ordinary).context!=PlanarAccess::get(ordinary).context)
        fail("HANDOFF_ENDPOINT_TARGET","canonical branch must retain its actual Ordinary owner and physical rectangle","endpoint binding");
    bool actual=false;
    for(const auto& curve:ordinary.curves()){
        charge_node();actual|=&PlanarAccess::get(curve.support)==&PlanarAccess::get(*arc.query.ordinary);
    }
    const auto& request=ordinary.request();const auto& chart=physical.chart();
    if(!actual||request.source!=source->source||request.axes!=chart.axes||
       !same_coordinate(request.fixed,chart.fixed)||!same_rectangle(source->chart,chart)||
       source->context->input!=BoundaryAccess::input(b.preparation())||
       !(source->context->carrier==physical.key()))
        fail("HANDOFF_ENDPOINT_SOURCE","whole zero source and canonical graph must describe the same actual physical restriction","endpoint binding");
    for(int i=0;i<2;++i){charge_node();
        if(!same_coordinate(request.lower[i],chart.lower[i])||!same_coordinate(request.upper[i],chart.upper[i])||
           !same_coordinate(source->partition.request().lower[i],chart.lower[i])||
           !same_coordinate(source->partition.request().upper[i],chart.upper[i]))
            fail("HANDOFF_ENDPOINT_RECTANGLE","whole original and canonical graph rectangles differ","endpoint binding");
    }
    const auto& strict=*ordinary.monotonicity();const auto derivative=strict.derivative;
    if(!(derivative.lower>0||derivative.upper<0)||strict.source_axis!=arc.query.ordinary->fiber_axis()||
       arc.axis!=arc.query.ordinary->parameter_axis()||
       (arc.axis!=chart.axes[0]&&arc.axis!=chart.axes[1])||
       arc.axis==strict.source_axis||
       *atom.parameter_axis()!=source->chart.axes[source->arc.vertical?1:0])
        fail("HANDOFF_ENDPOINT_FIBER","requires the actual closed-rectangle strict canonical tangential fiber","endpoint binding");
    // bind_original_arc has already restored the complete branch and trim and
    // proved the same source zero on its continuous injective arc including
    // both endpoints. Strict
    // canonical fiber uniqueness makes projection injective; continuity gives
    // the full interval image. Endpoint order now determines its orientation.
    const auto& ends=*atom.endpoints();const int order=b.order(ends[0].coordinates()[arc.axis],ends[1].coordinates()[arc.axis]);
    if(order==0)fail("HANDOFF_ENDPOINT_IMAGE","a simple whole zero arc cannot have a zero-length canonical image","endpoint binding");
    const int direction=order<0?1:-1;
    const auto& first=ends[direction>0?0:1];const auto& last=ends[direction>0?1:0];
    const auto& lower=first.coordinates()[arc.axis];const auto& upper=last.coordinates()[arc.axis];
    CoordinateProof lo,hi;const auto lower_order=b.roots.compare(lower,arc.full_domain[0],&lo);
    const auto upper_order=b.roots.compare(upper,arc.full_domain[1],&hi);
    if(lower_order==RootOrder::Unresolved||upper_order==RootOrder::Unresolved)
        fail("COMPLEX_COMPARISON_UNRESOLVED","whole endpoint arc trim cannot be compared with the actual canonical branch","endpoint binding");
    if(lower_order==RootOrder::Less||upper_order==RootOrder::Greater)return {};
    const auto kind=*atom.parameter_axis()==arc.axis?SupportMatchKind::SameRootGraph:SupportMatchKind::MonotoneChartChange;
    charge_record(4);
    SupportMatchCertificate proof{kind,atom,physical,arc.axis,direction,{lower,upper},{std::move(lo),std::move(hi)},{}};
    return AtomMatch{atom,{b.point_map.at(first.id().value),b.point_map.at(last.id().value)},
        {lower,upper},direction,std::move(proof)};
}
}
std::optional<AtomMatch> match_endpoint_ordinary_with_work(ComplexBuilder& b,const PhysicalArcBinding& source,
    const FaceAnalysis& physical,const ArcClass& arc){
    return endpoint_match(b,source,physical,arc);
}
bool endpoint_ordinary_candidate(ComplexBuilder& b,const BoundaryAtomRef& atom){
    if(!endpoint(atom)||atom.dimension()!=1||!std::holds_alternative<GridFaceKey>(atom.carrier()))return false;
    const auto& key=std::get<GridFaceKey>(atom.carrier());
    for(const auto& face:b.preparation().assembly().faces()){
        charge_node();if(face.key==key)return face.analysis.backend()==AreaBackend::Ordinary&&face.analysis.ordinary_partition();
    }return false;
}
std::optional<AtomMatch> retained_endpoint_match(ComplexBuilder& b,const BoundaryAtomRef& atom,const ArcClass& arc){
    try{
        if(!b.planned_execution||!b.handoff)fail("HANDOFF_ENDPOINT_PROOF","endpoint matching requires its original shared construction proof","endpoint binding");
        b.planned_execution->check();const auto& context=*b.handoff;
        if(!context.ledger||!context.legacy_face_atom(b.preparation(),atom))
            fail("HANDOFF_ENDPOINT_PROOF","actual endpoint atom has no complete retained whole-arc proof","endpoint binding");
        const auto index=HandoffAccess::get(*context.ledger).side_by_atom.at(atom.id().value);
        const auto& binding=context.ledger->sides().at(*index).get();
        if(!binding.endpoint||BoundaryAccess::owned(binding.original)!=BoundaryAccess::owned(atom))
            fail("HANDOFF_ENDPOINT_PROOF","retained source does not own this actual endpoint occurrence","endpoint binding");
        if(!arc.query.face||!arc.query.ordinary||
           arc.query.face->ordinary_partition()!=binding.canonical_face.ordinary_partition()||
           &PlanarAccess::get(*arc.query.ordinary)!=&PlanarAccess::get(binding.canonical_curve))return {};
        charge_record();charge_match_copy(binding.correspondence);return binding.match;
    }catch(const Failure& error){
        if(b.planned_execution){const auto& first=b.planned_execution->retain_failure(error.diagnostic);fail(first.code,first.message,first.location);}throw;
    }
}
SideArcBindingRef bind_side_arc_with_work(ComplexBuilder& b,const BoundaryAtomRef& atom){
    try{
    if(!b.planned_execution)fail("HANDOFF_EXECUTION","side correspondence requires the actual shared execution","side binding");
    b.planned_execution->check();const auto& prep=b.preparation();
    if(atom.dimension()!=1||!atom.endpoints()||!atom.parameter_axis()||
       !std::holds_alternative<GridFaceKey>(atom.carrier())||
       BoundaryAccess::get(atom.face()).input!=BoundaryAccess::input(prep))
        fail("HANDOFF_SIDE_OWNER","requires this preparation's actual open physical face atom","side binding");
    const auto key=std::get<GridFaceKey>(atom.carrier());
    const CanonicalGridFace* physical=nullptr;
    for(const auto& face:prep.assembly().faces()){charge_node();if(face.key==key)physical=&face;}
    if(!physical||!physical->analysis.ordinary_partition()||
       physical->analysis.source()!=prep.request().faces.source)
        fail("HANDOFF_SIDE_BACKEND","requires the actual same-source canonical ordinary face","side binding");
    const auto& ordinary=*physical->analysis.ordinary_partition();
    if(ordinary.completeness()!=LineCompleteness::Complete||!ordinary.monotonicity())
        fail("HANDOFF_SIDE_FIBER","canonical side graph must have complete strict fiber evidence","side binding");
    PhysicalArcBinding original;
    if(endpoint(atom)){
        original=b.planned_execution->invoke([&]{return bind_original_arc(prep,atom,{},b.work);});
    }else if(atom.lift()==BoundaryLiftKind::SideRoot){
        const auto* side=atom.side_lift();
        if(!side||!(side->canonical_face.key()==key)||
           side->canonical_face.ordinary_partition()!=physical->analysis.ordinary_partition()||
           side->canonical_face.source()!=prep.request().faces.source||
           side->surface.gradient_source()!=prep.request().faces.source||
           !atom.face().owning_cell()||side->surface.id()!=atom.face().cell_root()->id())
            fail("HANDOFF_SIDE_SOURCE","both real side owners must refer to the same original physical restriction","side binding");
    }else{
        const bool ordinary_endpoint=(atom.lift()==BoundaryLiftKind::MinimumEndpoint||atom.lift()==BoundaryLiftKind::MaximumEndpoint)&&
            atom.endpoint_trace()&&atom.lifted_surface()&&atom.face().owning_cell()&&
            atom.lifted_surface()->gradient_source()==prep.request().faces.source;
        if((atom.lift()!=BoundaryLiftKind::Embedded&&!ordinary_endpoint)||!atom.area_boundary()||
           !atom.area_boundary()->ordinary_curve())
            fail("HANDOFF_SIDE_ROLE","requires an original same-source physical side or cap arc","side binding");
    }
    std::optional<std::pair<std::size_t,AtomMatch>> selected;
    for(std::size_t i=0;i<b.arcs.size();++i){charge_node();auto& arc=b.arcs[i];
        if(arc.query.kind!=CurveQueryKind::Ordinary||
           !std::holds_alternative<GridFaceKey>(arc.carrier)||
           !(std::get<GridFaceKey>(arc.carrier)==key))continue;
        b.candidate();auto result=original?match_endpoint_ordinary_with_work(b,original,physical->analysis,arc):match_physical_arc(b,atom,arc);if(!result)continue;
        if(selected)fail("HANDOFF_SIDE_MULTIPLE","one actual side atom maps to multiple canonical branches","side binding");
        selected=std::make_pair(i,std::move(*result));
    }
    if(!selected||!selected->second.certificate)
        fail("HANDOFF_SIDE_UNRESOLVED","no complete same-source physical graph image was certified","side binding");
    const auto& arc=b.arcs[selected->first];const BoundaryAtomRef* canonical=nullptr;
    for(const auto& candidate:prep.atoms()){
        charge_node();if(candidate.dimension()!=1||!candidate.face().grid_patch()||
            !candidate.area_boundary()||!candidate.area_boundary()->ordinary_curve()||
            !std::holds_alternative<GridFaceKey>(candidate.carrier())||
            !(std::get<GridFaceKey>(candidate.carrier())==key)||
            candidate.area_boundary()->ordinary_curve()->id!=arc.query.ordinary->id())continue;
        if(!canonical||atom_origin_key(candidate)<atom_origin_key(*canonical))canonical=&candidate;
    }
    if(!canonical)fail("HANDOFF_SIDE_CANONICAL_OWNER","canonical graph lacks its actual original patch atom","side binding");
    if(b.planned_execution)b.planned_execution->reserve(RefinementCapacity::Proofs);
    if(++b.proofs>b.request().maximum_proofs)fail("COMPLEX_PROOF_BUDGET","physical side proofs exceed the common construction quota","side binding");
    charge_record(3);charge_match_copy(*selected->second.certificate);
    std::shared_ptr<const EndpointOrdinaryProof> endpoint_proof;
    if(original){
        b.planned_execution->reserve(RefinementCapacity::Proofs);charge_record(3);charge_match_copy(*selected->second.certificate);
        endpoint_proof=std::make_shared<const EndpointOrdinaryProof>(EndpointOrdinaryProof{
            std::move(original),physical->analysis,*arc.query.ordinary,*selected->second.certificate});
        auto& query=b.arcs[selected->first].query;
        query.endpoint_evidence=std::make_shared<const EndpointOrdinaryEvidence>(EndpointOrdinaryEvidence{endpoint_proof,query.endpoint_evidence});
    }
    return SideArcBindingRef(std::make_shared<const SideArcBindingData>(SideArcBindingData{prep,atom,*canonical,
        physical->analysis,*arc.query.ordinary,*selected->second.certificate,selected->first,std::move(selected->second),std::move(endpoint_proof)}));
    }catch(const Failure& error){
        if(b.planned_execution){const auto& first=b.planned_execution->retain_failure(error.diagnostic);fail(first.code,first.message,first.location);}
        throw;
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

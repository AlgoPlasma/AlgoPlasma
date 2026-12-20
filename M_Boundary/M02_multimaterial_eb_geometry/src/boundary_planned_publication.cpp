// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_planned_detail.hpp"
#include "backend_failure_detail.hpp"
#include "boundary_handoff_detail.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
namespace {
void quota(std::size_t n,std::size_t cap,const char* code){if(n>=cap)fail(code,"public object quota exhausted before allocation","planned publication");}
void stopped(const AnalysisWork& w){
    if(w.failure)fail(w.failure->code,w.failure->message,w.failure->location);
    if(w.shared)(void)remaining_resource(w,AnalysisResource::Nodes);
}
ComplexFailureKind failure_kind(const Diagnostic& d){
    if(backend_resource_failure({d}))return ComplexFailureKind::BudgetExhausted;
    if(d.code.find("_UNRESOLVED")!=std::string::npos)return ComplexFailureKind::UnresolvedComparison;
    if(d.code.find("_UNSUPPORTED")!=std::string::npos)return ComplexFailureKind::UnsupportedCorrespondence;
    return ComplexFailureKind::InvariantFailure;
}
template<class T>T gt(JointOperation<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result.value){if(result.diagnostics.empty())fail("COMPLEX_PLANNED_UNRESOLVED","qualified operation has no result","planned publication");const auto& d=result.diagnostics.front();fail(d.code,d.message,d.location);}
    return std::move(*result.value);
}
PlannedRoute route(PlanOriginalDisposition d){
    if(d==PlanOriginalDisposition::LegacyTransfer)return PlannedRoute::Legacy;
    if(d==PlanOriginalDisposition::TargetCurve)return PlannedRoute::Planned;
    if(d==PlanOriginalDisposition::TargetPoint)return PlannedRoute::RequiredPoint;
    return PlannedRoute::Outside;
}
// Closed extents in the host's integer lattice. Two carriers can share a
// point on a rim, including an end of an edge, so touching boxes stay in.
struct CarrierBox {
    std::array<std::int64_t,3> lower{};
    std::array<bool,3> spans{};
    explicit CarrierBox(const GridFaceKey& face){
        for(int a=0,j=0;a<3;++a){
            spans[a]=a!=face.axis;
            lower[a]=spans[a]?face.tangent_index[j++]:face.fixed_index;
        }
    }
    explicit CarrierBox(const GridEdgeKey& edge){
        for(int a=0,j=0;a<3;++a){
            spans[a]=a==edge.axis;
            lower[a]=spans[a]?edge.interval_index:edge.fixed_index[j++];
        }
    }
    explicit CarrierBox(const GridVertexKey& vertex):lower(vertex.index){}
    bool overlaps(const BoundaryCarrier& candidate)const {
        charge_node();
        const auto b=std::visit([](const auto& key){return CarrierBox(key);},candidate);
        for(int a=0;a<3;++a){
            if(lower[a]<b.lower[a]&&(!spans[a]||lower[a]+1<b.lower[a]))return false;
            if(b.lower[a]<lower[a]&&(!b.spans[a]||b.lower[a]+1<lower[a]))return false;
        }
        return true;
    }
};
CarrierBox box_of(const CurvePointGeometry& point) {
    if(const auto* p=std::get_if<BoundaryPointRef>(&point))
        return std::visit([](const auto& key){return CarrierBox(key);},p->carrier());
    return CarrierBox(joint_geometry(std::get<JointPointRef>(point)).context->carrier);
}
bool equal(ComplexBuilder& b,const std::array<BoundaryCoordinate,3>& a,const std::array<BoundaryCoordinate,3>& c){
    b.candidate();for(int axis=0;axis<3;++axis)if(b.order(a[axis],c[axis]))return false;return true;
}
}
bool legacy_atom(const ComplexBuilder& b,std::size_t i){return !b.out.input->planned||b.out.input->planned->atoms.at(i)==PlannedRoute::Legacy;}
bool legacy_point(const ComplexBuilder& b,std::size_t i){return !b.out.input->planned||b.out.input->planned->points.at(i)==PlannedRoute::Legacy;}
std::array<BoundaryCoordinate,3> planned_coordinates(const CurvePointGeometry& p){
    charge_record(3);
    if(const auto* original=std::get_if<BoundaryPointRef>(&p))return original->coordinates();
    const auto& point=std::get<JointPointRef>(p);
    return {BoundaryAccess::coordinate(JointCoordinateView{point,0}),BoundaryAccess::coordinate(JointCoordinateView{point,1}),BoundaryAccess::coordinate(JointCoordinateView{point,2})};
}
std::shared_ptr<const PlannedComplexInput> prepare_planned_input(const BoundaryPreparation& prep,
    const std::vector<FaceStarsRef>& supplied,RefinementExecution& execution,
    std::vector<BoundaryComplexFailure>& failures,HandoffBuildContext* handoff){
    auto& work=execution.work();AnalysisScope scope(work);
    charge_record(2);execution.reserve(RefinementCapacity::Candidates,supplied.size()+1);
    std::vector<FaceStarsRef> stars=supplied;std::vector<BoundaryPreparation> inputs{prep};
    if(supplied.empty()){
        // Standalone face requests and supplied stars keep their full inventories.
        if(handoff)handoff->index_face_sources(inputs);
        std::vector<FaceStarGeometryRef> geometry;
        for(const auto& face:prep.assembly().faces()){
            charge_node();
            if(face.analysis.backend()!=AreaBackend::Algebraic)continue;
            execution.check();
            auto refined=gt(refine_face_boundaries_with_work(inputs,face.key,{},execution,handoff));
            if(!refined.refinement)continue;
            if(handoff){
                auto raw=gt(prepare_face_star_geometry_with_work(*refined.refinement,{},execution,*handoff));
                if(raw.geometry){execution.reserve(RefinementCapacity::Candidates);geometry.push_back(std::move(*raw.geometry));}
            }else{
                auto analyzed=gt(analyze_face_stars_with_work(*refined.refinement,{},execution));
                if(analyzed.stars){charge_record();stars.push_back(std::move(*analyzed.stars));}
            }
        }
        if(handoff){
            // No BoundaryHandoff is certified until all actual physical faces
            // have supplied their whole-source geometry and raw use inventory.
            collect_neighbor_arcs_with_work(*handoff,geometry);
            for(const auto& raw:geometry){
                charge_node();
                auto certified=gt(certify_face_star_boundaries_with_work(raw,execution,*handoff));
                if(certified.stars){charge_record();stars.push_back(std::move(*certified.stars));}
            }
        }
    }
    execution.check();auto result=gt(plan_maximal_curves_with_work(inputs,stars,{},execution,handoff));
    if(!result.plan){
        for(const auto& issue:result.issues){charge_node();charge_record(2);BoundaryComplexFailure failure;
            failure.kind=ComplexFailureKind::UnsupportedCorrespondence;failure.stage="complete planned boundary scope";
            if(issue.face&&result.scope&&*issue.face<result.scope->faces().size())failure.carrier=result.scope->faces()[*issue.face].key;
            failure.diagnostics.push_back({issue.code,"complete original scope has an unresolved maximal-boundary obligation","planned scope"});
            failures.push_back(std::move(failure));
        }
        if(failures.empty())fail("COMPLEX_PLANNED_UNRESOLVED","maximal scope has no complete plan","planned scope");
        return {};
    }
    charge_record(2+prep.atoms().size()+prep.points().size());
    auto data=std::make_shared<PlannedComplexInput>(PlannedComplexInput{std::move(*result.plan),
        std::vector<PlannedRoute>(prep.atoms().size(),PlannedRoute::Outside),std::vector<PlannedRoute>(prep.points().size(),PlannedRoute::Outside)});
    for(const auto& row:data->plan.original_coverage()){
        charge_node();if(row.original.input!=0)fail("COMPLEX_PLANNED_INPUT_UNSUPPORTED","public constructor accepts exactly one actual preparation","planned scope");
        if(row.original.kind==PlanOriginalKind::Atom)data->atoms.at(row.original.entity)=route(row.disposition);
        if(row.original.kind==PlanOriginalKind::Point)data->points.at(row.original.entity)=route(row.disposition);
    }
    for(const auto& atom:prep.atoms()){
        charge_node();const auto r=data->atoms.at(atom.id().value);
        if(r==PlannedRoute::Outside)fail("COMPLEX_PLANNED_ATOM_UNSUPPORTED","an original atom lacks a publishable planned or legacy route","planned scope");
        if(r==PlannedRoute::Legacy){
            if(atom.dimension()==1&&!std::holds_alternative<GridEdgeKey>(atom.carrier())&&(!handoff||!handoff->legacy_face_atom(prep,atom)))
                fail("COMPLEX_PLANNED_HANDOFF_UNSUPPORTED","legacy face arcs need a further cross-perimeter continuation proof","planned scope");
            if(atom.endpoints())for(const auto& p:*atom.endpoints())data->points.at(p.id().value)=PlannedRoute::Legacy;
            if(atom.point())data->points.at(atom.point()->id().value)=PlannedRoute::Legacy;
        }
    }
    for(const auto& curve:data->plan.curves())for(const auto& visit:curve.visits()){
        const auto& ref=data->plan.scope().faces()[visit.face].stars->refinement();
        for(const auto& backing:ref.micros()[visit.micro].backings()){
            charge_node();if(!ref.sources()[backing.source_ordinal].atom())
                fail("COMPLEX_PLANNED_IB_UNSUPPORTED","target physical InteriorBacking has no public atom support adapter","planned scope");
        }
    }
    stopped(work);return data;
}
namespace {
BoundaryVertexRef vertex(ComplexBuilder& b,const JointPointRef& geometry,std::size_t ordinal){
    auto coordinates=planned_coordinates(CurvePointGeometry{geometry});
    const CarrierBox scope(joint_geometry(geometry).context->carrier);
    for(const auto& actual:b.out.vertices)if(scope.overlaps(actual.carrier())&&equal(b,coordinates,actual.coordinates()))return actual;
    quota(b.out.vertices.size(),b.request().maximum_vertices,"COMPLEX_VERTEX_BUDGET");
    b.planned_execution->reserve(RefinementCapacity::PointUses);
    charge_record(2);std::vector<BoundaryPointRef> origins;
    for(const auto& point:b.preparation().points())if(scope.overlaps(point.carrier())&&equal(b,point.coordinates(),coordinates)){charge_record();origins.push_back(point);}
    if(origins.empty())fail("COMPLEX_PLANNED_POINT_UNSUPPORTED","a mandatory point lacks an actual original occurrence","planned vertex");
    std::vector<EventEquality> equalities;
    for(std::size_t i=1;i<origins.size();++i){
        quota(b.proofs,b.request().maximum_proofs,"COMPLEX_PROOF_BUDGET");++b.proofs;
        b.planned_execution->reserve(RefinementCapacity::Proofs);charge_record(2);
        std::vector<CoordinateProof> proofs;
        for(int axis=0;axis<3;++axis){CoordinateProof proof;auto order=b.roots.compare(origins.front().coordinates()[axis],origins[i].coordinates()[axis],&proof);
            b.require(order==RootOrder::Equal,"COMPLEX_PLANNED_EQUALITY","all actual mandatory origins must be the same full physical point");charge_record();proofs.push_back(std::move(proof));}
        equalities.push_back({origins.front(),origins[i],std::move(proofs)});
    }
    charge_record(3+origins.size());for(const auto& proof:equalities)charge_equality_copy(proof);const auto key=checked_key({"planned-vertex-v1",carrier_key(BoundaryCarrier{joint_geometry(geometry).context->carrier}),std::to_string(ordinal)});
    auto ref=ComplexAccess::vertex(std::make_shared<const ComplexVertexData>(ComplexVertexData{b.out.input,{b.out.vertices.size()},key,
        joint_geometry(geometry).context->carrier,coordinates,origins,equalities}));
    const auto index=b.points.size();charge_record(2+origins.size());
    b.points.push_back({key,ref.carrier(),coordinates,origins,std::move(equalities),true,ref});
    for(const auto& point:origins)b.point_map.at(point.id().value)=index;
    b.out.vertices.push_back(ref);return ref;
}
}
void publish_planned_curves(ComplexBuilder& b){
    if(!b.out.input->planned)return;
    const auto& plan=b.out.input->planned->plan;
    charge_record();b.out.planned_relations=std::make_shared<PlannedRelations>();
    b.out.planned_relations->legacy_vertices=b.out.vertices.size();
    std::vector<JointPointRef> required;
    for(const auto& curve:plan.curves())if(curve.end_occurrences())for(const auto& end:*curve.end_occurrences()){b.planned_execution->reserve(RefinementCapacity::Candidates);required.push_back(end.geometry);}
    for(const auto& address:plan.zero_dimensional()){
        b.planned_execution->reserve(RefinementCapacity::Candidates);required.push_back(plan.scope().faces().at(address.face).stars->refinement().points().at(address.point).point);
    }
    std::sort(required.begin(),required.end(),[&](const auto& a,const auto& c){
        auto x=planned_coordinates(CurvePointGeometry{a}),y=planned_coordinates(CurvePointGeometry{c});
        for(int axis=0;axis<3;++axis){auto o=b.order(x[axis],y[axis]);if(o)return o<0;}return false;
    });
    for(std::size_t i=0;i<required.size();++i){charge_node();(void)vertex(b,required[i],i);}
    for(std::size_t c=0;c<plan.curves().size();++c){
        const auto& path=plan.curves()[c];b.location.carrier=plan.scope().faces()[path.start_germ().face].key;b.location.face.reset();quota(b.out.curves.size(),b.request().maximum_curves,"COMPLEX_CURVE_BUDGET");
        charge_record();std::vector<CurveChartRef> charts;
        for(std::size_t v=0;v<path.visits().size();++v){
            charge_node();const auto& visit=path.visits()[v];const auto& ref=plan.scope().faces()[visit.face].stars->refinement();
            quota(b.charts,b.request().maximum_charts,"COMPLEX_CHART_BUDGET");
            b.planned_execution->reserve(RefinementCapacity::Charts);++b.charts;
            charge_record(2);auto query=std::make_shared<PlannedChartQuery>(PlannedChartQuery{visit.query,c,v,{}});
            charge_record();std::vector<CurveBackingPiece> backing;
            const auto axis=visit.query.parameter_axis();
            charge_record(2);std::array<BoundaryCoordinate,2> domain{
                BoundaryAccess::coordinate(JointCoordinateView{visit.query.endpoints()[0],axis}),
                BoundaryAccess::coordinate(JointCoordinateView{visit.query.endpoints()[1],axis})};
            for(const auto& original:ref.micros()[visit.micro].backings()){
                charge_node();const auto& source=ref.sources()[original.source_ordinal];
                b.require(source.atom()!=nullptr,"COMPLEX_PLANNED_IB_UNSUPPORTED","actual target backing needs its original atom");
                const auto& atom=*source.atom();const auto& piece=original.fragment;
                b.require(piece.parameter_direction()==original.parameter_direction,"COMPLEX_PLANNED_DIRECTION","original-to-chart proof disagrees with the actual fragment");
                b.planned_execution->reserve(RefinementCapacity::Proofs);
                auto bounded=b.planned_execution->invoke([&]{return make_fragment_query_with_work(piece,ref.atlas(),visit.query.effective_limits(),b.work);});
                const auto native=*atom.parameter_axis();charge_record(8);
                std::array<BoundaryCoordinate,2> current{
                    BoundaryAccess::coordinate(JointCoordinateView{bounded.endpoints()[0],axis}),BoundaryAccess::coordinate(JointCoordinateView{bounded.endpoints()[1],axis})};
                std::array<BoundaryCoordinate,2> original_domain{
                    BoundaryAccess::coordinate(JointCoordinateView{bounded.endpoints()[piece.parameter_direction()>0?0:1],native}),
                    BoundaryAccess::coordinate(JointCoordinateView{bounded.endpoints()[piece.parameter_direction()>0?1:0],native})};
                query->evidence.push_back(query->evidence.size());
                SupportMatchCertificate proof{SupportMatchKind::AlgebraicTrim,atom,ref.atlas().analysis(),axis,piece.parameter_direction(),current,{}, {}};
                backing.push_back({atom,std::move(current),std::move(original_domain),piece.parameter_direction(),std::move(proof),
                    {CurvePointGeometry{bounded.endpoints()[0]},CurvePointGeometry{bounded.endpoints()[1]}}});
            }
            CurveQuerySource source;source.kind=CurveQueryKind::Algebraic;source.face=ref.atlas().analysis();source.chart=ref.atlas().chart();source.algebraic=std::move(query);
            charge_record(6);charts.push_back(ComplexAccess::chart(std::make_shared<const ComplexChartData>(ComplexChartData{
                b.out.input,axis,std::move(domain),{CurvePointGeometry{visit.query.endpoints()[0]},CurvePointGeometry{visit.query.endpoints()[1]}},visit.direction,std::move(backing),std::move(source)})));
        }
        std::optional<std::array<CurveEndOccurrence,2>> ends;
        if(path.end_occurrences()){
            const auto first=path.visits().front().direction>0?ChartEnd::Lower:ChartEnd::Upper;
            const auto last=path.visits().back().direction>0?ChartEnd::Upper:ChartEnd::Lower;
            auto a=vertex(b,(*path.end_occurrences())[0].geometry,required.size());
            auto z=vertex(b,(*path.end_occurrences())[1].geometry,required.size()+1);
            charge_record(2);ends=std::array<CurveEndOccurrence,2>{{{a,0,first},{z,charts.size()-1,last}}};
        }
        const auto carrier=plan.scope().faces()[path.start_germ().face].key;
        const auto key=checked_key({"planned-curve-v1",face_address(carrier),std::to_string(c)});
        charge_record(4);b.out.curves.push_back(ComplexAccess::curve(std::make_shared<const ComplexCurveData>(ComplexCurveData{
            b.out.input,{b.out.curves.size()},key,checked_key({"planned-component",face_address(carrier),std::to_string(c)}),carrier,
            path.topology()==MaximalCurveTopology::Closed?CurveTopology::Closed:CurveTopology::Open,std::move(charts),std::move(ends)})));
    }
}
BoundaryPointTarget planned_target(ComplexBuilder& b,const CurvePointGeometry& geometry){
    const auto point=planned_coordinates(geometry);
    const auto scope=box_of(geometry);
    for(const auto& v:b.out.vertices)if(scope.overlaps(v.carrier())&&equal(b,point,v.coordinates())){charge_record();return v;}
    std::optional<CurveInteriorAddress> found;
    for(const auto& curve:b.out.curves)if(scope.overlaps(curve.carrier()))for(std::size_t chart=0;chart<curve.charts().size();++chart){
        const auto& data=ComplexAccess::get(curve.charts()[chart]);if(data.query.kind!=CurveQueryKind::Algebraic)continue;
        for(const auto& endpoint:data.endpoints)if(equal(b,point,planned_coordinates(endpoint))){
            if(found&&found->curve.id()!=curve.id())fail("COMPLEX_PLANNED_POINT_UNRESOLVED","different complete curves meet without a mandatory point","planned point");
            if(!found){charge_record(2);found=CurveInteriorAddress{curve,chart,point[data.axis]};}
        }
    }
    if(!found)fail("COMPLEX_PLANNED_POINT_UNRESOLVED","original point has no proved full-point target on a complete curve","planned point");
    return std::move(*found);
}
Result<BoundaryComplexOutcome> planned_from_preparation_with_work(BoundaryComplexRequest request,
    const BoundaryPreparation& prep,const std::vector<FaceStarsRef>& stars,AnalysisWork& work,const RefinementLimits& caps,const AnalysisConsumption* geometry_begin,bool resolve_handoffs){
    const auto before=work.used;BoundaryComplexOutcome out;
    try{stopped(work);AnalysisScope scope(work);
        if(geometry_begin&&(geometry_begin->nodes>before.nodes||geometry_begin->evaluations>before.evaluations||geometry_begin->records>before.records||
            geometry_begin->comparisons>before.comparisons||geometry_begin->location_calls>before.location_calls||geometry_begin->refinement_steps>before.refinement_steps||
            geometry_begin->line_analyses>before.line_analyses||geometry_begin->cache_hits>before.cache_hits))
            fail("COMPLEX_GEOMETRY_PREFIX","geometry begin must be an earlier prefix of the same work ledger","planned publication");
        const auto& actual=prep.request().faces;const auto& expected=request.preparation.faces;
        if(actual.source!=expected.source||actual.geometry_version!=expected.geometry_version||
           actual.grid.id!=expected.grid.id||actual.grid.version!=expected.grid.version||
           actual.grid.layer.ml!=expected.grid.layer.ml||actual.grid.layer.mg!=expected.grid.layer.mg||actual.grid.first_cell!=expected.grid.first_cell)
            fail("COMPLEX_PLANNED_REQUEST","publication request does not describe its actual original preparation","planned publication");
        for(int axis=0;axis<3;++axis){charge_node();if(actual.grid.edges[axis].size()!=expected.grid.edges[axis].size())fail("COMPLEX_PLANNED_REQUEST","actual complete grid differs from publication request","planned publication");for(std::size_t i=0;i<actual.grid.edges[axis].size();++i){charge_node();if(!same_coordinate(actual.grid.edges[axis][i],expected.grid.edges[axis][i]))fail("COMPLEX_PLANNED_REQUEST","actual complete grid differs from publication request","planned publication");}}
        RefinementExecution execution(work,caps);
        auto comparisons=comparison_geometry(prep,work);charge_record(2);
        auto input=std::make_shared<ComplexInput>(ComplexInput{std::move(request),prep,std::move(comparisons),{}});
        auto data=std::make_shared<ComplexData>();data->input=input;ComplexBuilder b(*data,work);b.planned_execution=&execution;
        std::optional<HandoffBuildContext> handoff;
        if(resolve_handoffs){
            handoff.emplace(b,execution);b.location.stage="complete original handoff inventory";
            register_point_classes(b);collect_canonical_arcs(b);handoff->collect();
        }
        auto planned=prepare_planned_input(prep,stars,execution,out.failures,handoff?&*handoff:nullptr);if(planned){
        input->planned=std::move(planned);
        try{
        b.location.stage="legacy point classes";if(!resolve_handoffs)register_point_classes(b);
        b.location.stage="legacy support correspondence";match_original_atoms(b);
        b.location.stage="legacy common refinement";refine_boundaries(b);
        b.location.stage="planned object registration";b.location.atom.reset();b.location.point.reset();b.location.other_point.reset();publish_planned_curves(b);
        b.location.stage="complete mixed coverage";build_coverage(b);
        b.location.stage="neighbor actual publication";validate_neighbor_publication_with_work(b);
        b.location.stage="mixed coverage and original walks";validate_complex(b);
        b.location.stage="planned representation signature";serialize_complex(b);stopped(work);
        for(const auto& certificate:b.roots.certificates())charge_zero_set_copy(certificate);
        data->zero_sets=b.roots.certificates();
        data->planned_relations->temporary=execution.used();data->planned_relations->metrics=execution.metrics();
        data->planned_relations->public_candidates=b.candidates;data->planned_relations->public_proofs=b.proofs;
        data->used=difference(work.used,geometry_begin?*geometry_begin:before);out.complex=ComplexAccess::complex(std::move(data));
        }catch(const Failure& e){auto failure=std::move(b.location);failure.kind=failure_kind(e.diagnostic);failure.diagnostics.push_back(e.diagnostic);out.failures.push_back(std::move(failure));}
    }}catch(const Failure& e){BoundaryComplexFailure failure;failure.stage="planned boundary publication";failure.kind=failure_kind(e.diagnostic);failure.diagnostics.push_back(e.diagnostic);out.failures.push_back(std::move(failure));}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:21 +0800 | Kunpeng Zhong | edit (Codex-assisted)

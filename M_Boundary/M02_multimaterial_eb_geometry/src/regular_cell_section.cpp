// SPDX-License-Identifier: GPL-3.0-only
#include "regular_cell_section.hpp"
#include "implicit_equivalence.hpp"
#include "cartesian_backend_detail.hpp"
#include <algoplasma/geometry/cartesian_faces.hpp>
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {
bool strict(Sign sign) { return sign==Sign::Negative||sign==Sign::Positive; }

bool prepared_owner(const CellContext& cell) {
    return cell.prepared && &cell.prepared->input()==&field_owner(cell.definition).input();
}

bool certified_fiber(const CellContext& cell) {
    const auto& range=cell.range;
    const auto& mono=cell.monotone;
    return range&&range->domain==Domain::Valid&&range->smoothness==Smoothness::Smooth&&range->derivative&&
        mono&&mono->axis>=0&&mono->axis<=2&&cell.axes[0]>=0&&cell.axes[0]<cell.axes[1]&&
        cell.axes[1]<=2&&cell.axes[0]+cell.axes[1]+mono->axis==3&&
        (mono->increasing?(*range->derivative)[mono->axis].lower>0:(*range->derivative)[mono->axis].upper<0);
}

template<class T>T take(Result<T> result) {
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){
        const auto& reason=result.diagnostics.front();
        fail(reason.code,reason.message,reason.location);
    }
    return std::move(*result.value);
}

GridFaceKey cap_key(const RegularCellCapUse& use,int axis,const std::array<int,2>& tangents,std::size_t upper){
    const auto& cell=use.cell;
    return {cell.grid,cell.version,cell.layer,axis,cell.index[axis]+static_cast<std::int64_t>(upper),
        {cell.index[tangents[0]],cell.index[tangents[1]]}};
}

bool matches_cap(const PlanarPartition& cap,const CheckedDefinition& definition,const SourceId& source,const FaceChart& chart){
    charge_node();
    const auto same=[](const auto& a,const auto& b){charge_comparison();return same_coordinate(a,b);};
    const auto& request=cap.request();
    const auto& owner=PlanarAccess::get(cap).context->definition;
    if(&SupportAccess::definition(owner)!=&SupportAccess::definition(definition)||
       cap.completeness()!=LineCompleteness::Complete||request.source!=source||request.axes!=chart.axes||
       chart.normal_axis!=3-request.axes[0]-request.axes[1]||!same(request.fixed,chart.fixed))return false;
    for(std::size_t a=0;a<2;++a)
        if(!same(request.lower[a],chart.lower[a])||!same(request.upper[a],chart.upper[a]))return false;
    return true;
}

Sign pure_sign(const PlanarPartition& cap) {
    const auto sign=PlanarAccess::get(cap).context->entire_sign;
    if(!strict(sign)||cap.regions().size()!=1||cap.regions().front().sign!=sign||
       !cap.curves().empty()||!cap.zero_layers().empty()||cap.boundary_traces().size()!=4||cap.boundary_points().size()!=4)
        return Sign::Unresolved;
    for(const auto& point:cap.boundary_points()){
        charge_node();
        if(point.source_sign!=sign)return Sign::Unresolved;
    }
    for(const auto& trace:cap.boundary_traces()){
        charge_node();
        const auto& intervals=trace.partition.open_intervals();
        if(!trace.partition.roots().empty()||intervals.size()!=1||intervals.front().signs.front().sign!=sign)
            return Sign::Unresolved;
    }
    return sign;
}

void verify_cut(const PlanarPartition& cap) {
    if(cap.regions().size()!=2||cap.curves().size()!=1||!cap.zero_layers().empty())
        fail("REGULAR_CELL_CAP_CUT","the other cap must have a single original regular arc and its two strict regions","cell ordinary");
    const auto& curve=cap.curves().front();
    if(cap.regions().at(curve.negative_region).sign!=Sign::Negative||
       cap.regions().at(curve.positive_region).sign!=Sign::Positive||curve.endpoints[0]==curve.endpoints[1])
        fail("REGULAR_CELL_CAP_INCIDENCE","the original cap arc must have two signed regions and distinct physical ends","cell ordinary");
    for(const auto& point:cap.boundary_points()){
        charge_node();
        const bool endpoint=point.id==curve.endpoints[0]||point.id==curve.endpoints[1];
        if(endpoint?(point.source_sign!=Sign::Zero||point.roots.empty()||point.edges.empty()):!strict(point.source_sign))
            fail("REGULAR_CELL_CAP_INCIDENCE","the cap rim must contain just the certified exterior endpoints and its strict points","cell ordinary");
    }
    for(const auto& trace:cap.boundary_traces())for(const auto& interval:trace.partition.open_intervals()){
        charge_node();
        if(!strict(interval.signs.front().sign))
            fail("REGULAR_CELL_CAP_RIM","the cut cap rim must provide original strict open intervals","cell ordinary");
    }
}

PlanarPartition analyze_cap(const CellContext& cell,std::size_t end,RegularCellSectionOutcome& out,AnalysisWork& work,
    const RegularCellSection* paid_neighbor,const RegularCellCapUse* grid) {
    out.stopped_end=end;
    charge_record();
    const auto axis=cell.monotone->axis;
    PlanarRequest request;
    request.source=cell.request.source;request.axes=cell.axes;request.budget=work.budget;
    request.fixed=end?cell.request.upper[axis]:cell.request.lower[axis];
    for(std::size_t i=0;i<2;++i){
        request.lower[i]=cell.request.lower[request.axes[i]];
        request.upper[i]=cell.request.upper[request.axes[i]];
    }
    if(grid&&grid->interior[axis][end]){
        const auto found=grid->cache.faces.find(cap_key(*grid,axis,cell.axes,end));
        if(found!=grid->cache.faces.end()){
            const FaceChart chart{axis,request.axes,request.fixed,request.lower,request.upper};
            if(!matches_cap(found->second,cell.definition,request.source,chart))
                fail("REGULAR_CELL_CAP_OWNER","paid physical cap differs from the actual original grid face","cell ordinary");
            record_cache_hit(work);out.reused_caps[end]=true;
            return found->second;
        }
    }else if(paid_neighbor){
        const FaceChart chart{axis,request.axes,request.fixed,request.lower,request.upper};
        if(auto accepted=matching_regular_cell_cap(*paid_neighbor,cell.definition,request.source,chart,work)){
            record_cache_hit(work);
            out.reused_caps[end]=true;
            return *accepted;
        }
    }
    const auto before=work.used;
    auto outcome=planar_with_work(cell.definition,std::move(request),work);
    if(!outcome){
        out.attempts[end].emplace(CellBackendAttempt{AreaBackend::Ordinary,LineCompleteness::Partial,
            difference(work.used,before),outcome.diagnostics,axis});
        return take(std::move(outcome));
    }
    auto cap=std::move(*outcome.value);
    out.attempts[end].emplace(CellBackendAttempt{AreaBackend::Ordinary,cap.completeness(),
        difference(work.used,before),cap.diagnostics(),axis});
    cartesian_propagate_failure(work,cap.diagnostics());
    if(cap.completeness()!=LineCompleteness::Complete){
        const auto& reason=cap.diagnostics().front();
        fail(reason.code,reason.message,reason.location);
    }
    return cap;
}
} // namespace

RegularCellSectionOutcome regular_cell_section_with_work(const CellContext& cell,AnalysisWork& work,
    const RegularCellSection* paid_neighbor,const RegularCellCapUse* grid) {
    RegularCellSectionOutcome out;
    try {
        AnalysisScope scope(work);
        cartesian_propagate_failure(work,{});
        if(!prepared_owner(cell))
            fail("REGULAR_CELL_PREPARED_OWNER","the original cell must retain its own prepared definition","cell ordinary");
        if(!certified_fiber(cell))
            fail("REGULAR_CELL_MONOTONICITY","the original closed cell needs a certified strict fiber derivative","cell ordinary");
        std::array caps{analyze_cap(cell,0,out,work,paid_neighbor,grid),analyze_cap(cell,1,out,work,paid_neighbor,grid)};
        out.stopped_end=0;
        const auto low=pure_sign(caps[0]);
        out.stopped_end=1;
        const auto high=pure_sign(caps[1]);
        out.stopped_end.reset();
        if(strict(low)==strict(high))
            fail("REGULAR_CELL_ONE_STRICT_CAP","one and only one original closed cap must be strictly signed","cell ordinary");
        const std::size_t pure=strict(low)?0:1,cut=1-pure;
        const auto sign=pure?high:low;
        out.stopped_end=pure;
        if((sign==Sign::Positive)!=((pure==1)==cell.monotone->increasing))
            fail("REGULAR_CELL_CAP_ORDER","the strict cap sign contradicts the original fiber derivative","cell ordinary");
        out.stopped_end=cut;verify_cut(caps[cut]);
        const auto& curve=caps[cut].curves().front();
        auto area=take(area_with_work(caps[cut],sign==Sign::Negative?curve.positive_region:curve.negative_region,work));
        out.stopped_end=pure;
        auto whole=take(area_with_work(caps[pure],caps[pure].regions().front().id,work));
        cartesian_propagate_failure(work,{});
        const auto axis=cell.monotone->axis;
        if(grid)for(std::size_t end=0;end<2;++end)if(grid->interior[axis][end]&&!out.reused_caps[end]){
            out.stopped_end=end;
            charge_record();
            grid->cache.faces.emplace(cap_key(*grid,axis,cell.axes,end),caps[end]);
        }
        out.section=RegularCellSection{std::move(caps),sign==Sign::Negative?
            std::array{std::move(whole),std::move(area)}:std::array{std::move(area),std::move(whole)},pure,sign,*cell.monotone};
        out.stopped_end.reset();
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))throw;
        const auto* reason=work.failure?&*work.failure:&e.diagnostic;
        if(work.failure&&out.stopped_end){
            const auto& attempt=out.attempts[*out.stopped_end];
            if(attempt){
                const auto at=std::find_if(attempt->diagnostics.begin(),attempt->diagnostics.end(),[&](const auto& diagnostic){
                    return diagnostic.code==reason->code&&diagnostic.message==reason->message;
                });
                if(at!=attempt->diagnostics.end())reason=&*at;
            }
        }
        out.diagnostics.push_back(*reason);
    }
    return out;
}

std::array<Sign,2> regular_cell_endpoint_signs_with_work(const RegularCellSection& section,
    const std::array<std::string,2>& point,AnalysisWork& work) {
    auto query=take(area_query_with_work(section.root_projection(),point,work));
    cartesian_propagate_failure(work,query.diagnostics);
    if(query.signs.size()!=1||query.signs.front().sign==Sign::Unresolved){
        if(!query.diagnostics.empty()){
            const auto& reason=query.diagnostics.front();fail(reason.code,reason.message,reason.location);
        }
        fail("REGULAR_CELL_ENDPOINT_SIGN","the original cap must certify this projected point's sign","cell ordinary");
    }
    std::array<Sign,2> signs;
    signs[section.pure_end]=section.pure_sign;
    signs[section.cut_end()]=query.signs.front().sign;
    return signs;
}

TraceKey regular_cell_endpoint_key(const CellMonotonicity& mono,bool physical_upper) {
    return {physical_upper==mono.increasing?"cell_max":"cell_min"};
}

const PlanarPartition* matching_regular_cell_cap(const RegularCellSection& section,const CheckedDefinition& definition,
    const SourceId& source,const FaceChart& chart,AnalysisWork& work){
    AnalysisScope scope(work);
    for(const auto& cap:section.caps)if(matches_cap(cap,definition,source,chart))return &cap;
    return nullptr;
}

namespace {
std::size_t interval_point(const PlanarPartition& plane,const PlanarBoundaryTrace& trace,EndpointRef endpoint){
    const auto [fixed,high]=edge_coordinate(trace.edge);
    if(endpoint.kind!=EndpointKind::Root){
        const bool upper=endpoint.kind==EndpointKind::RequestUpper;
        return fixed==0?2*static_cast<std::size_t>(high)+upper:2*static_cast<std::size_t>(upper)+high;
    }
    for(const auto& point:plane.boundary_points())for(const auto& origin:point.roots){
        charge_node();
        if(origin.trace==trace.trace&&origin.root.id==endpoint.root)return point.id;
    }
    fail("REGULAR_CELL_LIFT_RIM","original interval endpoint lacks its B1 point occurrence","cell ordinary lift");
}

RegularCellLiftPoint lift_point(const CellContext& cell,const RegularCellSection& section,std::size_t id,AnalysisWork& work,
    bool locate_corner){
    const auto& cap=section.caps[section.cut_end()];
    const auto& origin=cap.boundary_points().at(id);
    const auto axis=cell.monotone->axis;
    charge_record(4);
    RegularCellLiftPoint point{id,{},{}};
    for(int i=0;i<2;++i)point.coordinates[cell.axes[i]]=origin.coordinates[i];
    if(origin.source_sign==Sign::Zero){
        const auto& endpoints=cap.curves().front().endpoints;
        if(id!=endpoints[0]&&id!=endpoints[1])
            fail("REGULAR_CELL_LIFT_ENDPOINT","each lifted cap zero point must be an actual source arc endpoint","cell ordinary lift");
        point.coordinates[axis].decimal=cap.request().fixed;
        point.endpoint=regular_cell_endpoint_key(*cell.monotone,section.cut_end()==1);
    }else{
        const auto expected=section.pure_sign==Sign::Negative?Sign::Positive:Sign::Negative;
        if(origin.source_sign!=expected||origin.edges.size()!=2||!origin.coordinates[0].decimal||!origin.coordinates[1].decimal)
            fail("REGULAR_CELL_LIFT_CORNER","strict lifted rim point requires its actual projection corner and cut sign","cell ordinary lift");
        if(locate_corner){
            LineBinding binding{axis,{},cell.request.lower[axis],cell.request.upper[axis]};
            for(int i=0;i<2;++i)binding.fixed[cell.axes[i]]=*origin.coordinates[i].decimal;
            std::array<Sign,2> signs;
            signs[section.pure_end]=section.pure_sign;signs[section.cut_end()]=expected;
            point.coordinates[axis].root=cell_root(cell,binding,signs[0],signs[1],work);
        }
    }
    return point;
}
} // namespace

namespace {
const PlanarPartition& verify_lift(const CellContext& cell,const RegularCellSection& section,
    const AreaBoundaryRef& boundary,AnalysisWork& work) {
    const auto& cap=section.caps[section.cut_end()];
    const auto& request=cap.request();
    const auto* original=boundary.ordinary_partition();
    if(request.axes!=cell.axes||!original||PlanarAccess::owned(*original)!=PlanarAccess::owned(cap)||
       std::find(boundary.associated_components().begin(),boundary.associated_components().end(),section.root_projection().component())==
           boundary.associated_components().end())
        fail("REGULAR_CELL_LIFT_OWNER","lift requires the actual certified cut-cap region occurrence","cell ordinary lift");
    if(!prepared_owner(cell)||!certified_fiber(cell)||cell.monotone->axis!=section.fiber.axis||
       cell.monotone->increasing!=section.fiber.increasing)
        fail("REGULAR_CELL_LIFT_FIBER","lift requires its own prepared definition and strict fiber direction","cell ordinary lift");
    const auto axis=section.fiber.axis;
    for(std::size_t end=0;end<2;++end){
        FaceChart physical{axis,cell.axes,end?cell.request.upper[axis]:cell.request.lower[axis],
            {cell.request.lower[cell.axes[0]],cell.request.lower[cell.axes[1]]},
            {cell.request.upper[cell.axes[0]],cell.request.upper[cell.axes[1]]}};
        if(matching_regular_cell_cap(section,cell.definition,cell.request.source,physical,work)!=&section.caps[end])
            fail("REGULAR_CELL_LIFT_CHART","fiber lifting requires both original physical cap addresses of the same closed cell","cell ordinary lift");
    }
    return cap;
}

const OpenInterval& side_interval(const RegularCellSection& section,const AreaBoundaryRef& boundary) {
    const auto* interval=boundary.ordinary_interval();
    const auto expected=section.pure_sign==Sign::Negative?Sign::Positive:Sign::Negative;
    if(!interval||interval->signs.front().sign!=expected)
        fail("REGULAR_CELL_LIFT_SIDE","a side lift needs its actual strict open interval in the cut cap","cell ordinary lift");
    return *interval;
}
} // namespace

RegularCellLift regular_cell_lift_with_work(const CellContext& cell,const RegularCellSection& section,
    const AreaBoundaryRef& boundary,AnalysisWork& work,bool locate_corners){
    AnalysisScope scope(work);
    cartesian_propagate_failure(work,{});
    const auto& cap=verify_lift(cell,section,boundary,work);
    charge_record();
    RegularCellLift lift;
    if(auto curve=boundary.ordinary_curve()){
        lift.endpoint=regular_cell_endpoint_key(*cell.monotone,section.cut_end()==1);
        lift.parameter_axis=curve->support.parameter_axis();
        for(std::size_t i=0;i<2;++i)lift.points[i]=lift_point(cell,section,curve->endpoints[i],work,locate_corners);
    }else if(boundary.ordinary_interval()){
        const auto& interval=side_interval(section,boundary);
        const auto& trace=*boundary.ordinary_trace();
        lift.side=trace.edge;lift.parameter_axis=trace.partition.request().binding.axis;
        lift.points[0]=lift_point(cell,section,interval_point(cap,trace,interval.lower),work,locate_corners);
        lift.points[1]=lift_point(cell,section,interval_point(cap,trace,interval.upper),work,locate_corners);
    }else if(auto point=boundary.ordinary_point()){
        lift.points[0]=lift_point(cell,section,point->id,work,locate_corners);
        lift.endpoint=lift.points[0]->endpoint;
    }else fail("REGULAR_CELL_LIFT_BOUNDARY","lift needs an original B1 curve, interval, or point","cell ordinary lift");
    return lift;
}

std::optional<RootSupport> regular_cell_side_root_with_work(const CellContext& cell,const RegularCellSection& section,
    const AreaBoundaryRef& boundary,const std::string& parameter,AnalysisWork& work){
    AnalysisScope scope(work);
    cartesian_propagate_failure(work,{});
    verify_lift(cell,section,boundary,work);
    const auto& interval=side_interval(section,boundary);
    const auto& side=boundary.ordinary_trace()->partition;
    const auto& line=side.request().binding;
    auto compare=[&](EndpointRef endpoint){
        charge_comparison();
        if(endpoint.kind!=EndpointKind::Root)
            return compare_parameters(parameter,endpoint.kind==EndpointKind::RequestLower?line.lower:line.upper);
        const auto& root=side.roots().at(endpoint.root);
        const auto order=compare_parameter_root(parameter,root.support,&root.location);
        if(order==RootOrder::Unresolved)
            fail("REGULAR_CELL_SIDE_TRIM","parameter ordering against the original side interval is not certified","cell ordinary lift");
        return order==RootOrder::Less?-1:order==RootOrder::Greater?1:0;
    };
    if(compare(interval.lower)<0||compare(interval.upper)>0)return std::nullopt;
    const auto axis=section.fiber.axis;
    LineBinding fiber{axis,line.fixed,cell.request.lower[axis],cell.request.upper[axis]};
    fiber.fixed[line.axis]=parameter;
    const std::array projected{fiber.fixed[cell.axes[0]],fiber.fixed[cell.axes[1]]};
    const auto signs=regular_cell_endpoint_signs_with_work(section,projected,work);
    return cell_root(cell,fiber,signs[0],signs[1],work);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 19:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

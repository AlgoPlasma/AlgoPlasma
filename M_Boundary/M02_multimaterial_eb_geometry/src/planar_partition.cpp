// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_closed_box.hpp"
#include "planar_support_detail.hpp"
#include <algorithm>
#include <set>
namespace algoplasma::geometry::implicit::detail {
namespace {
RectangleEdge edge(int index,bool upper){return static_cast<RectangleEdge>(2*index+(upper?1:0));}
void issue(PlanarData& out,const std::string& code,const std::string& message,const std::string& location="plane") {
    out.completeness=LineCompleteness::Partial;
    out.unresolved.push_back({out.context->request.lower,out.context->request.upper,code});out.diagnostics.push_back({code,message,location});
}
void propagate_budget(const std::vector<Diagnostic>& diagnostics,const std::string& role={}) {
    const auto at=std::find_if(diagnostics.begin(),diagnostics.end(),[](const auto& diagnostic){
        return diagnostic.code.find("_BUDGET")!=std::string::npos;
    });
    if(at!=diagnostics.end())fail(at->code,at->message,role.empty()?at->location:role);
}
Sign trace_sign(const std::vector<TraceSign>& signs,std::size_t trace){return signs.at(trace).sign;}
bool selected(int set,const std::vector<TraceSign>& signs,bool increasing) {
    bool negative=trace_sign(signs,increasing?0:1)==Sign::Negative;
    bool positive=trace_sign(signs,increasing?1:0)==Sign::Positive;
    return set==0?negative:set==1?positive:negative&&positive;
}
std::vector<ProjectionComponent> components(const TraceOverlay& o,int set,bool increasing) {
    std::vector<ProjectionComponent> result;
    for(std::size_t i=0;i<o.open_intervals().size();++i) {
        const auto& interval=o.open_intervals()[i];if(!selected(set,interval.signs,increasing))continue;
        bool join=false;
        if(!result.empty()&&result.back().intervals.back()+1==i&&interval.lower.kind==EndpointKind::Root) {
            const auto& event=o.roots()[interval.lower.root];join=selected(set,event.signs,increasing)&&!event.request_lower&&!event.request_upper;
            if(join){charge_record();result.back().interior_events.push_back(event.id);}
        }
        if(!join){charge_record();result.push_back({interval.lower,interval.upper,{},{}});}
        result.back().upper=interval.upper;charge_record();result.back().intervals.push_back(i);
    }
    return result;
}
std::size_t owner(const std::vector<PlanarRegion>& regions,Sign sign,std::size_t interval) {
    for(const auto& region:regions)if(region.sign==sign&&std::find(region.projection.intervals.begin(),region.projection.intervals.end(),interval)!=region.projection.intervals.end())return region.id;
    fail("PLANAR_INCIDENCE","curve interval lacks its side region","plane");
}
RootOrder root_order(const RootSupport& a,const RootSupport& b) {
    auto result=compare_roots(a,b);rethrow_numeric_environment_failure(result.diagnostics);if(!result)fail(result.diagnostics.front().code,result.diagnostics.front().message,"boundary");
    if(*result.value==RootOrder::Unresolved)fail("PLANAR_BOUNDARY_IDENTITY_UNRESOLVED","cannot prove boundary point identity","boundary");
    return *result.value;
}
int coordinate_endpoint(const PlanarContext& c,const BoundaryPointCoordinate& coordinate,EndpointRef endpoint) {
    if(coordinate.decimal)return parameter_endpoint(c,*coordinate.decimal,endpoint);
    RootOrder order;
    if(endpoint.kind==EndpointKind::Root)order=root_order(*coordinate.root,c.overlay->roots()[endpoint.root].roots.front().root.support);
    else {
        auto bound=endpoint.kind==EndpointKind::RequestLower?c.request.lower[c.parameter]:c.request.upper[c.parameter];
        order=compare_parameter_root(bound,*coordinate.root);
        order=order==RootOrder::Less?RootOrder::Greater:order==RootOrder::Greater?RootOrder::Less:order;
    }
    if(order==RootOrder::Unresolved)fail("PLANAR_BOUNDARY_IDENTITY_UNRESOLVED","cannot order boundary point and projection endpoint","boundary");
    return order==RootOrder::Less?-1:order==RootOrder::Greater?1:0;
}
bool closure_contains(const PlanarContext& c,const ProjectionComponent& projection,const BoundaryPointCoordinate& coordinate) {
    return coordinate_endpoint(c,coordinate,projection.lower)>=0&&coordinate_endpoint(c,coordinate,projection.upper)<=0;
}
void boundary_incidence(PlanarData& out,const PlanarContext& c) {
    for(auto& boundary:out.boundary) {
        auto [fixed,upper]=edge_coordinate(boundary.edge);
        for(std::size_t i=0;i<boundary.partition.open_intervals().size();++i) {
            const auto& interval=boundary.partition.open_intervals()[i];BoundaryIntervalIncidence incidence;incidence.interval=i;
            if(!out.zero.empty())incidence.zero_layer=0;
            else {
                Sign side=interval.signs.front().sign;
                if(side==Sign::Zero) {
                    if(!c.monotone||fixed!=c.fiber)fail("PLANAR_BOUNDARY_INCIDENCE","zero edge has no supported interior-side certificate","boundary");
                    side=(upper==c.monotone->increasing)?Sign::Negative:Sign::Positive;
                }
                if(side!=Sign::Negative&&side!=Sign::Positive)fail("PLANAR_BOUNDARY_INCIDENCE","boundary interval sign is unproved","boundary");
                std::optional<std::size_t> candidate;
                for(const auto& region:out.regions)if(region.sign==side) {
                    bool adjacent=!c.overlay;
                    if(c.overlay&&fixed==c.parameter) {
                        BoundaryPointCoordinate coordinate;coordinate.decimal=upper?c.request.upper[fixed]:c.request.lower[fixed];
                        adjacent=closure_contains(c,region.projection,coordinate);
                    } else if(c.overlay) {
                        auto coordinate=[&](EndpointRef ref) {
                            BoundaryPointCoordinate result;
                            if(ref.kind==EndpointKind::Root)result.root=boundary.partition.roots()[ref.root].support;
                            else result.decimal=ref.kind==EndpointKind::RequestLower?c.request.lower[c.parameter]:c.request.upper[c.parameter];
                            return result;
                        };
                        adjacent=coordinate_endpoint(c,coordinate(interval.lower),region.projection.upper)<0&&
                            coordinate_endpoint(c,coordinate(interval.upper),region.projection.lower)>0;
                    }
                    if(adjacent) {
                        if(candidate)fail("PLANAR_BOUNDARY_INCIDENCE","boundary interval has multiple adjacent regions","boundary");
                        candidate=region.id;
                    }
                }
                if(!candidate)fail("PLANAR_BOUNDARY_INCIDENCE","one open boundary interval must have one proved adjacent interior region","boundary");
                (side==Sign::Negative?incidence.negative_region:incidence.positive_region)=*candidate;
            }
            charge_record();boundary.incidence.push_back(std::move(incidence));
        }
    }
}
void boundaries(PlanarData& out,const std::shared_ptr<PlanarContext>& c,AnalysisWork& work) {
    for(int e=0;e<4;++e) {
        auto role=static_cast<RectangleEdge>(e);auto spec=boundary_spec(c->request,role);std::optional<LinePartition> line;
        try {
            if(c->overlay)for(const auto& trace:c->overlay->traces())if(trace.spec.role==spec.role)line=c->overlay->analyses()[trace.analysis];
            if(!line) {
                charge_line_analysis();auto result=partition_line(c->definition,{{c->request.source},spec.binding,remaining_line_budget(work)});
                rethrow_numeric_environment_failure(result.diagnostics);
                if(!result)fail(result.diagnostics.front().code,result.diagnostics.front().message,spec.key.value);
                line=std::move(*result.value);
            }
            rethrow_numeric_environment_failure(line->diagnostics());
            const bool partial=line->completeness()!=LineCompleteness::Complete;
            if(partial)propagate_budget(line->diagnostics(),spec.key.value);
            charge_record();out.boundary.push_back({role,spec.key,std::move(*line)});
            if(partial)fail("PLANAR_BOUNDARY_PARTIAL","a required rectangle boundary is incomplete","boundary");
        }catch(const Failure& e) {
            if(e.diagnostic.code.find("_BUDGET")!=std::string::npos)
                fail(e.diagnostic.code,e.diagnostic.message,spec.key.value);
            throw;
        }
    }
    // Corners have a single exact identity and both rectangle-edge roles.
    for(int first=0;first<2;++first)for(int second=0;second<2;++second) {
        PlanarBoundaryPoint point;point.id=out.points.size();
        point.coordinates[0].decimal=first?c->request.upper[0]:c->request.lower[0];
        point.coordinates[1].decimal=second?c->request.upper[1]:c->request.lower[1];
        point.edges={edge(0,first!=0),edge(1,second!=0)};
        auto sign0=out.boundary[static_cast<int>(edge(0,first!=0))].partition.endpoint_events()[second].signs.front().sign;
        auto sign1=out.boundary[static_cast<int>(edge(1,second!=0))].partition.endpoint_events()[first].signs.front().sign;
        if(sign0!=sign1||sign0==Sign::Unresolved)fail("PLANAR_CORNER_CONFLICT","two edges disagree at the same exact corner","boundary");
        point.source_sign=sign0;charge_record();out.points.push_back(std::move(point));
    }
    for(const auto& boundary:out.boundary) {
        auto [fixed,upper]=edge_coordinate(boundary.edge);int active=1-fixed;
        for(const auto& root:boundary.partition.roots()) {
            std::size_t point;
            if(root.request_lower||root.request_upper) {
                std::array<bool,2> upper_corner{};upper_corner[fixed]=upper;upper_corner[active]=root.request_upper;
                point=(upper_corner[0]?2:0)+(upper_corner[1]?1:0);
            } else {
                PlanarBoundaryPoint event;event.id=out.points.size();event.coordinates[fixed].decimal=upper?c->request.upper[fixed]:c->request.lower[fixed];
                event.coordinates[active].root=root.support;event.edges={boundary.edge};event.source_sign=Sign::Zero;
                charge_record();point=out.points.size();out.points.push_back(std::move(event));
            }
            charge_record();out.points[point].roots.push_back({boundary.trace,root});
        }
    }
    boundary_incidence(out,*c);
    if(!c->overlay) {
        for(auto& p:out.points)for(const auto& r:out.regions) {
            charge_record();(r.sign==Sign::Negative?p.negative_regions:p.positive_regions).push_back(r.id);
        }
        return;
    }
    for(auto& point:out.points)for(const auto& region:out.regions) {
        if(point.source_sign!=Sign::Zero&&point.source_sign!=region.sign)continue;
        if(closure_contains(*c,region.projection,point.coordinates[c->parameter])) {
            charge_record();(region.sign==Sign::Negative?point.negative_regions:point.positive_regions).push_back(region.id);
        }
    }
    for(auto& curve:out.curves)for(int upper=0;upper<2;++upper) {
        const auto& projection=curve.support.projection();auto endpoint=upper?projection.upper:projection.lower;
        std::optional<RectangleEdge> expected_edge;
        if(endpoint.kind==EndpointKind::RequestLower||endpoint.kind==EndpointKind::RequestUpper)
            expected_edge=edge(c->parameter,endpoint.kind==EndpointKind::RequestUpper);
        else {
            const auto& event=c->overlay->roots()[endpoint.root];
            if(event.request_lower||event.request_upper)expected_edge=edge(c->parameter,event.request_upper);
            else {
                bool lower_zero=event.signs[0].sign==Sign::Zero,upper_zero=event.signs[1].sign==Sign::Zero;
                if(lower_zero==upper_zero)fail("PLANAR_ENDPOINT_INVARIANT","ordinary curve endpoint must meet exactly one horizontal boundary","curve");
                expected_edge=edge(c->fiber,upper_zero);
            }
        }
        std::optional<std::size_t> found;
        for(const auto& point:out.points) {
            if(point.source_sign!=Sign::Zero||std::find(point.edges.begin(),point.edges.end(),*expected_edge)==point.edges.end())continue;
            if(coordinate_endpoint(*c,point.coordinates[c->parameter],endpoint)!=0)continue;
            if(found)fail("PLANAR_ENDPOINT_INVARIANT","multiple distinct boundary points match one curve endpoint","curve");
            found=point.id;
        }
        if(!found)fail("PLANAR_ENDPOINT_UNRESOLVED","curve boundary endpoint has no complete original edge support","curve");
        curve.endpoints[upper]=*found;charge_record();out.points[*found].curves.push_back({curve.id,upper!=0});
    }
}
void build(PlanarData& out,const std::shared_ptr<PlanarContext>& c,AnalysisWork& work) {
    charge_node();auto range=planar_range(c->definition,c->request,PlaneProof::Monotonicity);
    if(range.domain!=Domain::Valid)fail("PLANAR_ORIGINAL_DOMAIN_UNRESOLVED","cannot prove validity on the entire original rectangle","plane");
    if(range.sign==Sign::Negative||range.sign==Sign::Positive) {
        c->entire_sign=range.sign;charge_record();out.regions.push_back({0,range.sign,{{EndpointKind::RequestLower,0},{EndpointKind::RequestUpper,0},{},{}}});
    } else if(range.sign==Sign::Zero) {
        c->entire_sign=Sign::Zero;charge_record();out.zero.push_back({0,c->request.lower,c->request.upper});
    } else {
        if(range.smoothness!=Smoothness::Smooth||!range.derivative)fail("PLANAR_SMOOTHNESS_UNRESOLVED","ordinary route requires full-domain smoothness and derivatives","plane");
        bool found=false;
        for(int candidate:{c->request.preferred_fiber,1-c->request.preferred_fiber}) {
            auto derivative=(*range.derivative)[c->request.axes[candidate]];
            if(derivative.lower>0||derivative.upper<0){c->fiber=candidate;c->parameter=1-candidate;c->monotone=MonotoneEvidence{c->request.axes[candidate],derivative,derivative.lower>0};found=true;break;}
        }
        if(!found)fail("PLANAR_NONMONOTONE_UNSUPPORTED","no source direction has a strict whole-rectangle derivative bound","plane");
        auto lower=boundary_spec(c->request,edge(c->fiber,false)),upper=boundary_spec(c->request,edge(c->fiber,true));
        auto overlay=overlay_with_work(c->definition,{{lower,upper},work.budget},work);
        rethrow_numeric_environment_failure(overlay.diagnostics);
        if(!overlay)fail(overlay.diagnostics.front().code,overlay.diagnostics.front().message,"projection");
        c->overlay=std::move(*overlay.value);
        rethrow_numeric_environment_failure(c->overlay->diagnostics());
        if(c->overlay->completeness()!=LineCompleteness::Complete){
            propagate_budget(c->overlay->diagnostics());
            fail("PLANAR_PROJECTION_PARTIAL","required joint endpoint traces are incomplete","projection");
        }
        auto valid=[&](const std::vector<TraceSign>& signs) {
            int a=signs[0].sign==Sign::Negative?-1:signs[0].sign==Sign::Positive?1:0;
            int b=signs[1].sign==Sign::Negative?-1:signs[1].sign==Sign::Positive?1:0;
            if(!c->monotone->increasing)std::swap(a,b);
            if(a>b||(a==0&&b==0))fail("PLANAR_ORDER_INVARIANT","endpoint signs contradict the strict monotone source relation","projection");
        };
        for(const auto& interval:c->overlay->open_intervals())valid(interval.signs);
        for(const auto& event:c->overlay->roots())valid(event.signs);
        for(const auto& event:c->overlay->endpoint_events())valid(event.signs);
        for(int set=0;set<2;++set)for(auto& projection:components(*c->overlay,set,c->monotone->increasing)) {
            charge_record();out.regions.push_back({out.regions.size(),set==0?Sign::Negative:Sign::Positive,std::move(projection)});
        }
        for(auto& projection:components(*c->overlay,2,c->monotone->increasing)) {
            auto negative=owner(out.regions,Sign::Negative,projection.intervals.front()),positive=owner(out.regions,Sign::Positive,projection.intervals.front());
            for(auto interval:projection.intervals)if(owner(out.regions,Sign::Negative,interval)!=negative||owner(out.regions,Sign::Positive,interval)!=positive)
                fail("PLANAR_CURVE_SIDE_INVARIANT","one curve component has incompatible side-region ownership","curve");
            charge_record();auto data=std::make_shared<CurveData>(CurveData{c,std::move(projection),out.curves.size()});
            out.curves.push_back({out.curves.size(),PlanarAccess::curve(std::move(data)),negative,positive,{0,0}});
        }
    }
    boundaries(out,c,work);out.completeness=LineCompleteness::Complete;
}
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
LineCompleteness PlanarPartition::completeness() const noexcept{return data_->completeness;}
const PlanarRequest& PlanarPartition::request() const noexcept{return data_->context->request;}
int PlanarPartition::parameter_index() const noexcept{return data_->context->parameter;}
int PlanarPartition::fiber_index() const noexcept{return data_->context->fiber;}
const std::optional<TraceOverlay>& PlanarPartition::projection_partition() const noexcept{return data_->context->overlay;}
const std::vector<PlanarRegion>& PlanarPartition::regions() const noexcept{return data_->regions;}
const std::vector<PlanarCurve>& PlanarPartition::curves() const noexcept{return data_->curves;}
const std::vector<PlanarZeroLayer>& PlanarPartition::zero_layers() const noexcept{return data_->zero;}
const std::vector<PlanarBoundaryTrace>& PlanarPartition::boundary_traces() const noexcept{return data_->boundary;}
const std::vector<PlanarBoundaryPoint>& PlanarPartition::boundary_points() const noexcept{return data_->points;}
const std::vector<PlanarUnresolved>& PlanarPartition::unresolved_spans() const noexcept{return data_->unresolved;}
const std::optional<MonotoneEvidence>& PlanarPartition::monotonicity() const noexcept{return data_->context->monotone;}
const AnalysisConsumption& PlanarPartition::consumption() const noexcept{return data_->used;}
const std::vector<Diagnostic>& PlanarPartition::diagnostics() const noexcept{return data_->diagnostics;}
Result<PlanarPartition> detail::planar_with_work(const CheckedDefinition& definition,PlanarRequest request,AnalysisWork& work) {
    using namespace detail;
    try {
        validate_planar(definition,request);auto context=std::make_shared<PlanarContext>(PlanarContext{definition,request,1-request.preferred_fiber,request.preferred_fiber,{},{},Sign::Unresolved});
        auto out=std::make_shared<PlanarData>();out->context=context;auto before=work.used;AnalysisScope scope(work);
        try {build(*out,context,work);}catch(const Failure& e){
            if(is_numeric_environment_failure(e.diagnostic))throw;
            const auto& reason=e.diagnostic;
            issue(*out,reason.code,reason.message,reason.code.find("_BUDGET")!=std::string::npos?reason.location:"plane");
        }
        if(work.failure&&out->unresolved.empty())issue(*out,work.failure->code,work.failure->message);
        out->used=difference(work.used,before);return success(PlanarAccess::planar(std::move(out)));
    }catch(const Failure& e){return failure<PlanarPartition>(e);}
}
Result<PlanarPointQuery> detail::planar_query_with_work(const PlanarPartition& partition,const std::array<std::string,2>& point,AnalysisWork& work) {
    using namespace detail;
    try {
        for(const auto& x:point)original_rational(x,4096);
        const auto& data=PlanarAccess::get(partition);const auto& c=*data.context;auto before=work.used;AnalysisScope scope(work);PlanarPointQuery out;
        try {
            bool outside=false;
            for(int i=0;i<2;++i) {
                auto lower=compare_parameters(point[i],c.request.lower[i]),upper=compare_parameters(point[i],c.request.upper[i]);
                outside|=lower<0||upper>0;
                if(lower==0)out.edges.push_back(edge(i,false));
                if(upper==0)out.edges.push_back(edge(i,true));
            }
            if(outside)out.state=PlanarPointState::Outside;
            else if(data.completeness!=LineCompleteness::Complete)out.diagnostics.push_back({"PLANAR_QUERY_PARTIAL","point query requires a complete planar snapshot","point"});
            else if(!out.edges.empty()) {
                out.state=PlanarPointState::Boundary;out.dimension=out.edges.size()==2?0:1;
                if(!data.zero.empty())out.zero_layer=0;
                bool uncertain=false;
                for(const auto& event:data.points) {
                    bool equal=true;
                    for(int i=0;i<2&&equal;++i) {
                        if(event.coordinates[i].decimal)equal=same_coordinate(point[i],*event.coordinates[i].decimal);
                        else {
                            const auto* known=event.roots.empty()?nullptr:&event.roots.front().root.location;
                            auto order=compare_parameter_root(point[i],*event.coordinates[i].root,known);
                            uncertain|=order==RootOrder::Unresolved;equal=order==RootOrder::Equal;
                        }
                    }
                    if(equal){out.boundary_point=event.id;out.dimension=0;break;}
                }
                if(!out.boundary_point&&uncertain){out.state=PlanarPointState::Unresolved;out.dimension=-1;out.diagnostics.push_back({"PLANAR_BOUNDARY_QUERY_UNRESOLVED","boundary feature identity is not proved","point"});}
            } else if(!data.zero.empty()) {out.state=PlanarPointState::ZeroLayer;out.dimension=2;out.zero_layer=0;}
            else if(c.entire_sign!=Sign::Unresolved) {out.state=PlanarPointState::InteriorRegion;out.dimension=2;out.region=0;}
            else {
                auto sign=planar_point_sign(c,point,work);
                if(sign==Sign::Zero) {
                    for(const auto& curve:data.curves)if(projection_membership(c,curve.support.projection(),point[c.parameter])==1)
                        {out.state=PlanarPointState::InteriorCurve;out.dimension=1;out.curve=curve.id;break;}
                } else if(sign==Sign::Negative||sign==Sign::Positive) {
                    for(const auto& region:data.regions)if(region.sign==sign&&projection_membership(c,region.projection,point[c.parameter])==1)
                        {out.state=PlanarPointState::InteriorRegion;out.dimension=2;out.region=region.id;break;}
                }
                if(out.state==PlanarPointState::Unresolved)out.diagnostics.push_back({"PLANAR_POINT_UNRESOLVED","original sign or exact component membership is not proved at this precision","point"});
            }
        }catch(const Failure& e){out.diagnostics.push_back(e.diagnostic);out.state=PlanarPointState::Unresolved;out.dimension=-1;}
        out.consumption=difference(work.used,before);if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));
    }catch(const Failure& e){return failure<PlanarPointQuery>(e);}
}
Result<PlanarPartition> partition_planar(const CheckedDefinition& d,PlanarRequest r){detail::AnalysisWork work{r.budget,{}};return detail::planar_with_work(d,std::move(r),work);}
Result<PlanarPointQuery> PlanarPartition::query(const std::array<std::string,2>& point,const AnalysisBudget& budget) const {detail::AnalysisWork work{budget,{}};return detail::planar_query_with_work(*this,point,work);}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)

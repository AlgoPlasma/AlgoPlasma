// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_closed_box.hpp"
#include "cartesian_cell_detail.hpp"
#include "implicit_equivalence.hpp"
#include "single_source_material_quota.hpp"
#include "backend_failure_detail.hpp"
#include "cartesian_backend_detail.hpp"
#include "regular_cell_section.hpp"
#include <algorithm>
#include <set>
namespace algoplasma::geometry::implicit::detail {
namespace {
void validate(const CheckedDefinition& definition,const CellRequest& request) {
    if(definition.input().coordinates!=Coordinates::XYZ)fail("CELL_COORDINATES","this cell backend supports XYZ source coordinates only","cell");
    bool source=false;for(const auto& f:definition.input().functions)source|=f.id==request.source;if(!source)fail("CELL_SOURCE","source must be declared","cell");
    for(int a=0;a<3;++a)if(compare_parameters(request.lower[a],request.upper[a])>=0)fail("CELL_INTERVAL","cell requires three positive exact decimal intervals","cell");
    if(request.preferred_axis&&(*request.preferred_axis<0||*request.preferred_axis>2))fail("CELL_AXIS","preferred source axis must be 0, 1 or 2","cell");
    if(request.budget.line.maximum_degree>32||request.budget.line.maximum_coefficient_bits>4096||request.budget.line.location_relative_bits>4096)fail("CELL_LINE_LIMITS","line protections exceed supported degree/bit limits","cell");
}
bool exhausted(const std::vector<Diagnostic>& diagnostics) {
    static const std::set<std::string> guards{
        "AFFINE_KERNEL_BIT_GATE","AFFINE_LIMITS","AFFINE_LINE_LIMIT","PRODUCT_WITNESS_LIMIT","PRODUCT_WITNESS_DECIMAL","PRODUCT_WITNESS_UNRESOLVED",
        "LINE_SOURCE_ROOT_SCOPE_UNRESOLVED","LINE_ROOT_SCOPE_UNRESOLVED","ROOT_PRECISION_UNRESOLVED","LINE_ANALYSIS_PRECISION_STAGNATION",
        "LINE_CONTACT_OR_SIGN_UNRESOLVED","TRACE_ROOT_ORDER_UNRESOLVED","LINE_ROOT_ORDER_UNRESOLVED","LINE_WITNESS_UNRESOLVED"};
    for(const auto& d:diagnostics)if(d.code.find("_BUDGET")!=std::string::npos||guards.count(d.code))return true;
    return false;
}
bool capability_only(const std::vector<Diagnostic>& diagnostics) {
    static const std::set<std::string> capabilities{
        "PRODUCT_SEPARATION_UNPROVEN","PRODUCT_CONTINUITY_UNPROVEN","PRODUCT_ORIGINAL_DOMAIN","PRODUCT_ZERO_PLATFORM",
        "AFFINE_PROOF_UNSUPPORTED","AFFINE_ORIGINAL_DOMAIN","ALGEBRAIC_PROOF_UNSUPPORTED","ALGEBRAIC_ORIGINAL_DOMAIN","TRACE_ANALYSIS_PARTIAL","PRODUCT_AXIS_PARTIAL"};
    return !diagnostics.empty()&&std::all_of(diagnostics.begin(),diagnostics.end(),[&](const auto& d){return capabilities.count(d.code)!=0;});
}
StrictSelector atom(const char* key,Sign sign){return {{{SelectorOp::Atom,{key},sign,0,0}},0};}
void joint(CellContext& c,AnalysisWork& work,SingleSourceMaterialQuota* quota) {
    auto axis=c.monotone->axis;auto minimum=c.monotone->increasing?c.request.lower[axis]:c.request.upper[axis];auto maximum=c.monotone->increasing?c.request.upper[axis]:c.request.lower[axis];
    ProductRequest product;product.axes=c.axes;for(int a=0;a<2;++a){product.lower[a]=c.request.lower[c.axes[a]];product.upper[a]=c.request.upper[c.axes[a]];}
    product.planes={{{"cell_min"},c.request.source,minimum,"source minimum endpoint"},{{"cell_max"},c.request.source,maximum,"source maximum endpoint"}};product.budget=work.budget;
    charge_record(2);auto before=work.used;auto p=product_with_work(c.definition,product,work);
    if(!p){c.attempts.push_back({AreaBackend::Product,LineCompleteness::Partial,difference(work.used,before),p.diagnostics,axis});rethrow_numeric_environment_failure(p.diagnostics);fail(p.diagnostics.front().code,p.diagnostics.front().message,"cell projection");}
    c.product=std::move(*p.value);
    c.attempts.push_back({AreaBackend::Product,c.product->completeness(),difference(work.used,before),c.product->diagnostics(),axis});
    AreaBackend backend=AreaBackend::Product;
    if(c.product->completeness()==LineCompleteness::Complete)c.route=CellRoute::MonotoneProduct;
    else {
        rethrow_numeric_environment_failure(c.product->diagnostics());
        if(work.failure)fail(work.failure->code,work.failure->message,"cell projection");
        if(exhausted(c.product->diagnostics()))fail("CELL_PROJECTION_BUDGET","product attempt exhausted an active quota; no fresh backend budget is issued","cell projection");
        if(!capability_only(c.product->diagnostics()))fail("CELL_PROJECTION_FAILURE","unclassified product failure stops bounded retry conservatively","cell projection");
        AffineRequest affine;affine.axes=product.axes;affine.lower=product.lower;affine.upper=product.upper;affine.planes=product.planes;affine.budget=work.budget;
        charge_record(2);before=work.used;auto a=affine_with_work(c.definition,std::move(affine),work);
        if(!a){c.attempts.push_back({AreaBackend::Affine,LineCompleteness::Partial,difference(work.used,before),a.diagnostics,axis});rethrow_numeric_environment_failure(a.diagnostics);fail(a.diagnostics.front().code,a.diagnostics.front().message,"cell projection");}
        c.affine=std::move(*a.value);
        c.attempts.push_back({AreaBackend::Affine,c.affine->completeness(),difference(work.used,before),c.affine->diagnostics(),axis});
        if(c.affine->completeness()!=LineCompleteness::Complete) {
            rethrow_numeric_environment_failure(c.affine->diagnostics());
            if(work.failure)fail(work.failure->code,work.failure->message,"cell projection");
            if(exhausted(c.affine->diagnostics()))fail("CELL_PROJECTION_BUDGET","affine attempt exhausted an active quota","cell projection");
            if(!capability_only(c.affine->diagnostics()))fail("CELL_PROJECTION_FAILURE","unclassified affine failure stops bounded retry conservatively","cell projection");
            AlgebraicRequest algebraic;algebraic.axes=product.axes;algebraic.lower=product.lower;algebraic.upper=product.upper;algebraic.planes=product.planes;algebraic.budget=work.budget;
            charge_record(2);before=work.used;auto result=algebraic_with_work(c.definition,std::move(algebraic),work);
            if(!result){c.attempts.push_back({AreaBackend::Algebraic,LineCompleteness::Partial,difference(work.used,before),result.diagnostics,axis});rethrow_numeric_environment_failure(result.diagnostics);fail(result.diagnostics.front().code,result.diagnostics.front().message,"cell projection");}
            c.algebraic=std::move(*result.value);c.attempts.push_back({AreaBackend::Algebraic,c.algebraic->completeness(),difference(work.used,before),c.algebraic->diagnostics(),axis});
            if(c.algebraic->completeness()!=LineCompleteness::Complete){
                rethrow_numeric_environment_failure(c.algebraic->diagnostics());
                if(work.failure)fail(work.failure->code,work.failure->message,"cell projection");
                if(exhausted(c.algebraic->diagnostics()))fail("CELL_PROJECTION_BUDGET","algebraic attempt exhausted an active quota","cell projection");
                if(!capability_only(c.algebraic->diagnostics()))fail("CELL_PROJECTION_FAILURE","unclassified algebraic failure stops bounded retry conservatively","cell projection");
                fail("CELL_PROJECTION_UNSUPPORTED","bounded common-endpoint backends cannot prove this axis","cell projection");
            }
            c.affine.reset();c.route=CellRoute::MonotoneAlgebraic;backend=AreaBackend::Algebraic;
        }
        c.product.reset(); // Keep attempt history/charges, publish only the owning base.
        if(!c.algebraic){c.route=CellRoute::MonotoneAffine;backend=AreaBackend::Affine;}
    }
    std::array<StrictSelector,3> selectors{atom("cell_min",Sign::Negative),atom("cell_max",Sign::Positive),
        StrictSelector{{{SelectorOp::Atom,{"cell_min"},Sign::Negative,0,0},{SelectorOp::Atom,{"cell_max"},Sign::Positive,0,0},{SelectorOp::And,{},Sign::Negative,0,1}},2}};
    for(int set=0;set<3;++set) {
        auto result=cartesian_select(c,backend,selectors[set],work);
        if(!result){rethrow_numeric_environment_failure(result.diagnostics);fail(result.diagnostics.front().code,result.diagnostics.front().message,"cell selection");}
        cartesian_propagate_failure(work,result.value->diagnostics());
        if(result.value->completeness()!=LineCompleteness::Complete)fail("CELL_SELECTION_PARTIAL","required endpoint selection is incomplete","cell selection");
        charge_record();c.selections[set]=std::move(*result.value);
    }
    for(int set=0;set<2;++set)for(const auto& component:c.selections[set]->components()) {
        auto area=cartesian_area(c,backend,*c.selections[set],component.id,work);
        if(!area){rethrow_numeric_environment_failure(area.diagnostics);fail(area.diagnostics.front().code,area.diagnostics.front().message,"cell area");}
        auto id=c.regions.size();charge_record(2);(set==0?c.negative_map:c.positive_map).push_back(id);
        c.regions.push_back({set==0?Sign::Negative:Sign::Positive,std::move(*area.value),component.id});
    }
    auto minus=SelectionAccess::owned(*c.selections[0]),plus=SelectionAccess::owned(*c.selections[1]);
    for(const auto& component:c.selections[2]->components()) {
        std::optional<std::size_t> negative,positive;
        for(auto stratum:component.strata) {
            charge_node();auto a=minus->membership.at(stratum),b=plus->membership.at(stratum);
            if(!a||!b||(negative&&*negative!=*a)||(positive&&*positive!=*b))fail("CELL_D_SIDES","D strata do not map to exactly one component on each source side","cell");
            negative=*a;positive=*b;
        }
        if(!negative||!positive)fail("CELL_D_EMPTY","a published D component has no selected strata","cell");
        auto create=[&]{return cartesian_area(c,backend,*c.selections[2],component.id,work);};
        auto area=quota?quota->create_piece(work,create):create();
        if(!area){rethrow_numeric_environment_failure(area.diagnostics);fail(area.diagnostics.front().code,area.diagnostics.front().message,"cell root area");}
        charge_record();c.surfaces.push_back({std::move(*area.value),c.negative_map.at(*negative),c.positive_map.at(*positive),component.id});
        if(quota)quota->materialize_piece();
    }
    if(c.regions.empty())fail("CELL_COVERAGE","nonzero monotone cell must contain a strict volume region","cell");
}

std::shared_ptr<CellContext> axis_candidate(const CellContext& source,int axis) {
    auto candidate=std::make_shared<CellContext>(source.definition,source.request);
    candidate->prepared=source.prepared;
    const auto derivative=(*source.range->derivative)[axis];
    candidate->monotone=CellMonotonicity{axis,derivative,derivative.lower>0};
    int index=0;for(int a=0;a<3;++a)if(a!=axis)candidate->axes[index++]=a;
    return candidate;
}

bool ordinary_capability(const Diagnostic& reason) {
    return reason.code=="REGULAR_CELL_ONE_STRICT_CAP"||reason.code=="REGULAR_CELL_CAP_CUT"||
        reason.code=="REGULAR_CELL_CAP_RIM"||reason.code=="REGULAR_CELL_CAP_INCIDENCE"||
        reason.code=="PLANAR_NONMONOTONE_UNSUPPORTED"||reason.code=="PLANAR_PROJECTION_PARTIAL"||
        reason.code=="PLANAR_BOUNDARY_PARTIAL";
}

std::shared_ptr<CellContext> ordinary_cell(CellContext& source,AnalysisWork& work,SingleSourceMaterialQuota* quota,
    const RegularCellCapUse* grid) {
    const auto magnitude=[&](int axis){
        const auto& d=(*source.range->derivative)[axis];
        return std::max(d.lower,-d.upper);
    };
    auto order=source.axis_attempts;
    order.erase(std::remove_if(order.begin(),order.end(),[&](int a){return !(magnitude(a)>0);}),order.end());
    std::sort(order.begin(),order.end(),[&](int a,int z){
        charge_comparison();
        const bool prefer_a=source.request.preferred_axis==a,prefer_z=source.request.preferred_axis==z;
        if(prefer_a!=prefer_z)return prefer_a;
        const auto first=magnitude(a),second=magnitude(z);
        return first!=second?first>second:a<z;
    });
    std::vector<Diagnostic> unsupported;
    for(int axis:order){
        charge_node();
        auto candidate=axis_candidate(source,axis);candidate->range=source.range;
        auto proof=regular_cell_section_with_work(*candidate,work,nullptr,grid);
        for(auto& attempt:proof.attempts)if(attempt)source.attempts.push_back(std::move(*attempt));
        if(!proof.section){
            const auto& reason=proof.diagnostics.front();
            auto location=reason.location;
            if(proof.stopped_end){
                const bool upper=*proof.stopped_end==1;
                const auto& fixed=upper?source.request.upper[axis]:source.request.lower[axis];
                location+="; original "+std::string(upper?"upper":"lower")+" cap axis "+std::to_string(axis)+"="+fixed;
            }else location+="; original fiber axis "+std::to_string(axis);
            if(!work.failure&&ordinary_capability(reason)){
                charge_record();
                unsupported.push_back({reason.code,reason.message,std::move(location)});
                continue;
            }
            fail(reason.code,reason.message,std::move(location));
        }
        charge_record(5);
        candidate->ordinary=std::make_shared<const RegularCellSection>(std::move(*proof.section));
        for(std::size_t side=0;side<2;++side){
            const auto& area=candidate->ordinary->volumes[side];
            candidate->regions.push_back({side?Sign::Positive:Sign::Negative,area,area.component()});
        }
        candidate->negative_map.push_back(0);candidate->positive_map.push_back(1);
        auto surface=[&]{
            charge_record();const auto& area=candidate->ordinary->root_projection();
            candidate->surfaces.push_back({area,0,1,area.component()});
        };
        if(quota){quota->create_piece(work,surface);quota->materialize_piece();}
        else surface();
        candidate->route=CellRoute::MonotoneOrdinary;
        candidate->axis_attempts=std::move(source.axis_attempts);
        candidate->attempts=std::move(source.attempts);
        return candidate;
    }
    source.diagnostics=std::move(unsupported);
    return {};
}
}
bool backend_resource_failure(const std::vector<Diagnostic>& d){return exhausted(d);}
bool backend_capability_failure(const std::vector<Diagnostic>& d){return capability_only(d);}
Result<CellPartition> cell_with_regular_caps(const CheckedDefinition& definition,CellRequest request,AnalysisWork& work,
    SingleSourceMaterialQuota* quota,const RegularCellCapUse* grid) {
    try {
        validate(definition,request);auto before=work.used;AnalysisScope scope(work);auto context=std::make_shared<CellContext>(CellContext{definition,std::move(request)});auto out=std::make_shared<CellData>();out->context=context;
        try {
            // Section geometry may use the sign-equivalent carrier. Range,
            // axis monotonicity and public gradients always describe F.
            charge_node();auto prepared=prepare(field_owner(definition));if(!prepared){rethrow_numeric_environment_failure(prepared.diagnostics);fail(prepared.diagnostics.front().code,prepared.diagnostics.front().message,"cell prepare");}context->prepared=std::move(*prepared.value);
            context->range=partition_cell_range(*context->prepared,context->request);const auto& range=*context->range;
            if(range.domain!=Domain::Valid)fail("CELL_ORIGINAL_DOMAIN","cannot prove original validity on entire closed cell","cell");
            if(range.sign==Sign::Negative||range.sign==Sign::Positive) {context->route=CellRoute::Pure;charge_record();context->regions.push_back({range.sign,{},{}});}
            else {
                if(range.sign==Sign::Zero)fail("CELL_ZERO_LAYER_UNSUPPORTED","whole-cell zero has no strict volume partition in this slice","cell");
                if(range.smoothness!=Smoothness::Smooth||!range.derivative)fail("CELL_SMOOTHNESS","ordinary cell requires full closed-domain smooth derivative evidence","cell");
                std::vector<int> order;if(context->request.preferred_axis)order.push_back(*context->request.preferred_axis);for(int a=0;a<3;++a)if(std::find(order.begin(),order.end(),a)==order.end())order.push_back(a);
                bool strict=false,accepted=false;
                for(int axis:order) {
                    charge_node();charge_record();context->axis_attempts.push_back(axis);auto derivative=(*range.derivative)[axis];
                    if(!(derivative.lower>0||derivative.upper<0))continue;
                    strict=true;
                    // Each direction owns a complete isolated candidate. Only a
                    // successful candidate is published; parent work never resets.
                    auto candidate=axis_candidate(*context,axis);
                    std::optional<Diagnostic> error;
                    try {joint(*candidate,work,quota);}catch(const Failure& e){error=e.diagnostic;}
                    for(auto& attempt:candidate->attempts)context->attempts.push_back(std::move(attempt));
                    candidate->attempts.clear();
                    if(error) {
                        if(work.failure||error->code!="CELL_PROJECTION_UNSUPPORTED")fail(error->code,error->message,error->location);
                        continue;
                    }
                    candidate->range=std::move(context->range);candidate->axis_attempts=std::move(context->axis_attempts);candidate->attempts=std::move(context->attempts);
                    context=std::move(candidate);out->context=context;accepted=true;break;
                }
                if(!strict)fail("CELL_MONOTONICITY","no original source partial is strictly signed on the closed cell","cell");
                if(!accepted){
                    auto candidate=ordinary_cell(*context,work,quota,grid);
                    if(!candidate)fail("CELL_PROJECTION_UNSUPPORTED","all certified axes retain unsupported common endpoint partitions","cell");
                    context=std::move(candidate);out->context=context;
                }
            }
            for(std::size_t i=0;i<context->regions.size();++i){charge_record();const auto& region=context->regions[i];out->regions.push_back({i,region.sign,region.component,CellAccess::volume(context,i)});}
            for(std::size_t i=0;i<context->surfaces.size();++i){charge_record();const auto& surface=context->surfaces[i];out->surfaces.push_back({i,surface.negative,surface.positive,surface.component,CellAccess::surface(context,i)});}
            if(work.failure)fail(work.failure->code,work.failure->message,"cell");
            context->completeness=LineCompleteness::Complete;
        }catch(const Failure& e){context->diagnostics.insert(context->diagnostics.begin(),e.diagnostic);context->completeness=LineCompleteness::Partial;}
        out->used=difference(work.used,before);return success(CellAccess::cell(std::move(out)));
    }catch(const Failure& e){return failure<CellPartition>(e);}
}
Result<CellPartition> cell_with_work(const CheckedDefinition& definition,CellRequest request,AnalysisWork& work,SingleSourceMaterialQuota* quota) {
    return cell_with_regular_caps(definition,std::move(request),work,quota,nullptr);
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
LineCompleteness CellPartition::completeness()const noexcept{return data_->context->completeness;}
const CellRequest& CellPartition::request()const noexcept{return data_->context->request;}
CellRoute CellPartition::route()const noexcept{return data_->context->route;}
const std::optional<FunctionRange>& CellPartition::source_range()const noexcept{return data_->context->range;}
const std::optional<CellMonotonicity>& CellPartition::monotonicity()const noexcept{return data_->context->monotone;}
const std::array<int,2>& CellPartition::projection_axes()const noexcept{return data_->context->axes;}
const std::vector<int>& CellPartition::axis_attempts()const noexcept{return data_->context->axis_attempts;}
const std::vector<CellRegion>& CellPartition::regions()const noexcept{return data_->regions;}
const std::vector<CellRootSurface>& CellPartition::root_surfaces()const noexcept{return data_->surfaces;}
const std::optional<ProductPartition>& CellPartition::product_partition()const noexcept{return data_->context->product;}
const std::optional<AffinePartition>& CellPartition::affine_partition()const noexcept{return data_->context->affine;}
const std::optional<AlgebraicPartition>& CellPartition::algebraic_partition()const noexcept{return data_->context->algebraic;}
const std::optional<StratifiedSelection>& CellPartition::negative_selection()const noexcept{return data_->context->selections[0];}
const std::optional<StratifiedSelection>& CellPartition::positive_selection()const noexcept{return data_->context->selections[1];}
const std::optional<StratifiedSelection>& CellPartition::root_selection()const noexcept{return data_->context->selections[2];}
const std::vector<std::size_t>& CellPartition::negative_region_map()const noexcept{return data_->context->negative_map;}
const std::vector<std::size_t>& CellPartition::positive_region_map()const noexcept{return data_->context->positive_map;}
const std::vector<CellBackendAttempt>& CellPartition::backend_attempts()const noexcept{return data_->context->attempts;}
const AnalysisConsumption& CellPartition::consumption()const noexcept{return data_->used;}
const std::vector<Diagnostic>& CellPartition::diagnostics()const noexcept{return data_->context->diagnostics;}
Result<CellPartition> partition_cartesian_cell(const CheckedDefinition& d,CellRequest r){detail::AnalysisWork work{r.budget,{}};return detail::cell_with_work(d,std::move(r),work);}
Result<CellPointQuery> CellPartition::query(const std::array<std::string,3>& p,const AnalysisBudget& b)const{detail::AnalysisWork work{b,{}};return detail::cell_query_with_work(*data_->context,p,work);}
} // namespace algoplasma::geometry::implicit

// 2026-12-26 18:43 +0800 | Kunpeng Zhong | edit (Codex-assisted)

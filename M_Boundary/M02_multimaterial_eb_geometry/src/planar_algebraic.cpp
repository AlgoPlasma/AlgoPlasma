// SPDX-License-Identifier: GPL-3.0-only
#include "planar_algebraic_detail.hpp"
#include "planar_algebraic_rectangles.hpp"
#include "planar_algebraic_box.hpp"
#include "analysis_batch.hpp"
#include <algorithm>
#include <limits>
#include <set>
namespace algoplasma::geometry::implicit::detail {
namespace {
enum class PlaneBuild { ProofOnly, Native, Section, DeferredSection };
void validate_box(const AlgebraicRequest& request){
    for(int a=0;a<2;++a)if(original_rational(request.lower[a],request.maximum_input_bits)>=original_rational(request.upper[a],request.maximum_input_bits))
        fail("ALGEBRAIC_RECTANGLE","closed rectangle must have positive exact lengths","algebraic");
}
// Both a complete serial build and a split build retain the first diagnostic
// and charge each stage to the same partition exactly once.
template<class Operation>
void run_algebraic_stage(AlgebraicData& out,AnalysisWork& work,Operation operation){
    const auto before=work.used;
    AnalysisScope scope(work);
    try{operation();}
    catch(const Failure& e){out.diagnostics.push_back(e.diagnostic);}
    catch(const std::exception& e){out.diagnostics.push_back({"ALGEBRAIC_NATIVE_EXCEPTION",e.what(),"algebraic native"});}
    if(work.failure){out.completeness=LineCompleteness::Partial;out.diagnostics.push_back(*work.failure);}
    add_consumption(out.used.work,difference(work.used,before));
}
Result<std::shared_ptr<AlgebraicData>> algebraic_data_with_work(const CheckedDefinition& definition,AlgebraicRequest request,
    PlaneBuild mode,AnalysisWork& work){
    try {
        if(request.planes.empty()||request.planes.size()>8)fail("ALGEBRAIC_PLANE_COUNT","requires 1..8 original plane roles","algebraic");
        if(request.maximum_input_bits>4096||request.maximum_coefficient_bits>4096||request.maximum_derived_bits>8192||request.maximum_degree>32||request.maximum_terms>4096)
            fail("ALGEBRAIC_LIMITS","request exceeds bounded exact-adapter capability","algebraic");
        if(request.axes[0]<0||request.axes[0]>2||request.axes[1]<0||request.axes[1]>2||request.axes[0]==request.axes[1])fail("ALGEBRAIC_AXES","requires two distinct Cartesian axes","algebraic");
        validate_box(request);
        std::set<TraceKey> unique;for(const auto& p:request.planes){
            if(p.key.value.empty()||!unique.insert(p.key).second)fail("ALGEBRAIC_TRACE_KEY","plane roles require unique nonempty trace keys","algebraic");
            PlanarRequest validate;validate.source=p.source;validate.axes=request.axes;validate.fixed=p.fixed;validate.lower=request.lower;validate.upper=request.upper;validate_planar(definition,validate);
        }
        auto out=std::make_shared<AlgebraicData>(definition);out->request=std::move(request);
        run_algebraic_stage(*out,work,[&]{
            if(out->request.planes.size()>out->request.maximum_planes)
                fail("ALGEBRAIC_TRACE_BUDGET","plane count exceeds requested limit","algebraic");
            std::map<std::string,std::size_t> cache;std::set<std::string> degree_keys;std::size_t degrees=0;
            auto degree=[&](const AlgebraicPolynomial& polynomial){unsigned d=0;for(const auto& t:polynomial.terms)d=std::max(d,t.u+t.v);if(!d)return;
                auto key=algebraic_polynomial_key(polynomial);if(!degree_keys.count(key)){
                    if(d>out->request.maximum_degree_sum||degrees>out->request.maximum_degree_sum-d){
                        fail("ALGEBRAIC_DEGREE_SUM_BUDGET","unique original numerator/denominator degree sum exceeds limit","algebraic");}
                    degrees+=d;charge_record();degree_keys.insert(key);}};
            for(const auto& plane:out->request.planes){charge_line_analysis();auto key=std::to_string(plane.source.value.size())+":"+plane.source.value+":"+text(original_rational(plane.fixed,out->request.maximum_input_bits));
                std::size_t analysis;auto found=cache.find(key);
                if(found!=cache.end()){analysis=found->second;record_cache_hit(work);++out->used.plane_cache_hits;}
                else {auto proof=prove_algebraic(definition,out->request,plane);degree(proof.numerator);degree(proof.denominator);for(const auto& q:proof.original_denominators)degree(q);
                    analysis=out->analyses.size();charge_record(2);out->analyses.push_back(std::move(proof));cache.emplace(std::move(key),analysis);++out->used.plane_analyses;}
                charge_record();out->planes.push_back({plane,analysis});if(out->analyses[analysis].numerator.terms.empty()){charge_record();out->zero.push_back({plane.key,2});}}
            if(mode==PlaneBuild::ProofOnly)return;
            if(mode==PlaneBuild::Native||!certify_strict_box(*out,work)){
                if(mode==PlaneBuild::DeferredSection)return;
                algebraic_native_build(*out);
            }
            out->completeness=LineCompleteness::Complete;
        });
        return success(std::move(out));
    }catch(const Failure& e){return failure<std::shared_ptr<AlgebraicData>>(e);}
}
void account_local_proofs(const AlgebraicData& proof){
    const auto charge_text=[](const std::string& s){charge_record(s.size()+1);};
    const auto polynomial=[&](const AlgebraicPolynomial& p){
        charge_record(2*p.terms.size());for(const auto& term:p.terms)charge_text(term.coefficient);
    };
    charge_record(proof.request.planes.size()+proof.planes.size()+proof.analyses.size()+proof.zero.size()+8);
    for(const auto& a:proof.analyses){
        charge_text(a.source.value);charge_text(a.fixed);charge_text(a.evidence);
        polynomial(a.numerator);polynomial(a.denominator);
        for(const auto& condition:a.original_denominators)polynomial(condition);
    }
    for(const auto& role:proof.planes){
        for(int copy=0;copy<2;++copy){
            charge_text(role.spec.key.value);charge_text(role.spec.source.value);charge_text(role.spec.fixed);
        }
    }
    for(const auto& layer:proof.zero)charge_text(layer.trace.value);
}
void validate_knots(const std::vector<std::string>& knots,const AlgebraicRequest& input,unsigned axis){
    if(knots.size()<2)fail("ALGEBRAIC_PROFILE_KNOTS","the covered physical interval needs at least two knots","algebraic rectangles");
    auto previous=original_rational(knots.front(),input.maximum_input_bits);
    charge_comparison();
    if(previous!=original_rational(input.lower[axis],input.maximum_input_bits))
        fail("ALGEBRAIC_PROFILE_KNOTS","the first physical knot must match the original lower boundary","algebraic rectangles");
    for(std::size_t i=1;i<knots.size();++i){
        auto current=original_rational(knots[i],input.maximum_input_bits);
        charge_comparison();
        if(current<=previous)fail("ALGEBRAIC_PROFILE_KNOTS","physical knots must strictly increase",knots[i]);
        if(i+1<knots.size())charge_line_analysis();
        previous=std::move(current);
    }
    charge_comparison();
    if(previous!=original_rational(input.upper[axis],input.maximum_input_bits))
        fail("ALGEBRAIC_PROFILE_KNOTS","the last physical knot must match the original upper boundary","algebraic rectangles");
}
} // namespace
Result<AlgebraicPartition> algebraic_with_work(const CheckedDefinition& definition,AlgebraicRequest request,AnalysisWork& work){
    auto data=algebraic_data_with_work(definition,std::move(request),PlaneBuild::Native,work);
    if(!data)return {std::nullopt,std::move(data.diagnostics)};
    return success(AlgebraicAccess::algebraic(std::move(*data.value)));
}
Result<AlgebraicPartition> algebraic_section_with_work(const CheckedDefinition& definition,AlgebraicRequest request,AnalysisWork& work){
    auto data=algebraic_data_with_work(definition,std::move(request),PlaneBuild::Section,work);
    if(!data)return {std::nullopt,std::move(data.diagnostics)};
    return success(AlgebraicAccess::algebraic(std::move(*data.value)));
}
Result<SectionPlaneProof::First> SectionPlaneProof::first(const CheckedDefinition& definition,
        AlgebraicRequest request,AnalysisWork& work){
    source_.reset();
    auto result=algebraic_data_with_work(definition,std::move(request),PlaneBuild::ProofOnly,work);
    if(!result)return {std::nullopt,std::move(result.diagnostics)};
    auto data=std::move(*result.value);
    if(data->diagnostics.empty()){
        cost_=data->used.work;
        run_algebraic_stage(*data,work,[&]{
            if(certify_strict_box(*data,work))data->completeness=LineCompleteness::Complete;
        });
    }
    const auto prepared=work.used;
    auto partition=finish_section_box(std::move(data),work);
    if(partition.completeness()==LineCompleteness::Complete)
        source_=AlgebraicAccess::owned(partition);
    return success(First{std::move(partition),prepared});
}
namespace {
bool same_plane(const AlgebraicData& source,const CheckedDefinition& d,const AlgebraicRequest& r){
    // Only XYZ admits the same trace binding on every positive rectangle.
    // Cylindrical binding additionally depends on the local radial interval.
    const auto& q=source.request;
    if(&SupportAccess::definition(source.definition)!=&SupportAccess::definition(d)||
       d.input().coordinates!=Coordinates::XYZ||q.axes!=r.axes||q.planes.size()!=r.planes.size()||
       q.maximum_planes!=r.maximum_planes||q.maximum_degree!=r.maximum_degree||
       q.maximum_terms!=r.maximum_terms||q.maximum_degree_sum!=r.maximum_degree_sum||
       q.maximum_input_bits!=r.maximum_input_bits||q.maximum_coefficient_bits!=r.maximum_coefficient_bits||
       q.maximum_derived_bits!=r.maximum_derived_bits)return false;
    for(std::size_t i=0;i<r.planes.size();++i){
        const auto& a=q.planes[i];const auto& b=r.planes[i];
        if(!(a.key==b.key)||!(a.source==b.source)||a.fixed!=b.fixed||a.role!=b.role)return false;
    }
    return true;
}
bool can_accept_proof(const AnalysisWork& work,const AnalysisConsumption& cost){
    // If the complete proof will not fit, run the original operations to
    // preserve the exact point of refusal, even with competing limits.
    return !work.shared&&!work.failure&&!cost.location_calls&&!cost.refinement_steps&&
        !cost.cache_hits&&!cost.evaluations&&
        remaining_resource(work,AnalysisResource::Nodes)>=cost.nodes&&
        remaining_resource(work,AnalysisResource::Comparisons)>=cost.comparisons&&
        remaining_resource(work,AnalysisResource::Records)>=cost.records&&
        remaining_resource(work,AnalysisResource::Traces)>=cost.line_analyses;
}
}
Result<std::shared_ptr<AlgebraicData>> SectionPlaneProof::prepare(const CheckedDefinition& definition,
        AlgebraicRequest request,AnalysisWork& work)const{
    if(!source_||!same_plane(*source_,definition,request)||!can_accept_proof(work,cost_))
        return algebraic_data_with_work(definition,std::move(request),PlaneBuild::DeferredSection,work);
    try{
        validate_box(request);
        auto out=std::make_shared<AlgebraicData>(definition);
        out->request=std::move(request);
        run_algebraic_stage(*out,work,[&]{
            // Each partition accepts the entire logical derivation. Its
            // construction budget is independent of arithmetic reuse.
            charge_analysis_batch(work,cost_.nodes,cost_.comparisons);
            charge_record(cost_.records);
            for(std::size_t i=0;i<cost_.line_analyses;++i)charge_line_analysis();
            out->planes=source_->planes;
            out->analyses=source_->analyses;
            out->zero=source_->zero;
            out->used.plane_analyses=source_->used.plane_analyses;
            // Never copy signs, events, native results or domain decisions.
            if(certify_strict_box(*out,work))out->completeness=LineCompleteness::Complete;
        });
        return success(std::move(out));
    }catch(const Failure& e){return failure<std::shared_ptr<AlgebraicData>>(e);}
}
AlgebraicPartition finish_section_box(std::shared_ptr<AlgebraicData> data,AnalysisWork& work){
    if(data->completeness!=LineCompleteness::Complete&&data->diagnostics.empty()){
        run_algebraic_stage(*data,work,[&]{
            algebraic_native_build(*data);
            data->completeness=LineCompleteness::Complete;
        });
    }
    return AlgebraicAccess::algebraic(std::move(data));
}
Result<AlgebraicRectangles> algebraic_rectangles_with_work(const CheckedDefinition& definition,AlgebraicRequest request,
    const std::vector<std::string>& first_knots,const std::vector<std::string>* second_knots,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(first_knots.size()<2||(second_knots&&second_knots->size()<2))
            fail("ALGEBRAIC_PROFILE_KNOTS","each covered physical interval needs at least two knots","algebraic rectangles");
        const auto source=algebraic_data_with_work(definition,std::move(request),PlaneBuild::ProofOnly,work);
        if(!source)return {std::nullopt,source.diagnostics};
        const auto& proof=**source.value;
        if(!proof.diagnostics.empty())return {std::nullopt,proof.diagnostics};
        const auto& input=proof.request;
        validate_knots(first_knots,input,0);
        if(second_knots)validate_knots(*second_knots,input,1);
        AlgebraicRectangles result;
        result.shape={first_knots.size()-1,second_knots?second_knots->size()-1:1};
        result.original_plane_analyses=proof.used.plane_analyses;
        if(result.shape[0]>(std::numeric_limits<std::size_t>::max()-1)/result.shape[1])
            fail("ALGEBRAIC_RECTANGLE_COUNT","physical rectangle count exceeds addressable storage","algebraic rectangles");
        const auto count=result.shape[0]*result.shape[1];
        charge_record(count+1);result.partitions.reserve(count);
        for(std::size_t i=0;i<result.shape[0];++i)for(std::size_t j=0;j<result.shape[1];++j){
            charge_node();const auto before=work.used;
            const auto& lo=second_knots?(*second_knots)[j]:input.lower[1];
            const auto& hi=second_knots?(*second_knots)[j+1]:input.upper[1];
            account_local_proofs(proof);
            charge_record(first_knots[i].size()+first_knots[i+1].size()+lo.size()+hi.size()+6);
            auto local=std::make_shared<AlgebraicData>(definition);
            local->request=input;
            local->request.lower={first_knots[i],lo};local->request.upper={first_knots[i+1],hi};
            local->planes=proof.planes;local->analyses=proof.analyses;local->zero=proof.zero;
            algebraic_native_build(*local);
            if(work.failure)return {std::nullopt,{*work.failure}};
            local->completeness=LineCompleteness::Complete;local->used.work=difference(work.used,before);
            result.partitions.push_back(AlgebraicAccess::algebraic(std::move(local)));
        }
        return success(std::move(result));
    }catch(const Failure& e){return failure<AlgebraicRectangles>(e);}
    catch(const std::exception& e){return {std::nullopt,{{"ALGEBRAIC_NATIVE_EXCEPTION",e.what(),"algebraic rectangles"}}};}
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
LineCompleteness AlgebraicPartition::completeness()const noexcept{return data_->completeness;}
const AlgebraicRequest& AlgebraicPartition::request()const noexcept{return data_->request;}
const std::vector<AlgebraicPlaneEntry>& AlgebraicPartition::planes()const noexcept{return data_->planes;}
const std::vector<AlgebraicAnalysis>& AlgebraicPartition::analyses()const noexcept{return data_->analyses;}
const std::vector<StratifiedCell>& AlgebraicPartition::strata()const noexcept{return data_->strata;}
const std::vector<AlgebraicCellSupport>& AlgebraicPartition::supports()const noexcept{return data_->supports;}
const std::vector<AlgebraicEvent>& AlgebraicPartition::events()const noexcept{return data_->events;}
const std::vector<AlgebraicZeroLayer>& AlgebraicPartition::zero_layers()const noexcept{return data_->zero;}
const AlgebraicConsumption& AlgebraicPartition::consumption()const noexcept{return data_->used;}
const std::vector<Diagnostic>& AlgebraicPartition::diagnostics()const noexcept{return data_->diagnostics;}
Result<AlgebraicPartition> partition_algebraic(const CheckedDefinition& d,AlgebraicRequest r){detail::AnalysisWork work{r.budget,{}};return detail::algebraic_with_work(d,std::move(r),work);}
Result<AlgebraicPointQuery> AlgebraicPartition::query(const std::array<std::string,2>& p,const AnalysisBudget& b)const{
    try{detail::AnalysisWork work{b,{}};detail::AnalysisScope scope(work);
        for(const auto& token:p)detail::affine_coordinate(token,data_->request.maximum_derived_bits);
        return detail::success(detail::algebraic_query(*data_,p,work));}
    catch(const detail::Failure& e){return detail::failure<AlgebraicPointQuery>(e);}
    catch(const std::exception& e){return {std::nullopt,{{"ALGEBRAIC_NATIVE_EXCEPTION",e.what(),"algebraic query"}}};}
}
Result<AlgebraicPosition> AlgebraicPartition::locate_point(std::size_t id,const std::string& width,const AnalysisBudget& b)const{
    try{detail::AnalysisWork work{b,{}};detail::AnalysisScope scope(work);
        if(id>=data_->strata.size()||data_->strata[id].dimension!=0)detail::fail("ALGEBRAIC_POINT","invalid point stratum","algebraic locate");
        if(detail::affine_coordinate(width,data_->request.maximum_derived_bits)<=0)detail::fail("ALGEBRAIC_WIDTH","width must be positive","algebraic locate");
        return detail::success(detail::algebraic_locate(*data_,id,std::nullopt,width,work));}
    catch(const detail::Failure& e){return detail::failure<AlgebraicPosition>(e);}
    catch(const std::exception& e){return {std::nullopt,{{"ALGEBRAIC_NATIVE_EXCEPTION",e.what(),"algebraic locate"}}};}
}
Result<AlgebraicPosition> AlgebraicPartition::locate_arc(std::size_t id,const std::string& parameter,const std::string& width,const AnalysisBudget& b)const{
    try{detail::AnalysisWork work{b,{}};detail::AnalysisScope scope(work);
        if(id>=data_->strata.size()||data_->strata[id].dimension!=1)detail::fail("ALGEBRAIC_ARC","invalid arc stratum","algebraic locate");
        detail::affine_coordinate(parameter,data_->request.maximum_derived_bits);
        if(detail::affine_coordinate(width,data_->request.maximum_derived_bits)<=0)detail::fail("ALGEBRAIC_WIDTH","width must be positive","algebraic locate");
        return detail::success(detail::algebraic_locate(*data_,id,parameter,width,work));}
    catch(const detail::Failure& e){return detail::failure<AlgebraicPosition>(e);}
    catch(const std::exception& e){return {std::nullopt,{{"ALGEBRAIC_NATIVE_EXCEPTION",e.what(),"algebraic locate"}}};}
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_root_proof.hpp"
#include "finite_geometry_detail.hpp"
#include <algorithm>
#include <limits>
#include <variant>
#include "backend_failure_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct ProofBuilder {
    OrderedRootProofContext* context;
    const MaterialTopologyRequest& request;
    AnalysisWork& work;
    std::optional<int> preferred_axis;
    std::function<void()> reserve;
    geometry_internal::Ledger ledger;
    ProofBuilder(OrderedRootProofContext& c,const MaterialTopologyRequest& r,AnalysisWork& w,std::optional<int> p,const std::function<void()>& f):context(&c),request(r),work(w),preferred_axis(p),reserve(f),ledger(w){ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();}
    geometry_internal::Work& w(){return ledger.w;}
    void reserve_piece(){reserve();}
};
namespace {
using geometry_internal::Q;
Sign signed_side(int sign){return sign<0?Sign::Negative:Sign::Positive;}
template<class T>T require(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){const auto& e=result.diagnostics.at(0);fail(e.code,e.message,e.location);}
    return std::move(*result.value);
}
AlgebraicPartition plane_proof(ProofBuilder& b,const std::string& height){
    const auto& c=*b.context;
    auto result=root_plane_proof(c,b.work,c.axis,{&c.sources[0].id,&c.sources[1].id},2,height);
    support_internal::require(result.completeness()==LineCompleteness::Complete,"ORDERED_PLANE_UNRESOLVED","complete original rational algebraic plane proof required");
    return result;
}
void actual_rule_witnesses(ProofBuilder& b,std::vector<Diagnostic>& diagnostics){
    auto& c=*b.context;auto& w=b.w();
    for(unsigned index=0;index<27;++index){
        unsigned digits=index;geometry_internal::P3 p;
        for(unsigned axis=0;axis<3;++axis){auto lo=geometry_internal::decimal_number(c.lower[axis],w),hi=geometry_internal::decimal_number(c.upper[axis],w);auto numerator=digits%3+1;digits/=3;p[axis]=w.add(lo,w.mul(w.div(w.add(hi,-lo),Q(4)),Q(numerator)));}
        std::vector<SourceEvidence> evidence;w.record(2);bool strict=true;
        for(const auto& source:c.sources){auto q=require(finite_internal::original_point_with_work(c.definition,source.id,p,b.work));if(!q.exact_value||q.domain!=Domain::Valid){strict=false;break;}auto value=w.derived(*q.exact_value);if(value==0){strict=false;break;}evidence.push_back({source.id,value<0?Sign::Negative:Sign::Positive,Domain::Valid,{}});}
        if(!strict)continue;
        auto original=require(interpret_with_work(c.definition,evidence,b.work));
        if(original.complete&&original.query.state==MaterialState::RuleOverlap){
            w.record(original.query.diagnostics.size());diagnostics=std::move(original.query.diagnostics);
            fail("TOPOLOGY_MATERIAL_RULE_OVERLAP","actual original rational physical point confirms multiple material rules: "+w.text(p[0])+","+w.text(p[1])+","+w.text(p[2]),"ordered material rules");
        }
    }
}
std::array<Sign,2> full_signs(const AlgebraicPartition& p,ProofBuilder& b){
    return {ordered_plane_sign(p,0,b.w()),ordered_plane_sign(p,1,b.w())};
}
}
AlgebraicPartition root_plane_proof(const OrderedRootProofContext& c,AnalysisWork& work,int axis,const std::array<const SourceId*,2>& sources,std::size_t count,const std::string& height){
    if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
    support_internal::require(axis>=0&&axis<3&&(count==1||count==2)&&sources[0]&&(count==1||sources[1]),"ORDERED_PLANE_SCOPE","actual original source and physical plane required");
    geometry_internal::Ledger ledger(work);ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
    AlgebraicRequest request;request.budget=work.budget;
    unsigned k=0;for(int a=0;a<3;++a)if(a!=axis){request.axes[k]=a;request.lower[k]=c.lower[a];request.upper[k++]=c.upper[a];}
    for(std::size_t s=0;s<count;++s){ledger.w.record(8);request.planes.push_back({{"ordered-source-"+std::to_string(s)},*sources[s],height,count==2?"original ordered-root separator":"original ordered-root axis endpoint"});}
    auto result=require(algebraic_with_work(c.definition,std::move(request),work));
    rethrow_numeric_environment_failure(result.diagnostics());
    if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
    return result;
}
Sign ordered_plane_sign(const AlgebraicPartition& p,std::size_t source,geometry_internal::Work& w){
    Sign sign=Sign::Unresolved;bool first=true,uniform=true;
    for(const auto& cell:p.strata()){
        w.node();auto found=std::find_if(cell.signs.begin(),cell.signs.end(),[&](const TraceSign& v){return v.trace==p.planes().at(source).spec.key;});
        support_internal::require(found!=cell.signs.end(),"ORDERED_SOURCE_SIGN","original joint stratum must retain every source sign");
        if(first){sign=found->sign;first=false;}else uniform&=sign==found->sign;
    }
    return first||!uniform?Sign::Unresolved:sign;
}
namespace {
bool endpoint_sign(ProofBuilder& b,const SourceId& source,int axis,const std::string& height,const FunctionRange& range,Sign wanted){
    rethrow_numeric_environment_failure(range.diagnostics);
    if(geometry_internal::stopped(b.work))fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);
    if(range.domain==Domain::Invalid)fail("ORDERED_ORIGINAL_DOMAIN","original source is invalid on the physical endpoint","ordered grid");
    if(range.domain!=Domain::Valid)return false;
    if(range.value&&(wanted==Sign::Negative?range.value->upper<0:range.value->lower>0))return true;
    // An interval that includes zero is inconclusive. Before the later center
    // gate, supplement only this one original source on this one actual plane.
    auto exact=root_plane_proof(*b.context,b.work,axis,{&source,nullptr},1,height);
    if(exact.completeness()!=LineCompleteness::Complete){
        const auto& diagnostics=exact.diagnostics();
        const bool original_domain=std::any_of(diagnostics.begin(),diagnostics.end(),[](const auto& e){return e.code=="ALGEBRAIC_ORIGINAL_DOMAIN";});
        if(original_domain||backend_resource_failure(diagnostics)||!backend_capability_failure(diagnostics)){
            if(!diagnostics.empty()){const auto& e=diagnostics.front();fail(e.code,e.message,e.location);}
            fail("ORDERED_PLANE_UNRESOLVED","endpoint proof failed without a classified capability cause","ordered grid");
        }
        return false;
    }
    return ordered_plane_sign(exact,0,b.w())==wanted;
}
std::optional<int> proof_common_axis(ProofBuilder& b,const std::array<std::size_t,3>& shape,
    bool unsplit,int excluded=-1){
    auto actual=require(rule_sources_with_work(b.context->definition,b.work));support_internal::require(actual.complete&&actual.sources.size()==2,"ORDERED_SOURCE_COUNT_UNSUPPORTED","two actual original rule sources required");
    auto prepared=require(prepare(b.context->definition));std::vector<FunctionRange> ranges;
    for(const auto& source:actual.sources){if(geometry_internal::stopped(b.work))fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);b.w().record();ranges.push_back(cell_range(prepared,source,b.context->lower,b.context->upper));rethrow_numeric_environment_failure(ranges.back().diagnostics);if(geometry_internal::stopped(b.work))fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);support_internal::require(ranges.back().domain==Domain::Valid,"ORDERED_ORIGINAL_DOMAIN","original source must be valid on the complete closed physical cell");}
    // Finish the complete old interval search first. An earlier inconclusive
    // axis must not add Native work when a later axis already has a fast proof.
    for(bool exact:{false,true})for(int axis=0;axis<3;++axis){if(axis==excluded||(unsplit&&shape[axis]!=1))continue;bool proved=true;
        for(std::size_t s=0;s<actual.sources.size()&&proved;++s){const auto& r=ranges[s];if(r.domain!=Domain::Valid||r.smoothness!=Smoothness::Smooth||!r.derivative){proved=false;break;}const auto& d=r.derivative->at(axis);if(!(d.lower>0||d.upper<0)){proved=false;break;}
            auto lower=b.context->lower,upper=b.context->upper;upper[axis]=lower[axis];auto lo=cell_range(prepared,actual.sources[s],lower,upper);rethrow_numeric_environment_failure(lo.diagnostics);if(geometry_internal::stopped(b.work))fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);lower=b.context->lower;upper=b.context->upper;lower[axis]=upper[axis];auto hi=cell_range(prepared,actual.sources[s],lower,upper);rethrow_numeric_environment_failure(hi.diagnostics);if(geometry_internal::stopped(b.work))fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);
            const bool increasing=d.lower>0;
            if(!exact)proved=lo.domain==Domain::Valid&&hi.domain==Domain::Valid&&lo.value&&hi.value&&(increasing?(lo.value->upper<0&&hi.value->lower>0):(lo.value->lower>0&&hi.value->upper<0));
            else proved=endpoint_sign(b,actual.sources[s],axis,b.context->lower[axis],lo,increasing?Sign::Negative:Sign::Positive)&&endpoint_sign(b,actual.sources[s],axis,b.context->upper[axis],hi,increasing?Sign::Positive:Sign::Negative);
        }
        if(proved)return axis;
    }
    return std::nullopt;
}

using RootBrackets=std::array<std::array<Q,2>,2>;
enum class ProjectionMiss {Center,Endpoint};
using ProjectionResult=std::variant<RootBrackets,ProjectionMiss>;
ProjectionResult root_brackets(ProofBuilder& b,std::vector<Diagnostic>& diagnostics){
    auto& c=*b.context;auto& w=b.w();
    // Center-fiber roots only propose a rational separator search bracket.
    // Every accepted ordering is subsequently proved over the whole projection.
    std::array<std::string,2> center;
    for(unsigned a=0;a<2;++a){auto q=w.div(w.add(geometry_internal::decimal_number(c.lower[c.axes[a]],w),geometry_internal::decimal_number(c.upper[c.axes[a]],w)),Q(2));auto text=finite_internal::exact_decimal(q,w);support_internal::require(text.has_value(),"ORDERED_CENTER_UNRESOLVED","bounded exact decimal center is required for the original root locator");center[a]=std::move(*text);}
    RootBrackets roots;
    for(unsigned s=0;s<2;++s){
        auto at=require(cell_locate_with_work(c.sources[s].root,center,"1e-24",b.work));
        rethrow_numeric_environment_failure(at.diagnostics);
        if(b.work.failure){
            const auto& e=*b.work.failure;
            fail(e.code,e.message,e.location);
        }
        if(!at.diagnostics.empty()){
            const auto& e=at.diagnostics.front();
            fail(e.code,e.message,e.location);
        }
        if(at.state==CellRootState::OutsideTrim||at.state==CellRootState::BoundaryParameter)
            return ProjectionMiss::Center;
        support_internal::require(at.state==CellRootState::InteriorRoot&&at.location&&at.location->target_reached,
            "ORDERED_PROPOSAL_UNRESOLVED","original center root brackets are required only to propose a separator");
        roots[s]={w.derived(at.location->lower),w.derived(at.location->upper)};
    }
    if(roots[0][1]<roots[1][0])c.height_order={0,1};
    else if(roots[1][1]<roots[0][0])c.height_order={1,0};
    else{actual_rule_witnesses(b,diagnostics);fail("ORDERED_SEPARATION_UNRESOLVED","center roots are not strictly separated; no root-order certificate","ordered roots");}
    // A necessary center-root separation check may safely reject this slice
    // before constructing unnecessary joint planes for coincident carriers.
    // It is never sufficient acceptance: both complete endpoint planes and
    // the whole-projection separator certificate below remain mandatory.
    // A complete all-strata proof includes rectangle edges and corners. It
    // certifies strict interior root existence on every fiber, not a sample.
    auto low=plane_proof(b,c.lower[c.axis]);auto high=plane_proof(b,c.upper[c.axis]);
    auto low_sign=full_signs(low,b),high_sign=full_signs(high,b);
    for(unsigned s=0;s<2;++s)if(low_sign[s]!=signed_side(-c.sources[s].increasing)||
        high_sign[s]!=signed_side(c.sources[s].increasing))return ProjectionMiss::Endpoint;
    return roots;
}

// A strictly monotone source can cover only part of this projection. Keep the
// original fast path, then spend more work only on a classified geometric miss.
RootBrackets find_brackets(ProofBuilder& b,std::vector<Diagnostic>& diagnostics){
    auto& c=*b.context;
    prove_fiber_root_sources(c,b.request,b.work,b.preferred_axis,b.reserve,false);
    auto trial=root_brackets(b,diagnostics);
    if(auto roots=std::get_if<RootBrackets>(&trial))return std::move(*roots);
    if(!b.preferred_axis){
        // The first attempt used the first common direction. Both original
        // source ranges are available, including when the center missed.
        for(int axis=c.axis+1;axis<3;++axis){
            const bool possible=std::all_of(c.sources.begin(),c.sources.end(),[&](const OrderedSource& source){
                const auto& d=source.closed_range.derivative->at(axis);
                return d.lower>0||d.upper<0;
            });
            if(!possible)continue;
            if(const auto other=proof_common_axis(b,{1,1,1},false,c.axis)){
                // Reuse the two reserved output slots. The same work ledger
                // covers both proofs, including the discarded first attempt.
                c.sources.clear();
                prove_fiber_root_sources(c,b.request,b.work,other,[]{},false);
                trial=root_brackets(b,diagnostics);
                if(auto roots=std::get_if<RootBrackets>(&trial))return std::move(*roots);
            }
            break; // proof_common_axis already checked every remaining axis.
        }
    }
    support_internal::require(std::get<ProjectionMiss>(trial)!=ProjectionMiss::Center,
        "ORDERED_PROPOSAL_UNRESOLVED","original center root brackets are required only to propose a separator");
    fail("ORDERED_ENDPOINT_UNRESOLVED","strict opposite signs on both complete endpoint planes required","piecewise support");
}
} // namespace
int choose_ordered_axis(OrderedRootProofContext& c,const MaterialTopologyRequest& r,AnalysisWork& w,
    const std::array<std::size_t,3>& shape,bool unsplit){
    ProofBuilder b(c,r,w,std::nullopt,[]{});
    if(auto axis=proof_common_axis(b,shape,unsplit))return *axis;
    fail("ORDERED_GRID_AXIS_UNRESOLVED","one unsplit common strict fiber axis with full original endpoint signs is required","ordered grid");
}
void prove_ordered_root_sources(OrderedRootProofContext& context,const MaterialTopologyRequest& request,AnalysisWork& work,std::optional<int> preferred,const std::function<void()>& reserve,std::vector<Diagnostic>& diagnostics){
    ProofBuilder b{context,request,work,preferred,reserve};
    auto& c=*b.context;auto& w=b.w();
    const auto roots=find_brackets(b,diagnostics);
    auto lo=roots[c.height_order[0]][1],hi=roots[c.height_order[1]][0];
    bool proved=false;
    for(unsigned attempt=0;attempt<24&&!proved;++attempt){
        w.node();auto middle=w.div(w.add(lo,hi),Q(2));auto decimal=finite_internal::exact_decimal(middle,w);
        if(!decimal)break;
        auto proof=plane_proof(b,*decimal);auto signs=full_signs(proof,b);
        bool above_lower=signs[c.height_order[0]]==signed_side(c.sources[c.height_order[0]].increasing);
        bool below_upper=signs[c.height_order[1]]==signed_side(-c.sources[c.height_order[1]].increasing);
        if(above_lower&&below_upper){c.order_proof=HorizontalRootOrderProof{std::move(*decimal),std::move(proof)};proved=true;}
        else if(below_upper)lo=middle;
        else if(above_lower)hi=middle;
        else break;
    }
    if(!proved){
        if(geometry_internal::stopped(b.work))fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);
        const auto& lower=c.sources[c.height_order[0]];const auto& upper=c.sources[c.height_order[1]];
        auto relation=prove_root_order_residual({c.definition,lower.id,upper.id,lower.increasing,upper.increasing,c.lower,c.upper},b.work);
        if(relation.proof){c.order_proof=std::move(*relation.proof);proved=true;}
        else{w.record(relation.diagnostics.size());for(auto& diagnostic:relation.diagnostics)diagnostics.push_back(std::move(diagnostic));}
    }
    if(!proved)actual_rule_witnesses(b,diagnostics);
    support_internal::require(proved,"ORDERED_SEPARATION_UNRESOLVED","neither the healthy horizontal search nor a bounded original residual certified strict whole-domain root order");
    for(unsigned layer=0;layer<3;++layer){
        std::array<Sign,2> signs;
        for(unsigned height=0;height<2;++height){auto s=c.height_order[height];signs[s]=signed_side((layer>height?1:-1)*c.sources[s].increasing);}
        std::vector<SourceEvidence> evidence;w.record(2);
        for(unsigned s=0;s<2;++s)evidence.push_back({c.sources[s].id,signs[s],Domain::Valid,{}});
        auto material=require(interpret_with_work(c.definition,evidence,b.work));
        rethrow_numeric_environment_failure(material.query.diagnostics);
        if(geometry_internal::stopped(b.work))fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);
        if(!material.complete||material.query.state!=MaterialState::Interior||!material.query.material){
            w.record(material.query.diagnostics.size());diagnostics=std::move(material.query.diagnostics);
            fail("TOPOLOGY_MATERIAL_EVIDENCE","a geometrically reachable open layer has no unique original material","ordered material rules");
        }
        w.record();c.layers.push_back({signs,std::move(material)});
    }
    for(unsigned a=0;a<3;++a)for(unsigned z=0;z<a;++z)support_internal::require(c.layers[a].interpretation.query.material!=c.layers[z].interpretation.query.material,"ORDERED_DISTINCT_MATERIALS_UNSUPPORTED","first ordered slice requires three distinct open-layer materials");
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:27 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:31 +0800 | Kunpeng Zhong | edit (Codex-assisted)

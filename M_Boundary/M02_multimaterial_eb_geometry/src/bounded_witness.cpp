// SPDX-License-Identifier: GPL-3.0-only
#include "area_support_detail.hpp"
#include <algorithm>
#include <type_traits>
namespace algoplasma::geometry::implicit::detail {
namespace {
Rational fence_value(const OpenFence& fence,bool lower) {
    if(!fence.root)return Rational(fence.rational);
    if(!fence.location)fail("AREA_WITNESS_LOCATION","root fence lacks an owned reliable location","witness");
    return Rational(lower?fence.location->upper:fence.location->lower);
}
Rational floor_grid(const Rational& q,unsigned bits,std::size_t limit) {
    if(affine_bits(q)+bits+2>limit)fail("AREA_WITNESS_BITS","dyadic floor exceeds coordinate arithmetic budget before expansion","witness");
    Integer scale(1),n;mpz_mul_2exp(scale.get_mp(),scale.get_mp(),bits);
    auto scaled=affine_mul(q,Rational(scale),limit);mpz_fdiv_q(n.get_mp(),mpq_numref(scaled.get_mp()),mpq_denref(scaled.get_mp()));return Rational(n,scale);
}
std::optional<Rational> dyadic_between(const Rational& lower,const Rational& upper,const AreaWitnessBudget& budget) {
    for(unsigned bits=1;bits<=budget.maximum_dyadic_bits;++bits) {
        charge_node();auto q=floor_grid(lower,bits,budget.maximum_coordinate_bits);Integer scale(1);mpz_mul_2exp(scale.get_mp(),scale.get_mp(),bits);
        q=affine_add(q,Rational(Integer(1),scale),budget.maximum_coordinate_bits);
        if(q>lower&&q<upper)return q;
    }
    return std::nullopt;
}
bool strict_fence(const OpenFence& fence,const std::string& decimal,bool lower) {
    if(!fence.root){auto q=original_rational(decimal,4096),bound=Rational(fence.rational);return lower?q>bound:q<bound;}
    auto order=compare_parameter_root(decimal,*fence.root,fence.location?&*fence.location:nullptr);
    return order==(lower?RootOrder::Greater:RootOrder::Less);
}
void validate_budget(const AreaWitnessBudget& b) {
    if(b.maximum_candidates>4096||b.maximum_dyadic_bits>1024||b.maximum_coordinate_bits==0||b.maximum_coordinate_bits>4096||b.maximum_coordinate_characters==0||b.maximum_coordinate_characters>Limits::numeric_bytes)
        fail("AREA_WITNESS_BUDGET","candidate/dyadic/coordinate limits exceed supported 4096/1024/4096/256","witness");
}
}
std::string dyadic_decimal(const Rational& q,const AreaWitnessBudget& budget) {
    if(affine_bits(q)>budget.maximum_coordinate_bits)fail("AREA_WITNESS_BITS","coordinate exceeds configured bit limit","witness");
    Integer denominator,n;mpz_set(denominator.get_mp(),mpq_denref(q.get_mp()));mpz_set(n.get_mp(),mpq_numref(q.get_mp()));unsigned exponent=0;
    while(mpz_divisible_ui_p(denominator.get_mp(),2)){mpz_divexact_ui(denominator.get_mp(),denominator.get_mp(),2);++exponent;}
    if(denominator!=1)fail("AREA_WITNESS_DECIMAL","candidate must be dyadic before decimal conversion","witness");
    if(mpz_sizeinbase(n.get_mp(),2)+3*exponent>budget.maximum_coordinate_bits)fail("AREA_WITNESS_BITS","decimal conversion exceeds bit budget before expansion","witness");
    for(unsigned i=0;i<exponent;++i)n*=5;
    auto digits=text(n);while(exponent&&digits.back()=='0'){digits.pop_back();--exponent;}
    auto token=exponent?digits+"e-"+std::to_string(exponent):digits;
    if(token.size()>budget.maximum_coordinate_characters)fail("AREA_WITNESS_DECIMAL","finite decimal exceeds character/range budget","witness");
    auto converted=decimal_bounds(token);
    if(!converted) {
        const auto& diagnostic=converted.diagnostics.front();
        if(diagnostic.code.rfind("NUMERIC_ENVIRONMENT_",0)==0)fail(diagnostic.code,diagnostic.message,diagnostic.location);
        fail("AREA_WITNESS_DECIMAL","finite decimal exceeds character/range budget","witness");
    }
    return token;
}
std::string open_decimal(OpenFence lower,OpenFence upper,const AreaWitnessBudget& budget,AnalysisWork& work) {
    validate_budget(budget);
    std::array<std::size_t,2> spent{};
    for(unsigned round=0;round<=budget.maximum_dyadic_bits;++round) {
        auto a=fence_value(lower,true),b=fence_value(upper,false);
        if(a<b)if(auto q=dyadic_between(a,b,budget)) {
            auto token=dyadic_decimal(*q,budget);
            if(strict_fence(lower,token,true)&&strict_fence(upper,token,false))return token;
        }
        if(!work.budget.line.maximum_refinement_steps||round==budget.maximum_dyadic_bits)break;
        std::optional<Rational> target;
        for(const auto* fence:{&lower,&upper})if(fence->root&&fence->location) {
            auto width=affine_add(Rational(fence->location->upper),-Rational(fence->location->lower),budget.maximum_coordinate_bits);
            if(width>0&&(!target||width<*target))target=width;
        }
        if(!target)break;
        auto width=text(affine_div(*target,Rational(4),budget.maximum_coordinate_bits));
        bool changed=false;
        std::size_t index=0;
        for(auto* fence:{&lower,&upper}) {
            auto remaining=work.budget.line.maximum_refinement_steps-spent[index];
            if(!fence->root||!remaining){++index;continue;}
            auto before_steps=work.used.refinement_steps;
            auto result=fence->root->locate(width,remaining);
            spent[index]+=work.used.refinement_steps-before_steps;++index;
            rethrow_numeric_environment_failure(result.diagnostics);
            if(!result)fail(result.diagnostics.front().code,result.diagnostics.front().message,"witness");
            if(fence->location) {
                result.value->lower=text(std::max(Rational(fence->location->lower),Rational(result.value->lower)));
                result.value->upper=text(std::min(Rational(fence->location->upper),Rational(result.value->upper)));
            }
            changed|=!fence->location||fence->location->lower!=result.value->lower||fence->location->upper!=result.value->upper;
            fence->location=std::move(*result.value);
        }
        if(!changed)break;
    }
    fail("AREA_WITNESS_INTERVAL","cannot certify a finite decimal strictly between original endpoints within budget","witness");
}
OpenFence overlay_fence(const TraceOverlay& overlay,EndpointRef endpoint,const std::string& lower,const std::string& upper) {
    if(endpoint.kind!=EndpointKind::Root)return {original_coordinate(endpoint.kind==EndpointKind::RequestLower?lower:upper),{}, {}};
    const auto& root=overlay.roots()[endpoint.root].roots.front().root;return {{},root.support,root.location};
}
OpenFence line_fence(const LinePartition& line,EndpointRef endpoint) {
    if(endpoint.kind!=EndpointKind::Root)return {original_coordinate(endpoint.kind==EndpointKind::RequestLower?line.request().binding.lower:line.request().binding.upper),{}, {}};
    const auto& root=line.roots()[endpoint.root];return {{},root.support,root.location};
}
Result<AreaWitness> witness_with_work(const PlanarAreaSupport& support,const AreaWitnessBudget& budget,AnalysisWork& work) {
    try {
        validate_budget(budget);auto before=work.used;AnalysisScope scope(work);AreaWitness out;out.component=support.component();auto data=AreaAccess::owned(support);
        auto verify=[&](const std::array<std::string,2>& p,std::optional<std::size_t> expected=std::nullopt) {
            if(out.candidates>=budget.maximum_candidates)fail("AREA_WITNESS_CANDIDATES","candidate limit exhausted","witness");
            ++out.candidates;charge_record();auto q=area_query_with_work(support,p,work);
            rethrow_numeric_environment_failure(q.diagnostics);
            if(!q)fail(q.diagnostics.front().code,q.diagnostics.front().message,"witness");
            rethrow_numeric_environment_failure(q.value->diagnostics);
            // A hard parent failure ends candidate search. A later charge must
            // not replace the first output-reservation reason with another one.
            if(work.failure){const auto diagnostic=*work.failure;fail(diagnostic.code,diagnostic.message,diagnostic.location);}
            if(q.value->state!=AreaPointState::Interior||(expected&&q.value->entity!=expected))return false;
            out.point=p;out.entity=q.value->entity;out.signs=std::move(q.value->signs);out.certified=true;return true;
        };
        try {
            if(auto owner=std::get_if<std::shared_ptr<const PlanarData>>(&data->owner)) {
                const auto& c=*(*owner)->context;const auto& region=(*owner)->regions[data->component];std::array<std::string,2> point;
                if(c.entire_sign!=Sign::Unresolved) {
                    for(int a=0;a<2;++a)point[a]=open_decimal({original_coordinate(c.request.lower[a]),{},{}},{original_coordinate(c.request.upper[a]),{},{}},budget,work);
                    verify(point);
                } else {
                if(c.overlay) {
                    const auto& interval=c.overlay->open_intervals().at(region.projection.intervals.front());
                    point[c.parameter]=open_decimal(overlay_fence(*c.overlay,interval.lower,c.request.lower[c.parameter],c.request.upper[c.parameter]),overlay_fence(*c.overlay,interval.upper,c.request.lower[c.parameter],c.request.upper[c.parameter]),budget,work);
                } else point[c.parameter]=open_decimal({original_coordinate(c.request.lower[c.parameter]),{},{}},{original_coordinate(c.request.upper[c.parameter]),{},{}},budget,work);
                LineBinding binding;binding.axis=c.request.axes[c.fiber];binding.lower=c.request.lower[c.fiber];binding.upper=c.request.upper[c.fiber];binding.fixed[c.request.axes[c.parameter]]=point[c.parameter];binding.fixed[3-c.request.axes[0]-c.request.axes[1]]=c.request.fixed;
                charge_line_analysis();auto line=partition_line(c.definition,{{c.request.source},binding,remaining_line_budget(work)});
                rethrow_numeric_environment_failure(line.diagnostics);
                if(!line)fail(line.diagnostics.front().code,line.diagnostics.front().message,"witness");
                charge_record();
                rethrow_numeric_environment_failure(line.value->diagnostics());
                if(line.value->completeness()!=LineCompleteness::Complete)fail("AREA_WITNESS_FIBER","original fiber partition is incomplete","witness");
                for(const auto& interval:line.value->open_intervals())if(interval.signs.front().sign==region.sign) {
                    point[c.fiber]=open_decimal(line_fence(*line.value,interval.lower),line_fence(*line.value,interval.upper),budget,work);if(verify(point))break;
                }
                }
            } else {
                auto selected_owner=std::get<std::shared_ptr<const SelectionData>>(data->owner);
                std::visit([&](const auto& base){using T=typename std::decay_t<decltype(base)>::element_type;
                    for(auto entity:selected_owner->components[data->component].strata)if(base->strata[entity].dimension==2) {
                        if constexpr(std::is_same_v<T,const ProductData>) {
                            std::array<std::string,2> point;
                            for(int a=0;a<2;++a) {const auto& part=base->axes[a].parts[base->supports[entity].axis_parts[a]];OpenFence lower,upper;
                                if(base->axes[a].overlay){lower=overlay_fence(*base->axes[a].overlay,part.lower,base->request.lower[a],base->request.upper[a]);upper=overlay_fence(*base->axes[a].overlay,part.upper,base->request.lower[a],base->request.upper[a]);}
                                else {lower.rational=original_coordinate(base->request.lower[a]);upper.rational=original_coordinate(base->request.upper[a]);}
                                point[a]=open_decimal(lower,upper,budget,work);
                            }
                            if(verify(point,entity))return;
                        } else if constexpr(std::is_same_v<T,const AffineData>) {
                            const auto& polygon=base->supports[entity].vertices;std::array<Rational,2> center{Rational(0),Rational(0)},lower,upper;
                            for(int a=0;a<2;++a) {
                                lower[a]=upper[a]=Rational(polygon[0].coordinates[a]);
                                for(const auto& v:polygon){auto q=Rational(v.coordinates[a]);center[a]=affine_add(center[a],q,budget.maximum_coordinate_bits);lower[a]=std::min(lower[a],q);upper[a]=std::max(upper[a],q);}
                                center[a]=affine_div(center[a],Rational(static_cast<unsigned long>(polygon.size())),budget.maximum_coordinate_bits);
                            }
                            unsigned start=1;
                            for(;start<=budget.maximum_dyadic_bits;++start) {
                                bool grid=true;for(int a=0;a<2;++a){auto q=floor_grid(lower[a],start,budget.maximum_coordinate_bits);Integer scale(1);mpz_mul_2exp(scale.get_mp(),scale.get_mp(),start);q=affine_add(q,Rational(Integer(1),scale),budget.maximum_coordinate_bits);grid&=q<upper[a];}if(grid)break;
                            }
                            for(unsigned b=start;b<=budget.maximum_dyadic_bits;++b){charge_node();std::array<std::string,2> point{dyadic_decimal(floor_grid(center[0],b,budget.maximum_coordinate_bits),budget),dyadic_decimal(floor_grid(center[1],b,budget.maximum_coordinate_bits),budget)};if(verify(point,entity))return;}
                        } else {
                            const auto& saved=base->supports.at(entity).face.value().interior_point;
                            std::array<Rational,2> center{Rational(saved[0]),Rational(saved[1])};
                            bool dyadic=true;for(const auto& q:center)dyadic&=mpz_popcount(mpq_denref(q.get_mp()))==1&&mpz_sizeinbase(mpq_denref(q.get_mp()),2)-1<=budget.maximum_dyadic_bits;
                            if(dyadic){std::array<std::string,2> point{dyadic_decimal(center[0],budget),dyadic_decimal(center[1],budget)};if(verify(point,entity))return;}
                            for(unsigned b=1;b<=budget.maximum_dyadic_bits;++b){
                                charge_node();std::array<std::string,2> point{dyadic_decimal(floor_grid(center[0],b,budget.maximum_coordinate_bits),budget),dyadic_decimal(floor_grid(center[1],b,budget.maximum_coordinate_bits),budget)};
                                if(verify(point,entity))return;
                            }
                        }
                    }
                },selected_owner->base);
            }
            if(!out.certified)fail("AREA_WITNESS_UNRESOLVED","no certified finite decimal interior point within configured limits","witness");
        }catch(const Failure& e){out.diagnostics.push_back(e.diagnostic);}
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){return failure<AreaWitness>(e);}
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

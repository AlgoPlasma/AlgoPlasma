// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_detail.hpp"
#include "grid_storage.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
using root_relation::Polynomial;using root_relation::Interval;using root_relation::Algebra;
using geometry_internal::Q;
int strict(const Interval& range){return range.lower>0?1:range.upper<0?-1:0;}
Polynomial derivative(const Polynomial& p,unsigned axis,Algebra& a){
    Polynomial out;
    for(const auto& [exponent,coefficient]:p){a.work.node();if(!exponent[axis])continue;auto e=exponent;--e[axis];a.insert(out,e,a.multiply(coefficient,Q(exponent[axis])));}
    return out;
}
std::optional<std::pair<Polynomial,Polynomial>> affine(const Polynomial& p,unsigned axis,Algebra& a){
    Polynomial coefficient,constant;
    for(const auto& [exponent,value]:p){a.work.node();if(exponent[axis]>1)return {};auto e=exponent;e[axis]=0;a.insert(exponent[axis]?coefficient:constant,e,value);}
    if(coefficient.empty())return {};
    return std::make_pair(std::move(coefficient),std::move(constant));
}
std::string expression(const Polynomial& p,Algebra& a){
    std::string out="0";
    for(const auto& [e,c]:p){
        a.work.node();auto term="("+a.text(c)+")";
        for(unsigned axis=0;axis<3;++axis)for(unsigned n=0;n<e[axis];++n){a.work.record(2);term+="*"+std::string(1,"xyz"[axis]);}
        a.work.record(a.work.sum(out.size(),a.work.sum(term.size(),4)));out+="+("+term+")";
    }
    support_internal::require(out.size()<=Limits::expression_bytes,"TRANSVERSE_DERIVED_UNSUPPORTED","bounded checked rho expression required");return out;
}
void stop(AnalysisWork& work){if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);}
}
Sign transverse_sign(int value){return value<0?Sign::Negative:value>0?Sign::Positive:Sign::Zero;}
bool transverse_sources(TransverseBuilder& b,std::vector<Diagnostic>& diagnostics){
    auto& c=*b.context;auto& w=b.w();stop(b.work);
    auto actual=transverse_accept(rule_sources_with_work(c.definition,b.work));
    if(!actual.complete||actual.sources.size()!=2)return false;
    w.record(32);auto proof=std::make_shared<TransverseProof>(c.definition);
    for(unsigned axis=0;axis<3;++axis){proof->lower[axis]=b.request.grid.edges[axis].front();proof->upper[axis]=b.request.grid.edges[axis].back();}
    w.record(w.product(4,SupportAccess::definition(c.definition).nodes.size()));
    auto prepared=transverse_accept(prepare(c.definition));std::array<FunctionRange,2> ranges;
    for(unsigned s=0;s<2;++s){
        ranges[s]=cell_range(prepared,actual.sources[s],proof->lower,proof->upper);
        rethrow_numeric_environment_failure(ranges[s].diagnostics);stop(b.work);
        if(ranges[s].domain==Domain::Invalid){if(!ranges[s].diagnostics.empty()){const auto& d=ranges[s].diagnostics.front();fail(d.code,d.message,d.location);}fail("ORDERED_ORIGINAL_DOMAIN","original source is invalid on the closed bbox","transverse admission");}
        if(ranges[s].domain!=Domain::Valid||ranges[s].smoothness!=Smoothness::Smooth||!ranges[s].derivative)return false;
    }
    RootRelationLimits limits;root_relation::Algebra algebra(limits,w);
    std::array<root_relation::Fraction,2> lowered;
    std::vector<root_relation::Divisor> divisors;
    try{
        root_relation::Lowering lowering(c.definition,algebra);
        for(unsigned s=0;s<2;++s)lowered[s]=lowering.source(actual.sources[s]);
        divisors=std::move(lowering.divisors);
    }catch(const root_relation::NonCertificate&){stop(b.work);return false;}
    std::array<Interval,3> box;
    for(unsigned axis=0;axis<3;++axis)box[axis]={geometry_internal::decimal_number(proof->lower[axis],w),geometry_internal::decimal_number(proof->upper[axis],w)};
    bool mode=false;
    for(unsigned axis=0;axis<3&&!mode;++axis){
        try{
            w.node();bool compatible=true;std::array<TransverseSourceAlgebra,2> candidates;
            for(unsigned s=0;s<2&&compatible;++s){
                const auto& d=ranges[s].derivative->at(axis);compatible=d.lower>0||d.upper<0;
                if(!compatible)break;
                auto parts=affine(lowered[s].numerator,axis,algebra);if(!parts){compatible=false;break;}
                auto a_sign=strict(root_relation::evaluate(parts->first,box,algebra));
                auto d_sign=strict(root_relation::evaluate(lowered[s].denominator,box,algebra));
                if(!a_sign||!d_sign){compatible=false;break;}
                w.record(actual.sources[s].value.size()+2);
                candidates[s]={actual.sources[s],algebra.copy(lowered[s].numerator),algebra.copy(lowered[s].denominator),std::move(parts->first),std::move(parts->second),a_sign,d_sign};
            }
            if(!compatible)continue;
            auto rho=algebra.plus(algebra.times(candidates[0].constant,candidates[1].coefficient),algebra.times(candidates[1].constant,candidates[0].coefficient),-1);
            for(unsigned transverse=0;transverse<3&&!mode;++transverse){
                if(transverse==axis)continue;
                auto derivative_range=root_relation::evaluate(derivative(rho,transverse,algebra),box,algebra);
                auto d_sign=strict(derivative_range);
                if(!d_sign)continue;
                auto lo=box,hi=box;lo[transverse].upper=lo[transverse].lower;hi[transverse].lower=hi[transverse].upper;
                auto lower_range=root_relation::evaluate(rho,lo,algebra),upper_range=root_relation::evaluate(rho,hi,algebra);
                if(strict(lower_range)!=-d_sign||strict(upper_range)!=d_sign)continue;
                // A derivative/linear numerator only proposes a fiber axis.
                // Commit it only after both original full-projection endpoint
                // certificates and complete roots succeed on that same axis.
                FiberRootProofContext trial(c.definition);
                std::size_t trial_payload=16;for(unsigned a=0;a<3;++a)trial_payload=w.sum(trial_payload,w.sum(proof->lower[a].size(),proof->upper[a].size()));w.record(trial_payload);
                trial.lower=proof->lower;trial.upper=proof->upper;
                try{
                    prove_fiber_root_sources(trial,b.request,b.work,static_cast<int>(axis),[&]{b.reserve(b.work);},true);
                }catch(const Failure& failure){
                    rethrow_numeric_environment_failure({failure.diagnostic});stop(b.work);
                    if(topology_failure_kind({failure.diagnostic})==ImplicitTopologyFailureKind::Unsupported)break;
                    throw;
                }
                static_cast<FiberRootProofContext&>(*proof)=std::move(trial);
                proof->equality_derivative_range=root_relation::save(derivative_range,algebra);
                proof->equality_endpoint_ranges={root_relation::save(lower_range,algebra),root_relation::save(upper_range,algebra)};
                proof->axis=axis;proof->equality_axis=transverse;proof->equality_increasing=d_sign;
                proof->algebra=std::move(candidates);proof->rho=std::move(rho);mode=true;
            }
        }catch(const root_relation::NonCertificate&){stop(b.work);}
    }
    if(!mode)return false;
    try{
        for(const auto& divisor:divisors){
            auto range=root_relation::evaluate(divisor.numerator,box,algebra);
            support_internal::require(strict(range)!=0,"TRANSVERSE_DIVISOR_UNSUPPORTED","every original divisor must retain a whole-box nonzero certificate");
            w.record(8);proof->divisors.push_back({divisor.node,algebra.save(divisor.numerator),root_relation::save(range,algebra)});
        }
    }catch(const root_relation::NonCertificate&){stop(b.work);return false;}
    // The accepted candidate carries the same neutral complete proof into
    // assembly. The old ordered center-before-count2 path is unchanged.
    proof->root_difference_factor=proof->algebra[0].coefficient_sign*proof->algebra[1].coefficient_sign;
    proof->other_source_factor={-proof->algebra[0].coefficient_sign*proof->algebra[1].denominator_sign,proof->algebra[1].coefficient_sign*proof->algebra[0].denominator_sign};
    std::size_t input_payload=32;const auto& original_input=c.definition.input();
    auto payload=[&](const std::string& value){input_payload=w.sum(input_payload,w.sum(value.size(),2));};
    for(const auto& p:original_input.parameters){payload(p.name);payload(p.value);}
    for(const auto& f:original_input.functions){payload(f.id.value);payload(f.expression);}
    for(const auto& m:original_input.materials)payload(m.value);
    for(const auto& r:original_input.rules){payload(r.region.value);payload(r.material.value);payload(r.expression);}
    for(const auto& surface:original_input.surfaces){payload(surface.tag.value);payload(surface.source.value);if(surface.negative_material)payload(surface.negative_material->value);if(surface.positive_material)payload(surface.positive_material->value);}
    w.record(input_payload);
    auto input=c.definition.input();std::string name="transverse_root_equality";
    for(unsigned suffix=0;std::any_of(input.functions.begin(),input.functions.end(),[&](const auto& f){return f.id.value==name;});++suffix){w.node();name="transverse_root_equality_"+std::to_string(suffix);}
    proof->equality_source={name};auto rho_expression=expression(proof->rho,algebra);w.record(rho_expression.size()+name.size()+8);
    input.functions.push_back({proof->equality_source,std::move(rho_expression)});
    proof->analysis=transverse_accept(check(std::move(input)));
    for(unsigned region=0;region<4;++region){
        auto& output=c.regions[region];output.signs={region&2?Sign::Positive:Sign::Negative,region&1?Sign::Positive:Sign::Negative};
        std::vector<SourceEvidence> evidence;w.record(2);
        for(unsigned s=0;s<2;++s)evidence.push_back({proof->sources[s].id,output.signs[s],Domain::Valid,{}});
        auto material=transverse_accept(interpret_with_work(c.definition,evidence,b.work));
        rethrow_numeric_environment_failure(material.query.diagnostics);stop(b.work);
        if(!material.complete||material.query.state!=MaterialState::Interior||!material.query.material){w.record(material.query.diagnostics.size());diagnostics=std::move(material.query.diagnostics);fail("TOPOLOGY_MATERIAL_EVIDENCE","a reachable original sign sector has no unique material","transverse materials");}
        output.interpretation=std::move(material);
    }
    for(unsigned i=0;i<4;++i)for(unsigned j=0;j<i;++j)if(c.regions[i].interpretation.query.material==c.regions[j].interpretation.query.material)c.material_union=true;
    c.proof=std::move(proof);
    c.grid=transverse_accept(shared_face_grid_with_work(b.request.grid,b.work));b.limit(c.grid.cell_count-1,b.request.limits.maximum_cells,"TOPOLOGY_CELL_BUDGET");
    auto base=material_identity(c.definition,b.request,c.grid,w,c.definition_identity);w.record(w.sum(w.product(2,base->size()),256));
    c.identity=std::make_shared<const std::string>(checked_key({*base,"transverse-root-v1"},b.request.limits.maximum_identity_characters));
    require_grid_storage<decltype(c.cells)::value_type>(c.grid.cell_count,"transverse cells");
    w.record(w.product(c.grid.cell_count,128));c.cells.resize(c.grid.cell_count);std::size_t ci=0;
    for(std::size_t x=0;x<c.grid.cell_shape[0];++x)for(std::size_t y=0;y<c.grid.cell_shape[1];++y)for(std::size_t z=0;z<c.grid.cell_shape[2];++z){
        auto& cell=c.cells[ci++];std::array<std::size_t,3> offset{x,y,z};
        std::size_t cell_payload=w.sum(32,w.sum(b.request.grid.id.size(),b.request.grid.version.size()));
        for(unsigned a=0;a<3;++a){cell_payload=w.sum(cell_payload,w.sum(b.request.grid.edges[a][offset[a]].size(),b.request.grid.edges[a][offset[a]+1].size()));}
        w.record(cell_payload);
        cell.key={b.request.grid.id,b.request.grid.version,b.request.grid.layer,{}};
        for(unsigned axis=0;axis<3;++axis){cell.key.index[axis]=b.request.grid.first_cell[axis]+static_cast<std::int64_t>(offset[axis]);cell.lower[axis]=b.request.grid.edges[axis][offset[axis]];cell.upper[axis]=b.request.grid.edges[axis][offset[axis]+1];}
    }
    return true;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | edit (Codex-assisted)

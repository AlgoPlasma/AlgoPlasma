// SPDX-License-Identifier: GPL-3.0-only
#include "curved_rim_signs.hpp"
#include "coupled_section_detail.hpp"
#include "coupled_section_transport.hpp"
#include "finite_geometry_detail.hpp"
#include "implicit_logic_detail.hpp"
#include "independent_section_proof.hpp"
#include "ordered_root_relation_algebra.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
std::shared_ptr<const Prepared> numerical(std::shared_ptr<const Definition>);
namespace {
using namespace root_relation;

struct Linear {
    std::size_t atom;
    Q scale=1,shift=0;
};
struct Axial {int axis;Q cut,slope;};
struct ClosedAxisRange {int axis;const Q& lower;const Q& upper;};
struct Radial {
    root_relation::Polynomial section;
    Q slope;
    std::optional<Q> radical_root;
    std::size_t polynomial_node=0;
    Q level=0;
};
struct StrictSectionFactor {
    root_relation::Polynomial sign;
    std::vector<Radial> zero;
};

int sign(const Q& x){return x<0?-1:x>0?1:0;}
int strict(const Jet& jet){
    if(jet.domain!=Domain::Valid)return 0;
    return jet.value.lb()>0?1:jet.value.ub()<0?-1:0;
}

class ProofBuilder {
public:
    ProofBuilder(const CheckedDefinition& definition,const std::vector<Jet>& ranges,Algebra& algebra)
        :ast_(SupportAccess::definition(definition)),ranges_(ranges),a_(algebra),lower_(definition,algebra){}

    std::optional<RimSignProof> prove(const CheckedDefinition& definition,const SourceId& source,std::size_t root,
        const std::array<std::string,3>& lo,const std::array<std::string,3>& hi,std::shared_ptr<const Prepared> prepared){
        const auto outer=linear(root,false);
        auto choice=outer;
        std::optional<std::size_t> multiplier;int h_sign=1;
        const auto& node=ast_.nodes[outer.atom];
        if(node.op==Op::Multiply&&outer.shift==0){
            const auto first=strict(ranges_[node.a]),second=strict(ranges_[node.b]);
            if(first){multiplier=node.a;h_sign=first;choice=linear(node.b,false);}
            else if(second){multiplier=node.b;h_sign=second;choice=linear(node.a,false);}
            else return {};
            choice.scale=a_.multiply(outer.scale,choice.scale);
            choice.shift=a_.multiply(outer.scale,choice.shift);
        }
        const auto& branch=ast_.nodes[choice.atom];
        if((branch.op!=Op::Max&&branch.op!=Op::Min)||choice.scale==0)return {};
        const auto threshold=a_.divide(-choice.shift,choice.scale);
        const std::array args{branch.a,branch.b};
        for(std::size_t i=0;i<args.size();++i){
            const auto axis=axial(args[i],threshold);
            if(!axis)continue;
            const auto side=radial(args[1-i],threshold,axis->axis);
            if(!side)continue;
            const auto lower=geometry_internal::decimal_number(lo[axis->axis],a_.work);
            const auto upper=geometry_internal::decimal_number(hi[axis->axis],a_.work);
            if(!(lower<axis->cut&&axis->cut<upper))continue;
            const auto cut=finite_internal::exact_decimal(axis->cut,a_.work);
            if(!cut)continue;
            // For max, A>k makes the whole slab positive before applying
            // the outer factor. Min has the opposite controlling sign.
            const int pure=branch.op==Op::Max?1:-1;
            const int orientation=sign(choice.scale)*h_sign;
            a_.work.record(20+source.value.size());
            for(int d=0;d<3;++d)a_.work.record(lo[d].size()+hi[d].size());
            return RimSignProof{definition,source,lo,hi,std::move(prepared),root,multiplier,h_sign,
                a_.text(choice.scale),axis->axis,*cut,a_.text(axis->slope),a_.text(side->slope),
                side->radical_root?std::optional(a_.text(*side->radical_root)):std::nullopt,a_.save(side->section),
                pure*sign(axis->slope)>0,pure*orientation>0?Sign::Positive:Sign::Negative,
                orientation*sign(side->slope)};
        }
        return {};
    }

    std::optional<SeparableSectionProof> section(const CheckedDefinition& definition,const SourceId& source,std::size_t root,
        const std::array<std::string,3>& lo,const std::array<std::string,3>& hi,std::shared_ptr<const Prepared> prepared,
        bool allow_cut,bool allow_invariant){
        const auto outer=linear(root,false);
        const auto product=outer.shift==0&&ast_.nodes[outer.atom].op==Op::Multiply;
        const auto scale=product?outer.scale:Q(1);
        if(scale==0)return {};
        auto masks=axis_dependencies();
        for(int axis=0;axis<3;++axis){
            a_.work.node();bool axial=false;
            std::vector<std::size_t> factors,queue;
            a_.work.record();queue.push_back(product?outer.atom:root);
            while(!queue.empty()){
                a_.work.node();const auto node=queue.back();queue.pop_back();
                const auto& original=ast_.nodes[node];
                if(original.op==Op::Reference){a_.work.record();queue.push_back(original.a);continue;}
                if(original.op!=Op::Multiply){a_.work.record();factors.push_back(node);continue;}
                a_.work.record(2);queue.push_back(original.b);queue.push_back(original.a);
            }
            auto section=a_.scale(a_.one(),Q(sign(scale)));
            auto unscaled=a_.one();
            std::vector<SectionZeroBranch> branches;
            std::optional<root_relation::Polynomial> first_base;
            bool complete=true;
            std::optional<SectionAxisCut> cut;
            int pure=sign(scale);
            const auto lower=geometry_internal::decimal_number(lo[axis],a_.work);
            const auto upper=geometry_internal::decimal_number(hi[axis],a_.work);
            for(std::size_t f=0;f<factors.size();++f){
                a_.work.node();
                std::optional<StrictSectionFactor> factor;
                if(allow_cut){
                    if(const auto orientation=strict(ranges_[factors[f]])){
                        pure*=orientation;factor=constant_sign(orientation);
                    }else factor=cut_factor(factors[f],f,axis,masks,lower,upper,cut,pure);
                    axial=cut.has_value();
                }else factor=factor_section(factors[f],axis,masks,axial);
                if(!factor){complete=false;break;}
                section=a_.times(section,factor->sign);
                for(const auto& root:factor->zero){
                    a_.work.node();
                    if(!disjoint_level(root.section,first_base,branches)){complete=false;break;}
                    unscaled=a_.times(unscaled,root.section);
                    a_.work.record(6);branches.push_back({a_.save(root.section),a_.text(root.slope),
                        root.radical_root?std::optional<std::string>(a_.text(*root.radical_root)):std::nullopt,f,
                        root.polynomial_node,a_.text(root.level)});
                }
                if(!complete)break;
            }
            // Connectivity also accepts an exactly extruded source. Keep
            // the existing automatic full-topology routing unchanged.
            const bool invariant=allow_invariant&&!(masks[root]&(1u<<axis));
            if(!complete||(!axial&&!invariant)||branches.empty()||section.empty())continue;
            if(cut)cut->pure_sign=pure>0?Sign::Positive:Sign::Negative;
            const int carrier_sign=sign(section.begin()->second)*sign(unscaled.begin()->second);
            if(a_.scale(unscaled,Q(carrier_sign))!=section)continue;
            a_.work.record(16+source.value.size());
            for(int a=0;a<3;++a)a_.work.record(lo[a].size()+hi[a].size());
            return SeparableSectionProof{definition,source,lo,hi,std::move(prepared),root,axis,a_.save(section),carrier_sign,
                a_.text(scale),std::move(factors),std::move(branches),std::move(cut)};
        }
        return {};
    }

private:
    const Definition& ast_;
    const std::vector<Jet>& ranges_;
    Algebra& a_;
    Lowering lower_;

    std::vector<unsigned> axis_dependencies(){
        a_.work.record(ast_.nodes.size());std::vector<unsigned> masks(ast_.nodes.size());
        for(std::size_t at=0;at<ast_.nodes.size();++at){
            a_.work.node();const auto& n=ast_.nodes[at];
            switch(n.op){
            case Op::Number:case Op::Pi:break;
            case Op::Coordinate:masks[at]=1u<<n.coordinate;break;
            case Op::Add:case Op::Subtract:case Op::Multiply:case Op::Divide:case Op::Power:case Op::Min:case Op::Max:
                masks[at]=masks[n.a]|masks[n.b];break;
            default:masks[at]=masks[n.a];break;
            }
        }
        return masks;
    }

    StrictSectionFactor constant_sign(int orientation){
        return {a_.scale(a_.one(),Q(orientation)),{}};
    }

    int compare_range(std::size_t node,const Q& threshold){
        const auto& value=ranges_[node];
        if(value.domain!=Domain::Valid||!finite(value.value))return 0;
        a_.work.comparison();
        return Q(value.value.ub())<threshold?-1:Q(value.value.lb())>threshold?1:0;
    }

    // The ordinary signed comparison holds over the complete physical box.
    // Squaring a radical uses a positive threshold in its proved valid domain.
    // Its zero derivative is retained in original units, before multiplication.
    std::optional<StrictSectionFactor> comparison(std::size_t operand,const Q& threshold,bool use_abs){
        if(const auto orientation=compare_range(operand,threshold))return constant_sign(orientation);
        const auto stripped=linear(operand,false);
        if(stripped.scale==0)return {};
        auto level=a_.divide(a_.add(threshold,-stripped.shift),stripped.scale);
        const auto& n=ast_.nodes[stripped.atom];
        if(n.op==Op::Abs&&use_abs){
            if(level<0)return constant_sign(sign(stripped.scale));
            if(level==0)return {};
            // |u|-k has the sign of (u-k)(u+k) for k>0, even at a tie.
            // On the two original zero sets its active slopes are +1 and -1.
            auto positive=comparison(n.a,level,false),negative=comparison(n.a,-level,false);
            if(!positive||!negative)return {};
            StrictSectionFactor result{a_.scale(a_.times(positive->sign,negative->sign),Q(sign(stripped.scale))),{}};
            const auto retain=[&](const auto& factors,const Q& slope){
                for(const auto& factor:factors){
                    a_.work.record();result.zero.push_back({a_.copy(factor.section),a_.multiply(slope,factor.slope),factor.radical_root,
                        factor.polynomial_node,factor.level});
                }
            };
            retain(positive->zero,stripped.scale);retain(negative->zero,-stripped.scale);
            return result;
        }
        std::size_t node=stripped.atom;std::optional<Q> radical;
        if(n.op==Op::Sqrt){
            if(ranges_[node].domain!=Domain::Valid)return {};
            if(level<0)return constant_sign(sign(stripped.scale));
            if(level==0)return {};
            radical=level;level=a_.multiply(level,level);node=n.a;
        }
        auto section=polynomial(node);
        if(!section)return {};
        a_.insert(*section,{},-level);
        if(a_.degree(*section)==0){
            if(section->empty())return {};
            return constant_sign(sign(stripped.scale)*sign(section->begin()->second));
        }
        auto oriented=a_.scale(*section,Q(sign(stripped.scale)));
        a_.work.record();std::vector<Radial> roots;
        roots.push_back({std::move(*section),stripped.scale,std::move(radical),node,level});
        return StrictSectionFactor{std::move(oriented),std::move(roots)};
    }

    std::optional<StrictSectionFactor> factor_section(std::size_t root,int axis,const std::vector<unsigned>& masks,bool& axial){
        if(const auto orientation=strict(ranges_[root]))return constant_sign(orientation);
        const auto axis_mask=1u<<axis;
        if(!(masks[root]&axis_mask))return comparison(root,0,true);
        const auto stripped=linear(root,false);
        const auto& n=ast_.nodes[stripped.atom];
        if((n.op!=Op::Max&&n.op!=Op::Min)||stripped.scale==0)return {};
        const auto threshold=a_.divide(-stripped.shift,stripped.scale);
        const std::array pair{n.a,n.b};
        for(std::size_t i=0;i<2;++i){
            const auto a=pair[i],b=pair[1-i];
            if(masks[a]!=axis_mask||(masks[b]&axis_mask))continue;
            const auto required=n.op==Op::Max?-1:1;
            if(compare_range(a,threshold)!=required)continue;
            auto original=comparison(b,threshold,true);
            if(!original)return {};
            axial=true;
            original->sign=a_.scale(original->sign,Q(sign(stripped.scale)));
            for(auto& branch:original->zero)branch.slope=a_.multiply(branch.slope,stripped.scale);
            return original;
        }
        return {};
    }

    std::optional<StrictSectionFactor> cut_factor(std::size_t root,std::size_t factor,int axis,const std::vector<unsigned>& masks,
        const Q& lower,const Q& upper,std::optional<SectionAxisCut>& accepted,int& pure){
        const auto stripped=linear(root,false);
        const auto& n=ast_.nodes[stripped.atom];
        if((n.op!=Op::Max&&n.op!=Op::Min)||stripped.scale==0)return {};
        const auto threshold=a_.divide(-stripped.shift,stripped.scale);
        const std::array pair{n.a,n.b};
        const auto axis_mask=1u<<axis;
        for(std::size_t i=0;i<2;++i){
            const auto a=pair[i],b=pair[1-i];
            if(masks[a]!=axis_mask||(masks[b]&axis_mask))continue;
            const ClosedAxisRange closed{axis,lower,upper};
            const auto slope=axial(a,threshold,&closed);
            if(!slope||slope->axis!=axis||slope->cut<=lower||slope->cut>=upper)continue;
            const auto cut=finite_internal::exact_decimal(slope->cut,a_.work);
            if(!cut)continue;
            const int dominant=n.op==Op::Max?1:-1;
            const bool mixed_low=dominant*sign(slope->slope)>0;
            if(accepted&&(accepted->coordinate!=*cut||accepted->mixed_low!=mixed_low))return {};
            auto original=comparison(b,threshold,true);
            if(!original)return {};
            const auto orientation=sign(stripped.scale);
            original->sign=a_.scale(original->sign,Q(orientation));
            for(auto& zero:original->zero)zero.slope=a_.multiply(zero.slope,stripped.scale);
            const int local_pure=dominant*orientation;
            // For each actual max/min retain its own signed transverse
            // comparison. At the plane the factor has either its strict
            // pure sign or the exact zero, with the recorded axial slope.
            if(!accepted){a_.work.record(cut->size()+4);accepted=SectionAxisCut{*cut,mixed_low,Sign::Unresolved,{}};}
            a_.work.record(4);accepted->caps.push_back({a_.save(original->sign),factor,
                local_pure>0?Sign::Positive:Sign::Negative,a_.text(a_.multiply(slope->slope,stripped.scale))});
            pure*=local_pure;
            return original;
        }
        return {};
    }

    bool disjoint_level(const root_relation::Polynomial& poly,std::optional<root_relation::Polynomial>& first,
        const std::vector<SectionZeroBranch>& branches){
        // The first support is one transverse polynomial at distinct exact
        // levels. This proves that only one original factor can vanish at any
        // zero; general intersecting sections need an independent atlas.
        auto shape=a_.copy(poly);shape.erase(Exponent{});
        if(!first){first=std::move(shape);return true;}
        if(shape!=*first)return false;
        const auto constant=poly.find(Exponent{});
        const auto level=constant==poly.end()?std::string("0"):a_.text(constant->second);
        for(const auto& branch:branches){
            a_.work.node();
            const auto& first_term=branch.polynomial.front();
            const auto existing=first_term.exponent==Exponent{}?first_term.coefficient:std::string("0");
            if(existing==level)return false;
        }
        return true;
    }

    std::optional<root_relation::Polynomial> polynomial(std::size_t n){
        try{
            auto fraction=lower_.checked_node(n);
            if(fraction.denominator.size()==1&&fraction.denominator.begin()->first==Exponent{}&&
               fraction.denominator.begin()->second==1)return std::move(fraction.numerator);
        }catch(const NonCertificate&){}
        return {};
    }

    std::optional<Q> constant(std::size_t n){
        if(!ast_.nodes[n].constant)return {};
        auto p=polynomial(n);
        if(!p)return {};
        if(p->empty())return Q(0);
        if(p->size()==1&&p->begin()->first==Exponent{})return p->begin()->second;
        return {};
    }

    int closed_affine_sign(std::size_t node,const ClosedAxisRange& range){
        auto actual=polynomial(node);
        if(!actual||a_.degree(*actual)>1)return 0;
        Q constant=0,slope=0;Exponent axial{};axial[range.axis]=1;
        for(const auto& [exponent,value]:*actual){
            a_.work.node();
            if(exponent==Exponent{})constant=value;
            else if(exponent==axial)slope=value;
            else return 0;
        }
        const auto a=a_.add(constant,a_.multiply(slope,range.lower));
        const auto b=a_.add(constant,a_.multiply(slope,range.upper));
        return a>=0&&b>=0?1:a<=0&&b<=0?-1:0;
    }

    // Peel only exact rational-affine wrappers. A selected abs operand
    // requires one whole-box direction of its original argument. The sweep
    // additionally certifies exact closed one-sided affine cases at a grid end.
    Linear linear(std::size_t root,bool resolve_abs,const ClosedAxisRange* closed=nullptr){
        Linear out{root};
        for(;;){
            a_.work.node();const auto& n=ast_.nodes[out.atom];
            switch(n.op){
            case Op::Reference:out.atom=n.a;break;
            case Op::Negate:out.scale=-out.scale;out.atom=n.a;break;
            case Op::Abs:{
                if(!resolve_abs)return out;
                const auto& value=ranges_[n.a];
                auto direction=strict(value);
                // Only the axial-cut proof may admit a closed end where abs
                // touches zero. Its affine comparison is used within this
                // box and the actual threshold must be strictly interior.
                if(!direction&&closed&&value.domain==Domain::Valid)
                    direction=closed_affine_sign(n.a,*closed);
                if(!direction)return out;
                if(direction<0)out.scale=-out.scale;
                out.atom=n.a;break;
            }
            case Op::Add:case Op::Subtract:
                if(const auto right=constant(n.b)){
                    out.shift=a_.add(out.shift,a_.multiply(out.scale,n.op==Op::Add?*right:Q(-*right)));
                    out.atom=n.a;break;
                }else if(const auto left=constant(n.a)){
                    out.shift=a_.add(out.shift,a_.multiply(out.scale,*left));
                    if(n.op==Op::Subtract)out.scale=-out.scale;
                    out.atom=n.b;break;
                }
                return out;
            case Op::Multiply:case Op::Divide:
                if(const auto right=constant(n.b);right&&*right!=0){
                    out.scale=n.op==Op::Multiply?a_.multiply(out.scale,*right):a_.divide(out.scale,*right);
                    out.atom=n.a;break;
                }else if(n.op==Op::Multiply){
                    if(const auto left=constant(n.a);left&&*left!=0){
                        out.scale=a_.multiply(out.scale,*left);out.atom=n.b;break;
                    }
                }
                return out;
            default:return out;
            }
        }
    }

    std::optional<Axial> axial(std::size_t operand,const Q& threshold,const ClosedAxisRange* closed=nullptr){
        const auto stripped=linear(operand,true,closed);
        if(stripped.scale==0)return {};
        auto atom=polynomial(stripped.atom);
        if(!atom||a_.degree(*atom)!=1)return {};
        int axis=-1;Q slope,constant=0;
        for(const auto& [exponent,value]:*atom){
            a_.work.node();if(exponent==Exponent{}){constant=value;continue;}
            if(axis>=0)return {};
            axis=static_cast<int>(std::find(exponent.begin(),exponent.end(),1u)-exponent.begin());
            slope=a_.multiply(value,stripped.scale);
        }
        if(axis<0||slope==0)return {};
        auto offset=a_.add(stripped.shift,a_.multiply(stripped.scale,constant));
        return Axial{axis,a_.divide(a_.add(threshold,-offset),slope),slope};
    }

    std::optional<Radial> radial(std::size_t operand,const Q& threshold,int axis){
        const auto stripped=linear(operand,true);
        if(stripped.scale==0)return {};
        auto level=a_.divide(a_.add(threshold,-stripped.shift),stripped.scale);
        std::optional<Q> radical;
        auto node=stripped.atom;
        if(ast_.nodes[node].op==Op::Sqrt){
            // A strictly positive threshold and original sqrt domain on
            // the whole box make comparison to sqrt and its square equivalent.
            if(level<=0||ranges_[node].domain!=Domain::Valid)return {};
            radical=level;level=a_.multiply(level,level);node=ast_.nodes[node].a;
        }
        auto section=polynomial(node);
        if(!section||a_.degree(*section)<2)return {};
        for(const auto& [exponent,value]:*section){a_.work.node();if(exponent[axis])return {};}
        a_.insert(*section,{},-level);
        return Radial{std::move(*section),stripped.scale,std::move(radical)};
    }
};
}

std::optional<RimSignProof> prove_curved_rim(const CheckedDefinition& definition,const SourceId& source,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork& work){
    if(definition.input().coordinates!=Coordinates::XYZ||geometry_internal::stopped(work))return {};
    AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    const auto& ast=SupportAccess::definition(definition);
    const auto source_index=ast.functions.find(source.value);
    if(source_index==ast.functions.end())return {};
    const auto root=ast.roots.at(source_index->second);
    auto box=decimal_box(lower,upper);
    rethrow_numeric_environment_failure(box.diagnostics);
    if(!box){const auto& first=box.diagnostics.front();fail(first.code,first.message,first.location);}
    w.record(w.product(16,ast.nodes.size()));
    auto prepared=numerical(std::shared_ptr<const Definition>(std::make_shared<CheckedDefinition>(definition),&ast));
    NumericExecutionScope numeric;
    Workspace workspace(prepared);charge_evaluation();workspace.evaluate(*box.value);
    if(workspace.values[root].domain!=Domain::Valid)return {};
    RootRelationLimits limits;Algebra algebra(limits,w);
    try{return ProofBuilder(definition,workspace.values,algebra).prove(definition,source,root,lower,upper,std::move(prepared));}
    catch(const NonCertificate&){return {};}
}

static std::optional<SeparableSectionProof> prove_section(const CheckedDefinition& definition,const SourceId& source,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork& work,bool allow_cut,bool allow_invariant=false){
    if(definition.input().coordinates!=Coordinates::XYZ||geometry_internal::stopped(work))return {};
    AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    const auto& ast=SupportAccess::definition(definition);
    const auto index=ast.functions.find(source.value);if(index==ast.functions.end())return {};
    const auto root=ast.roots.at(index->second);
    auto box=decimal_box(lower,upper);rethrow_numeric_environment_failure(box.diagnostics);
    if(!box){const auto& first=box.diagnostics.front();fail(first.code,first.message,first.location);}
    w.record(w.product(16,ast.nodes.size()));
    auto prepared=numerical(std::shared_ptr<const Definition>(std::make_shared<CheckedDefinition>(definition),&ast));
    NumericExecutionScope numeric;
    Workspace workspace(prepared);charge_evaluation();workspace.evaluate(*box.value);
    if(workspace.values[root].domain!=Domain::Valid)return {};
    RootRelationLimits limits;Algebra algebra(limits,w);
    try{return ProofBuilder(definition,workspace.values,algebra).section(definition,source,root,lower,upper,std::move(prepared),allow_cut,allow_invariant);}
    catch(const NonCertificate&){return {};}
}

std::optional<SeparableSectionProof> prove_strict_section(const CheckedDefinition& definition,const SourceId& source,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork& work,bool allow_invariant){
    return prove_section(definition,source,lower,upper,work,false,allow_invariant);
}
std::optional<SeparableSectionProof> prove_section_axis_cut(const CheckedDefinition& definition,const SourceId& source,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork& work){
    return prove_section(definition,source,lower,upper,work,true);
}

namespace {
constexpr const char* independent_location="independent material section";
constexpr const char* coupled_location="coupled material section";
template<class T>T independent_take(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){const auto& reason=result.diagnostics.front();fail(reason.code,reason.message,reason.location);}
    return std::move(*result.value);
}
std::optional<Axial> independent_axis(const root_relation::Polynomial& source,Algebra& algebra){
    if(algebra.degree(source)!=1)return std::nullopt;
    int axis=-1;Q constant=0,slope;
    for(const auto& [powers,value]:source){
        algebra.work.node();
        if(powers==Exponent{}){constant=value;continue;}
        if(axis>=0)return std::nullopt;
        axis=static_cast<int>(std::find(powers.begin(),powers.end(),1u)-powers.begin());
        slope=value;
    }
    if(axis<0)return std::nullopt;
    return Axial{axis,algebra.divide(-constant,slope),slope};
}
bool independent_transverse(const root_relation::Polynomial& source,int axial,geometry_internal::Work& work){
    std::array<bool,3> affine{},nonzero{};
    affine.fill(true);
    for(const auto& [powers,value]:source){
        work.node();
        if(powers[axial])return false;
        for(int axis=0;axis<3;++axis)if(powers[axis]){
            Exponent linear{};linear[axis]=1;
            affine[axis]&=powers==linear;
            nonzero[axis]|=value!=0;
        }
    }
    for(int axis=0;axis<3;++axis)if(affine[axis]&&nonzero[axis])return true;
    return false;
}
}
MaterialQuery interpret_section_signs(const CheckedDefinition& definition,const SourceId& axial,
    const SourceId& transverse,SectionSigns signs,AnalysisWork& work){
    if(geometry_internal::stopped(work))
        fail(work.failure->code,work.failure->message,work.failure->location);
    AnalysisScope scope(work);
    charge_node();charge_record(2);
    auto result=independent_take(interpret_with_work(definition,
        {{axial,signs.axial,Domain::Valid,{}},{transverse,signs.transverse,Domain::Valid,{}}},work));
    if(!result.complete){
        if(!result.query.diagnostics.empty()){
            const auto& cause=result.query.diagnostics.front();fail(cause.code,cause.message,cause.location);
        }
        fail("INDEPENDENT_SECTION_MATERIAL","incomplete section rule evaluation",independent_location);
    }
    return std::move(result.query);
}
namespace {
enum class SectionLaw { Independent, Coupled };
SectionMaterials independent_materials(const CheckedDefinition& definition,const SourceId& axial,
    const SourceId& transverse,AnalysisWork& work,SectionLaw law){
    const bool coupled=law==SectionLaw::Coupled;
    const auto code=coupled?"COUPLED_SECTION_MATERIAL":"INDEPENDENT_SECTION_MATERIAL";
    const auto location=coupled?coupled_location:independent_location;
    SectionMaterials table;
    auto& out=table.strict;
    for(unsigned i=0;i<out.size();++i){
        auto label=interpret_section_signs(definition,axial,transverse,
            {i&2?Sign::Positive:Sign::Negative,i&1?Sign::Positive:Sign::Negative},work);
        if(label.state!=MaterialState::Interior||!label.material)
            fail(code,"each strict pair of original signs needs one actual material",location);
        for(unsigned j=0;j<i;++j){
            charge_comparison();
            if(out[j].material==label.material){
                if(coupled)fail(code,"this certificate requires distinct materials for the four strict sign pairs",location);
                table.repeated=true;
            }
        }
        out[i]=std::move(label);
    }
    return table;
}
struct OriginalSectionPair {
    std::vector<SourceId> sources;
    std::array<std::size_t,2> roots;
    std::array<root_relation::Polynomial,2> polynomials;
    std::shared_ptr<const Prepared> prepared;
};
OriginalSectionPair original_section_pair(const CheckedDefinition& definition,const std::array<std::string,3>& lower,
    const std::array<std::string,3>& upper,AnalysisWork& work,Algebra& algebra,bool coupled){
    const std::string prefix=coupled?"COUPLED_SECTION_":"INDEPENDENT_SECTION_";
    const auto location=coupled?coupled_location:independent_location;
    if(definition.input().coordinates!=Coordinates::XYZ)
        fail(prefix+"COORDINATES","section proof needs physical Cartesian coordinates",location);
    auto rules=independent_take(rule_sources_with_work(definition,work));
    if(!rules.complete&&!rules.diagnostics.empty()){
        const auto& reason=rules.diagnostics.front();fail(reason.code,reason.message,reason.location);
    }
    if(!rules.complete||rules.sources.size()!=2)
        fail(prefix+"SOURCES","exactly two original material sources are required",location);
    const auto& ast=SupportAccess::definition(definition);
    const std::array<std::size_t,2> roots{ast.roots.at(ast.functions.at(rules.sources[0].value)),
        ast.roots.at(ast.functions.at(rules.sources[1].value))};
    const auto box=independent_take(decimal_box(lower,upper));
    auto& w=algebra.work;
    w.record(w.product(16,ast.nodes.size()));
    auto prepared=numerical(std::shared_ptr<const Definition>(std::make_shared<CheckedDefinition>(definition),&ast));
    NumericExecutionScope numeric;
    Workspace workspace(prepared);charge_evaluation();workspace.evaluate(box);
    for(unsigned i=0;i<roots.size();++i){
        const auto& value=workspace.values[roots[i]];
        if(value.domain==Domain::Valid)continue;
        if(!value.diagnostics.empty()){
            const auto& reason=value.diagnostics.front();fail(reason.code,reason.message,reason.location);
        }
        fail(prefix+"DOMAIN","original source domain over the closed physical box was not proved",rules.sources[i].value);
    }
    Lowering lowering(definition,algebra);
    std::array<root_relation::Polynomial,2> polynomials;
    for(unsigned i=0;i<roots.size();++i){
        auto exact=lowering.checked_node(roots[i]);
        if(exact.denominator.size()!=1||exact.denominator.begin()->first!=Exponent{}||exact.denominator.begin()->second!=1)
            fail(prefix+"POLYNOMIAL","each original source needs a bounded exact polynomial",rules.sources[i].value);
        polynomials[i]=std::move(exact.numerator);
    }
    return {std::move(rules.sources),roots,std::move(polynomials),std::move(prepared)};
}
}

Result<IndependentSectionProof> prove_independent_section_with_work(const CheckedDefinition& definition,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork& work){
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        RootRelationLimits limits;
        Algebra algebra(limits,w);
        auto original=original_section_pair(definition,lower,upper,work,algebra,false);
        for(unsigned i=0;i<original.roots.size();++i){
            const auto axis=independent_axis(original.polynomials[i],algebra);
            if(!axis||!independent_transverse(original.polynomials[1-i],axis->axis,w))continue;
            const auto lo=geometry_internal::decimal_number(lower[axis->axis],w);
            const auto hi=geometry_internal::decimal_number(upper[axis->axis],w);
            charge_comparison();charge_comparison();
            if(axis->cut<=lo||axis->cut>=hi)continue;
            const auto& axial=original.sources[i];
            const auto& transverse=original.sources[1-i];
            auto materials=independent_materials(definition,axial,transverse,work,SectionLaw::Independent);
            const auto root=original.roots[1-i];
            w.record(26+axial.value.size()+transverse.value.size());
            for(int d=0;d<3;++d)w.record(lower[d].size()+upper[d].size());
            const auto& q=original.polynomials[1-i];
            SeparableSectionProof section{definition,transverse,lower,upper,std::move(original.prepared),root,axis->axis,
                algebra.save(q),1,"1",{root},{{algebra.save(q),"1",{},0,root,"0"}},{}};
            return success(IndependentSectionProof{std::move(section),{axial,algebra.text(axis->cut),algebra.text(axis->slope)},std::move(materials)});
        }
        fail("INDEPENDENT_SECTION_TRANSVERSALITY","need one original interior axial plane and an independent regular transverse polynomial",independent_location);
    }catch(const NonCertificate& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){return failure<IndependentSectionProof>(e);}
}

namespace {
using Point=geometry_internal::P3;
using Range=std::array<Q,2>;
struct GraphLaw {
    std::array<Q,3> profile{};
    Q root_slope=0,axial_slope=0;
};
std::optional<GraphLaw> graph_law(const root_relation::Polynomial& polynomial,const std::array<int,3>& axes,Algebra& exact){
    GraphLaw out;
    for(const auto& [powers,value]:polynomial){
        exact.work.node();
        const auto root=powers[axes[0]],profile=powers[axes[1]],axial=powers[axes[2]];
        if(root==1&&!profile&&!axial)out.root_slope=value;
        else if(axial==1&&!root&&!profile)out.axial_slope=value;
        else if(!root&&!axial&&profile<out.profile.size())out.profile[profile]=value;
        else return {};
    }
    if(out.root_slope==0||out.axial_slope==0)return {};
    return out;
}
Q profile_value(const GraphLaw& law,const Q& y,Algebra& exact){
    return exact.add(law.profile[0],exact.multiply(y,exact.add(law.profile[1],exact.multiply(law.profile[2],y))));
}
Q graph_value(const GraphLaw& law,const Q& y,const Q& z,Algebra& exact){
    return exact.add(profile_value(law,y,exact),exact.multiply(law.axial_slope,z));
}
struct ProfileExtremum { Q value,coordinate; };
std::array<ProfileExtremum,2> root_extrema(const GraphLaw& law,const Range& y,const Range& z,Algebra& exact){
    const ProfileExtremum first{profile_value(law,y[0],exact),y[0]};
    std::array<ProfileExtremum,2> profile{first,first};
    const auto include=[&](const Q& coordinate){
        const auto value=profile_value(law,coordinate,exact);
        charge_comparison();charge_comparison();
        if(value<profile[0].value)profile[0]={value,coordinate};
        if(value>profile[1].value)profile[1]={value,coordinate};
    };
    include(y[1]);
    if(law.profile[2]!=0){
        const auto turning=exact.divide(-law.profile[1],exact.multiply(2,law.profile[2]));
        charge_comparison();charge_comparison();
        if(y[0]<turning&&turning<y[1])include(turning);
    }
    const auto low=law.axial_slope>0?0:1;
    for(int i=0;i<2;++i)
        profile[i].value=exact.divide(-exact.add(profile[i].value,exact.multiply(law.axial_slope,z[i?1-low:low])),law.root_slope);
    charge_comparison();
    if(profile[1].value<profile[0].value)std::swap(profile[0],profile[1]);
    return profile;
}
GraphLaw graph_law(const CoupledSectionProof& proof,geometry_internal::Work& w){
    return {{w.derived(proof.profile[0]),w.derived(proof.profile[1]),w.derived(proof.profile[2])},
        w.derived(proof.root_slope),w.derived(proof.axial_slope)};
}
Sign exact_sign(const Q& value){return value<0?Sign::Negative:value>0?Sign::Positive:Sign::Zero;}
bool inside(const Q& value,const Range& range){charge_comparison();charge_comparison();return range[0]<=value&&value<=range[1];}
Range axis_range(const CoupledSectionProof& proof,int axis,geometry_internal::Work& w){
    return {w.derived(proof.lower[axis]),w.derived(proof.upper[axis])};
}
Sign plane_side(const Q& lower,const Q& cut,const Q& slope){
    charge_comparison();charge_comparison();
    return (lower<cut)==(slope>0)?Sign::Negative:Sign::Positive;
}
Range patch_range(const CoupledSectionProof& proof,const CoupledSectionPatch& patch,geometry_internal::Work& w){
    const Range bounds{w.derived(patch.axial[0]),w.derived(patch.axial[1])};
    const auto domain=axis_range(proof,proof.axes[2],w);
    const auto cut=w.derived(proof.plane.cut),slope=w.derived(proof.plane.slope);
    charge_comparison();charge_comparison();charge_comparison();
    if(bounds[0]>=bounds[1]||!inside(bounds[0],domain)||!inside(bounds[1],domain)||
        (bounds[0]<cut&&cut<bounds[1])||patch.plane_side!=plane_side(bounds[0],cut,slope))
        fail("COUPLED_SECTION_PATCH","bounded graph patch must lie on one actual side of the original plane",proof.source.value);
    return bounds;
}
template<class T,class F>Result<T> coupled_query(AnalysisWork& work,F build){
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        RootRelationLimits limits;
        Algebra exact(limits,ledger.w);
        return success(build(exact));
    }catch(const Failure& e){return failure<T>(e);}
    catch(const NonCertificate& e){return {std::nullopt,{e.diagnostic}};}
    catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
}
}

Result<CoupledSectionProof> prove_coupled_section_with_work(const CheckedDefinition& definition,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork& work){
    std::optional<CoupledSectionBoundsIssue> issue;
    return prove_coupled_section_with_work(definition,lower,upper,work,issue);
}

Result<CoupledSectionProof> prove_coupled_section_with_work(const CheckedDefinition& definition,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork& work,
    std::optional<CoupledSectionBoundsIssue>& issue){
    issue.reset();
    return coupled_query<CoupledSectionProof>(work,[&](Algebra& exact){
        auto& w=exact.work;
        Point lo,hi;
        for(int a=0;a<3;++a){
            lo[a]=geometry_internal::decimal_number(lower[a],w);
            hi[a]=geometry_internal::decimal_number(upper[a],w);
            charge_comparison();
            if(lo[a]>=hi[a])fail("COUPLED_SECTION_BOX","the physical projection requires strictly increasing bounds",
                "coupled material section/box/"+std::to_string(a));
        }
        auto original=original_section_pair(definition,lower,upper,work,exact,true);
        std::optional<CoupledSectionBoundsIssue> reaches_boundary;
        for(std::size_t i=0;i<original.polynomials.size();++i){
            const auto plane=independent_axis(original.polynomials[i],exact);
            if(!plane)continue;
            const auto axial=plane->axis;
            charge_comparison();charge_comparison();
            if(plane->cut<=lo[axial]||plane->cut>=hi[axial])continue;
            for(int root=0;root<3;++root){
                if(root==axial)continue;
                const auto profile=3-root-axial;
                const std::array<int,3> axes{root,profile,axial};
                const auto law=graph_law(original.polynomials[1-i],axes,exact);
                if(!law)continue;
                const Range ys{lo[profile],hi[profile]};
                const auto extent=root_extrema(*law,ys,{lo[axial],hi[axial]},exact);
                charge_comparison();charge_comparison();
                if(extent[0].value<=lo[root]||extent[1].value>=hi[root]){
                    charge_comparison();charge_comparison();
                    if(!reaches_boundary&&extent[0].value<=hi[root]&&extent[1].value>=lo[root]){
                        const auto initial=root_extrema(*law,ys,{lo[axial],lo[axial]},exact);
                        auto height=lo[axial];
                        charge_comparison();charge_comparison();
                        const auto lower_failed=initial[0].value<=lo[root];
                        auto side=lower_failed?0:1;
                        if(!lower_failed&&initial[1].value<hi[root]){
                            // Axial drift does not change which profile points
                            // attain the extrema. Solve the first wall contact
                            // using the extremum that moves toward that wall.
                            const auto drift=exact.divide(-law->axial_slope,law->root_slope);
                            charge_comparison();
                            side=drift>0?1:0;
                            const auto gap=exact.add(side?hi[root]:lo[root],-initial[side].value);
                            height=exact.add(height,exact.divide(gap,drift));
                        }
                        const auto& source=original.sources[1-i];
                        charge_record(6+source.value.size());
                        reaches_boundary=CoupledSectionBoundsIssue{source,profile,axial,w.text(initial[side].coordinate),
                            w.text(height),law->profile[2]!=0};
                    }
                    continue;
                }
                const auto& p=original.sources[i];const auto& q=original.sources[1-i];
                auto materials=independent_materials(definition,p,q,work,SectionLaw::Coupled);
                charge_record(14+p.value.size()+q.value.size());
                return CoupledSectionProof{definition,{p,w.text(plane->cut),w.text(plane->slope)},q,axes,w.codec(lo),w.codec(hi),
                    w.codec(law->profile),w.text(law->root_slope),w.text(law->axial_slope),
                    {w.text(extent[0].value),w.text(extent[1].value)},std::move(materials.strict),std::move(original.prepared),original.roots[1-i]};
            }
        }
        if(reaches_boundary){
            issue=std::move(reaches_boundary);
            fail("COUPLED_SECTION_ROOT_BOUNDS",std::string("the exact coupled root loses strict separation at ")+
                "xyz"[issue->axial]+"="+issue->first_height+", "+"xyz"[issue->profile]+"="+issue->first_profile,
                std::string(coupled_location)+"/functions/"+issue->source.value);
        }
        fail("COUPLED_SECTION_TRANSVERSALITY","need one actual interior plane and one regular transverse graph affine in the axial coordinate",coupled_location);
    });
}

Result<std::vector<CoupledSectionPatch>> coupled_section_patches_with_work(const CoupledSectionProof& proof,
    const std::vector<std::string>& axial_edges,AnalysisWork& work){
    return coupled_query<std::vector<CoupledSectionPatch>>(work,[&](Algebra& exact){
        auto& w=exact.work;
        const auto domain=axis_range(proof,proof.axes[2],w);
        const auto cut=w.derived(proof.plane.cut),slope=w.derived(proof.plane.slope);
        if(axial_edges.size()<2)fail("COUPLED_SECTION_GRID","actual axial grid needs an interval",proof.plane.source.value);
        auto low=geometry_internal::decimal_number(axial_edges.front(),w);
        if(low!=domain[0])fail("COUPLED_SECTION_GRID","first actual axial edge is outside the proved grid",axial_edges.front());
        std::vector<CoupledSectionPatch> out;
        for(std::size_t i=1;i<axial_edges.size();++i){
            charge_node();
            auto high=geometry_internal::decimal_number(axial_edges[i],w);
            charge_comparison();charge_comparison();
            if(low>=high||high>domain[1])fail("COUPLED_SECTION_GRID","actual axial edges do not fit their certified domain",axial_edges[i]);
            const auto add=[&](const Q& a,const Q& b){
                charge_record(4);out.push_back({i-1,{w.text(a),w.text(b)},plane_side(a,cut,slope)});
            };
            charge_comparison();charge_comparison();
            if(low<cut&&cut<high){add(low,cut);add(cut,high);}else add(low,high);
            low=std::move(high);
        }
        if(low!=domain[1])fail("COUPLED_SECTION_GRID","last actual axial edge does not finish the proved grid",axial_edges.back());
        return out;
    });
}

Result<std::optional<ExactPhysicalPoint>> coupled_section_lift_with_work(const CoupledSectionProof& proof,
    const CoupledSectionPatch& patch,const std::string& profile,const std::string& axial,AnalysisWork& work){
    using Output=std::optional<ExactPhysicalPoint>;
    return coupled_query<Output>(work,[&](Algebra& exact){
        const auto [root,y,z]=proof.axes;
        auto& w=exact.work;
        auto point=geometry_internal::parse_physical_coordinates(ExactPhysicalPoint{Coordinates::XYZ,{profile,axial,"0"}},w);
        const auto py=point[0],pz=point[1];
        if(!inside(py,axis_range(proof,y,w))||!inside(pz,patch_range(proof,patch,w)))return Output{};
        const auto law=graph_law(proof,w);
        point[root]=exact.divide(-graph_value(law,py,pz,exact),law.root_slope);
        point[y]=py;point[z]=pz;
        return Output{ExactPhysicalPoint{Coordinates::XYZ,w.codec(point)}};
    });
}

Result<std::optional<CoupledSectionPoint>> coupled_section_point_with_work(const CoupledSectionProof& proof,
    const CoupledSectionPatch& patch,const ExactPhysicalPoint& point,AnalysisWork& work){
    using Output=std::optional<CoupledSectionPoint>;
    return coupled_query<Output>(work,[&](Algebra& exact){
        auto& w=exact.work;
        if(point.coordinates!=Coordinates::XYZ)
            fail("COUPLED_SECTION_COORDINATES","coupled patch query needs an original Cartesian point",proof.source.value);
        const auto p=geometry_internal::parse_physical_coordinates(point,w);
        const auto [root,y,z]=proof.axes;
        const auto profile=axis_range(proof,y,w);
        const auto axial=patch_range(proof,patch,w);
        for(int a=0;a<3;++a)if(!inside(p[a],axis_range(proof,a,w)))return Output{};
        const auto law=graph_law(proof,w);
        Point plane_gradient{},graph_gradient{};
        plane_gradient[z]=w.derived(proof.plane.slope);
        graph_gradient[root]=law.root_slope;
        graph_gradient[y]=exact.add(law.profile[1],exact.multiply(exact.multiply(2,law.profile[2]),p[y]));
        graph_gradient[z]=law.axial_slope;
        const auto a=exact.multiply(plane_gradient[z],exact.add(p[z],-w.derived(proof.plane.cut)));
        const auto b=exact.add(exact.multiply(law.root_slope,p[root]),graph_value(law,p[y],p[z],exact));
        auto location=FacePointState::Outside;
        if(b==0&&inside(p[z],axial)){
            charge_comparison();charge_comparison();
            location=p[y]==profile[0]||p[y]==profile[1]||p[z]==axial[0]||p[z]==axial[1]?
                FacePointState::Boundary:FacePointState::Interior;
        }
        const std::array signs{exact_sign(a),exact_sign(b)};
        std::optional<MaterialId> material;
        if(signs[0]!=Sign::Zero&&signs[1]!=Sign::Zero){
            material=proof.materials[(signs[0]==Sign::Positive?2:0)+(signs[1]==Sign::Positive?1:0)].material;
            if(material)charge_record(material->value.size());
        }
        charge_record(11);
        return Output{CoupledSectionPoint{signs,{w.text(a),w.text(b)},
            {w.codec(plane_gradient),w.codec(graph_gradient)},location,std::move(material)}};
    });
}

Result<RootRelationPolynomial> coupled_section_slice_with_work(const CoupledSectionProof& proof,const std::string& axial,AnalysisWork& work){
    return coupled_query<RootRelationPolynomial>(work,[&](Algebra& exact){
        const auto [root,y,z]=proof.axes;
        auto& w=exact.work;
        const auto height=geometry_internal::parse_physical_coordinates(ExactPhysicalPoint{Coordinates::XYZ,{axial,"0","0"}},w)[0];
        if(!inside(height,axis_range(proof,z,w)))fail("COUPLED_SECTION_SLICE","axial slice lies outside the checked physical graph",proof.source.value);
        const auto law=graph_law(proof,w);
        root_relation::Polynomial slice;
        exact.insert(slice,{},exact.add(law.profile[0],exact.multiply(law.axial_slope,height)));
        Exponent power{};
        power[root]=1;exact.insert(slice,power,law.root_slope);
        power[root]=0;
        for(unsigned i=1;i<law.profile.size();++i){power[y]=i;exact.insert(slice,power,law.profile[i]);}
        return exact.save(slice);
    });
}

CoupledSourceJet coupled_section_source_jet(const CoupledSectionProof& proof,const Point& point,geometry_internal::Work& w){
    const auto law=graph_law(proof,w);
    RootRelationLimits limits;
    Algebra exact(limits,w);
    const auto [root,y,z]=proof.axes;
    Point gradient{};
    gradient[root]=law.root_slope;
    gradient[y]=exact.add(law.profile[1],exact.multiply(exact.multiply(2,law.profile[2]),point[y]));
    gradient[z]=law.axial_slope;
    return {exact.add(exact.multiply(law.root_slope,point[root]),graph_value(law,point[y],point[z],exact)),std::move(gradient)};
}
Q coupled_section_shift(const CoupledSectionProof& proof,const Q& z,geometry_internal::Work& w){
    RootRelationLimits limits;
    Algebra exact(limits,w);
    return exact.divide(exact.multiply(-w.derived(proof.axial_slope),exact.add(z,-w.derived(proof.plane.cut))),
        w.derived(proof.root_slope));
}
Q coupled_section_transport_x(const CoupledSectionProof& proof,const Range& walls,const Q& x,const Q& y,const Q& z,
    bool to_physical,geometry_internal::Work& w){
    const auto cut=w.derived(proof.plane.cut);
    charge_comparison();charge_comparison();charge_comparison();
    if(z==cut||x<=walls[0]||x>=walls[1])return x;
    RootRelationLimits limits;
    Algebra exact(limits,w);
    const auto law=graph_law(proof,w);
    const auto reference=exact.divide(-graph_value(law,y,cut,exact),law.root_slope);
    const auto physical=exact.divide(-graph_value(law,y,z,exact),law.root_slope);
    const auto& from=to_physical?reference:physical;
    const auto& to=to_physical?physical:reference;
    charge_comparison();
    const auto& wall=walls[x<from?0:1];
    return exact.add(wall,exact.divide(exact.multiply(exact.add(x,-wall),exact.add(to,-wall)),exact.add(from,-wall)));
}

namespace {
void polynomial_source(std::string& expression,const Definition& d,std::size_t node,geometry_internal::Work& w){
    w.node();const auto& n=d.nodes[node];
    const auto append=[&](std::string_view text){
        if(text.size()>Limits::expression_bytes-expression.size())
            fail("SECTION_POLYNOMIAL_EXPRESSION","bounded exact section expression exceeds checked input size","section proof");
        w.record(text.size());expression.append(text);
    };
    if(n.op==Op::Number){append(n.token);return;}
    if(n.op==Op::Coordinate){append(std::string_view("xyz").substr(n.coordinate,1));return;}
    if(n.op==Op::Reference){polynomial_source(expression,d,n.a,w);return;}
    append("(");
    if(n.op==Op::Negate){append("-");polynomial_source(expression,d,n.a,w);}
    else{
        const auto op=[&]()->std::string_view{
            switch(n.op){
            case Op::Add:return "+";
            case Op::Subtract:return "-";
            case Op::Multiply:return "*";
            case Op::Divide:return "/";
            case Op::Power:return "^";
            default:fail("SECTION_POLYNOMIAL_EXPRESSION","checked algebraic section has no exact arithmetic expression","section proof");
            }
        }();
        polynomial_source(expression,d,n.a,w);append(op);polynomial_source(expression,d,n.b,w);
    }
    append(")");
}
}
std::string strict_section_carrier_expression(const SeparableSectionProof& proof,AnalysisWork& work){
    if(proof.exact_carrier)return section_polynomial_expression(proof.section,work);
    AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    const auto& definition=SupportAccess::definition(proof.definition);
    auto result=proof.carrier_sign>0?std::string("1"):std::string("-1");
    for(const auto& branch:proof.zero_branches){
        w.record(2);result+="*(";
        // Preserve checked source squares and other arithmetic grouping.
        // Expanding a shifted square can hide its local sign in interval sums.
        polynomial_source(result,definition,branch.polynomial_node,w);
        w.record(4+branch.level.size());result+="-("+branch.level+"))";
        if(result.size()>Limits::expression_bytes)
            fail("SECTION_POLYNOMIAL_EXPRESSION","bounded exact section expression exceeds checked input size","section proof");
    }
    return result;
}

std::string section_polynomial_expression(const RootRelationPolynomial& section,AnalysisWork& work){
    AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    std::string result="0";
    for(const auto& term:section){
        w.node();const auto& [powers,coefficient]=term;
        w.record(coefficient.size()+4);result+="+("+coefficient+")";
        for(int d=0;d<3;++d)for(unsigned k=0;k<powers[d];++k){w.record(2);result+='*';result+="xyz"[d];}
    }
    if(result.size()>Limits::expression_bytes)fail("CURVED_RIM_EXPRESSION_UNSUPPORTED","exact section expression exceeds bounded checked input","curved rim");
    return result;
}
std::string curved_rim_section_expression(const RimSignProof& proof,AnalysisWork& work){
    return section_polynomial_expression(proof.section,work);
}
}

// 2026-12-01 21:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 15:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 17:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:12 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

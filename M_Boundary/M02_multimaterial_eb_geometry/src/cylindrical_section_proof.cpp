// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_section_proof.hpp"
#include "cylindrical_aligned_detail.hpp"
#include "cylindrical_height_proof.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "planar_affine_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {
constexpr std::size_t coefficient_bits=512;
enum Basis : std::size_t { One,Radius,Cosine,Sine,X,Y,Z,RadiusSquared,XSquared,YSquared,XY,XZ,YZ,ZSquared,TermCount };
using Polynomial=std::array<Rational,TermCount>;
using Phase=std::array<Rational,2>; // Exact linear combination of theta and pi.
struct SourceForm {
    std::optional<Polynomial> polynomial;
    std::optional<Phase> phase;
};
SourceForm monomial(Basis basis,const Rational& scale=Rational(1)){
    Polynomial p{};p[basis]=scale;
    return {std::move(p),scale==0?std::optional<Phase>(Phase{}):std::nullopt};
}
bool binary(const Op op){
    return op==Op::Add||op==Op::Subtract||op==Op::Multiply||op==Op::Divide||
        op==Op::Min||op==Op::Max||op==Op::Power;
}
bool leaf(const Op op){return op==Op::Number||op==Op::Pi||op==Op::Coordinate;}
bool constant(const Polynomial& p){
    return std::all_of(p.begin()+1,p.end(),[](const auto& a){return a==0;});
}
Rational add(const Rational& a,const Rational& b){return affine_add(a,b,coefficient_bits);}
Rational multiply(const Rational& a,const Rational& b){return affine_mul(a,b,coefficient_bits);}
Rational reciprocal(const Rational& a){return affine_div(Rational(1),a,coefficient_bits);}
SourceForm scale(const SourceForm& form,const Rational& factor){
    SourceForm out;
    if(form.polynomial){
        out.polynomial=*form.polynomial;
        for(auto& coefficient:*out.polynomial)coefficient=multiply(coefficient,factor);
    }
    if(form.phase){
        out.phase=*form.phase;
        for(auto& coefficient:*out.phase)coefficient=multiply(coefficient,factor);
    }
    if(factor==0&&(form.polynomial||form.phase))return monomial(One,0);
    return out;
}
SourceForm sum(const SourceForm& a,const SourceForm& b){
    SourceForm out;
    if(a.polynomial&&b.polynomial){
        out.polynomial=*a.polynomial;
        for(std::size_t i=0;i<TermCount;++i)(*out.polynomial)[i]=add((*out.polynomial)[i],(*b.polynomial)[i]);
        if(constant(*out.polynomial)&&(*out.polynomial)[One]==0)out.phase=Phase{};
    }
    if(a.phase&&b.phase){
        out.phase=Phase{add((*a.phase)[0],(*b.phase)[0]),add((*a.phase)[1],(*b.phase)[1])};
        if((*out.phase)[0]==0&&(*out.phase)[1]==0)out.polynomial=Polynomial{};
    }
    return out;
}
std::optional<std::size_t> product_term(std::size_t a,std::size_t b){
    if(a==One||b==One)return std::max(a,b);
    if(a>b)std::swap(a,b);
    if(a==Radius&&b==Cosine)return X;
    if(a==Radius&&b==Sine)return Y;
    if(a==Radius&&b==Radius)return RadiusSquared;
    if(a==X&&b==X)return XSquared;
    if(a==Y&&b==Y)return YSquared;
    if(a==X&&b==Y)return XY;
    if(a==X&&b==Z)return XZ;
    if(a==Y&&b==Z)return YZ;
    if(a==Z&&b==Z)return ZSquared;
    return std::nullopt;
}
SourceForm product(const SourceForm& a,const SourceForm& b){
    if(a.polynomial&&constant(*a.polynomial))return scale(b,(*a.polynomial)[One]);
    if(b.polynomial&&constant(*b.polynomial))return scale(a,(*b.polynomial)[One]);
    if(!a.polynomial||!b.polynomial)return {};
    Polynomial p{};
    for(std::size_t i=0;i<TermCount;++i){
        if((*a.polynomial)[i]==0)continue;
        for(std::size_t j=0;j<TermCount;++j){
            if((*b.polynomial)[j]==0)continue;
            const auto term=product_term(i,j);
            if(!term)return {};
            p[*term]=add(p[*term],multiply((*a.polynomial)[i],(*b.polynomial)[j]));
        }
    }
    return {std::move(p),std::nullopt};
}
SourceForm trigonometric(Op operation,const SourceForm& a){
    if(!a.phase)return {};
    const auto& argument=*a.phase;
    if(argument[0]!=0&&argument[0]!=1&&argument[0]!=-1)return {};
    const Rational quarter_turns=2*argument[1];
    if(mpz_cmp_ui(mpq_denref(quarter_turns.get_mp()),1)!=0)return {};
    const auto shift=mpz_fdiv_ui(mpq_numref(quarter_turns.get_mp()),4);
    const int sign=shift<2?1:-1;
    const bool cosine=(operation==Op::Cos)==(shift%2==0);
    // sin(t+pi/2)=cos(t) and cos(t+pi/2)=-sin(t).
    const int rotated=operation==Op::Cos&&shift%2?-sign:sign;
    if(argument[0]==0)return monomial(One,cosine?rotated:0);
    return monomial(cosine?Cosine:Sine,cosine?rotated:argument[0]*rotated);
}
SourceForm reduce(const Node& n,Coordinates coordinate,const std::vector<SourceForm>& forms,bool constant_exponent){
    if(n.op==Op::Number)return monomial(One,original_rational(n.token,coefficient_bits));
    if(n.op==Op::Pi)return {std::nullopt,Phase{0,1}};
    if(n.op==Op::Coordinate){
        if(n.coordinate==2)return monomial(Z);
        if(coordinate==Coordinates::XYZ)return monomial(n.coordinate==0?X:Y);
        if(n.coordinate==0)return monomial(Radius);
        return {std::nullopt,Phase{1,0}};
    }
    const auto& a=forms[n.a];const auto& b=binary(n.op)?forms[n.b]:a;
    switch(n.op){
    case Op::Reference:return a;
    case Op::Negate:return scale(a,-1);
    case Op::Add:return sum(a,b);
    case Op::Subtract:return sum(a,scale(b,-1));
    case Op::Multiply:return product(a,b);
    case Op::Divide:
        if(b.polynomial&&constant(*b.polynomial)&&(*b.polynomial)[One]!=0)
            return scale(a,reciprocal((*b.polynomial)[One]));
        break;
    case Op::Power:
        if(constant_exponent&&b.polynomial&&constant(*b.polynomial)){
            if((*b.polynomial)[One]==1)return a;
            if((*b.polynomial)[One]==2)return product(a,a);
            if((*b.polynomial)[One]==0&&(a.polynomial||a.phase))return monomial(One);
        }
        break;
    case Op::Sin:case Op::Cos:return trigonometric(n.op,a);
    default:break;
    }
    return {};
}
std::optional<Polynomial> original_polynomial(const CheckedDefinition& definition,const SourceId& source){
    const auto& ast=SupportAccess::definition(definition);
    const auto function=ast.functions.find(source.value);
    if(function==ast.functions.end())fail("UNDEFINED_SOURCE","unknown cylindrical source",source.value);
    const auto root=ast.roots[function->second];
    charge_record(root+1);std::vector<bool> active(root+1,false);active[root]=true;
    for(std::size_t j=root+1;j>0;--j){
        charge_node();const auto i=j-1;const auto& n=ast.nodes[i];
        if(!active[i]||leaf(n.op))continue;
        active[n.a]=true;if(binary(n.op))active[n.b]=true;
    }
    charge_record(root+1);std::vector<SourceForm> forms(root+1);
    for(std::size_t i=0;i<=root;++i){
        charge_node();
        if(!active[i])continue;
        charge_record(TermCount+2);
        const auto& node=ast.nodes[i];
        // The checked original power admits nonpositive bases only for a
        // constant integer exponent. Algebraic cancellation by itself does
        // not grant that domain to a nonconstant checked exponent.
        forms[i]=reduce(node,ast.input.coordinates,forms,node.op==Op::Power&&ast.nodes[node.b].constant);
    }
    return std::move(forms[root].polynomial);
}
bool only(const Polynomial& p,std::initializer_list<Basis> used){
    for(std::size_t i=1;i<TermCount;++i){
        if(p[i]!=0&&std::find(used.begin(),used.end(),i)==used.end())return false;
    }
    return true;
}
}
Result<CylindricalSectionPlane> cylindrical_section_plane_with_work(
    const CheckedDefinition& definition,const SourceId& source,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        CylindricalMpfrEnvironment mpfr("cylindrical section plane");
        const auto p=original_polynomial(definition,source);
        if(!p||!only(*p,{X,Y})||((*p)[X]==0&&(*p)[Y]==0))
            fail("CYLINDRICAL_SECTION_PLANE","the original source has no proved nonconstant rational vertical planar form",source.value);
        return success(CylindricalSectionPlane{source,{(*p)[X],(*p)[Y],(*p)[One]}});
    }catch(const Failure& e){return failure<CylindricalSectionPlane>(e);}
}

Result<std::optional<CylindricalAlignedLaw>> cylindrical_aligned_law_with_work(
    const CheckedDefinition& definition,const SourceId& source,AnalysisWork& work,CylindricalCapProbe* cap_probe){
    if(cap_probe)cap_probe->possible=false;
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        CylindricalMpfrEnvironment mpfr("cylindrical aligned source");
        const auto p=original_polynomial(definition,source);
        using Law=std::optional<CylindricalAlignedLaw>;
        if(!p)return success(Law{});
        // Reuse this exact reduction on the failed orthogonal path. A possible
        // angular height still needs a separate certificate on the full host.
        if(cap_probe&&(*p)[Z]!=0&&only(*p,{Z,X,Y,RadiusSquared,XSquared,YSquared,XY})&&
           ((*p)[X]!=0||(*p)[Y]!=0||(*p)[XSquared]!=(*p)[YSquared]||(*p)[XY]!=0)){
            // An affine height passing through the axis cuts this cap on a
            // diameter. The split radial connector needs an annular chord.
            const bool plane=(*p)[XY]==0&&(*p)[XSquared]==(*p)[YSquared]&&(*p)[XSquared]==-(*p)[RadiusSquared];
            // This fixed coefficient test, like only(), compares no isolated roots.
            cap_probe->possible=!plane||(*p)[Z]*cap_probe->height!=-(*p)[One];
        }
        if((*p)[Z]!=0&&only(*p,{Z}))
            return success(Law{CylindricalAlignedLaw{source,CylindricalAlignedVariable::Height,(*p)[Z],(*p)[One]}});
        if((*p)[Radius]!=0&&only(*p,{Radius}))
            return success(Law{CylindricalAlignedLaw{source,CylindricalAlignedVariable::Radius,(*p)[Radius],(*p)[One]}});
        if((*p)[RadiusSquared]!=0&&only(*p,{RadiusSquared}))
            return success(Law{CylindricalAlignedLaw{source,CylindricalAlignedVariable::RadiusSquared,(*p)[RadiusSquared],(*p)[One]}});
        if((*p)[XSquared]!=0&&(*p)[XSquared]==(*p)[YSquared]&&only(*p,{XSquared,YSquared}))
            return success(Law{CylindricalAlignedLaw{source,CylindricalAlignedVariable::RadiusSquared,(*p)[XSquared],(*p)[One]}});
        return success(Law{});
    }catch(const Failure& e){return failure<std::optional<CylindricalAlignedLaw>>(e);}
}

Result<CylindricalHeightLaw> cylindrical_height_law_with_work(
    const CheckedDefinition& definition,const SourceId& source,bool includes_axis,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        CylindricalMpfrEnvironment mpfr("cylindrical height law");
        const auto p=original_polynomial(definition,source);
        if(!p)fail("CYLINDRICAL_HEIGHT_EXPRESSION","source has no proved physical polynomial with a valid original domain",source.value);
        if(includes_axis&&((*p)[Radius]!=0||(*p)[Cosine]!=0||(*p)[Sine]!=0))
            fail("CYLINDRICAL_HEIGHT_AXIS","remaining radial or angular source terms have no single Cartesian first derivative on the axis",source.value);
        if(!only(*p,{Z,X,Y,RadiusSquared,XSquared,YSquared,XY})||(*p)[Z]==0)
            fail("CYLINDRICAL_HEIGHT_EXPRESSION","height graph requires a nonzero constant axial derivative and a supported transverse polynomial",source.value);
        const auto mean=multiply(add((*p)[XSquared],(*p)[YSquared]),Rational(1)/2);
        const auto anisotropy=multiply(add((*p)[XSquared],-(*p)[YSquared]),Rational(1)/2);
        return success(CylindricalHeightLaw{source,(*p)[Z],(*p)[One],(*p)[X],(*p)[Y],
            add((*p)[RadiusSquared],mean),anisotropy,(*p)[XY]});
    }catch(const Failure& e){return failure<CylindricalHeightLaw>(e);}
}
}

// 2026-12-02 17:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 17:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)

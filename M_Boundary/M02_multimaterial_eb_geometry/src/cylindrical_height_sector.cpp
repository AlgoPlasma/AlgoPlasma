// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_height_sector_detail.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "planar_affine_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {
struct RadicalCosine {Rational base,multiplier;unsigned square;};
std::optional<RadicalCosine> small_cosine(CylindricalTurn turn){
    const auto j=turn.numerator(),n=turn.denominator();
    const int quadrant_sign=std::min(j,n-j)<n/4+(n%4!=0)?1:-1;
    switch(n){
    case 1:return RadicalCosine{1,0,0};
    case 2:return RadicalCosine{-1,0,0};
    case 3:return RadicalCosine{Rational(-1,2),0,0};
    case 4:return RadicalCosine{0,0,0};
    case 5:return RadicalCosine{Rational(-1,4),Rational(quadrant_sign,4),5};
    case 6:return RadicalCosine{Rational(1,2),0,0};
    case 8:return RadicalCosine{0,Rational(quadrant_sign,2),2};
    case 10:return RadicalCosine{Rational(1,4),Rational(quadrant_sign,4),5};
    case 12:return RadicalCosine{0,Rational(quadrant_sign,2),3};
    default:return {};
    }
}
}
CylindricalTurn cylindrical_double_turn(CylindricalTurn turn){
    turn=turn.periodic();
    const auto j=turn.numerator(),n=turn.denominator();
    return CylindricalTurn(j<n-j?j+j:j-(n-j),n);
}
int cylindrical_ray_affine_sign(CylindricalTurn turn,const Rational& x,const Rational& y,const Rational& c,
    AnalysisWork& work,const std::string& where){
    AnalysisScope scope(work);
    if(work.failure){const auto& d=*work.failure;fail(d.code,d.message,d.location);}
    charge_node();charge_comparison();
    if(x==0&&y==0)return CORE::sign(c);
    turn=turn.periodic();
    const auto bits=work.budget.line.maximum_coefficient_bits;
    const auto add=[&](const auto& a,const auto& b){return affine_add(a,b,bits);};
    const auto mul=[&](const auto& a,const auto& b){return affine_mul(a,b,bits);};
    if(const auto u=small_cosine(turn)){
        const auto radical_sign=[&](const Rational& a,const Rational& b){
            charge_comparison();
            const int sa=CORE::sign(a),sb=CORE::sign(b);
            if(!sa||!sb||sa==sb)return sa?sa:sb;
            return sa*CORE::sign(add(mul(a,a),-mul(u->square,mul(b,b))));
        };
        const auto j=turn.numerator(),n=turn.denominator();
        const auto e=CORE::sign(y)*(!j||j==n-j?0:j<n-j?1:-1);
        const auto d=radical_sign(add(mul(x,u->base),c),mul(x,u->multiplier));
        if(!d||!e||d==e)return d?d:e;
        // D and E have opposite signs. Compare D²-E² in Q(cos φ).
        const auto leading=add(mul(x,x),mul(y,y)),linear=mul(2,mul(x,c));
        const auto constant=add(mul(c,c),-mul(y,y));
        const auto delta=radical_sign(
            add(add(mul(leading,add(mul(u->base,u->base),mul(u->square,mul(u->multiplier,u->multiplier)))),
                mul(linear,u->base)),constant),
            mul(add(mul(2,mul(leading,u->base)),linear),u->multiplier));
        return delta>0?d:delta<0?e:0;
    }
    // For other reduced orders cos φ has degree greater than two. With at
    // least one nonzero linear coefficient, equality would contradict it.
    const auto limit=refinement_limit(work.budget.line.maximum_refinement_steps);
    const auto maximum=std::min<std::size_t>(1024,bits/4);
    if(maximum>=16){
        auto precision=std::min<std::size_t>(64,maximum);
        for(std::size_t step=0;;++step){
            charge_node();
            const auto ray=cylindrical_turn_enclosure(turn,precision,work);
            const auto i=x<0?1:0,j=y<0?1:0;
            const auto lower=add(c,add(mul(x,ray[0][i]),mul(y,ray[1][j])));
            const auto upper=add(c,add(mul(x,ray[0][1-i]),mul(y,ray[1][1-j])));
            charge_comparison();charge_comparison();
            if(lower>0)return 1;
            if(upper<0)return -1;
            if(step==limit||precision==maximum)break;
            charge_refinement();precision=std::min(maximum,2*precision);
        }
    }
    fail("CYLINDRICAL_HEIGHT_CHORD_RAY_UNRESOLVED","the directed enclosure cannot resolve the strict original form on this physical ray",where);
}
namespace {
template<class Constraint>
CylindricalExactPosition native_position(CylindricalTurn turn,const std::array<Rational,2>& coefficients,
    Constraint constraint,const std::array<Rational,2>& radial,const Rational& z,const Rational& width,AnalysisWork& work){
    AnalysisScope scope(work);
    constexpr auto where="cylindrical original ray/chord vertex";
    const auto radius=cylindrical_rational_value(radial[1]),axial=cylindrical_rational_value(z);
    CylindricalExactPosition out{{-radius,-radius,axial},{radius,radius,axial},false,{}};
    const auto bits=work.budget.line.maximum_coefficient_bits;
    const auto maximum=std::min<std::size_t>(1024,bits/4);
    const auto limit=refinement_limit(work.budget.line.maximum_refinement_steps);
    const auto multiply=[&](const auto& a,const auto& b){return affine_mul(a,b,bits);};
    const auto combine=[&](const auto& a,const auto& b){return affine_add(a,b,bits);};
    const auto& x=coefficients[0];const auto& y=coefficients[1];
    if(maximum>=16){
        // These enclosures are retained as physical endpoints. Subtracting
        // close endpoints, or lifting a steep plane, can consume another
        // mantissa even when a sign test succeeded at lower precision.
        auto precision=std::min<std::size_t>(160,maximum);
        for(std::size_t step=0;;++step){
            try{
                charge_node();
                if(step)charge_refinement();
                const auto ray=cylindrical_turn_enclosure(turn,precision,work);
                const auto i=x<0?1:0,j=y<0?1:0;
                const auto a=combine(multiply(x,ray[0][i]),multiply(y,ray[1][j]));
                const auto b=combine(multiply(x,ray[0][1-i]),multiply(y,ray[1][1-j]));
                charge_comparison();
                if(a>0||b<0){
                    const auto k=constraint(precision);
                    const std::array<Rational,4> radii{affine_div(k[0],a,bits),affine_div(k[0],b,bits),
                        affine_div(k[1],a,bits),affine_div(k[1],b,bits)};
                    const auto ends=std::minmax_element(radii.begin(),radii.end());
                    const auto low=std::max(radial[0],*ends.first),high=std::min(radial[1],*ends.second);
                    charge_comparison();
                    if(low>high)fail("CYLINDRICAL_HEIGHT_CHORD_BOUNDARY","the physical root left its certified radial interval",where);
                    for(std::size_t axis=0;axis<2;++axis){
                        const std::array<Rational,4> products{multiply(low,ray[axis][0]),multiply(low,ray[axis][1]),
                            multiply(high,ray[axis][0]),multiply(high,ray[axis][1])};
                        const auto ends=std::minmax_element(products.begin(),products.end());
                        out.lower[axis]=*ends.first;out.upper[axis]=*ends.second;
                    }
                    for(std::size_t axis=0;axis<2;++axis){
                        const auto& fixed=coefficients[axis];
                        const auto& other=coefficients[1-axis];
                        if(fixed==0)continue;
                        const auto xy0=multiply(other,out.lower[1-axis]),xy1=multiply(other,out.upper[1-axis]);
                        const auto lo=affine_div(combine(k[0],-std::max(xy0,xy1)),fixed,bits);
                        const auto hi=affine_div(combine(k[1],-std::min(xy0,xy1)),fixed,bits);
                        charge_comparison();charge_comparison();
                        out.lower[axis]=std::max(out.lower[axis],std::min(lo,hi));
                        out.upper[axis]=std::min(out.upper[axis],std::max(lo,hi));
                    }
                    charge_comparison();charge_comparison();
                    out.target_reached=out.upper[0]-out.lower[0]<=width&&out.upper[1]-out.lower[1]<=width;
                    if(out.target_reached)return out;
                }
            }catch(const Failure& e){
                if(!work.failure)throw;
                out.diagnostics.push_back(e.diagnostic);return out;
            }
            if(step==limit||precision==maximum)break;
            precision=std::min(maximum,2*precision);
        }
    }
    out.diagnostics.push_back({"CYLINDRICAL_FEATURE_PRECISION","the verified native root does not meet the requested width",where});
    return out;
}
}
CylindricalExactPosition cylindrical_native_chord_position(CylindricalTurn turn,const Rational& x,const Rational& y,
    const Rational& offset,const std::array<Rational,2>& radial,const Rational& z,const Rational& width,AnalysisWork& work){
    return native_position(turn,{cylindrical_rational_value(x),cylindrical_rational_value(y)},
        [&](std::size_t){const Rational value=-offset;return std::array<Rational,2>{value,value};},radial,z,width,work);
}
CylindricalExactPosition cylindrical_native_parabolic_position(CylindricalTurn turn,std::size_t coordinate,int sign,
    const Rational& square,const std::array<Rational,2>& radial,const Rational& z,const Rational& width,AnalysisWork& work){
    std::array<Rational,2> normal{};
    normal.at(coordinate)=1;
    const auto exact=cylindrical_exact_sqrt(square);
    return native_position(turn,normal,[&](std::size_t precision){
        auto range=exact?std::array<Rational,2>{*exact,*exact}:cylindrical_sqrt_enclosure(square,precision,work);
        if(sign<0)range={-range[1],-range[0]};
        return range;
    },radial,z,width,work);
}
}

// 2026-12-26 18:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)

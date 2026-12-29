// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_height_sector_order.hpp"
#include "cylindrical_numeric_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
using height_arithmetic::Exact;
using height_arithmetic::quadratic_sign;
// Rank an algebraic direction in the regular angular grid using its own
// Cartesian coordinates. Integer powers count whole turns without sampling a
// grid ray. Both coordinates belong to one real quadratic field after scaling.
struct QuadraticCoordinate { Rational a,b; };
struct AngularPower {
    QuadraticCoordinate x,y;
    std::size_t turns;
    bool second_half;
    bool on_axis;
};
class SectorPowerOrder {
public:
    SectorPowerOrder(const Exact& exact,Rational radicand):exact_(exact),radicand_(std::move(radicand)){}

    int orientation(CylindricalTurn turn,QuadraticCoordinate x,QuadraticCoordinate y)const{
        const auto n=turn.denominator(),j=turn.periodic().numerator();
        auto phase=make(std::move(x),std::move(y),0);
        // Compare the first few angular bits. Points on opposite sides of
        // a dyadic boundary need only this short proof, even for large n.
        const auto twice_mod=[n](std::size_t k){return k<n-k?k+k:k-(n-k);};
        const auto orientation_sign=phase.second_half==(j>=n-j)?1:-1;
        auto probe=phase;
        auto k=j;
        for(unsigned bit=0;bit<5;++bit){
            probe=compose(probe,probe);
            k=twice_mod(k);
            const bool zero=probe.on_axis&&!probe.second_half;
            if(!k)return zero?0:orientation_sign;
            if(zero)return -orientation_sign;
            if(probe.second_half!=(k>=n-k))return orientation_sign*(probe.second_half?1:-1);
        }
        auto total=make({1,0},{0,0},0);
        for(auto exponent=n;exponent;exponent/=2){
            if(exponent%2)total=compose(total,phase);
            if(exponent>1)phase=compose(phase,phase);
        }
        // total.turns=floor(n*arg(v)/(2*pi)). Its residual phase decides
        // both exact grid-ray coincidence and the opposite half-turn.
        const auto gap=total.turns>=j?total.turns-j:n-(j-total.turns);
        const auto remaining=n-gap;
        if(gap==0&&total.on_axis&&!total.second_half)return 0;
        if(gap>remaining)return -1;
        if(gap==remaining)return total.on_axis&&!total.second_half?0:-1;
        if(remaining-gap==1&&total.second_half)return total.on_axis?0:-1;
        return 1;
    }
private:
    const Exact& exact_;
    const Rational radicand_;
    QuadraticCoordinate product(const QuadraticCoordinate& u,const QuadraticCoordinate& v)const{
        return {exact_.add(exact_.mul(u.a,v.a),exact_.mul(radicand_,exact_.mul(u.b,v.b))),
                exact_.add(exact_.mul(u.a,v.b),exact_.mul(u.b,v.a))};
    }
    AngularPower make(QuadraticCoordinate x,QuadraticCoordinate y,std::size_t turns)const{
        charge_node();
        const auto sign=[&](const QuadraticCoordinate& q){return quadratic_sign(q.a,q.b,radicand_,exact_);};
        const int vertical=sign(y);
        const bool second=vertical<0||(!vertical&&sign(x)<0);
        return {std::move(x),std::move(y),turns,second,vertical==0};
    }
    AngularPower compose(const AngularPower& a,const AngularPower& b)const{
        const auto xx=product(a.x,b.x),yy=product(a.y,b.y);
        const auto xy=product(a.x,b.y),yx=product(a.y,b.x);
        auto c=make({exact_.add(xx.a,-yy.a),exact_.add(xx.b,-yy.b)},
                    {exact_.add(xy.a,yx.a),exact_.add(xy.b,yx.b)},a.turns+b.turns);
        c.turns+=a.second_half==b.second_half?a.second_half:!c.second_half;
        return c;
    }
};
int turn_determinant(CylindricalTurn a,CylindricalTurn b,const Exact& exact){
    const auto value=[](CylindricalTurn turn){
        return Rational(static_cast<unsigned long>(turn.numerator()),static_cast<unsigned long>(turn.denominator()));
    };
    Rational gap=exact.add(value(b),-value(a));
    if(gap<0)gap=exact.add(gap,1);
    if(gap==0||gap==1)return 0;
    return CORE::sign(exact.add(1,-exact.mul(2,gap)));
}
int algebraic_determinant(CylindricalTurn turn,const CylindricalHeightChordPoint& other,
    const Rational& discriminant,const Exact& exact){
    if(other.squared_xy){
        const auto& pair=*other.squared_xy;
        const auto sx=pair.sign[0],sy=pair.sign[1];
        if(!sx)return turn_determinant(turn,CylindricalTurn(sy>0?1:3,4),exact);
        if(!sy)return turn_determinant(turn,CylindricalTurn(sx>0?0:1,2),exact);
        return SectorPowerOrder(exact,exact.mul(pair.square[0],pair.square[1])).orientation(turn,
            {exact.mul(sx,pair.square[0]),0},{0,sy});
    }
    return SectorPowerOrder(exact,cylindrical_rational_value(discriminant)).orientation(turn,
        {cylindrical_rational_value(other.base[0]),cylindrical_rational_value(other.radical[0])},
        {cylindrical_rational_value(other.base[1]),cylindrical_rational_value(other.radical[1])});
}
}
int cylindrical_native_chord_order(const CylindricalHeightChordPoint& first,const Rational& first_discriminant,
    const CylindricalHeightChordPoint& second,const Rational& second_discriminant,const height_arithmetic::Exact& exact){
    if(first.axis()||second.axis())return 0;
    if(first.ray&&second.ray)return turn_determinant(first.ray->turn,second.ray->turn,exact);
    if(first.ray)return algebraic_determinant(first.ray->turn,second,second_discriminant,exact);
    return -algebraic_determinant(second.ray->turn,first,first_discriminant,exact);
}
}

// 2026-12-13 18:16 +0800 | Kunpeng Zhong | create (Codex-assisted)

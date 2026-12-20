// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_point_detail.hpp"
#include "cylindrical_angular.hpp"
#include "cylindrical_numeric_detail.hpp"
#include <cmath>

namespace algoplasma::geometry::implicit::detail {
namespace {
constexpr const char* location="cylindrical physical point";
constexpr mpfr_prec_t initial_precision=160,maximum_precision=10240;

class Number {
public:
    explicit Number(mpfr_prec_t precision){mpfr_init2(value,precision);}
    ~Number(){mpfr_clear(value);}
    Number(const Number&)=delete;
    Number& operator=(const Number&)=delete;
    mpfr_t value;
};
Integer integer(std::size_t value){
    Integer result;mpz_import(result.get_mp(),1,1,sizeof(value),0,0,&value);return result;
}
Rational fraction(CylindricalTurn turn){return Rational(integer(turn.numerator()),integer(turn.denominator()));}
void angle_at(mpfr_ptr result,CylindricalTurn turn,mpfr_rnd_t round){
    mpfr_const_pi(result,round);
    const Rational multiple=2*fraction(turn);
    mpfr_mul_q(result,result,multiple.get_mp(),round);
}
Bounds interval(mpfr_srcptr lower,mpfr_srcptr upper){
    const double l=mpfr_get_d(lower,MPFR_RNDD),u=mpfr_get_d(upper,MPFR_RNDU);
    if(!std::isfinite(l)||!std::isfinite(u)||l>u)
        fail("CYLINDRICAL_METRIC_RANGE","physical point has no finite binary64 enclosure",location);
    return {l,u};
}
Bounds exact_bound(const Rational& exact){
    charge_evaluation();
    // outward is bounded by the same capped exact coordinate representation.
    const auto bounds=outward(exact,exact);
    if(!std::isfinite(bounds.lower)||!std::isfinite(bounds.upper))
        fail("CYLINDRICAL_METRIC_RANGE","physical point has no finite binary64 enclosure",location);
    return bounds;
}
struct Angle {
    std::optional<CylindricalTurn> exact;
    Rational radians_or_tangent;
    bool cartesian=false;
    std::size_t half_turns=0;
    bool subtract=false;
};
Angle cartesian_angle(const Rational& x,const Rational& y){
    if(auto turn=exact_cylindrical_direction(x,y))return {turn,{}};
    const bool right=x>0,up=y>0;
    return {std::nullopt,abs(y/x),true,right?(up?0u:2u):1u,right!=up};
}
void enclose(const Angle& angle,mpfr_ptr lower,mpfr_ptr upper,mpfr_prec_t precision){
    charge_evaluation();
    if(angle.exact){
        angle_at(lower,*angle.exact,MPFR_RNDD);angle_at(upper,*angle.exact,MPFR_RNDU);
        return;
    }
    mpfr_set_q(lower,angle.radians_or_tangent.get_mp(),MPFR_RNDD);
    mpfr_set_q(upper,angle.radians_or_tangent.get_mp(),MPFR_RNDU);
    if(!angle.cartesian)return;
    mpfr_atan(lower,lower,MPFR_RNDD);mpfr_atan(upper,upper,MPFR_RNDU);
    if(!angle.half_turns)return;
    Number offset(precision);
    const CylindricalTurn base(angle.half_turns,2);
    angle_at(offset.value,base,MPFR_RNDD);
    if(angle.subtract){
        mpfr_sub(offset.value,offset.value,upper,MPFR_RNDD);
        angle_at(upper,base,MPFR_RNDU);
        mpfr_sub(upper,upper,lower,MPFR_RNDU);
        mpfr_set(lower,offset.value,MPFR_RNDD);
    }else{
        mpfr_add(lower,offset.value,lower,MPFR_RNDD);
        angle_at(offset.value,base,MPFR_RNDU);
        mpfr_add(upper,offset.value,upper,MPFR_RNDU);
    }
}
int compare_angle(const Angle& point,CylindricalTurn ray,AnalysisWork& work){
    if(point.exact){
        charge_comparison();const auto a=fraction(*point.exact),b=fraction(ray);
        return a<b?-1:a>b?1:0;
    }
    const auto retries=refinement_limit(work.budget.line.maximum_refinement_steps);
    std::size_t step=0;
    for(mpfr_prec_t precision=initial_precision;precision<=maximum_precision;precision*=2){
        Number low(precision),high(precision),reference(precision);
        enclose(point,low.value,high.value,precision);
        charge_evaluation();charge_comparison();
        angle_at(reference.value,ray,MPFR_RNDU);
        if(mpfr_cmp(low.value,reference.value)>0)return 1;
        angle_at(reference.value,ray,MPFR_RNDD);
        if(mpfr_cmp(high.value,reference.value)<0)return -1;
        if(step==retries||precision==maximum_precision)break;
        charge_refinement();++step;
    }
    fail("CYLINDRICAL_ANGLE_UNRESOLVED","cannot separate the actual angle from this exact grid ray",location);
}
std::pair<std::size_t,bool> angular_address(const Angle& point,const CylindricalGrid& grid,AnalysisWork& work){
    if(point.exact&&!point.exact->numerator())return {0,true};
    std::size_t lo=0,hi=grid.shape[1];
    while(hi-lo>1){
        charge_node();const auto middle=lo+(hi-lo)/2;
        const auto relative=compare_angle(point,grid.turn(middle),work);
        if(!relative)return {middle,true};
        if(relative>0)lo=middle;
        else hi=middle;
    }
    return {lo,false};
}
Bounds positive_radius(const CylindricalPointAddress& point){
    Number lo(initial_precision),hi(initial_precision);
    charge_evaluation();
    mpfr_set_q(lo.value,point.radius_squared.get_mp(),MPFR_RNDD);
    mpfr_set_q(hi.value,point.radius_squared.get_mp(),MPFR_RNDU);
    mpfr_sqrt(lo.value,lo.value,MPFR_RNDD);mpfr_sqrt(hi.value,hi.value,MPFR_RNDU);
    return interval(lo.value,hi.value);
}
}
std::optional<CylindricalTurn> exact_cylindrical_direction(const Rational& x,const Rational& y){
    if(x==0&&y==0)return {};
    if(y==0)return CylindricalTurn(x>0?0:4,8);
    if(x==0)return CylindricalTurn(y>0?2:6,8);
    if(x==y)return CylindricalTurn(x>0?1:5,8);
    if(x==-y)return CylindricalTurn(x>0?7:3,8);
    return {};
}
Result<CylindricalPointAddress> cylindrical_locate_point_with_work(
    const CylindricalGrid& grid,const CylindricalPhysicalPoint& point,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        CylindricalMpfrEnvironment environment(location);
        if(!grid.shape[1])fail("CYLINDRICAL_ADDRESS","point requires a built cylindrical grid",location);
        const auto& a=point.values[0];const auto& b=point.values[1];
        charge_record(9);charge_node();
        for(const auto& coordinate:point.values)
            if(mpz_sizeinbase(mpq_numref(coordinate.get_mp()),2)>4096||
                mpz_sizeinbase(mpq_denref(coordinate.get_mp()),2)>4096)
                fail("LINE_COEFFICIENT_BUDGET","exact physical point exceeds the coefficient bit budget",location);
        const bool cart=point.coordinates==Coordinates::XYZ;
        if(!cart&&!cylindrical_coordinates(point.coordinates))
            fail("CYLINDRICAL_SOURCE_COORDINATES","unknown physical point coordinates",location);
        if(!cart&&a<0)fail("CYLINDRICAL_RADIUS","physical radius must be nonnegative",location);
        CylindricalPointAddress out{point,cart?Rational(a*a+b*b):Rational(a*a),{},grid.shape[1],0,false};
        out.angular_edges=grid.angular_edges;
        if(out.axis())return success(std::move(out));
        if(!cart&&b<0)fail("CYLINDRICAL_POINT_ANGLE","physical radians must be in the principal complete turn",location);
        const auto angle=cart?cartesian_angle(a,b):Angle{b==0?std::optional<CylindricalTurn>(CylindricalTurn{}):std::nullopt,b};
        if(!cart&&!angle.exact&&compare_angle(angle,CylindricalTurn(1,1),work)>=0)
            fail("CYLINDRICAL_POINT_ANGLE","physical radians must be in the principal complete turn",location);
        const auto [ordinal,knot]=angular_address(angle,grid,work);
        out.angular=ordinal;out.angular_knot=knot;
        Number lo(initial_precision),hi(initial_precision);
        enclose(angle,lo.value,hi.value,initial_precision);out.radians=interval(lo.value,hi.value);
        return success(std::move(out));
    }catch(const Failure& e){return failure<CylindricalPointAddress>(e);}
}
Result<Box> cylindrical_source_point_box_with_work(const CylindricalPointAddress& point,Coordinates source,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        CylindricalMpfrEnvironment environment(location);
        charge_record(3);
        const auto& original=point.original;
        const auto z=exact_bound(point.height());
        if(source==Coordinates::XYZ){
            if(original.coordinates==Coordinates::XYZ)
                return success(Box{{exact_bound(original.values[0]),exact_bound(original.values[1]),z}});
            if(point.axis())return success(Box{{Bounds{},Bounds{},z}});
            const auto r=exact_bound(original.values[0]);
            const ibex::Interval radius(r.lower,r.upper),theta(point.radians.lower,point.radians.upper);
            charge_evaluation();
            const auto x=radius*ibex::cos(theta),y=radius*ibex::sin(theta);
            if(!finite(x)||!finite(y))fail("CYLINDRICAL_METRIC_RANGE","point conversion lacks a finite XYZ enclosure",location);
            return success(Box{{{x.lb(),x.ub()},{y.lb(),y.ub()},z}});
        }
        if(!cylindrical_coordinates(source))fail("CYLINDRICAL_SOURCE_COORDINATES","unknown source coordinates",location);
        const auto radius=point.axis()?Bounds{}:
            original.coordinates==Coordinates::XYZ?positive_radius(point):exact_bound(original.values[0]);
        return success(Box{{radius,point.radians,z}});
    }catch(const Failure& e){return failure<Box>(e);}
}
}

// 2026-12-02 17:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)

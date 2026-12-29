// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_quadric.hpp"
#include "cylindrical_height_arithmetic.hpp"
#include "cylindrical_numeric_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail::polar {
namespace {
using Location=CylindricalLocation;
using Point=CylindricalPointAddress;
using height_arithmetic::Exact;
using Id=std::size_t;
struct Query {
    const CylindricalHeightSupport& support;
    const Point& point;
    AnalysisWork& work;
    const Atlas& atlas=*support.polar;
    int side()const{
        const auto s=cylindrical_height_sign(support.proof.law,point,work);
        return (s==Sign::Zero?0:s==Sign::Negative?-1:1)*atlas.orientation;
    }
    bool angular(Id j,bool fixed)const{
        if(point.axis())return true;
        const auto& a=atlas.rays.at(j).direction;
        const auto turn=cylindrical_transverse_sign(-a[1],a[0],point,work);
        if(fixed)return !turn&&cylindrical_transverse_sign(a[0],a[1],point,work)>0;
        if(turn<0)return false;
        const auto& b=atlas.rays.at(j+1).direction;
        return cylindrical_transverse_sign(-b[1],b[0],point,work)<=0;
    }
    // An auxiliary box boundary is an internal partition only. Its use for
    // selecting a connected component never changes a physical incidence.
    bool contains(Index key,int fixed=-1,int high=0,int along=-1)const{
        charge_node();
        if(fixed>=0&&fixed<3)key[fixed]+=high;
        const auto upper=[&](int axis){return key[axis]+(axis!=fixed&&(along<0||along==axis));};
        const auto& r=point.radius_squared;
        const auto& z=point.height();
        charge_comparison();charge_comparison();
        if(r<atlas.radius_squared.at(key[0])||r>atlas.radius_squared.at(upper(0))||
           z<atlas.z.at(key[2])||z>atlas.z.at(upper(2)))return false;
        return angular(key[1],key[1]==upper(1));
    }
    bool matches(const Vertex& v)const{
        return contains(v.knot,-1,0,v.along)&&(v.along==3||side()==0);
    }
};
struct Locate {
    const Atlas& atlas;
    AnalysisWork& work;
    Exact exact;
    std::size_t precision;
    Rational sq(const Rational& a)const{return exact.mul(a,a);}
    Bound root(const Rational& a)const{
        if(auto r=cylindrical_exact_sqrt(a))return {*r,*r};
        return cylindrical_sqrt_enclosure(a,precision,work);
    }
    Bound scalar(const Rational& a)const{return {cylindrical_rational_value(a),cylindrical_rational_value(a)};}
    std::array<Bound,3> operator()(Vertex v)const{
        const auto [i,j,k]=v.knot;
        const auto& ray=atlas.rays.at(j);
        const auto& c=atlas.centre;
        const auto& u=ray.direction;
        const auto& r2=atlas.radius_squared.at(i);
        const auto& z=atlas.z.at(k);
        const auto d=exact.add(atlas.offset_squared,-atlas.square);
        const auto w=exact.add(d,exact.mul(atlas.axial_weight,sq(exact.add(z,-c[2]))));
        const auto& d2=atlas.offset_squared;
        std::array<Bound,3> result;
        result[2]=scalar(z);
        if(v.along==1){
            const auto dot=exact.div(exact.add(w,r2),2);
            const auto det=[&](const Vector& p){return exact.add(exact.mul(c[0],p[1]),-exact.mul(c[1],p[0]));};
            int side=CORE::sign(det(u));
            if(!side)side=CORE::sign(det(atlas.rays.at(j+1).direction));
            const auto cross=exact.scale(side,root(exact.add(exact.mul(d2,r2),-sq(dot))));
            for(int a=0;a<2;++a)result[a]=exact.sum(scalar(exact.div(exact.mul(c[a],dot),d2)),
                exact.scale(exact.div(a?cylindrical_rational_value(c[0]):-c[1],d2),cross));
            return result;
        }
        const auto norm=exact.add(sq(u[0]),sq(u[1]));
        auto scale=root(exact.div(r2,norm));
        if(v.along==0){
            const auto& m2=ray.projection_squared;
            const auto slope=ray.sign>0&&r2<m2?-1:1;
            const auto branch=root(exact.div(exact.add(m2,-w),norm));
            const auto m=exact.div(exact.add(exact.mul(u[0],c[0]),exact.mul(u[1],c[1])),norm);
            scale=exact.sum(scalar(m),exact.scale(slope,branch));
        }
        for(int a=0;a<2;++a)result[a]=exact.scale(u[a],scale);
        if(v.along==2){
            const auto cross=exact.scale(2*ray.sign,root(exact.mul(r2,ray.projection_squared)));
            const auto square=exact.scale(exact.div(1,atlas.axial_weight),
                exact.sum(scalar(-exact.add(r2,d)),cross));
            if(square[1]<0)fail("CYLINDRICAL_QUADRIC_PROOF","negative height radicand","polar vertex");
            const Bound height{root(std::max(Rational(0),square[0]))[0],root(square[1])[1]};
            result[2]=exact.sum(scalar(c[2]),exact.scale(z<c[2]?-1:1,height));
        }
        return result;
    }
};
} // namespace

CylindricalPointLocation in_body(const CylindricalHeightSupport& h,Id row,const Point& p,
                                 CylindricalPointLocation loc,AnalysisWork& work){
    if(loc.location==Location::Outside)return loc;
    Query query{h,p,work};
    const int side=query.side();
    const auto sign=h.volumes.at(row)==CylindricalHeightTrim::Below?-1:1;
    if(side&&side!=sign*h.polar->orientation)return {};
    for(auto i:h.polar->bodies.at(row))if(query.contains(h.polar->boxes.at(i).lower)){
        if(!side)loc.location=Location::Boundary;
        return loc;
    }
    return {};
}
CylindricalPointLocation on_face(const CylindricalHeightSupport& h,Id row,const Point& p,
                                CylindricalPointLocation loc,AnalysisWork& work){
    if(loc.location==Location::Outside)return loc;
    Query query{h,p,work};
    const auto sign=query.side();
    for(const auto& panel:h.polar->faces.at(row)){
        if(sign&&sign!=panel.sign)continue;
        if(!query.contains(h.polar->boxes.at(panel.box).lower,panel.axis,panel.upper))continue;
        if(!sign&&panel.sign)loc.location=Location::Boundary;
        return loc;
    }
    return {};
}
Location at_vertex(const CylindricalHeightSupport& h,Id id,const Point& p,AnalysisWork& work){
    return Query{h,p,work}.matches(h.polar->points.at(id))?Location::Interior:Location::Outside;
}
Location on_curve(const CylindricalHeightSupport& h,Id id,const Point& p,AnalysisWork& work){
    const Query q{h,p,work};
    const auto& chain=h.polar->curves.at(id);
    for(const auto end:chain.ends)if(end&&q.matches(h.polar->points.at(*end)))return Location::Boundary;
    const auto side=q.side();
    for(const auto& piece:chain.pieces){
        if(side!=piece.sign)continue;
        if(side?q.contains(piece.knot,-1,0,piece.along):q.contains(piece.knot,piece.along))
            return Location::Interior;
    }
    return Location::Outside;
}
CylindricalFeaturePosition position(const Atlas& atlas,Id id,const Rational& width,AnalysisWork& work){
    const auto bits=work.budget.line.maximum_coefficient_bits;
    const auto maximum=std::max<std::size_t>(16,std::min<std::size_t>(1024,bits/4));
    auto precision=std::min<std::size_t>(128,maximum);
    for(std::size_t step=0;;++step){
        charge_node();charge_record(30);
        Locate evaluate{atlas,work,Exact(bits),precision};
        const auto ranges=evaluate(atlas.points.at(id));
        CylindricalFeaturePosition result{true,{},{},{}};
        for(int a=0;a<3;++a){
            const auto& r=ranges[a];
            result.target_reached&=evaluate.exact.add(r[1],-r[0])<=width;
            result.lower[a]=text(r[0]);result.upper[a]=text(r[1]);
        }
        if(result.target_reached)return result;
        if(precision==maximum||step==work.budget.line.maximum_refinement_steps){
            result.diagnostics.push_back({"CYLINDRICAL_FEATURE_PRECISION",
                "shifted quadric vertex enclosure exceeds the original width request","polar vertex"});
            return result;
        }
        charge_refinement();precision=std::min(2*precision,maximum);
    }
}
} // namespace algoplasma::geometry::implicit::detail::polar

// 2026-12-27 14:24 +0800 | Kunpeng Zhong | create (Codex-assisted)

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "moments_detail.hpp"
#include "cylindrical_height_proof.hpp"
#include <boost/multiprecision/mpfr.hpp>

namespace algoplasma::geometry::implicit::detail::integration::chord {
// Opposite walls of a near-tangent region may round to the same radius.
// Form the small physical displacements and Jacobians before converting to
// the ordinary chart precision. All inputs are retained G.T coefficients,
// native rays, vertex coordinates or original bounds.
using Wide=boost::multiprecision::number<boost::multiprecision::mpfr_float_backend<50>,
                                       boost::multiprecision::et_off>;
using Triple=std::array<Wide,3>;
using Partition=CylindricalHeightChordPartition;
using Edge=CylindricalHeightChordEdge;
using Kind=CylindricalHeightChordEdgeKind;

inline Wide wide(const Rational& q){
    const auto s=q.get_str();
    const auto k=s.find('/');
    if(k==std::string::npos)return Wide(s);
    return Wide(s.substr(0,k))/Wide(s.substr(k+1));
}
inline const Wide& turn(){
    static const Wide full=2*acos(Wide(-1));
    return full;
}
// Exactly cardinal directions have a zero Cartesian component. Avoid
// turning the rounding residue of sin(pi) into a spurious tiny moment.
inline std::pair<Wide,Wide> unit(const Wide& a){
    if(a==0||a==turn())return {1,0};
    if(a==turn()/4)return {0,1};
    if(a==turn()/2)return {-1,0};
    if(a==3*turn()/4)return {0,-1};
    return {cos(a),sin(a)};
}
struct Point {
    Wide x,y,phi,r;
};
inline Point point(const Partition& p,std::size_t i){
    const auto& v=p.points.at(i);
    Wide x,y;
    if(v.ray){
        const auto& ray=*v.ray;
        const Wide a=turn()*ray.turn.numerator()/ray.turn.denominator();
        if(v.radius_squared){
            const Wide r=sqrt(wide(*v.radius_squared));
            const auto [c,s]=unit(a);
            return {r*c,r*s,a,r};
        }
        if(!ray.xy)throw MissingSupport("missing chord endpoint");
        const auto coordinate=[](const auto& range)->Wide{
            const Wide l=wide(range[0]),h=wide(range[1]);
            return (l+h)/2;
        };
        x=coordinate((*ray.xy)[0]);
        y=coordinate((*ray.xy)[1]);
        return {x,y,a,sqrt(x*x+y*y)};
    }
    if(v.squared_xy){
        const auto& q=*v.squared_xy;
        x=q.sign[0]*sqrt(wide(q.square[0]));
        y=q.sign[1]*sqrt(wide(q.square[1]));
    }else{
        const Wide root=sqrt(wide(p.discriminant_at(i)));
        x=wide(v.base[0])+wide(v.radical[0])*root;
        y=wide(v.base[1])+wide(v.radical[1])*root;
    }
    Wide a=atan2(y,x);
    if(a<0)a+=turn();
    return {x,y,a,sqrt(x*x+y*y)};
}

struct Height {
    Wide c,x,y,u,v,xy;
    int sign;
    explicit Height(const CylindricalHeightLaw& h):sign(h.axial>0?1:-1){
        const Wide s=h.axial==0?Wide(0):-1/wide(h.axial);
        const Wide r=s*wide(h.radial_squared),d=s*wide(h.anisotropy);
        c=s*wide(h.constant);
        x=s*wide(h.x);y=s*wide(h.y);
        u=r+d;v=r-d;xy=s*wide(h.xy);
    }
    Wide z(const Wide& a,const Wide& b)const{return c+a*(x+u*a+xy*b)+b*(y+v*b);}
};
struct Arc {
    Wide r{},nx{},ny{},offset{};
    Arc(const Partition& p,const Edge* edge){
        if(!edge)return;
        const auto a=point(p,edge->endpoints[0]);
        if(edge->kind==Kind::Circle){r=a.r;return;}
        const auto b=point(p,edge->endpoints[1]);
        nx=b.y-a.y;ny=a.x-b.x;
        offset=nx*a.x+ny*a.y;
    }
    Wide radius(const Wide& c,const Wide& s)const{
        if(!nx&&!ny)return r;
        return offset/(nx*c+ny*s);
    }
};

struct Sample {Triple x,normal;};
template<class Map>
void append(MomentWork& work,Surface& out,Map map,bool fiber,int weight=1,bool affine=false){
    work.point();
    const auto centre=map(Wide(.5),Wide(.5)).x;
    Vec origin{};
    for(int i=0;i<3;++i)origin[i]=double(centre[i]);
    out.charts.push_back({[=](Real u,Real v){
        const auto q=map(Wide(u),Wide(v));
        Metric m{};
        for(int i=0;i<3;++i){
            m.x[i]=Real(q.x[i]-origin[i]);
            m.normal[i]=Real(q.normal[i]);
        }
        return m;
    },affine,weight,origin,false,fiber?Chart::Rule::LinearFiber:Chart::Rule::SmoothStrip});
}

// With a small axial coefficient, form the lifted points before
// subtracting the chart origin. Triangles still use polynomial quadrature.
inline void plane_walk(MomentWork& work,Surface& out,const Partition& p,
                       const std::vector<CylindricalHeightChordUse>& loop,
                       const CylindricalHeightLaw& law,const Rational* cap){
    const Height h(law);
    const bool fixed=cap!=nullptr;
    const Wide z=cap?wide(*cap):Wide(0);
    const auto metric=[=](const Wide& x,const Wide& y,const Wide& area){
        if(fixed)return Sample{{x,y,z},{0,0,area}};
        const Wide n=h.sign*area;
        return Sample{{x,y,h.z(x,y)},{-h.x*n,-h.y*n,n}};
    };
    const auto first=loop.front();
    const auto anchor=p.edges.at(first.edge).endpoints[!first.forward];
    const auto root=point(p,anchor);
    for(const auto& use:loop){
        const auto& edge=p.edges.at(use.edge);
        const auto i=edge.endpoints[!use.forward],j=edge.endpoints[use.forward];
        auto a=point(p,i),b=point(p,j);
        if(i!=anchor&&j!=anchor){
            const Wide ax=a.x-root.x,ay=a.y-root.y,bx=b.x-root.x,by=b.y-root.y;
            const Wide det=ax*by-ay*bx;
            if(det!=0)append(work,out,[=](Wide u,Wide v){
                return metric(root.x+v*(ax+u*(bx-ax)),root.y+v*(ay+u*(by-ay)),abs(det)*v);
            },false,det>0?1:-1,true);
        }
        if(edge.kind!=Kind::Circle)continue;
        if(!use.forward)std::swap(a,b);
        const Wide width=b.phi>a.phi?b.phi-a.phi:b.phi+turn()-a.phi;
        if(!(width>0&&width<=turn()/2))throw MissingSupport("invalid circular segment");
        append(work,out,[=](Wide u,Wide v){
            const Wide half=u*width/2,s=sin(half),mid=a.phi+half;
            return metric(a.x-2*a.r*v*s*sin(mid),a.y+2*a.r*v*s*cos(mid),2*a.r*a.r*v*s*s*width);
        },false,use.forward?1:-1);
        out.charts.back().rule=Chart::Rule::AffineFiber;
    }
}

inline void region(MomentWork& work,Surface& out,const Partition& p,const CylindricalHeightLaw& law,
                   const Edge* outer,const Edge* inner,std::size_t start,std::size_t end,
                   const Rational* level){
    const Wide a=point(p,start).phi,b=point(p,end).phi;
    const Wide width=b>a?b-a:b+turn()-a;
    if(!(width>0&&width<=turn()/2))throw MissingSupport("invalid narrow chord angle");
    const Arc low(p,inner),high(p,outer);
    const Height h(law);
    const bool cap=level!=nullptr;
    const Wide fixed=cap?wide(*level):Wide(0);
    append(work,out,[=](Wide u,Wide v){
        const auto [c,s]=unit(a+width*v);
        const Wide l=low.radius(c,s),span=high.radius(c,s)-l;
        if(!(span>0))throw MissingSupport("unresolved narrow chord thickness");
        const Wide radius=l+span*u,x=radius*c,y=radius*s;
        const Wide area=radius*span*width;
        if(cap)return Sample{{x,y,fixed},{0,0,area}};
        const Wide z=h.z(x,y),weight=h.sign*area;
        return Sample{{x,y,z},{-(h.x+2*h.u*x+h.xy*y)*weight,
                               -(h.y+2*h.v*y+h.xy*x)*weight,weight}};
    },false);
}

inline void lateral(MomentWork& work,Surface& out,const Partition& p,const CylindricalHeightLaw& law,
                    const Edge& edge,const Rational& bottom,const Rational& top,bool partial,bool below){
    const auto a=point(p,edge.endpoints[0]),b=point(p,edge.endpoints[1]);
    const bool circle=edge.kind==Kind::Circle;
    const Wide width=circle?(b.phi>a.phi?b.phi-a.phi:b.phi+turn()-a.phi):b.r-a.r;
    const Wide lo=wide(bottom),hi=wide(top);
    const Height h(law);
    append(work,out,[=](Wide u,Wide v){
        const auto [c,s]=unit(circle?a.phi+width*u:b.phi);
        const Wide r=circle?a.r:a.r+width*u,x=r*c,y=r*s;
        const Wide low=partial&&!below?h.z(x,y):lo;
        const Wide high=partial&&below?h.z(x,y):hi;
        if(!(width>0&&high>low))throw MissingSupport("unresolved narrow lateral strip");
        const Wide area=width*(high-low);
        const Triple pos{x,y,low+v*(high-low)};
        if(circle)return Sample{pos,{area*r*c,area*r*s,0}};
        return Sample{pos,{-area*s,area*c,0}};
    },true);
}
} // namespace algoplasma::geometry::implicit::detail::integration::chord

// 2026-12-26 18:43 +0800 | Kunpeng Zhong | create (Codex-assisted)

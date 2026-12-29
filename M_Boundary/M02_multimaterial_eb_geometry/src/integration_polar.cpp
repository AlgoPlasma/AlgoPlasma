// SPDX-License-Identifier: GPL-3.0-only
#include "integration_support.hpp"
#include "cylindrical_quadric.hpp"
#include <algorithm>
#include <cmath>

namespace algoplasma::geometry::implicit::detail::integration {
namespace {
const Real pi=std::acos(-1.L);
Real value(const Rational& q){return number(q.get_str());}
Real root(Real q){
    if(!(q>=0))throw MissingSupport("unresolved polar chart endpoint");
    return std::sqrt(q);
}
Real width(Real a,Real b){
    if(!(b>a))throw MissingSupport("unresolved polar chart width");
    return b-a;
}

// beta is the absolute azimuthal displacement from the centre ray.
// w=sqrt(k)*abs(z-c), k the original axial weight. Both increase away
// from the equatorial nearest ray. The two native sides can be reversed.
struct Window {
    Real a,b,c,d,R,K;
    int angular,vertical,orientation;
    Real beta[2],w[2],projection[2];

    Window(const polar::Atlas& atlas,const polar::Box& box){
        const auto j=box.lower[1],k=box.lower[2];
        a=value(atlas.centre[0]);b=value(atlas.centre[1]);c=value(atlas.centre[2]);
        d=root(value(atlas.offset_squared));R=root(value(atlas.square));K=root(value(atlas.axial_weight));
        orientation=atlas.orientation;
        for(unsigned end=0;end<2;++end){
            const auto& ray=atlas.rays.at(j+end);
            const Real x=value(ray.direction[0]),y=value(ray.direction[1]);
            beta[end]=std::atan2(std::abs(a*y-b*x),a*x+b*y);
            projection[end]=ray.sign*root(value(ray.projection_squared));
            w[end]=K*value(atlas.z.at(k+end)-atlas.centre[2]);
        }
        angular=beta[1]>beta[0]?1:-1;
        if(angular<0){std::swap(beta[0],beta[1]);std::swap(projection[0],projection[1]);}
        vertical=w[1]>0?1:-1;
        if(vertical<0){const auto t=-w[0];w[0]=-w[1];w[1]=t;}
        width(beta[0],beta[1]);width(w[0],w[1]);
    }
    Vec direction(Real cosine,Real sine)const{
        const auto y=angular*sine;
        return {(a*cosine-b*y)/d,(b*cosine+a*y)/d,0};
    }
    Vec direction(Real angle)const{return direction(std::cos(angle),std::sin(angle));}
    Real level(Real h)const{return c+vertical*h/K;}
    Real angle(Real r,Real h)const{
        const Real D=(R-r+d)*(R+r-d)-h*h,E=h*h-(R-r-d)*(R+r+d);
        return std::atan2(root(D*E),r*r+d*d+h*h-R*R);
    }
    Real altitude(Real r,int side)const{
        return root(R*R-d*d+r*(2*projection[side]-r));
    }
};

struct Strip {
    Real first,last;
    unsigned entered,left; // Event bits on the first and last radial edge.
    unsigned mask; // phi + 2*z, sorted by increasing beta and |z-c|.
    bool inside(unsigned ray,unsigned level)const{return mask&(1u<<(ray+2*level));}
    // At a radial event an inverse-angle or inverse-height endpoint can
    // open as sqrt(distance). A double sine endpoint map restores smoothness.
    std::pair<Real,Real> at(Real u)const{
        const Real a=pi*u/2,b=std::sin(a);
        const auto span=last-first;
        return {first+span*b*b,span*pi*std::sin(pi*u)/2};
    }
};

void wall(Surface& out,const Window& h,const Strip& strip,const polar::Panel& face){
    const bool selected=face.sign<0;
    const int fixed=face.axis==2?face.upper^(h.vertical<0):face.upper^(h.angular<0);
    const auto side=[&](int end){
        return face.axis==2?strip.inside(end,fixed):strip.inside(fixed,end);
    };
    const bool left=side(0)==selected,right=side(1)==selected;
    if(!left&&!right)return;
    const bool full=left&&right;
    if(face.axis==2){
        const Real w=h.w[fixed],z=h.level(w);
        out.charts.push_back({[=](Real u,Real v){
            const auto [r,dr]=strip.at(u);
            const auto lo=left?h.beta[0]:h.angle(r,w),hi=right?h.beta[1]:h.angle(r,w);
            const auto e=h.direction(lo+v*width(lo,hi));
            return Metric{{r*e[0],r*e[1],z},{0,0,r*dr*(hi-lo)}};
        },false,1,{},false,Chart::Rule::SmoothStrip});
        return;
    }
    const auto e=h.direction(h.beta[fixed]);
    out.charts.push_back({[=](Real u,Real v){
        const auto line=full?std::pair{strip.first+u*(strip.last-strip.first),strip.last-strip.first}:strip.at(u);
        const auto [r,dr]=line;
        const auto lo=left?h.w[0]:h.altitude(r,fixed),hi=right?h.w[1]:h.altitude(r,fixed);
        const auto area=dr*width(lo,hi)/h.K;
        return Metric{{r*e[0],r*e[1],h.level(lo+v*(hi-lo))},{-e[1]*area,e[0]*area,0}};
    },full,1,{},false,Chart::Rule::LinearFiber});
}

void cylinder(Surface& out,const Window& h,Real r,unsigned mask,const polar::Panel& face){
    if(!r)return;
    std::vector<Real> cuts{h.beta[0],h.beta[1]};
    for(int k=0;k<2;++k){
        const auto ends=(mask>>(2*k))&3u;
        if(ends==1||ends==2)cuts.push_back(h.angle(r,h.w[k]));
    }
    std::sort(cuts.begin(),cuts.end());
    for(unsigned i=1;i<cuts.size();++i){
        const Real low=cuts[i-1],span=width(low,cuts[i]);
        // beta increases towards the exterior. Each included cap trace
        // flips exactly the corresponding bit of the vertical fiber.
        const bool left=bool(mask&1)==(face.sign<0),right=bool(mask&4)==(face.sign<0);
        if(left||right){
            out.charts.push_back({[=](Real u,Real v){
                const auto t=std::sin(pi*u/2);
                const auto phi=low+span*t*t;
                const auto e=h.direction(phi);
                const auto cut=left&&right?0:root(h.R*h.R-r*r-h.d*h.d+2*r*h.d*std::cos(phi));
                const auto bottom=left?h.w[0]:cut,top=right?h.w[1]:cut;
                const auto area=r*span*pi/2*std::sin(pi*u)*width(bottom,top)/h.K;
                return Metric{{r*e[0],r*e[1],h.level(bottom+v*(top-bottom))},{e[0]*area,e[1]*area,0}};
            },false,1,{},false,Chart::Rule::LinearFiber});
        }
        // The upper cap leaves the inside first as beta increases.
        if((mask&4)&&!(mask&8))mask^=4;
        else if((mask&1)&&!(mask&2))mask^=1;
    }
}

// For a given r put U=2 sqrt(rd) sin(beta/2), V=2 sqrt(rd) cos(beta/2).
// On the EB, U²+w²=R²-(r-d)² and w²-V²=R²-(r+d)². The two charts use
// t=atan2(U,w) near the centre ray and t=log(V+w) near the opposite ray.
// Thus dU/w=dt or dV/w=dt. In either chart the equator w=0 is regular.
// The Atlas bits specify whether each end belongs to a ray or a z cap.
void embedded(Surface& out,const Window& h,const Strip& strip){
    if(strip.mask==0||strip.mask==15)return;
    const bool start_ray=!strip.inside(0,1),stop_ray=strip.inside(1,0);
    const bool back=h.beta[1]>.75L*pi;
    const bool saddle=back&&h.beta[1]==pi&&h.w[0]==0&&((strip.entered|strip.left)&2);
    // At the opposite equatorial saddle the lower bound V+w vanishes.
    // Map distance to the cut quadratically and use two triangles in
    // (sqrt(distance), V+w). Their Jacobian cancels the 1/(V+w) pole
    // without introducing a logarithmic endpoint into the quadrature.
    for(int triangle=0;triangle<=(saddle?1:0);++triangle){
        out.charts.push_back({[=](Real u,Real v){
            Real sub=1;
            if(saddle){
                sub=u;
                if(triangle)v*=u;
                else {u*=v;v=sub;}
            }
            const bool upper=saddle&&(strip.left&2);
            const auto [r,dr]=strip.at(upper?1-u:u);
            Real P=(h.R-r-h.d)*(h.R+r+h.d);
            if(saddle){
                // Form P from distance to the certified stationary event
                // even for offsets smaller than one ulp of the radius.
                const auto span=strip.last-strip.first;
                const auto fraction=std::sin(pi*u/2);
                const auto delta=(upper?-span:span)*fraction*fraction;
                P=-delta*(2*h.R+delta);
            }
            const Real scale=2*root(r*h.d),L=(h.R-r+h.d)*(h.R+r-h.d);
            const auto parameter=[&](int i,bool ray){
                const auto w=!ray?h.w[1-i]:saddle&&i?root(P):h.altitude(r,i);
                if(back){
                    const auto V=ray?(h.beta[i]==pi?0:scale*std::cos(h.beta[i]/2)):root(w*w-P);
                    return saddle?V+w:std::log(V+w);
                }
                const auto U=ray?scale*std::sin(h.beta[i]/2):root(L-w*w);
                return std::atan2(U,w);
            };
            const auto start=parameter(0,start_ray),stop=parameter(1,stop_ray);
            Real span=back?width(stop,start):width(start,stop);
            const Real t=saddle?stop+span*v:start+(stop-start)*v;
            Real U,V,w;
            if(back){
                const Real s=saddle?t:std::exp(t);
                if(saddle)span*=sub/s;
                V=(s-P/s)/2;w=(s+P/s)/2;U=root(scale*scale-V*V);
            }else{
                U=root(L)*std::sin(t);w=root(L)*std::cos(t);V=root(scale*scale-U*U);
            }
            if(!(w>0&&U>0&&V>0))throw MissingSupport("unresolved polar chart interior");
            const auto e=h.direction((V*V-U*U)/(scale*scale),2*U*V/(scale*scale));
            const Real x=r*e[0],y=r*e[1],area=2*h.orientation*r*dr*span/(h.K*(back?U:V));
            return Metric{{x,y,h.level(w)},{(x-h.a)*area,(y-h.b)*area,h.vertical*h.K*w*area}};
        },false,1,{},false,Chart::Rule::SmoothStrip});
    }
}

void append(Surface& out,const polar::Atlas& atlas,const polar::Panel& panel){
    const auto& box=atlas.boxes.at(panel.box);
    const Window window(atlas,box);
    std::array<Real,2> r;
    for(unsigned end=0;end<2;++end)
        r[end]=root(value(atlas.radius_squared.at(box.lower[0]+end)));
    const auto orient=[&](unsigned bits){
        unsigned result=0;
        for(unsigned i=0;i<4;++i)if(bits&(1u<<i))
            result|=1u<<(i^(window.angular<0?1:0)^(window.vertical<0?2:0));
        return result;
    };
    const auto end_mask=[&](unsigned end){
        unsigned bits=0;
        for(unsigned i=0;i<4;++i)if(box.inside&(1u<<(2*i+end)))bits|=1u<<i;
        return orient(bits);
    };
    if(panel.axis==0){
        cylinder(out,window,r[panel.upper],end_mask(panel.upper),panel);
        return;
    }
    // G.T has ordered the events and certified each open band. Converting
    // endpoints to working precision may never merge two distinct bands.
    Real low=r[0];
    unsigned mask=end_mask(0),previous=0;
    const auto append_band=[&](Real high,unsigned event){
        if(!(high>low))throw MissingSupport("working precision collapses a certified polar interval");
        const Strip strip{low,high,previous,event,mask};
        if(panel.axis==3)embedded(out,window,strip);
        else wall(out,window,strip,panel);
        previous=event;
        low=high;
    };
    for(const auto& cut:box.radial_cuts){
        append_band((value(cut.radius[0])+value(cut.radius[1]))/2,orient(cut.changed));
        mask=orient(cut.inside);
    }
    append_band(r[1],0);
}
}

void polar_surface(Surface& out,const polar::Atlas& atlas,std::size_t row){
    out.rz=false;
    for(const auto& panel:atlas.faces.at(row))append(out,atlas,panel);
}
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-26 18:43 +0800 | Kunpeng Zhong | create (Codex-assisted)

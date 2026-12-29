// SPDX-License-Identifier: GPL-3.0-only
#include "integration_planar.hpp"
#include <charconv>
#include <gmpxx.h>
#include <algoplasma/geometry/planar_algebraic.hpp>
#include <cmath>

namespace algoplasma::geometry::implicit::detail::integration {
namespace {
Real decimal(std::string_view token){
    if(!token.empty()&&token.front()=='+')token.remove_prefix(1);
    Real result=0;
    const auto end=token.data()+token.size();
    const auto parsed=std::from_chars(token.data(),end,result);
    if(parsed.ec!=std::errc{}||parsed.ptr!=end||!std::isfinite(result))
        throw MissingSupport("support coordinate outside floating-point range");
    return result;
}
Vec delta(Vec a,Vec b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
Vec cross(Vec a,Vec b){
    return {a[1]*b[2]-b[1]*a[2],a[2]*b[0]-b[2]*a[0],a[0]*b[1]-b[0]*a[1]};
}
Real dot(Vec a,Vec b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
}

Real number(const std::string& text){
    std::string_view s(text);
    auto pos=s.find('/');
    const auto x=decimal(s.substr(0,pos));
    return pos==s.npos?x:x/decimal(s.substr(pos+1));
}

// Convert an already identified algebraic coordinate to a working value.
// Only degree-one or degree-two addresses are admitted. The isolating
// interval chooses the conjugate exactly. Never use an interval midpoint
// as a trim or reconstruct the CAD from a source function.
Real abscissa(const AlgebraicRootAddress& address){
    if(address.lower==address.upper)return number(address.lower);
    const auto& p=address.polynomial;
    if(p.size()<2||p.size()>3)throw MissingSupport("unsupported algebraic vertex degree");
    const mpq_class a(p.size()==2?"0":p[2]),b(p[1]),c(p[0]);
    if(a==0){
        if(b==0)throw MissingSupport("missing algebraic vertex coordinate");
        return number(mpq_class(-c/b).get_str());
    }
    const mpq_class mid=-b/(2*a),square=mid*mid-c/a;
    if(square<0)throw MissingSupport("invalid real vertex address");
    const mpq_class lo=mpq_class(address.lower)-mid,hi=mpq_class(address.upper)-mid;
    const bool left=lo<=0&&lo*lo>=square&&(hi>=0||hi*hi<=square);
    const Real m=number(mid.get_str()),d=std::sqrt(number(square.get_str()));
    const Real far=m<0?m-d:m+d;
    if(!far)return 0;
    return left==(m<0)?far:number(mpq_class(c/a).get_str())/far;
}

Surface rectangle(Vec lo,Vec hi,int axis,int sign){
    const int u=(axis+1)%3,v=(axis+2)%3;
    const Vec width=delta(hi,lo);
    if(width[u]<=0||width[v]<=0)throw MissingSupport("degenerate rectangle");
    Surface result;
    result.charts.push_back({[=](Real s,Real t){
        Metric m{};
        m.x[u]+=s*width[u];m.x[v]+=t*width[v];
        m.normal[axis]=sign*width[u]*width[v];
        return m;
    },true,1,lo});
    return result;
}

namespace {
void triangle(Surface& result,Vec origin,Vec residual,Vec u,Vec v,Vec n,int weight){
    result.charts.push_back({[=](Real s,Real t){
        Metric m{};
        for(int k=0;k<3;++k){
            m.x[k]=s*u[k]+(1-s)*t*v[k];
            m.normal[k]=(1-s)*n[k];
        }
        return m;
    },true,weight,origin,false,Chart::Rule::General,residual});
}

// Grid charts can retain decimal tokens, whereas proof vertices use
// fractions. Convert only the already published coordinates.
using PointQ=std::array<mpq_class,3>;
mpq_class coordinate(std::string text){
    if(!text.empty()&&text.front()=='+')text.erase(0,1);
    if(text.find_first_of(".eE")==text.npos){
        mpq_class value;
        if(mpq_set_str(value.get_mpq_t(),text.c_str(),10)||value.get_den()<=0)
            throw MissingSupport("invalid rational vertex");
        value.canonicalize();
        return value;
    }
    // Reject out-of-range exponents before allocating a power of ten.
    if(decimal(text)==0)return 0;
    auto e=text.find_first_of("eE");
    long power=0;
    if(e!=text.npos){
        power=std::stol(text.substr(e+1));
        text.resize(e);
    }
    auto p=text.find('.');
    if(p!=text.npos){
        power-=static_cast<long>(text.size()-p-1);
        text.erase(p,1);
    }
    mpq_class value(text,10);
    mpz_class scale;
    mpz_ui_pow_ui(scale.get_mpz_t(),10,std::abs(power));
    if(power<0)value/=scale;
    else value*=scale;
    return value;
}
PointQ point(const RecordedPoint& x){
    return {coordinate(x[0]),coordinate(x[1]),coordinate(x[2])};
}
Vec working(const PointQ& v){
    return {number(v[0].get_str()),number(v[1].get_str()),number(v[2].get_str())};
}
struct Frame {
    Vec origin{},residual{};
    explicit Frame(const PointQ& base){
        for(int a=0;a<3;++a){
            const double high=double(number(base[a].get_str()));
            if(!std::isfinite(high))throw MissingSupport("planar vertex outside binary64");
            origin[a]=high;
            residual[a]=number(mpq_class(base[a]-mpq_class(high)).get_str());
        }
    }
};
} // namespace

Surface recorded_rectangle(const RecordedPoint& low,const RecordedPoint& high,int axis,int sign){
    const auto base=point(low);
    const Frame frame(base);
    auto width=point(high);
    for(int a=0;a<3;++a)width[a]-=base[a];
    auto result=rectangle({},working(width),axis,sign);
    result.charts.front().origin=frame.origin;
    result.charts.front().residual=frame.residual;
    return result;
}

void recorded_polygon(Surface& out,const std::vector<RecordedPoint>& ring,Vec ray,int weight){
    if(ring.size()<3)throw MissingSupport("incomplete recorded polygon");
    const auto base=point(ring.front());
    const Frame frame(base);
    const auto delta_from_base=[&](std::size_t i){
        auto q=point(ring[i]);
        for(int a=0;a<3;++a)q[a]-=base[a];
        return q;
    };
    // All fan elements share a plane. Project onto the strongest normal
    // component and accumulate the signed winding before rounding.
    int axis=0;
    for(int a=1;a<3;++a)if(std::abs(ray[a])>std::abs(ray[axis]))axis=a;
    if(!ray[axis])throw MissingSupport("missing planar reference normal");
    const auto first=out.charts.size();
    auto u=delta_from_base(1);
    mpq_class winding=0;
    for(std::size_t i=2;i<ring.size();++i){
        auto v=delta_from_base(i);
        PointQ n{};
        for(int a=0;a<3;++a){
            const int b=(a+1)%3,c=(a+2)%3;
            n[a]=u[b]*v[c]-u[c]*v[b];
        }
        const int direction=sgn(n[axis]);
        if(direction){
            winding+=n[axis];
            if((direction<0)!=(ray[axis]<0))for(auto& x:n)x=-x;
            triangle(out,frame.origin,frame.residual,working(u),working(v),working(n),weight*direction);
        }
        u=std::move(v);
    }
    if(!winding)throw MissingSupport("recorded polygon has no oriented area");
    if(winding<0)for(auto i=first;i<out.charts.size();++i)out.charts[i].weight*=-1;
}

void polygon(Surface& result,const std::vector<Vec>& ring,Vec ray,int weight){
    if(ring.size()<3)throw MissingSupport("incomplete polygon");
    const Vec origin=ring.front();
    // An oriented fan also integrates non-convex rings. The signed weights
    // account for overlap outside the ring, independently of the reference normal.
    Real winding=0;
    for(std::size_t i=2;i<ring.size();++i)
        winding+=dot(ray,cross(delta(ring[i-1],origin),delta(ring[i],origin)));
    if(!winding)throw MissingSupport("polygon has no oriented area");
    for(std::size_t i=2;i<ring.size();++i){
        const Vec u=delta(ring[i-1],origin),v=delta(ring[i],origin);
        auto n=cross(u,v);
        const auto projection=dot(n,ray);
        if(!projection)continue;
        if(projection<0)for(auto& x:n)x=-x;
        triangle(result,origin,{},u,v,n,(projection>0)==(winding>0)?weight:-weight);
    }
}
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-27 14:09 +0800 | Kunpeng Zhong | create (Codex-assisted)

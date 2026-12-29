// SPDX-License-Identifier: GPL-3.0-only
#include "integration_envelope.hpp"
#include "convex_profile.hpp"
#include <cmath>

namespace algoplasma::geometry::implicit::detail::integration {
namespace {
using Pair=std::array<Real,2>;
using Vertex=std::array<Pair,3>;
using Exact=mpq_class;
Real value(const convex::Q& q){return number(Exact(q.mpq()).get_str());}
Real pi(){return std::acos(Real(-1));}

struct Direction {
    Real span=0;
    Real s0=0,c0=0,c1=0,s1=0,arc=0,rise=0;
    // Values at one point: displacement from the physical start and the
    // positive Jacobian of the inverse coordinate map. The two distances
    // are independently retained even for a sub-ulp clipped support.
    Pair inverse(Real u,Real v)const{
        if(!arc)return {u*span,std::abs(span)};
        const auto s=std::sqrt(s0*s0+u*rise);
        const auto c=std::sqrt(c1*c1+v*rise);
        // sin(theta-alpha) from the difference of squares; the direct
        // formula loses all relative accuracy when the trimmed arc is short.
        const Real sine=u*rise/(s*c0+c*s0);
        const Real d=std::atan2(sine,s*s0+c*c0);
        return {span*(d/arc),std::abs(span)*(rise/(2*arc*s*c))};
    }
};
struct Triangle {
    std::array<Direction,3> inverse;
    std::array<Vertex,3> corners;
    Vec projection{};
    int axis=3;

    Metric operator()(Real u,Real v)const{
        // Quadratic contact in parameter space cancels each inverse cosine
        // endpoint singularity. Apply Duffy's triangle transform afterwards.
        const Real a=u*u*(3-2*u),b=v*v*(3-2*v);
        const Real c=(1-u)*(1-u)*(1+2*u),d=(1-v)*(1-v)*(1+2*v);
        const Vec weights{c,a*d,a*b};
        const Real scale=36*a*u*(1-u)*v*(1-v);
        Metric metric{};
        Vec derivative{};
        for(int k=0;k<3;++k)if(k!=axis){
            Real left=0,right=0;
            for(unsigned i=0;i<3;++i){
                left+=weights[i]*corners[i][k][0];
                right+=weights[i]*corners[i][k][1];
            }
            const auto ray=inverse[k].inverse(left,right);
            metric.x[k]=ray[0];
            derivative[k]=ray[1];
        }
        for(int k=0;k<3;++k)if(axis==3||axis==k){
            const auto p=(k+1)%3,q=(k+2)%3;
            metric.normal[k]=scale*projection[k]*derivative[p]*derivative[q];
        }
        return metric;
    }
};

// Coordinates in the oriented unit value box. Each entry has a separately
// stable representation of distance from the two ends of its carrier.
Vertex point(const convex::ProfileBox& box,convex::ProfileKnot edge){
    const auto a=edge[0],b=edge[1];
    Vertex out;
    for(unsigned k=0;k<3;++k){
        const auto bit=1u<<k;
        if((a&bit)==(b&bit))out[k]=(a&bit)?Pair{1,0}:Pair{0,1};
        else{
            const auto l=box.magnitude[a],h=box.magnitude[b];
            if(!(l>0&&h>0&&std::isfinite(l+h)))
                throw MissingSupport("unresolved relative metric of a bounded profile crossing");
            out[k]={l/(l+h),h/(l+h)};
        }
    }
    return out;
}

Chart chart(const convex::ProfileBox& box,const convex::ProfileTriangle& piece,int axis){
    Triangle triangle{};
    triangle.axis=axis;
    for(unsigned i=0;i<3;++i)triangle.corners[i]=point(box,piece.corners[i]);
    // A turn met at only one vertex needs a radial parameter there. A
    // whole turning edge already has quadratic endpoint grading. Prefer
    // the isolated events when choosing the collapsed end of the triangle.
    std::array<unsigned,3> priority{};
    for(int k=0;k<3;++k)if(k!=axis&&box.axes[k].phase){
        const auto& phase=*box.axes[k].phase;
        for(int end=0;end<2;++end)if(phase[end]==end){
            unsigned count=0,last=0;
            for(unsigned i=0;i<3;++i)if(!triangle.corners[i][k][end]){last=i;++count;}
            if(count==1)++priority[last];
        }
    }
    const auto first=std::max_element(priority.begin(),priority.end())-priority.begin();
    std::swap(triangle.corners[0],triangle.corners[first]);
    Vec origin{},residual{};
    for(int k=0;k<3;++k){
        const auto& law=box.axes[k];
        // Anchor each coordinate on the nearer endpoint. Keep its small
        // exact remainder outside the quadrature map for translated cells.
        const bool reverse=triangle.corners[0][k][0]>triangle.corners[0][k][1];
        if(reverse)for(auto& p:triangle.corners)std::swap(p[k][0],p[k][1]);
        const Exact first((reverse?law.last:law.first).mpq());
        const Exact last((reverse?law.first:law.last).mpq());
        origin[k]=double(number(first.get_str()));
        residual[k]=number(Exact(first-Exact(double(origin[k]))).get_str());
        if(axis==k)continue;
        auto& r=triangle.inverse[k];
        r.span=number(Exact(last-first).get_str());
        if(!law.phase)continue;
        const auto& interval=*law.phase;
        const auto start=value(reverse?1-interval[1]:interval[0]);
        const auto end=value(reverse?interval[0]:1-interval[1]);
        const auto half=pi()/2;
        r.arc=half*value(interval[1]-interval[0]);
        r.s0=std::sin(half*start);r.c0=std::cos(half*start);
        r.c1=std::sin(half*end);r.s1=std::cos(half*end);
        r.rise=(r.s0*r.c1+r.c0*r.s1)*std::sin(r.arc);
        if(!(r.arc>0&&r.rise>0))throw MissingSupport("unresolved directed half-turn width");
    }
    // The value plane increases in each of the three directed coordinates.
    // Transform its oriented area by the diagonal inverse cofactor. Wall
    // records instead always have the physical +axis orientation.
    const auto delta=[&](unsigned i,int k){
        return triangle.corners[i][k][0]-triangle.corners[0][k][0];
    };
    for(int k=0;k<3;++k)if(axis==3||axis==k){
        const auto p=(k+1)%3,q=(k+2)%3;
        const Real det=std::abs(delta(1,p)*delta(2,q)-delta(1,q)*delta(2,p));
        if(!(det>0))throw MissingSupport("lost normalized profile projection");
        triangle.projection[k]=(axis==3&&box.axes[k].last<box.axes[k].first)?-det:det;
    }
    Chart out{triangle,false,1,origin};
    out.rule=Chart::Rule::SmoothStrip;
    out.residual=residual;
    return out;
}
}

Surface profile_surface(const convex::ProfileCover& cover,int axis,bool upper,std::size_t local){
    const auto& pieces=axis==3?cover.interfaces:cover.openings.at(2*axis+upper);
    Surface out;
    for(const auto& piece:pieces.at(local))
        out.charts.push_back(chart(cover.boxes.at(piece.box),piece,axis));
    if(out.charts.empty())throw MissingSupport("empty monotone profile support");
    return out;
}
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-26 17:39 +0800 | Kunpeng Zhong | create (Codex-assisted)

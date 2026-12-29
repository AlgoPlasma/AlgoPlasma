// SPDX-License-Identifier: GPL-3.0-only
#include "integration_snapshot_caps.hpp"
#include "mother_height_profile.hpp"
#include "mother_geometry_detail.hpp"
#include "integration_envelope.hpp"
#include "convex_charts.hpp"
#include <algorithm>
#include <cmath>

namespace algoplasma::geometry::implicit::detail::integration {
namespace {
void require_chart(bool condition,const char* reason)
{
    if (!condition) throw MissingSupport(reason);
}

// F = a*w + b + c*exp(d + sign*(U^2 + V^2)).  U,V measure distances
// from the retained box corner, scaled separately in each tangent axis.
struct CapMap {
    int w,u,v;
    Vec low,high;
    Real a,b,c,d,sign;
    Vec origin,step;

    Real level(Real z) const {
        return sign*(std::log(-(a*z+b)/c)-d);
    }
    Real length(int axis) const {
        return (high[axis]-low[axis])/std::abs(step[axis]);
    }
};

CapMap export_map(const MotherGeometryContext& owner)
{
    const auto& proof=*owner.height_profile;
    const auto& f=proof.equation;
    const auto& p=proof.profile;
    CapMap map{};
    int w=-1;
    for (int i=0;i<3;++i) {
        require_chart(f.square[i]==0,"Height law has a quadratic axial term");
        if (f.linear[i]!=0) {
            require_chart(w==-1 && p.linear[i]==0 && p.square[i]==0,
                          "Height law lacks an independent linear axis");
            w=i;
        }
        map.low[i]=number(owner.root.lower[i]);
        map.high[i]=number(owner.root.upper[i]);
    }
    require_chart(w>=0,"Height law lacks an axial coefficient");
    map.w=w;map.u=(w+1)%3;map.v=(w+2)%3;
    map.a=number(text(f.linear[w]));
    map.b=number(text(f.constant));
    map.c=number(text(f.amplitude));
    require_chart(p.square[map.u]*p.square[map.v]>0,"Height level sets must be elliptic");
    map.sign=p.square[map.u]>0 ? 1 : -1;
    Rational offset=p.constant;
    for (int i : {map.u,map.v}) {
        const Rational center=-p.linear[i]/(2*p.square[i]);
        offset-=center*center*p.square[i];
        const bool low=center==proof.lower[i];
        require_chart(low || center==proof.upper[i],
                      "Ellipse center lacks a root-plane corner binding");
        map.origin[i]=low?map.low[i]:map.high[i];
        map.step[i]=(low?1:-1)/std::sqrt(std::abs(number(text(p.square[i]))));
    }
    map.d=number(text(offset));
    const auto extent=std::min(map.length(map.u),map.length(map.v));
    for (Real cap : {map.low[w],map.high[w]}) {
        const auto level=map.level(cap);
        // A strict trim ensures one bounded quarter ellipse on each cap,
        // contained in both lateral extents for the whole monotone height law.
        require_chart(level>0 && level<extent*extent && std::isfinite(level),
                      "Cap profile touches the axis or leaves a lateral wall");
    }
    return map;
}

constexpr Real quarter_turn=1.57079632679489661923132169163975144L;

Surface annulus(CapMap m)
{
    Surface out;
    out.charts.push_back({[=](Real s,Real t) {
        Metric q{};
        const Real dz=m.high[m.w]-m.low[m.w];
        const Real z=m.low[m.w]+s*dz;
        const Real radius=std::sqrt(m.level(z));
        const Real cosine=std::cos(quarter_turn*t),sine=std::sin(quarter_turn*t);
        q.x[m.u]=m.origin[m.u]+m.step[m.u]*radius*cosine;
        q.x[m.v]=m.origin[m.v]+m.step[m.v]*radius*sine;
        q.x[m.w]=z;
        // du dv = |step_u step_v| d(radius^2) dtheta / 2.
        const Real height=z+m.b/m.a;
        const Real area=quarter_turn*std::abs(m.step[m.u]*m.step[m.v]*dz/(2*height));
        q.normal[m.w]=(m.a>0?area:-area);
        q.normal[m.u]=-q.normal[m.w]*2*m.sign*height*radius*cosine/m.step[m.u];
        q.normal[m.v]=-q.normal[m.w]*2*m.sign*height*radius*sine/m.step[m.v];
        return q;
    }});
    return out;
}

Surface cap(CapMap m,Real z,bool inner)
{
    Surface out;
    const Real radius=std::sqrt(m.level(z));
    const Real split=std::atan2(m.length(m.v),m.length(m.u));
    // The outside patch reaches the opposite u wall and then the opposite
    // v wall. Split at the actual corner angle to avoid a kink in the map.
    auto add=[&](Real start,Real width,int wall) {
        out.charts.push_back({[=](Real s,Real t) {
            const Real phi=start+width*s;
            const Real x=std::cos(phi),y=std::sin(phi);
            const Real end=inner?radius:m.length(wall)/(wall==m.u?x:y);
            const Real begin=inner?0:radius;
            const Real r=begin+t*(end-begin);
            Metric q{};
            q.x[m.w]=z;
            q.x[m.u]=m.origin[m.u]+m.step[m.u]*r*x;
            q.x[m.v]=m.origin[m.v]+m.step[m.v]*r*y;
            q.normal[m.w]=width*r*(end-begin)*std::abs(m.step[m.u]*m.step[m.v]);
            return q;
        }});
    };
    if (inner) add(0,quarter_turn,m.u);
    else {
        add(0,split,m.u);
        add(split,quarter_turn-split,m.v);
    }
    return out;
}

Surface side(CapMap m,int axis,bool inner)
{
    const int radial=axis==m.u?m.v:m.u;
    Surface out;
    out.charts.push_back({[=](Real s,Real t) {
        Metric q{};
        const Real height=m.high[m.w]-m.low[m.w];
        const Real z=m.low[m.w]+s*height;
        const Real r=std::sqrt(m.level(z));
        const Real low=inner?0:r;
        const Real high=inner?r:m.length(radial);
        q.x[axis]=m.origin[axis];
        q.x[m.w]=z;
        q.x[radial]=m.origin[radial]+m.step[radial]*(low+t*(high-low));
        q.normal[axis]=height*(high-low)*std::abs(m.step[radial]);
        return q;
    }});
    return out;
}

// The tensor mother merges all and only matching child incidences. Require
// a single physical face for each retained wall component and interface.
std::optional<Sign> wall_sign(const MotherGeometryContext& owner,const MotherFaceGeometry& face)
{
    std::optional<Sign> sign;
    for (auto id : face.children) {
        const auto* patch=owner.source_faces.at(id).grid_patch();
        if (!patch || (sign && *sign!=patch->sign()))
            throw MissingSupport("Mother wall lacks a common retained donor orientation");
        sign=patch->sign();
    }
    return sign;
}
} // namespace

Surface mother_surface(const GeometricFaceRef& geometry,const ImplicitFaceDirection& direction)
{
    const auto* ordered=ordered_face(geometry);
    const auto* address=ordered?ordered->mother():nullptr;
    if(address&&address->owner->envelope)
        return finite_convex_surface(address->owner->envelope->shell,address->face);
    if (!address || !address->owner->source || address->owner->private_carrier())
        throw MissingSupport("Cartesian face lacks a bounded planar or tensor chart");
    const auto& owner=*address->owner;
    const auto& face=owner.faces.at(address->face);
    require_chart(bool(owner.height_profile),"Mother lacks a retained height profile");
    const auto law=export_map(owner);
    if (face.source_zero) {
        require_chart(direction.source && *direction.source==owner.height_profile->source,"Root orientation mismatch");
        return annulus(law);
    }
    require_chart(face.root_plane && direction.axis && *direction.axis==int(*face.root_plane/2),
                  "Mother wall lacks a physical root plane");
    const auto sign=wall_sign(owner,face);
    require_chart(sign && (*sign==Sign::Negative || *sign==Sign::Positive),
                  "Mother wall lacks a retained side sign");
    for (const auto& other : owner.faces)
        if (&other!=&face && other.root_plane==face.root_plane && wall_sign(owner,other)==sign)
            throw MissingSupport("Disconnected wall patches require distinct bounded charts");

    const int axis=*direction.axis;
    const Real fixed=*face.root_plane%2 ? law.high[axis] : law.low[axis];
    const bool inner=(*sign==Sign::Negative)==(law.c*law.sign>0);
    if (axis==law.w) return cap(law,fixed,inner);
    if (fixed==law.origin[axis]) return side(law,axis,inner);
    require_chart(!inner,"Unexpected material on an outer rectangle");
    Vec low=law.low,high=law.high;
    low[axis]=high[axis]=fixed;
    return rectangle(low,high,axis);
}
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-26 18:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)

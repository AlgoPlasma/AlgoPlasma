// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "section_height.hpp"
#include "section_harmonic_metric.hpp"
#include "integration_support.hpp"
#include <memory>
#include <optional>
#include <sstream>

namespace algoplasma::geometry::implicit::detail::integration {
namespace section {
inline Real scalar(const height::Q& q){
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<q;
    return number(out.str());
}
// Translate the certified graph in exact arithmetic, before conversion.
// Oscillatory sections use the separate directed harmonic metric.
struct Patch {
    int x,y,z,axis,orientation;
    Real c,linear,square,cubic,slope,mixed;
    Vec widths{};
    Patch(const height::Law& h,int fixed,const geometry_internal::P3& origin)
        :x(h.x),y(h.y),z(h.z),axis(fixed),orientation(h.scale>0?1:-1){
        const auto& u=origin[x];
        const auto& v=origin[y];
        c=scalar(h.p[0]-origin[z]+u*(h.p[1]+u*(h.p[2]+h.p[3]*u))+v*(h.b[0]+h.b[1]*u));
        linear=scalar(h.p[1]+u*(2*h.p[2]+3*h.p[3]*u)+h.b[1]*v);
        square=scalar(h.p[2]+3*h.p[3]*u);
        cubic=scalar(h.p[3]);
        slope=scalar(h.b[0]+h.b[1]*u);
        mixed=scalar(h.b[1]);
    }
    Real graph(Real u,Real v)const{
        return c+u*(linear+u*(square+u*cubic))+(slope+mixed*u)*v;
    }
    // The clipping proof selected one explicit bound for each strip.
    // A level trim uses the stored transverse affine section. Its denominator
    // is nonzero throughout every open slab carrying such a trim.
    Real bound(height::Bound end,int fiber,Real u,Real v)const{
        using height::Bound;
        if(end==Bound::Lower)return 0;
        if(end==Bound::Upper)return widths[fiber];
        if(end==Bound::Graph)return graph(u,v);
        const Real b=slope+mixed*u;
        if(!b)throw MissingSupport("collapsed transverse height trim");
        const Real level=end==Bound::Top?widths[z]:0;
        return (level-graph(u,0))/b;
    }
    Metric evaluate(const height::Tile& tile,Real low,Real span,Real s,Real t)const{
        const int fiber=axis==y?z:y;
        const Real u=low+s*span;
        const auto a=bound(tile.lower,fiber,u,0);
        const auto b=bound(tile.upper,fiber,u,0);
        const Real v=(1-t)*a+t*b;
        const Real area=(b-a)*span;
        Metric m{};
        m.x[x]=u;m.x[fiber]=v;
        if(axis!=3)m.normal[axis]=area;
        else{
            m.x[z]=graph(u,v);
            const Real dx=linear+u*(2*square+3*cubic*u)+mixed*v;
            m.normal[z]=orientation*area;
            m.normal[x]=-m.normal[z]*dx;
            m.normal[y]=-m.normal[z]*(slope+mixed*u);
        }
        return m;
    }
};
}

inline Surface height_surface(const height::Atlas& mesh,LocalIndex p,int axis,std::size_t local){
    const auto& h=mesh.law;
    const auto& opening=mesh.faces.at({p,axis}).at(local);
    geometry_internal::P3 origin;
    Vec base{},residual{};
    for(int a=0;a<3;++a){
        origin[a]=mesh.edges[a][p[a]];
        base[a]=double(section::scalar(origin[a]));
        residual[a]=section::scalar(origin[a]-height::Q(double(base[a])));
    }
    geometry_internal::P3 extent{};
    for(int a=0;a<3;++a)if(axis!=a)extent[a]=mesh.edges[a][p[a]+1]-origin[a];
    std::optional<section::Patch> patch;
    std::shared_ptr<const section::harmonic::Wave> wave;
    if(h.wave())wave=std::make_shared<const section::harmonic::Wave>(h,axis,origin,extent);
    else{
        patch.emplace(h,axis,origin);
        for(int a=0;a<3;++a)patch->widths[a]=section::scalar(extent[a]);
    }
    Surface result;
    if(axis==h.x){
        if(wave)wave->wall(result,opening);
        else{
            std::vector<Vec> ring;
            for(const auto& vertex:opening.polygon){
                Vec v{};
                v[h.y]=patch->bound(vertex[0],h.y,0,0);
                v[h.z]=patch->bound(vertex[1],h.z,0,v[h.y]);
                ring.push_back(v);
            }
            Vec ray{};ray[axis]=1;
            polygon(result,ring,ray);
        }
        for(auto& chart:result.charts)for(int a=0;a<3;++a){
            chart.residual[a]=residual[a]+chart.origin[a];
            chart.origin[a]=base[a];
        }
    }else{
        const auto& knots=mesh.cuts[p[h.x]];
        for(const auto& tile:opening.tiles){
            const Real low=knots[tile.slab].offset,span=knots[tile.slab+1].offset-low;
            if(!(span>0))throw MissingSupport("collapsed finite height slab");
            if(wave){
                using Wave=section::harmonic::Wave;
                const Wave::Slab slab(*wave,knots[tile.slab],knots[tile.slab+1]);
                // One local chart belongs to this moment preparation. All
                // Gauss nodes in a fibre use the same bounded section.
                auto map=[wave,tile,slab,last=Real(-1),line=Wave::Line{}](Real s,Real t)mutable{
                    if(s!=last){line=wave->line(tile,slab,s);last=s;}
                    return line.at(t);
                };
                result.charts.push_back({std::move(map),false,1,base,false,Chart::Rule::LinearFiber,residual});
            }else{
                const auto rule=axis==3&&h.p[3]==0?Chart::Rule::SmoothStrip:Chart::Rule::LinearFiber;
                result.charts.push_back({[=](Real s,Real t){return patch->evaluate(tile,low,span,s,t);},
                                         false,1,base,false,rule,residual});
            }
        }
    }
    if(result.charts.empty())throw MissingSupport("empty bounded height support");
    return result;
}
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)

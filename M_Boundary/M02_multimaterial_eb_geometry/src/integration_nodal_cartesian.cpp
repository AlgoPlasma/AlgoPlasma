// SPDX-License-Identifier: GPL-3.0-only
#include "nodal_complex.hpp"
#include "integration_support.hpp"
#include "scoped_mpfr_detail.hpp"
#include <cmath>
#include <limits>

namespace algoplasma::geometry::implicit::detail::integration {
namespace {
struct Convert {
    mpfr_t value;
    Convert(){mpfr_init2(value,std::numeric_limits<Real>::digits);}
    ~Convert(){mpfr_clear(value);}
    Convert(const Convert&)=delete;
    Convert& operator=(const Convert&)=delete;
    Real operator()(const nodal::Number& q){
        mpfr_set_q(value,q.mpq(),MPFR_RNDN);
        const auto v=mpfr_get_ld(value,MPFR_RNDN);
        if(!std::isfinite(v)||(v==0&&q!=0))
            throw MissingSupport("nodal chart exceeds the working range");
        return v;
    }
};
} // namespace

Surface nodal_surface(const NodalComplex& mesh,const SectionFace& f)try{
    ScopedMpfrEnvironment environment("nodal charts","Cartesian chart conversion needs thread-local MPFR");
    Convert real;
    Surface out;
    out.charts.reserve(f.patches.size());
    for(auto id:f.patches){
        const auto& t=mesh.triangles.at(id);
        const auto& a=mesh.vertices.at(t[0]);
        const auto ray=mesh.area_vector(id);
        Vec origin{},residual{},du{},dv{},area{};
        for(unsigned k=0;k<3;++k){
            // Form differences before conversion, even if two absolute
            // positions would round to the same machine number.
            const auto high=static_cast<double>(real(a[k]));
            if(!std::isfinite(high))throw MissingSupport("nodal coordinate outside binary64");
            origin[k]=high;
            residual[k]=real(a[k]-nodal::Number(high));
            du[k]=real(mesh.vertices.at(t[1])[k]-a[k]);
            dv[k]=real(mesh.vertices.at(t[2])[k]-a[k]);
            area[k]=real(ray[k]);
        }
        // Duffy map of one retained, oriented triangle. The factor (1-s)
        // belongs to both scalar area and all three normal components.
        out.charts.push_back({[=](Real s,Real t){
            Metric m{};
            for(unsigned k=0;k<3;++k){
                m.x[k]=s*du[k]+(1-s)*t*dv[k];
                m.normal[k]=(1-s)*area[k];
            }
            return m;
        },true,1,origin,false,Chart::Rule::General,residual});
    }
    return out;
}catch(const Failure& e){
    throw MissingSupport(e.diagnostic.message);
}
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)

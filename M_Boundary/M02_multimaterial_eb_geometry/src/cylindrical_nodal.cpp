// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_nodal.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "cylindrical_height_arithmetic.hpp"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <limits>

namespace algoplasma::geometry::implicit::detail {
namespace {
// Private provenance shared by the native skeleton and detached supports.
// No expression nodes are built. Public finite queries dispatch on the
// meridian carrier and evaluate the retained physical P1 coefficients.
// The snapshot identity also encodes the exact grid and all versions.
CheckedDefinition provenance(const NodalLevelSet& f,const CylindricalGrid& g,std::size_t limit){
    static_assert(sizeof(double)==sizeof(std::uint64_t)&&std::numeric_limits<double>::is_iec559);
    std::string encoding="@rz-p1-v1:"+std::to_string(g.radial_edges.size())+":"+std::to_string(g.axial_edges.size())+":";
    if(encoding.size()>limit||f.values.size()>(limit-encoding.size())/16)
        fail("TOPOLOGY_IDENTITY_BUDGET","the exact RZ samples exceed the snapshot identity limit","level_set");
    const auto bytes=encoding.size()+16*f.values.size();
    charge_record(bytes);charge_record(8);
    encoding.reserve(bytes);
    constexpr char hex[]="0123456789abcdef";
    for(const double value:f.values){
        charge_node();
        std::uint64_t bits=0;
        if(value!=0)std::memcpy(&bits,&value,sizeof(bits));
        for(int shift=60;shift>=0;shift-=4)encoding+=hex[(bits>>shift)&15u];
    }
    auto data=std::make_shared<Definition>();
    for(unsigned i=0;i<3;++i)charge_record(f.source.value.size()+1);
    for(const auto* label:{&f.negative.value,&f.positive.value}){
        charge_record(label->size()+1);
        charge_record(label->size()+1);
    }
    auto& input=data->input;
    input.coordinates=Coordinates::RPhiZ;
    input.materials={f.negative,f.positive};
    input.rules={{f.negative_region,f.negative,"@rz-p1-negative"},
                 {f.positive_region,f.positive,"@rz-p1-positive"}};
    input.functions.push_back({f.source,std::move(encoding)});
    input.surfaces.reserve(f.tags.size());
    for(const auto& tag:f.tags){
        charge_node();charge_record(f.source.value.size()+f.negative.value.size()+f.positive.value.size()+4);
        input.surfaces.push_back({tag,f.source,f.negative,f.positive});
    }
    data->functions.emplace(f.source.value,0);
    data->records.push_back({f.source,{},{}});
    return SupportAccess::geometry_view(std::move(data));
}
}

std::shared_ptr<const CylindricalPureTopology> nodal_meridian(
    const NodalLevelSet& f,CylindricalGrid grid,std::size_t maximum_identity_characters,AnalysisWork& work){
    auto definition=provenance(f,grid,maximum_identity_characters);
    charge_record(f.source.value.size()+1);
    CylindricalHeightLaw source{};
    source.source=f.source;
    const std::array<CylindricalHeightMaterial,2> materials{{
        {f.negative,f.negative_region},{f.positive,f.positive_region}}};
    CylindricalHeightProof proof{definition,std::move(source),materials,0,{}};
    auto height=std::make_shared<CylindricalHeightSupport>(CylindricalHeightSupport{std::move(proof),{},{}});
    CylindricalPureTopology out{definition,std::move(grid),{},{0},{true},{},{},0};
    height->meridian=build_nodal_meridian(out,*height,f,work);
    out.height=std::move(height);
    return std::make_shared<const CylindricalPureTopology>(std::move(out));
}

NodalTrace nodal_trace(const CylindricalPureTopology& owner,const CylindricalPointAddress& p,AnalysisWork& work){
    using namespace height_arithmetic;
    const Exact exact(work.budget.line.maximum_coefficient_bits);
    const auto& grid=owner.grid;
    const auto& r=grid.radial_edges;const auto& z=grid.axial_edges;
    // Visit every incident simplex at a knot or diagonal. A value is
    // unambiguous there, but the original physical derivative may jump.
    const auto radial=[&](const Rational& a){
        return meridian_radius_order(p.radius_squared,{cylindrical_rational_value(a)},work);
    };
    if(radial(r.front())<0||radial(r.back())>0||p.height()<z.front()||p.height()>z.back())
        fail("CYLINDRICAL_SOURCE_SCOPE","sampled point lies outside the RZ grid",owner.height->proof.law.source.value);
    const auto first=[](const auto& axis,const auto& below){
        auto it=std::lower_bound(axis.begin()+1,axis.end(),0,[&](const Rational& a,int){charge_comparison();return below(a);});
        return std::size_t(it-axis.begin()-1);
    };
    const auto i0=first(r,[&](const Rational& a){return radial(a)>0;});
    const auto k0=first(z,[&](const Rational& a){return p.height()>a;});
    const auto& cells=owner.height->meridian->nodal->cells;
    const NodalMeridian::Plane* shared=nullptr;
    bool smooth=true;
    for(auto i=i0;i+1<r.size()&&radial(r[i])>=0;++i)for(auto k=k0;k+1<z.size()&&p.height()>=z[k];++k){
        charge_node();
        const auto dr=exact.add(r[i+1],-r[i]),dz=exact.add(z[k+1],-z[k]);
        const auto base=exact.add(exact.mul(dz,r[i]),exact.mul(dr,exact.add(p.height(),-z[k])));
        const auto diagonal=quadratic_sign(-base,dz,p.radius_squared,exact);
        const auto& planes=cells.at(i*(z.size()-1)+k);
        for(int t=0;t<2;++t){
            if((t==0&&diagonal<0)||(t==1&&diagonal>0))continue;
            if(!shared)shared=&planes[t];
            smooth&=shared->dr==planes[t].dr&&shared->dz==planes[t].dz;
        }
    }
    if(!shared)fail("CYLINDRICAL_NODAL_TRACE","no incident physical simplex","level_set");
    // Form a reader-owned plane without touching a coefficient's shared
    // CORE reference count, even when the incident planes coincide.
    NodalTrace trace{{},smooth};
    trace.plane.source=owner.height->proof.law.source;
    trace.plane.radial=cylindrical_rational_value(shared->dr);
    trace.plane.axial=cylindrical_rational_value(shared->dz);
    trace.plane.constant=cylindrical_rational_value(shared->constant);
    return trace;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-27 14:17 +0800 | Kunpeng Zhong | create (Codex-assisted)

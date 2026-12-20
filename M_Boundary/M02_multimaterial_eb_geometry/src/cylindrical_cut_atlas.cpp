// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_cut_detail.hpp"
#include "implicit_logic_detail.hpp"
#include "planar_algebraic_detail.hpp"
#include "finite_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
constexpr const char* location="cylindrical vertical section";
[[noreturn]] void raise(const Diagnostic& d){fail(d.code,d.message,d.location);}
template<class T>T take(Result<T> result){
    if(!result)raise(result.diagnostics.front());
    return std::move(*result.value);
}
void complete(LineCompleteness status,const std::vector<Diagnostic>& diagnostics){
    if(status==LineCompleteness::Complete)return;
    if(!diagnostics.empty())raise(diagnostics.front());
    fail("CYLINDRICAL_SECTION_ATLAS","original geometry needs a complete native algebraic section",location);
}
std::string decimal_expression(const Rational& value){
    // Internal embedding in the ordinary expression grammar maintains the exact
    // rational coefficient, even if its decimal expansion does not terminate.
    const auto token=text(value);return "("+token+")";
}
CheckedDefinition geometry(const CylindricalGrid& grid,const CylindricalSectionPlane& law){
    const auto& r=grid.radial_edges.back();const auto& f=law.coefficients;
    charge_record(10);
    Input in;
    in.functions={{{"disk"},"x*x+y*y-"+decimal_expression(r*r)},
        {{"section"},decimal_expression(f[0])+"*x+"+decimal_expression(f[1])+"*y+"+decimal_expression(f[2])}};
    in.materials={{"inside"},{"outside"}};
    in.rules={{{"negative"},{"inside"},"section<0"},{{"positive"},{"outside"},"section>0"}};
    return take(check(std::move(in)));
}
CylindricalSectionFootprint footprint(const CheckedDefinition& original,const CheckedDefinition& carrier,
    const CylindricalSectionPlane& plane,const std::string& outer,std::size_t sector,AnalysisWork& work){
    AlgebraicRequest request;request.budget=work.budget;
    const bool right=sector==0||sector==3,above=sector<2;
    for(int i=0;i<2;++i){
        const bool positive=i==0?right:above;
        request.lower[i]=positive?"0":"-"+outer;request.upper[i]=positive?outer:"0";
        if(!positive&&!outer.empty()&&outer.front()=='+')request.lower[i]="-"+outer.substr(1);
    }
    request.planes={{{"disk"},{"disk"},"0",{}},{{"section"},{"section"},"0",{}}};
    auto shape=take(algebraic_with_work(carrier,std::move(request),work));
    complete(shape.completeness(),shape.diagnostics());
    CylindricalSectionFootprint out{std::move(shape),{}};
    for(std::size_t i=0;i<2;++i){
        const auto sign=i?Sign::Positive:Sign::Negative;
        StrictSelector filter{{{SelectorOp::Atom,{"disk"},Sign::Negative,0,0},
            {SelectorOp::Atom,{"section"},sign,0,0},{SelectorOp::And,{},Sign::Negative,0,1}},2};
        auto choice=take(select_with_work(out.partition,std::move(filter),work));
        complete(choice.completeness(),choice.diagnostics());
        if(choice.components().empty())continue;
        if(choice.components().size()!=1)
            fail("CYLINDRICAL_SECTION_ATLAS","a strict half-disk quadrant must have a single convex component",location);
        auto ruling=take(interpret_with_work(original,{{plane.source,sign,Domain::Valid,{}}},work));
        if(!ruling.complete||ruling.query.state!=MaterialState::Interior||
            !ruling.query.material||ruling.query.confirmed_regions.size()!=1){
            if(!ruling.query.diagnostics.empty())raise(ruling.query.diagnostics.front());
            fail("CYLINDRICAL_SECTION_RULE","original region rules do not give one strict material",plane.source.value);
        }
        charge_record(out.partition.strata().size()+4);
        CylindricalSectionArea area{*ruling.query.material,ruling.query.confirmed_regions.front(),
            std::vector<CylindricalLocation>(out.partition.strata().size(),CylindricalLocation::Outside)};
        for(const auto s:choice.components()[0].strata){
            charge_node();area.membership[s]=CylindricalLocation::Interior;
        }
        for(const auto& closure:choice.boundary()){
            charge_node();area.membership[closure.stratum]=CylindricalLocation::Boundary;
        }
        out.areas[i]=std::move(area);
    }
    if(!out.areas[0]&&!out.areas[1])
        fail("CYLINDRICAL_SECTION_ATLAS","each physical quarter disk needs at least one actual material component",location);
    if(out.areas[0]&&out.areas[1]&&out.areas[0]->material==out.areas[1]->material)
        fail("CYLINDRICAL_SECTION_RULE","same-material switching needs a finite component quotient",plane.source.value);
    return out;
}
}
std::vector<CylindricalSectionFootprint> cylindrical_footprints(const CheckedDefinition& original,const CylindricalGrid& grid,
    const CylindricalSectionPlane& plane,AnalysisWork& work){
    std::string binary_radius;
    if(!grid.request.radial_binary_edges.empty()){
        geometry_internal::Ledger ledger(work);
        geometry_internal::Q exact;
        mpq_set(exact.mpq(),grid.radial_edges.back().get_mp());
        auto token=finite_internal::exact_decimal(exact,ledger.w);
        if(!token)fail("CYLINDRICAL_SECTION_RADIAL_PRECISION_UNSUPPORTED",
            "the native cut section requires an exact decimal chart endpoint fitting its existing input limits",location);
        binary_radius=std::move(*token);
    }
    const auto& outer=grid.request.radial_binary_edges.empty()?grid.request.radial_edges.back():binary_radius;
    auto definition=geometry(grid,plane);
    charge_record(4);
    std::vector<CylindricalSectionFootprint> out;out.reserve(4);
    for(std::size_t sector=0;sector<4;++sector)out.push_back(footprint(original,definition,plane,outer,sector,work));
    return out;
}
}

// 2026-12-02 17:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

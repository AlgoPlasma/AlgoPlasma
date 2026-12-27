// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/level_set_change.hpp>
#include "nodal_complex.hpp"
#include "integration_support.hpp"
#include "implicit_topology_detail.hpp"
#include "cylindrical_public_detail.hpp"
#include "cylindrical_skeleton_detail.hpp"
#include "cylindrical_height_detail.hpp"
#include "cylindrical_nodal.hpp"
#include "scoped_mpfr_detail.hpp"
#include <cmath>

namespace algoplasma::geometry::implicit {
namespace detail::nodal {
namespace {
[[noreturn]] void mismatch(const char* reason){
    fail("LEVEL_SET_INCOMPATIBLE",reason,"level_set_change");
}
template<class A,class B>
void lattice(const A& a,const B& b){
    if(a.id!=b.id||a.version!=b.version||a.first_cell!=b.first_cell||
       a.layer.ml!=b.layer.ml||a.layer.mg!=b.layer.mg)
        mismatch("grid identities, layers or origins differ");
}
Number number(const Rational& value){
    Number q;
    mpq_set(q.mpq(),value.get_mp());
    return q;
}
double upper_root(const Number& q){
    if(q==0)return 0;
    ScopedMpfrEnvironment env("level set displacement","directed rounding needs thread-local MPFR");
    mpfr_t v;
    mpfr_init2(v,96);
    mpfr_set_q(v,q.mpq(),MPFR_RNDU);
    mpfr_sqrt(v,v,MPFR_RNDU);
    const auto bound=mpfr_get_d(v,MPFR_RNDU);
    mpfr_clear(v);
    if(!(bound>0)||!std::isfinite(bound))
        fail("LEVEL_SET_RANGE","displacement outside the supported range","level_set_change");
    return bound;
}
template<class Mesh,class Position>
LevelSetChange compare(const Mesh& a,const Mesh& b,const std::string& old_version,
        const std::string& version,Position position){
    if(version==old_version)
        fail("LEVEL_SET_VERSION","an update requires a new geometry version","level_set_change");
    if(a.signs.size()!=b.signs.size())mismatch("incompatible nodal lattices");
    charge_record(old_version.size()+version.size()+1);
    LevelSetChange result;
    result.previous_geometry_version=old_version;
    result.geometry_version=version;
    for(std::size_t i=0;i<a.signs.size();++i){
        charge_comparison();
        result.changed_node_signs+=a.signs[i]!=b.signs[i];
    }
    if(result.changed_node_signs)return result;

    // Same signed simplex, same cut polytope combinatorics. Reuse the
    // barycentric weights of an arbitrary point on the paired polytope.
    // Convexity bounds both directed distances by the largest vertex
    // displacement. Zero nodes are shared, including aligned facets.
    if(a.cuts.size()!=b.cuts.size())mismatch("missing edge witnesses");
    Number maximum=0;
    for(std::size_t i=0;i<a.cuts.size();++i){
        charge_node();charge_comparison();
        if(a.cuts[i].first!=b.cuts[i].first)mismatch("inconsistent crossing edge");
        const auto v=difference(position(a,i),position(b,i));
        const auto squared=dot(v,v);
        if(squared>maximum)maximum=squared;
    }
    result.displacement_bound=upper_root(maximum);
    return result;
}
LevelSetChange inspect(const MaterialConnectivity& old,const MaterialConnectivity& next){
    const auto& a=integration::CompactAccess::data(old);
    const auto& b=integration::CompactAccess::data(next);
    if(!a.nodal||!b.nodal)mismatch("two Cartesian nodal graphs required");
    lattice(old.grid(),next.grid());
    if(a.grid.exact_edges!=b.grid.exact_edges)mismatch("Cartesian coordinates differ");
    if(!(a.nodal->source==b.nodal->source)||a.surfaces[0].tags!=b.surfaces[0].tags)
        mismatch("source or surface tags differ");
    for(unsigned i=0;i<2;++i)
        if(!(*a.labels[i].material==*b.labels[i].material)||a.labels[i].confirmed_regions!=b.labels[i].confirmed_regions)
            mismatch("phase assignment differs");
    return compare(*a.nodal,*b.nodal,a.nodal->geometry_version,b.nodal->geometry_version,
        [](const NodalComplex& m,std::size_t i)->const Point&{return m.vertices.at(m.cuts[i].second);});
}
const CylindricalTopologyBackend& backend(const ImplicitTopologySnapshot& s){
    const auto& input=ImplicitTopologyAccess::get(s).input;
    const auto* b=input?std::get_if<CylindricalTopologyBackend>(&input->backend):nullptr;
    if(!b||!cylindrical_nodal(*b->geometry))mismatch("two axisymmetric nodal snapshots required");
    return *b;
}
const NodalMeridian& meridian(const CylindricalTopologyBackend& b){
    const auto& p=std::get<std::shared_ptr<const CylindricalPureTopology>>(b.geometry->geometry);
    return *p->height->meridian->nodal;
}
LevelSetChange inspect(const ImplicitTopologySnapshot& old,const ImplicitTopologySnapshot& next){
    const auto& a=backend(old);
    const auto& b=backend(next);
    const auto& x=cylindrical_host_grid(*a.geometry);
    const auto& y=cylindrical_host_grid(*b.geometry);
    lattice(x.request,y.request);
    if(x.shape!=y.shape||x.radial_edges!=y.radial_edges||x.axial_edges!=y.axial_edges)
        mismatch("cylindrical coordinates or angular grids differ");
    const auto& f=cylindrical_definition(*a.geometry).input();
    const auto& g=cylindrical_definition(*b.geometry).input();
    if(!(f.functions[0].id==g.functions[0].id)||f.materials!=g.materials||
       f.surfaces.size()!=g.surfaces.size())mismatch("sources or phase assignments differ");
    for(unsigned i=0;i<2;++i)
        if(!(f.rules[i].region==g.rules[i].region))mismatch("region tags differ");
    for(std::size_t i=0;i<f.surfaces.size();++i)
        if(!(f.surfaces[i].tag==g.surfaces[i].tag))mismatch("surface tags differ");
    return compare(meridian(a),meridian(b),a.request.geometry_version,b.request.geometry_version,
        [](const NodalMeridian& m,std::size_t i){
            const auto& p=m.cuts[i].second;
            return Point{number(p[0]),0,number(p[1])};
        });
}
template<class Graph>
Result<LevelSetChange> measure(const Graph& previous,const Graph& candidate,const AnalysisBudget& budget)try{
    AnalysisWork work{budget,{}};
    AnalysisScope scope(work);
    auto result=inspect(previous,candidate);
    if(work.failure)return {std::nullopt,{*work.failure}};
    result.consumption=work.used;
    return success(std::move(result));
}catch(const Failure& e){return failure<LevelSetChange>(e);}
} // namespace
} // namespace detail::nodal

Result<LevelSetChange> compare_level_sets(const MaterialConnectivity& a,const MaterialConnectivity& b,
        const AnalysisBudget& budget){return detail::nodal::measure(a,b,budget);}
Result<LevelSetChange> compare_level_sets(const ImplicitTopologySnapshot& a,const ImplicitTopologySnapshot& b,
        const AnalysisBudget& budget){return detail::nodal::measure(a,b,budget);}
} // namespace algoplasma::geometry::implicit

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)

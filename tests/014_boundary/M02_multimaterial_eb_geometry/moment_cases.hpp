// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/moments.hpp>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace moment_cases {
namespace g=algoplasma::geometry;
using namespace algoplasma::geometry::implicit;
constexpr double pi=3.14159265358979323846;
inline void expect(bool ok,const std::string& message){
    if(!ok)throw std::runtime_error(message);
}
inline void near(double actual,double expected,double scale=1,double tol=5e-13){
    if(!(std::abs(actual-expected)<=scale*tol)){
        std::cerr.precision(17);
        std::cerr<<"actual "<<actual<<" expected "<<expected<<" scale "<<scale<<'\n';
        throw std::runtime_error("moment mismatch");
    }
}
template<class T>T take(g::Result<T> r){
    if(!r){
        const auto& d=r.diagnostics.at(0);
        throw std::runtime_error(d.code+" "+d.location+" "+d.message);
    }
    return std::move(*r.value);
}
inline CheckedDefinition definition(std::string expression,Coordinates system=Coordinates::XYZ){
    Input input;
    input.coordinates=system;
    input.functions={{{"F"},std::move(expression)}};
    input.materials={{"low"},{"high"}};
    input.rules={{{"inside"},{"low"},"F<0"},{{"outside"},{"high"},"F>0"}};
    return take(check(std::move(input)));
}
inline MaterialTopologyOptions options(){
    MaterialTopologyOptions o;
    o.version="published";o.geometry_version="geometry";
    auto& b=o.budget;
    b.maximum_nodes=16777216;
    b.maximum_records=33554432;
    b.maximum_evaluations=4194304;
    b.maximum_comparisons=8388608;
    b.maximum_traces=32768;
    b.maximum_location_calls=2097152;
    b.line.maximum_refinement_steps=256;
    return o;
}
inline MaterialTopologyRequest cube(){
    MaterialTopologyRequest r;
    r.grid.id="cube";r.grid.version="1";
    for(auto& a:r.grid.edges)a={"0","1"};
    r.version="published";r.geometry_version="geometry";r.budget=options().budget;
    r.maximum_local_depth=3;
    return r;
}
inline ImplicitTopologySnapshot snapshot(g::Result<ImplicitTopologyOutcome> result){
    auto built=take(std::move(result));
    if(!built.snapshot){
        for(const auto& fail:built.failures)for(const auto& d:fail.diagnostics)
            std::cerr<<d.code<<" "<<d.message<<'\n';
        throw std::runtime_error("topology unavailable");
    }
    return *built.snapshot;
}
inline double first(const VolumeMoments<3>& m,int axis){
    std::array<unsigned,3> a{};
    a[axis]=1;
    return take(m.at(a))+m.center()[axis]*take(m.at({}));
}
inline double second(const VolumeMoments<3>& m,int axis){
    std::array<unsigned,3> a{};
    a[axis]=2;
    const auto c=m.center()[axis];
    return take(m.at(a))+2*c*first(m,axis)-c*c*take(m.at({}));
}
inline double normal_xx(const FaceMoments<3>& m){
    return take(m.normal({1,0,0}))[0]+m.center()[0]*take(m.normal({}))[0];
}
}

// 2026-12-25 16:46 +0800 | Kunpeng Zhong | create (Codex-assisted)

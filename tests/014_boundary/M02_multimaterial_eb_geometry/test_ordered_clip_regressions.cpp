// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/implicit_topology.hpp>
#include <algoplasma/geometry/curve_view.hpp>
#include <algorithm>
#include <iostream>
#include <map>
#include <stdexcept>
namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace {
void check(bool yes,const char* message){if(!yes)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> result){
    if(!result){
        for(const auto& d:result.diagnostics)std::cerr<<d.code<<":"<<d.message<<"\n";
        throw std::runtime_error("original public result has no value");
    }
    return std::move(*result.value);
}
v::AnalysisBudget budget(){
    v::AnalysisBudget b;
    b.maximum_nodes=33554432;
    b.maximum_records=134217728;
    b.maximum_comparisons=b.maximum_evaluations=b.maximum_location_calls=4194304;
    b.maximum_traces=16384;
    return b;
}
struct Fixture {v::CheckedDefinition definition;v::MaterialTopologyRequest request;};
Fixture fixture() {
    v::Input input;
    input.functions = {{{"f"}, "z-x*x-y*y"}, {{"g"}, "f-1/4"}};
    input.materials = {{"A"}, {"B"}, {"C"}};
    input.rules = {{{"a"}, {"A"}, "f<0"},
                   {{"b"}, {"B"}, "f>0&&g<0"},
                   {{"c"}, {"C"}, "g>0"}};
    v::MaterialTopologyRequest r;
    r.version="clipped-regression-1";
    r.geometry_version="original-1";
    r.grid.id="actual-grid";
    r.grid.version="1";
    r.grid.edges = {{{"-0.5","0.25"}, {"-0.5","0.5"}, {"-1","0.0625","2"}}};
    r.worker_count=1;
    r.budget=budget();
    return {take(v::check(std::move(input))),std::move(r)};
}
v::ImplicitTopologySnapshot graph(const Fixture& f){
    auto out=take(v::build_material_topology(f.definition,f.request));
    for(const auto& failure:out.failures)for(const auto& d:failure.diagnostics)
        std::cerr<<failure.stage<<"/"<<d.code<<"\n";
    check(out.snapshot.has_value(),"complete original-input Snapshot required");
    return std::move(*out.snapshot);
}
void branches(const v::ImplicitTopologySnapshot& s){
    for(const auto& point:s.point_uses())for(const auto& branch:point.branches){
        const auto& edge=s.edge_uses().at(branch.use.ordinal());
        const auto& ends=s.features().at(edge.feature.ordinal()).boundary_features;
        check(branch.end_occurrence<ends.size()&&ends[branch.end_occurrence]==point.feature,
              "each branch identifies its true ordered endpoint occurrence");
    }
}

void tangent(const v::ImplicitTopologySnapshot& s){
    check(s.fragments().size()==5&&s.faces().size()==24&&s.incidences().size()==29,
          "independent tangent fragment/face/incidence counts");
    std::size_t points=0,curves=0,loops=0;
    v::ExactPhysicalPoint p{v::Coordinates::XYZ,{"1/4","0","1/16"}};
    std::optional<v::ImplicitFeatureId> point;
    for(const auto& f:s.features()){
        points+=f.dimension==0;
        curves+=f.dimension==1;
        if(f.dimension==0&&take(f.geometry.query(p,budget())).hit){
            check(f.fragments.size()==4&&f.contact_pairs.size()==2,"touching point preserves four closures and two diagonal contacts");
            point=f.id;
        }
        if(f.dimension!=1||f.boundary_features.size()!=2||f.boundary_features[0]!=f.boundary_features[1])continue;
        ++loops;
        auto view=take(f.geometry.curve_view(budget()));
        check(view.capability()==v::CurveViewCapability::Complete&&view.topology()==v::CurveTopology::Open&&view.end_occurrences(),
              "a geometrically closed loop stopped at a junction is Open with two genuine end occurrences");
        const auto& ends=*view.end_occurrences();
        check(ends[0].chart!=ends[1].chart||ends[0].end!=ends[1].end,"same physical point retains distinct native chart-end occurrences");
        for(std::size_t e=0;e<ends.size();++e){
            const auto& end=ends[e];
            const std::array<std::string,3> decimal{"0.25","0","0.0625"};
            auto original=take(f.geometry.locate_curve(end.chart,decimal[view.chart(end.chart).parameter_axis()],"1e-20",budget()));
            check(original.endpoint&&*original.endpoint==e,"legacy explicit-chart location retains the two true end occurrences");
            auto position=take(view.chart(end.chart).domain()[end.end==v::ChartEnd::Lower?0:1].locate("1e-20",budget()));
            check(position.target_reached&&position.exact_bounds,"both actual endpoint locators retain precise bounds");
            const std::array<std::string,3> expected{"1/4","0","1/16"};
            for(unsigned a=0;a<3;++a)check(position.exact[a]&&*position.exact[a]==expected[a],"both ends are the same exact physical tangent point");
        }
        for(std::size_t i=0;i<view.chart_count();++i){
            auto chart=view.chart(i);
            for(auto end:{v::ChartEnd::Lower,v::ChartEnd::Upper})
                check(take(chart.locate_end(end,"1e-20",budget())).position.has_value(),"every actual native chart end remains locatable");
        }
    }
    check(points==21&&curves==39&&loops==1&&point,"independent complete tangent skeleton");
    std::map<std::size_t,std::size_t> visits;
    for(const auto& use:s.point_uses())if(use.feature==*point)++visits[use.face.ordinal()];
    check(std::any_of(visits.begin(),visits.end(),[](const auto& row){return row.second==2;}),
          "the same selected face retains two different sector visits at the tangent point");
    std::size_t total=0,disk_double_ends=0,categories=0;
    for(const auto& row:visits)total+=row.second;
    check(total==10,"the tangent point retains every one of its ten actual face occurrences");
    for(const auto& face:s.faces()){
        auto support=face.geometry.finite_support();
        std::optional<std::size_t> expected;
        bool disk=false;
        if(face.role==g::FaceRole::MaterialInterface&&face.direction.source&&face.direction.source->value=="f"&&support.cell()){
            disk=support.cell()->index[2]==0;
            expected=disk?1u:2u;
        }else if(face.role==g::FaceRole::OrdinaryChannel&&support.grid_face()&&support.grid_face()->axis==2){
            const auto& material=s.fragments().at(face.sides[0].fragment->ordinal()).material.value;
            check(material=="A"||material=="B","only the actual two material channels meet this tangent");
            disk=material=="B";
            expected=disk?1u:2u;
        }
        if(!expected)continue;
        ++categories;
        check(visits[face.id.ordinal()]==*expected,"lower f/shared B disks have one point use, upper f/shared A have two");
        if(disk)for(const auto& use:s.point_uses())if(use.feature==*point&&use.face==face.id){
            check(use.branches.size()==2&&use.branches[0].use==use.branches[1].use&&
                  use.branches[0].end_occurrence!=use.branches[1].end_occurrence,
                  "each disk retains both canonical ends of its one Open loop edge use");
            ++disk_double_ends;
        }
    }
    check(categories==4&&disk_double_ends==2,"both actual disk occurrences and both outside-sector faces are individually accounted");
}

}
int main() try {
    const auto snapshot = graph(fixture());
    branches(snapshot);
    tangent(snapshot);
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

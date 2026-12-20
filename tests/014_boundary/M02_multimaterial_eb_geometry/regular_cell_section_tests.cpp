// SPDX-License-Identifier: GPL-3.0-only
#include "hall_channel/hall_geometry.hpp"
#include "regular_cell_section.hpp"
#include "independent_section_proof.hpp"
#include "coupled_section_detail.hpp"
#include "coupled_fiber_topology.hpp"
#include "coupled_fiber_geometry.hpp"
#include "coupled_fiber_mosaic.hpp"
#include "implicit_topology_detail.hpp"
#include "material_shared_face_detail.hpp"
#include "scoped_mpfr_detail.hpp"
#include "section_sweep_detail.hpp"
#include "analysis_budget_detail.hpp"
#include "convex_connectivity.hpp"
#include <algoplasma/geometry/cartesian_faces.hpp>
#include <algoplasma/geometry/curve_view.hpp>
#include <algoplasma/geometry/implicit_topology.hpp>
#include <algoplasma/geometry/material_connectivity.hpp>
#include <map>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <tuple>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace d=v::detail;
namespace {
std::size_t checks=0;
void check(bool condition,std::string_view text){
    ++checks;
    if(!condition)throw std::runtime_error(std::string(text));
}

template<class T>T take(g::Result<T> result){
    if(!result)throw std::runtime_error(result.diagnostics.front().code);
    return std::move(*result.value);
}

v::CheckedDefinition definition(std::string expression){
    v::Input input;
    input.functions={{{"F"},std::move(expression)}};
    input.materials={{"negative"},{"positive"}};
    input.rules={{{"negative"},{"negative"},"F<0"},{{"positive"},{"positive"},"F>0"}};
    return take(v::check(input));
}

d::Rational q(const std::string& decimal){return d::original_rational(decimal,4096);}
d::Rational located(const std::string& exact){return d::affine_coordinate(exact,4096);}

std::array<int,2> tangents(int axis){
    std::array<int,2> order;int next=0;
    for(int d=0;d<3;++d)if(d!=axis)order[next++]=d;
    return order;
}

std::array<std::string,3> physical(int axis,const char* s,const char* u,const char* v){
    const auto t=tangents(axis);
    std::array<std::string,3> p;p[axis]=s;p[t[0]]=u;p[t[1]]=v;return p;
}

v::AnalysisBudget public_budget(){
    v::AnalysisBudget b;
    b.maximum_nodes=2097152;b.maximum_records=8388608;b.maximum_evaluations=1048576;
    b.maximum_comparisons=2097152;b.maximum_traces=2048;b.maximum_location_calls=65536;
    b.line.maximum_refinement_steps=256;
    return b;
}

v::ImplicitTopologyOutcome build_public(const v::CheckedDefinition& source,const v::CartesianGrid3& grid,
    int axis,bool material,std::size_t workers,const v::AnalysisBudget& budget,std::optional<std::size_t> local_depth={}){
    if(material){
        v::MaterialTopologyRequest r;r.grid=grid;r.geometry_version="original source";r.version="published";
        r.budget=budget;r.worker_count=workers;if(local_depth)r.maximum_local_depth=*local_depth;
        return take(v::build_material_topology(source,r));
    }
    v::ImplicitTopologyRequest r;r.version="published";if(local_depth)r.maximum_local_depth=*local_depth;
    auto& f=r.boundary.preparation.faces;f.grid=grid;f.geometry_version="original source";
    f.source={"F"};f.budget=budget;f.preferred_cell_axis=axis;f.worker_count=workers;
    return take(v::build_implicit_topology(source,r));
}

v::CartesianGrid3 double_cap_grid(int axis){
    v::CartesianGrid3 grid;
    grid.id="one physical double-cap root";grid.version="original mesh";grid.first_cell={-5,12,7};
    for(int a=0;a<3;++a)grid.edges[a]=a==axis?
        std::vector<std::string>{"0",".125"}:std::vector<std::string>{"0","1"};
    return grid;
}

std::string double_cap_source(int axis,bool reverse,bool exact_root){
    const std::array<std::string,3> xyz{"x","y","z"};
    const auto t=tangents(axis);
    auto source=xyz[axis]+"+exp("+xyz[t[0]]+"^2+"+xyz[t[1]]+"^2"+
        (exact_root?"-5/32)-17/16":")-5/4");
    return reverse?"-("+source+")":source;
}

v::AnalysisBudget double_cap_budget(){
    auto b=public_budget();
    b.maximum_nodes=16777216;b.maximum_records=33554432;b.maximum_evaluations=4194304;
    b.maximum_comparisons=8388608;b.maximum_traces=32768;b.maximum_location_calls=2097152;
    return b;
}

d::Rational shift(bool exact_root){return exact_root?d::Rational(5,32):d::Rational(0);}
d::Rational target(bool exact_root){return exact_root?d::Rational(17,16):d::Rational(5,4);}
std::array<d::Rational,2> radial_exp(const d::Rational& s){
    check(s>=-2&&s<=2,"the independent Taylor remainder uses exp(2)<8");
    d::Rational term(1),sum(1);
    for(int n=1;n<=28;++n){term*=s/d::Rational(n);sum+=term;}
    const d::Rational remainder=8*(term<0?-term:term)*(s<0?-s:s)/29;
    return {sum-remainder,sum+remainder};
}

void in_original_zero(const v::BoundaryPosition& position,int axis,bool exact_root,int stretch=1){
    check(position.target_reached&&position.exact_bounds.has_value(),"original curve point has certified three-axis bounds");
    const auto t=tangents(axis);
    const auto& b=*position.exact_bounds;
    std::array<d::Rational,3> lower,upper;
    for(int a=0;a<3;++a){
        const d::Rational lo(b[a].lower),hi(b[a].upper);
        check(hi>=lo&&hi-lo<=q("1e-12"),"each original coordinate meets the requested exact width");
        lower[a]=lo;upper[a]=hi;
    }
    const auto value=[&](const auto& x){
        auto exponential=radial_exp(stretch*x[t[0]]*x[t[0]]+x[t[1]]*x[t[1]]-shift(exact_root));
        for(auto& endpoint:exponential)endpoint+=x[axis]-target(exact_root);
        return exponential;
    };
    check(value(lower)[1]<=0&&value(upper)[0]>=0,"certified opposite endpoint signs bracket the original exponential zero");
}

void check_double_cap(const v::ImplicitTopologySnapshot& graph,const v::CartesianGrid3& grid,
    int axis,bool reverse,bool exact_root,const v::AnalysisBudget& budget){
    const v::CellKey root{grid.id,grid.version,grid.layer,grid.first_cell};
    check(graph.cells().size()==1&&graph.cells()[0].cell==root&&graph.fragments().size()==2&&
          graph.faces().size()==11&&graph.incidences().size()==12,"publication retains the one physical root and its exact incidence counts");
    std::array<std::size_t,6> walls{};
    const auto t=tangents(axis);
    std::optional<v::ImplicitFaceId> eb;
    for(const auto& face:graph.faces()){
        check(face.geometry.cell()&&*face.geometry.cell()==root,"every formal face belongs to the actual physical root");
        if(face.role==g::FaceRole::MaterialInterface){
            check(!eb&&face.sides[0].fragment&&face.sides[1].fragment&&face.sides[0].sigma==-face.sides[1].sigma,
                "the unique original EB face has distinct oriented fragment sides");
            eb=face.id;continue;
        }
        const auto* key=face.geometry.grid_face();
        check(key&&key->grid==root.grid&&key->version==root.version,"exterior area retains its physical grid face address");
        const auto end=key->fixed_index-root.index[key->axis];
        const auto other=tangents(key->axis);
        const std::array<std::int64_t,2> indices{root.index[other[0]],root.index[other[1]]};
        check((end==0||end==1)&&key->tangent_index==indices,"exterior area uses the actual physical plane and tangent indices");
        ++walls[2*key->axis+end];
    }
    check(eb&&walls[2*axis]==2&&walls[2*axis+1]==2&&walls[2*t[0]]==2&&walls[2*t[0]+1]==1&&
        walls[2*t[1]]==2&&walls[2*t[1]+1]==1,"all six physical walls have the analytic open patch counts");

    const auto* negative=reverse?"positive":"negative";
    const auto* positive=reverse?"negative":"positive";
    for(int end=0;end<2;++end){
        const auto* lateral=end?"1/5":"3/10";
        const d::Rational z(end,8),a(lateral);
        const auto circle=radial_exp(2*a*a-shift(exact_root));
        const auto chord=radial_exp(4*a*a-shift(exact_root));
        check(z+circle[1]<target(exact_root)&&z+chord[0]>target(exact_root),"the probe is mathematically inside the arc and outside its endpoint chord");
        const v::ExactPhysicalPoint p{v::Coordinates::XYZ,physical(axis,end?"1/8":"0",lateral,lateral)};
        std::size_t selected=0;
        for(const auto& wall:graph.faces())if(const auto* key=wall.geometry.grid_face();key&&key->axis==axis&&key->fixed_index==root.index[axis]+end){
            const auto hit=take(wall.geometry.finite_support().query(p,budget));
            check(hit.state==v::GeometryQueryState::Complete&&hit.location,"both boundary patches can classify the rational chord-control point");
            if(hit.location!=v::FacePointState::Interior){check(hit.location==v::FacePointState::Outside,"the opposite original patch is outside");continue;}
            const auto fragment=wall.sides[0].fragment?wall.sides[0].fragment:wall.sides[1].fragment;
            check(fragment&&graph.fragments()[fragment->ordinal()].material.value==negative,"the original curved patch owns the chord-control point");++selected;
        }
        check(selected==1,"the two actual cap openings are mutually exclusive");
    }

    const auto midpoint=(exact_root?17./16:5./4)-std::exp(exact_root?0.:5./32);
    const auto estimate=std::llround(1e12*midpoint);
    const auto original=radial_exp(d::Rational(5,32)-shift(exact_root));
    for(int side:{-1,1}){
        const auto height=std::to_string(estimate+40*side)+"e-12";
        if(side<0)check(q(height)+original[1]<target(exact_root),"independent strict original sign just below the root");
        else check(q(height)+original[0]>target(exact_root),"independent strict original sign just above the root");
        const v::PhysicalPoint p{v::Coordinates::XYZ,physical(axis,height.c_str(),".375",".125")};
        for(const auto& f:graph.fragments()){
            const auto hit=take(f.volume.query(p,budget));
            const auto expected=f.material.value==(side<0?negative:positive)?v::FragmentPointState::Interior:v::FragmentPointState::Outside;
            check(hit.state==expected,"public volume query brackets the true original root within 8e-11");
        }
    }

    std::array<std::size_t,3> boundary_planes{};
    std::size_t eb_curves=0;
    for(const auto& feature:graph.features())if(feature.dimension==1&&std::find(feature.faces.begin(),feature.faces.end(),*eb)!=feature.faces.end()){
        ++eb_curves;
        const v::GridFaceKey* plane=nullptr;
        for(const auto& face:feature.faces)if(face!=*eb){
            const auto* key=graph.faces()[face.ordinal()].geometry.grid_face();
            check(key&&(!plane||*key==*plane),"each true EB boundary arc belongs to just one physical clipping plane");
            plane=key;
        }
        check(plane&&feature.faces.size()==3&&feature.boundary_features.size()==2,"one maximal open arc is shared by three actual faces");
        ++boundary_planes[plane->axis];
        const auto view=take(feature.geometry.curve_view(budget));
        check(view.capability()==v::CurveViewCapability::Complete&&view.topology()==v::CurveTopology::Open&&view.chart_count()>0,
            "physical EB arc exposes complete owning native charts");
        std::array<bool,2> hits{};
        for(const auto& id:feature.boundary_features){
            const auto point=take(graph.features()[id.ordinal()].geometry.locate_vertex("1e-12",budget));
            in_original_zero(point,axis,exact_root);
            if(plane->axis==axis){
                for(std::size_t i=0;i<2;++i)
                    hits[i]|=point.exact[t[i]]&&d::Rational(*point.exact[t[i]])==0;
            }else{
                const auto& value=point.exact[axis];
                if(value&&d::Rational(*value)==0)hits[0]=true;
                if(value&&d::Rational(*value)==d::Rational(1,8))hits[1]=true;
            }
        }
        check(hits[0]&&hits[1],"only the two genuine physical endpoints are formal vertices of this arc");
        for(std::size_t i=0;i<view.chart_count();++i){
            const auto chart=view.chart(i);
            const auto lower=take(chart.locate_end(v::ChartEnd::Lower,"1e-12",budget));
            const auto upper=take(chart.locate_end(v::ChartEnd::Upper,"1e-12",budget));
            check(lower.position&&upper.position,"true chart endpoints retain original positions");
            in_original_zero(*lower.position,axis,exact_root);in_original_zero(*upper.position,axis,exact_root);
            const auto p=chart.parameter_axis();
            const auto sample=std::to_string((lower.position->enclosure[p].upper+upper.position->enclosure[p].lower)/2);
            const auto actual=take(chart.query(sample,"1e-12",budget));
            check(actual.membership==v::ChartMembership::Interior&&actual.position&&actual.backing_piece,
                "interior chart query has an original curve piece");
            in_original_zero(*actual.position,axis,exact_root);
        }
    }
    check(eb_curves==4&&boundary_planes[axis]==2&&boundary_planes[t[0]]==1&&boundary_planes[t[1]]==1,
        "the EB perimeter has exactly four distinguishable arcs and no artificial feature");
    if(exact_root){
        const v::ExactPhysicalPoint point{v::Coordinates::XYZ,physical(axis,"1/16","3/8","1/8")};
        const auto& surface=graph.faces()[eb->ordinal()].geometry;
        const auto query=take(surface.finite_support().query(point,budget));
        check(query.state==v::GeometryQueryState::Complete&&query.location==v::FacePointState::Interior,
            "a true original EB point on a subdivision seam is interior to the physical EB");
        for(const auto& incidence:graph.incidences())if(incidence.face==*eb){
            v::NormalQueryRequest n;n.budget=budget;
            const auto normals=take(graph.outward_normals(incidence.id,point,n));
            check(normals.state==v::GeometryQueryState::Complete&&!normals.finite_normals.empty(),"each true EB side has an outward normal");
            for(const auto& use:normals.finite_normals){
                check(use.normal.exact_ray.has_value(),"exp(0) preserves the exact source gradient ray");
                const auto& ray=*use.normal.exact_ray;
                const d::Rational dz(ray[axis]);
                check(dz*incidence.sigma*(reverse?-1:1)>0&&d::Rational(ray[t[0]])==3*dz/4&&d::Rational(ray[t[1]])==dz/4,
                    "actual incidence transforms all three original derivative components");
            }
        }
    }
}

void double_cap_graph(){
    const auto budget=double_cap_budget();
    for(int axis:{0,1,2})for(bool reverse:{false,true})for(bool material:{false,true})for(bool exact:{false,true}){
        const auto grid=double_cap_grid(axis);
        const auto built=build_public(definition(double_cap_source(axis,reverse,exact)),grid,axis,material,1,budget);
        if(!built.snapshot){
            for(const auto& f:built.failures)for(const auto& d:f.diagnostics)
                std::cerr<<f.stage<<" "<<d.code<<" "<<d.location<<" "<<d.message<<'\n';
        }
        check(built.snapshot.has_value(),"public one-cell double-cap graph must be complete");
        check((material?built.snapshot->material_build_request()!=nullptr:built.snapshot->current_build_request()!=nullptr)&&
            built.execution_report&&built.execution_report->cell_stage().total_tasks==1,"publication retains its public request and sole original physical cell task");
        check_double_cap(*built.snapshot,grid,axis,reverse,exact,budget);
    }
}

void double_cap_controls(){
    const auto grid=double_cap_grid(2);
    const auto source=definition(double_cap_source(2,false,false));
    const auto budget=double_cap_budget();
    const auto run=[&](const v::CheckedDefinition& original,bool material,std::size_t depth,v::AnalysisBudget work){
        if(material){
            v::MaterialTopologyRequest r;r.grid=grid;r.geometry_version="original source";r.version="published";
            r.budget=work;r.maximum_local_depth=depth;return take(v::build_material_topology(original,r));
        }
        v::ImplicitTopologyRequest r;r.version="published";r.maximum_local_depth=depth;
        auto& f=r.boundary.preparation.faces;f.grid=grid;f.geometry_version="original source";
        f.source={"F"};f.budget=work;
        return take(v::build_implicit_topology(original,r));
    };
    const auto cause=[](const v::ImplicitTopologyOutcome& out,std::string_view code,std::string_view detail={}){
        for(const auto& f:out.failures)for(const auto& d:f.diagnostics)
            if(d.code==code&&d.message.find(detail)!=std::string::npos)return true;
        return false;
    };
    for(bool material:{false,true}){
        const auto direct=run(source,material,0,budget);
        check(!direct.snapshot&&cause(direct,"PLANAR_NONMONOTONE_UNSUPPORTED"),"depth zero preserves the actual direct cap error");
        const auto limited=run(source,material,2,budget);
        check(!limited.snapshot&&cause(limited,"REGULAR_DOUBLE_CAP_DEPTH")&&cause(limited,"ADAPTIVE_LOCAL_ADDRESS","[0,0.25]")&&
            limited.failures.front().cell&&limited.failures.front().cell->index==grid.first_cell,
            "under-resolved tangent split preserves the original finite box and cell address");
        const auto complete=run(source,material,3,budget);
        check(complete.snapshot&&complete.snapshot->faces().size()==11&&complete.execution_report&&
            complete.consumption.nodes==complete.execution_report->consumption().nodes&&
            complete.consumption.records==complete.snapshot->consumption().records,
            "three exact local levels suffice and all phases charge the request ledger once");
        auto records=budget;records.maximum_records=complete.consumption.records;
        check(run(source,material,3,records).snapshot.has_value(),"the measured complete record capacity including the execution report is sufficient");
        --records.maximum_records;
        const auto low=run(source,material,3,records);
        check(!low.snapshot&&cause(low,"ANALYSIS_RECORD_BUDGET"),"one less record preserves the actual exhausted work item");
        auto small=budget;small.maximum_nodes=(complete.consumption.nodes+direct.consumption.nodes)/2;
        const auto stopped=run(source,material,3,small);
        check(!stopped.snapshot&&cause(stopped,"ANALYSIS_NODE_BUDGET")&&
            stopped.failures.front().cell&&stopped.failures.front().cell->index==grid.first_cell,
            "real cumulative work exhaustion keeps the actual original parent and first cause");
        auto face_budget=budget;face_budget.maximum_nodes=material?2400:1400;
        const auto donor_stop=run(source,material,3,face_budget);
        check(!donor_stop.snapshot&&(cause(donor_stop,"ANALYSIS_NODE_BUDGET")||cause(donor_stop,"LINE_NODE_BUDGET"))&&
            cause(donor_stop,"ADAPTIVE_LOCAL_ADDRESS","original donor finite face axis")&&
            donor_stop.failures.front().cell&&donor_stop.failures.front().cell->index==grid.first_cell,
            "a donor face worker stop preserves its real finite side and original outer cell");
        const auto bump=definition("z+exp(x*x+y*y)-5/4-2560*(x*(1-x)*y*(1-y))^2*exp(-256*((x-.75)^2+(y-.75)^2))");
        const auto unknown=run(bump,material,8,budget);
        check(!unknown.snapshot,"boundary agreement does not authorize a simple double-cap graph for a different actual zero set");
        const auto all_strict=definition("8*z+exp(x)+exp(y)-21/5");
        const auto monotone=build_public(all_strict,grid,2,material,1,budget);
        check(monotone.snapshot&&monotone.snapshot->cells().size()==1&&monotone.snapshot->fragments().size()==2&&
              monotone.snapshot->faces().size()==13&&monotone.snapshot->incidences().size()==14,
            "strict derivatives in all three directions permit six genuinely cut physical walls");
        const auto constant=run(definition("z+exp(x)-3/2"),material,3,budget);
        check(constant.snapshot&&constant.snapshot->faces().size()==11,"an identically zero tangential derivative preserves the true cylindrical section");
    }

    const auto formal=[&](auto configure){
        v::ImplicitTopologyRequest r;r.version="published";
        auto& f=r.boundary.preparation.faces;f.grid=grid;f.geometry_version="original source";f.source={"F"};f.budget=budget;
        configure(r);
        return take(v::build_implicit_topology(source,r));
    };
    const auto complete=formal([](auto&){});
    check(complete.snapshot.has_value(),"wide physical/formal limits give the double-cap graph");
    const auto identity=complete.snapshot->identity_key().size(),signature=complete.snapshot->signature().size();
    const auto uses=complete.snapshot->edge_uses().size();
    const auto at=formal([&](auto& r){
        r.maximum_identity_characters=identity;r.maximum_signature_characters=signature;
        r.boundary.maximum_vertices=12;r.boundary.maximum_uses=uses;
        r.boundary.preparation.maximum_walks=11;r.boundary.preparation.maximum_walk_uses=uses;
        r.boundary.preparation.faces.maximum_patches=10;
    });
    check(at.snapshot&&at.snapshot->signature()==complete.snapshot->signature(),"exact formal byte, vertex, use and patch counts permit the same actual graph");
    const auto rejects=[&](auto configure,std::string_view code){
        const auto rest=formal(configure);
        check(!rest.snapshot&&cause(rest,code)&&rest.failures.front().cell&&rest.failures.front().cell->index==grid.first_cell,
            "each separate published limit preserves its actual original physical cell and cause");
    };
    rejects([&](auto& r){r.maximum_identity_characters=identity-1;},"TOPOLOGY_IDENTITY_BUDGET");
    rejects([&](auto& r){r.maximum_signature_characters=signature-1;},"TOPOLOGY_SIGNATURE_BUDGET");
    rejects([](auto& r){r.maximum_relations=0;},"TOPOLOGY_RELATION_BUDGET");
    rejects([](auto& r){r.boundary.maximum_vertices=0;},"COMPLEX_VERTEX_BUDGET");
    rejects([](auto& r){r.boundary.maximum_uses=0;},"COMPLEX_USE_BUDGET");
    rejects([](auto& r){r.boundary.maximum_proofs=0;},"COMPLEX_PROOF_BUDGET");
    rejects([](auto& r){r.boundary.maximum_candidates=0;},"COMPLEX_CANDIDATE_BUDGET");
    rejects([](auto& r){r.boundary.preparation.faces.maximum_patches=9;},"FACE_PATCH_BUDGET");
    rejects([](auto& r){r.boundary.preparation.maximum_walks=10;},"BOUNDARY_WALK_BUDGET");
    rejects([&](auto& r){r.boundary.preparation.maximum_walk_uses=uses-1;},"BOUNDARY_WALK_USE_BUDGET");
    rejects([](auto& r){r.boundary.preparation.maximum_atoms=0;},"BOUNDARY_ATOM_BUDGET");
    rejects([](auto& r){r.boundary.preparation.maximum_points=0;},"BOUNDARY_POINT_BUDGET");
    rejects([](auto& r){r.boundary.preparation.maximum_events=0;},"BOUNDARY_EVENT_BUDGET");
    rejects([](auto& r){r.boundary.maximum_signature_characters=0;},"COMPLEX_SIGNATURE_BUDGET");

    v::Input missing;
    missing.functions={{{"F"},double_cap_source(2,false,false)}};
    missing.materials={{"negative"}};
    missing.rules={{{"negative"},{"negative"},"F<0"}};
    const auto incomplete=take(v::check(std::move(missing)));
    for(bool material:{false,true}){
        const auto stop=run(incomplete,material,3,budget);
        check(!stop.snapshot&&cause(stop,"ADAPTIVE_LOCAL_ADDRESS"," local region ")&&stop.failures.front().cell&&
            stop.failures.front().cell->index==grid.first_cell,
            "an uncovered donor region preserves its real closed box and original physical cell");
    }
}

const v::ImplicitTopologySnapshot& complete_shared(const v::ImplicitTopologyOutcome& result){
    if(!result.snapshot)for(const auto& failure:result.failures)for(const auto& issue:failure.diagnostics)
        std::cerr<<failure.stage<<" "<<issue.code<<" "<<issue.location<<" "<<issue.message<<'\n';
    check(result.snapshot.has_value(),"real adjacent cells produce one complete graph");
    return *result.snapshot;
}

v::CartesianGrid3 signed_factor_grid(std::array<std::vector<std::string>,3> edges){
    v::CartesianGrid3 grid;grid.id="original signed factor box";grid.version="mesh";grid.first_cell={2,-4,9};
    grid.edges=std::move(edges);return grid;
}

v::Input hall_channel_input(){
    auto input=definition("z").input();
    input.parameters=hall_channel::parameters();
    input.functions[0].expression=hall_channel::expression(input.coordinates);
    return input;
}

void check_curved_rim(const v::CheckedDefinition& original,const v::CartesianGrid3& grid,
    const v::ImplicitTopologySnapshot& graph,const v::ExactPhysicalPoint& rim,
    const std::array<std::array<d::Rational,3>,2>& gradients){
    const auto budget=double_cap_budget();
    check(graph.cells().size()==1&&graph.fragments().size()==2&&graph.faces().size()==11&&graph.incidences().size()==12,
        "one physical rim cell gives two fragments, ten exterior faces and one two-piece EB");
    check(!graph.boundary_complex()&&graph.cells()[0].cell==v::CellKey{grid.id,grid.version,grid.layer,grid.first_cell},
        "formal publication retains the actual physical cell");
    const v::ImplicitFaceRecord* eb=nullptr;
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        check(!eb,"the actual cap and side are one logical EB");eb=&face;
    }
    check(eb&&eb->direction.source==g::SourceId{"F"}&&eb->sides[0].sigma==1&&eb->sides[1].sigma==-1&&
        eb->sides[0].fragment&&eb->sides[1].fragment&&
        graph.fragments()[eb->sides[0].fragment->ordinal()].material.value=="negative"&&
        graph.fragments()[eb->sides[1].fragment->ordinal()].material.value=="positive",
        "opposite original strict materials retain their signed EB incidence");
    const auto support=eb->geometry.finite_support();
    if(!original.input().surfaces.empty()){
        check(eb->surface_tags==std::vector<g::SurfaceTag>{{"physical-rim"}}&&
            graph.fragments()[eb->sides[0].fragment->ordinal()].region_tags==std::vector<g::RegionTag>{{"negative"}}&&
            graph.fragments()[eb->sides[1].fragment->ordinal()].region_tags==std::vector<g::RegionTag>{{"positive"}},
            "the original source surface and both original region labels stay on their actual supports");
    }
    check(&support.definition().input()==&original.input()&&support.piece_count()==2&&support.cycle_count()==1&&
        support.internal_feature_count()==1&&eb->internal_features.size()==1,
        "the complete original finite EB retains two analytic patches, a perimeter and a real internal curve");
    const auto hit=take(support.query(rim,budget));
    check(hit.state==v::GeometryQueryState::Complete&&hit.location==v::FacePointState::Interior&&
        hit.crease&&!hit.artificial_seam&&hit.pieces.size()==2&&hit.lowest_atom_dimension==1&&hit.internal_features.size()==1,
        "the exact algebraic rim point hits both closed patches and the real internal crease");
    for(const auto& piece:hit.pieces){
        const auto source=piece.piece.source(0);
        check(source.source()==g::SourceId{"F"}&&source.effective()&&&source.definition().input()==&original.input()&&
            !piece.piece.root_surface()&&!source.root_surface()&&!source.face_analysis()&&!piece.piece.planar_area(),
            "the source handle exposes the original checked function on both real trimmed patches");
        const auto actual=take(source.query(rim,budget));
        check(actual.state==v::GeometryQueryState::Complete&&actual.exact_value=="0"&&
            actual.smoothness==v::Smoothness::NonsmoothCandidate&&!actual.gradient,
            "the original scalar is zero at the crease and has two gradient limits");
    }
    const auto curve=support.internal_feature(0);
    const auto curve_hit=take(curve.query(rim,budget));
    check(curve.same_owner(hit.internal_features[0])&&curve_hit.state==v::GeometryQueryState::Complete&&curve_hit.hit&&!curve_hit.boundary,
        "the true curved internal feature independently recognizes the rational rim point");
    const auto view=take(curve.curve_view(budget));
    check(view.capability()==v::CurveViewCapability::Complete&&view.chart_count()>0&&view.end_occurrences(),
        "the curve owns its real bounded native arc and genuine ends");
    for(const auto& end:*view.end_occurrences()){
        const auto value=take(view.chart(end.chart).locate_end(end.end,"1e-12",budget));
        check(value.position&&value.position->target_reached&&value.position->exact_bounds,
            "the true curve end has a certified physical location");
        for(std::size_t a=0;a<3;++a)check(!value.position->original_roots[a]&&!value.position->dynamic_roots[a]&&!value.position->bindings[a],
            "the location needs no private source backing");
    }
    v::NormalQueryRequest normal;normal.budget=budget;
    const auto directions=[&](const auto& query,int sigma){
        check(query.state==v::GeometryQueryState::Complete&&query.finite_normals.size()==2,
            "the crease exposes both actual effective original directions");
        std::array<bool,2> seen{};
        for(const auto& use:query.finite_normals){
            check(use.source&&use.source->source()==g::SourceId{"F"}&&use.normal.exact_ray,
                "normal direction retains its original source and certified ray");
            std::array<d::Rational,3> ray;
            for(unsigned a=0;a<3;++a)ray[a]=sigma*d::Rational((*use.normal.exact_ray)[a]);
            for(std::size_t i=0;i<2;++i)if(ray==gradients[i])seen[i]=true;
        }
        check(seen[0]&&seen[1],"the two signed exact rays retain both independent original gradient limits and their amplitudes");
    };
    directions(take(graph.reference_normals(eb->id,rim,normal)),1);
    for(const auto& incidence:graph.incidences())if(incidence.face==eb->id)
        directions(take(graph.outward_normals(incidence.id,rim,normal)),incidence.sigma);
    for(const auto& fragment:graph.fragments()){
        check(!fragment.volume.single_cell_support()&&take(fragment.volume.query(rim,budget)).state==v::FragmentPointState::Boundary,
            "the actual closed finite fragments both contain the real rim");
    }
    for(const auto& face:graph.faces())for(const auto& id:face.point_uses){
        const auto& sector=graph.point_uses()[id.ordinal()];
        check(sector.face==face.id&&sector.finite_occurrence&&sector.branches.size()==2&&
            sector.finite_occurrence->dimension()==0,"each original directed cycle publishes its reciprocal point sector");
        for(const auto& branch:sector.branches){
            const auto& edge=graph.edge_uses()[branch.use.ordinal()];
            check(edge.face==face.id&&graph.features()[edge.feature.ordinal()].boundary_features.at(branch.end_occurrence)==sector.feature,
                "incoming and outgoing branch ends both belong to the true sector point");
        }
    }
}

void nonmonotone_rim(){
    // The ellipse crosses both y walls. The two outer lobes below the
    // cap communicate above it, despite the lack of a monotone partial.
    const auto source=definition("max(z-.5,(x-.5)^2+4*(y-.5)^2-.0625)");
    const auto grid=signed_factor_grid({{{"0","1"},{".45",".55"},{"0","1"}}});
    const v::CellKey host{grid.id,grid.version,grid.layer,grid.first_cell};
    const auto budget=double_cap_budget();
    for(bool material:{false,true}){
        const auto result=build_public(source,grid,2,material,1,budget);
        const auto& graph=complete_shared(result);
        check(graph.cells().size()==1&&graph.cells().front().cell==host&&graph.fragments().size()==2&&
              graph.faces().size()==11&&graph.incidences().size()==12,"one physical cell with a capped strip");
        // Eight corners and four real intersections on each of two levels.
        const auto vertices=std::count_if(graph.features().begin(),graph.features().end(),
            [](const auto& feature){return feature.dimension==0;});
        check(vertices==16&&graph.features().size()==42&&graph.edge_uses().size()==56&&graph.point_uses().size()==56,
              "the projection turns introduce no physical vertices or extra curve uses");
        check(result.execution_report&&result.execution_report->cell_stage().total_tasks==1&&
              d::equal_consumption(result.execution_report->consumption(),graph.consumption())&&
              d::equal_consumption(result.consumption,graph.consumption()),"one cumulative physical work ledger");
        const auto& attempts=result.execution_report->failures();
        check(std::any_of(attempts.begin(),attempts.end(),[&](const auto& f){
            return f.cell&&*f.cell==host&&!f.diagnostics.empty()&&f.diagnostics.front().code=="CELL_MONOTONICITY";
        }),"retain the auxiliary proof stop on the host cell");
        const auto eb=std::find_if(graph.faces().begin(),graph.faces().end(),[](const auto& f){
            return f.role==g::FaceRole::MaterialInterface;
        });
        check(eb!=graph.faces().end()&&eb->internal_features.size()==2&&
              eb->geometry.finite_support().piece_count()==5,"a cap and four native side charts form two creases");
        for(const std::string x:{"1/4","3/4"}){
            const v::ExactPhysicalPoint rim{v::Coordinates::XYZ,{x,"1/2","1/2"}};
            const auto hit=take(eb->geometry.finite_support().query(rim,budget));
            check(hit.crease&&hit.pieces.size()==3&&hit.internal_features.size()==1&&hit.lowest_atom_dimension==1&&
                  hit.location==v::FacePointState::Interior,"the projection turn is inside one crease");
            const auto& curve=hit.internal_features.front();
            const auto view=take(curve.curve_view(budget));
            const auto turn=take(curve.query(rim,budget));
            check(view.chart_count()==2&&view.end_occurrences()&&turn.hit&&!turn.boundary,
                  "two native charts have only their two physical endpoints");
            for(const auto* y:{"47/104","57/104"}){
                const v::ExactPhysicalPoint flank{v::Coordinates::XYZ,{x=="1/4"?"7/26":"19/26",y,"1/2"}};
                check(take(curve.query(flank,budget)).hit,"both flanks of the turn belong to this curve");
            }
            v::NormalQueryRequest request;request.budget=budget;
            const auto normals=take(graph.reference_normals(eb->id,rim,request));
            std::set<std::array<std::string,3>> rays;
            for(const auto& use:normals.finite_normals)rays.insert(use.normal.exact_ray.value());
            check(rays==std::set<std::array<std::string,3>>{{"0","0","1"},{x=="1/4"?"-1/2":"1/2","0","0"}},
                  "the two side charts share one limiting gradient, distinct from the cap");
        }
        for(const auto& fragment:graph.fragments()){
            for(const auto* x:{"1/8","1/2","7/8"}){
                const v::ExactPhysicalPoint p{v::Coordinates::XYZ,{x,"1/2","1/4"}};
                const bool inside=(p.values[0]=="1/2")==(fragment.material.value=="negative");
                check(take(fragment.volume.query(p,budget)).state==
                      (inside?v::FragmentPointState::Interior:v::FragmentPointState::Outside),
                      "both outer lobes belong to the same positive fragment");
            }
        }
        auto tight=budget;
        tight.maximum_nodes=result.consumption.nodes-1;
        const auto stop=build_public(source,grid,2,material,1,tight);
        check(!stop.snapshot&&stop.failures.at(0).diagnostics.at(0).code=="ANALYSIS_NODE_BUDGET",
              "the section retry cannot reset the shared analysis budget");
    }
}

void singular_sections(){
    const auto grid=signed_factor_grid({{{"0","1"},{"0","1"},{"0","1"}}});
    const auto budget=double_cap_budget();
    const auto build=[&](const std::string& q){
        return build_public(definition("max(z-.5,"+q+")"),grid,2,true,1,budget);
    };
    const auto line=[&](const std::string& q,const std::string& x,bool crossing){
        const auto result=build(q);
        const auto& graph=complete_shared(result);
        const v::ExactPhysicalPoint point{v::Coordinates::XYZ,{x,"1/2","1/4"}};
        unsigned matches=0;
        for(const auto& f:graph.features())if(take(f.geometry.query(point,budget)).hit){
            ++matches;
            check(f.dimension==1&&f.boundary_features.size()==2&&f.contact_pairs.size()==(crossing?1u:0u),
                  "the axial junction is a finite curve with the correct contact pair");
            if(crossing){
                const auto& [a,b]=f.contact_pairs.front();
                check(a!=b&&graph.fragments()[a.ordinal()].material.value=="negative"&&
                      graph.fragments()[b.ordinal()].material.value=="negative","the two negative lobes only touch");
            }
            for(auto face:f.faces){
                const auto hit=take(graph.faces()[face.ordinal()].geometry.query(point,budget));
                check(!hit.artificial_seam&&hit.lowest_atom_dimension==1&&(hit.crease||hit.boundary),
                      "each incident face keeps the actual axial trace");
            }
        }
        check(matches==1&&graph.fragments().size()==(crossing?3u:2u),"one junction, no spurious transport");
    };
    line("(x-.5)*(y-.5)","1/2",true);
    line("x^2-(y-.5)^2","0",true);
    line("(y-.5)^2-(x-.5)^3","1/2",false);
    // Four cells share the axis of the crossing. Each contributes two
    // fragments. At the cap two more pairs become face neighbours.
    const auto split=signed_factor_grid({{{"0",".5","1"},{"0",".5","1"},{"0","1"}}});
    const auto crossing=build_public(definition("max(z-.5,(x-.5)^2-(y-.5)^2)"),split,2,true,1,budget);
    const auto& graph=complete_shared(crossing);
    const auto contacts=[&](const std::string& y,const std::string& z,int dimension,
                            std::size_t bodies,std::size_t pairs){
        const v::ExactPhysicalPoint p{v::Coordinates::XYZ,{"1/2",y,z}};
        unsigned matches=0;
        for(const auto& f:graph.features())if(f.dimension==dimension&&take(f.geometry.query(p,budget)).hit){
            ++matches;
            check(f.fragments.size()==bodies&&f.contact_pairs.size()==pairs,
                  "contact pairs use only the faces incident to this feature");
        }
        check(matches==1,"one physical feature at the requested dimension");
    };
    contacts("1/2","1/4",1,8,20);
    contacts("1/2","1/2",0,8,18);
    contacts("1/4","1/2",1,4,2);
    const auto isolated=build("(x-.5)^2+(y-.5)^2");
    check(!isolated.snapshot&&isolated.failures.at(0).diagnostics.at(0).code=="SECTION_SWEEP_UNRESOLVED",
          "an isolated trace must not disappear inside a full wall");
}

void curved_rims(){
    nonmonotone_rim();
    singular_sections();
    const auto budget=double_cap_budget();
    auto hall=hall_channel_input();
    hall.surfaces={{{"physical-rim"},{"F"},g::MaterialId{"negative"},g::MaterialId{"positive"}},
                   {{"opposite"},{"F"},g::MaterialId{"positive"},g::MaterialId{"negative"}}};
    const auto original=take(v::check(hall));
    const auto xyz=[](std::array<std::string,3> p){
        for(auto& coordinate:p)if(coordinate.find('.')!=std::string::npos)coordinate=d::text(q(coordinate));
        return v::ExactPhysicalPoint{v::Coordinates::XYZ,std::move(p)};
    };
    const auto r35=signed_factor_grid({{{".031",".039"},{".004",".008"},{".022",".028"}}});
    const auto xy_r35=signed_factor_grid({r35.edges[1],r35.edges[0],r35.edges[2]});
    const auto r50=signed_factor_grid({{{".045",".054"},{".004",".008"},{".022",".028"}}});
    // Probe the same formula outside the example mesh to verify its finite outer rim.
    const auto outer_rim=signed_factor_grid({{{".077",".083"},{".057",".063"},{".022",".028"}}});
    const auto ellipse=signed_factor_grid({{{".043",".049"},{".0098",".0102"},{".023",".027"}}});
    const auto permuted=signed_factor_grid({ellipse.edges[2],ellipse.edges[0],ellipse.edges[1]});
    const auto deformed=definition("(2+abs(y-.010))*max(z-.025,((x-.040)^2+4*(y-.006)^2-.0001)/.020)");
    const auto min_form=definition("-(2+abs(z-.010))*min(.025-x,(.0001-(y-.040)^2-4*(z-.006)^2)/.020)");
    for(bool material:{false,true}){
        const auto run=[&](const auto& source,const auto& grid,int axis,const auto& point,
            const std::array<std::array<d::Rational,3>,2>& gradients){
            const auto result=build_public(source,grid,axis,material,1,budget);
            check_curved_rim(source,grid,complete_shared(result),point,gradients);
            return result;
        };
        const auto first=run(original,r35,2,xyz({"693/20200","7/1010","1/40"}),
            {{{d::Rational(-120*99,7*101),d::Rational(-120*20,7*101),0},{0,0,-24}}});
        const auto xy=run(original,xy_r35,2,xyz({"7/1010","693/20200","1/40"}),
            {{{d::Rational(-120*20,7*101),d::Rational(-120*99,7*101),0},{0,0,-24}}});
        const auto xy_eb=std::find_if(xy.snapshot->faces().begin(),xy.snapshot->faces().end(),[](const auto& f){
            return f.role==g::FaceRole::MaterialInterface;
        });
        const auto xy_side=take(xy_eb->geometry.finite_support().query(xyz({"7/1010","693/20200","3/125"}),budget));
        check(xy_side.state==v::GeometryQueryState::Complete&&xy_side.pieces.size()==1&&
            xy_side.location==v::FacePointState::Interior&&!xy_side.crease,
            "the exact nonterminating rational point belongs to the selected trimmed side in swapped shape coordinates");
        run(original,r50,2,xyz({"51/1028","8/1285","1/40"}),
            {{{d::Rational(120*255,7*257),d::Rational(120*32,7*257),0},{0,0,d::Rational(-120,7)}}});
        run(original,outer_rim,2,xyz({".080",".060",".025"}),
            {{{d::Rational(-416,7),d::Rational(-312,7),0},{0,0,d::Rational(-520,7)}}});
        const auto shape=run(deformed,ellipse,2,xyz({".046",".010",".025"}),
            {{{d::Rational(6,5),d::Rational(16,5),0},{0,0,2}}});
        run(min_form,permuted,0,xyz({".025",".046",".010"}),
            {{{0,d::Rational(6,5),d::Rational(16,5)},{2,0,0}}});
        const auto& graph=*shape.snapshot;
        const auto ordinary_edge=xyz({".049",".0098",".025"});
        std::size_t physical_spans=0;
        for(const auto& feature:graph.features()){
            const auto hit=take(feature.geometry.query(ordinary_edge,budget));
            if(!hit.hit)continue;
            check(feature.dimension==1&&!hit.boundary,"the exact outlet height is not a spurious vertex of an uncut physical edge");
            ++physical_spans;
        }
        check(physical_spans==1,"both true incident wall patches keep one shared complete axial edge");
        const auto eb=std::find_if(graph.faces().begin(),graph.faces().end(),[](const auto& f){return f.role==g::FaceRole::MaterialInterface;});
        const auto source=eb->geometry.finite_support().piece(0).source(0);
        const auto outside=take(source.query(xyz({".046",".010",".028"}),budget));
        const auto cap=take(source.query(xyz({".045",".010",".025"}),budget));
        const auto side=take(source.query(xyz({".046",".010",".024"}),budget));
        check(outside.exact_value=="3/500"&&cap.exact_gradient&&(*cap.exact_gradient)[2]=="2"&&
            side.exact_gradient&&(*side.exact_gradient)[0]=="6/5"&&(*side.exact_gradient)[1]=="16/5",
            "original off-skin values and each smooth branch keep the physical gradient amplitude");
        for(const auto& fragment:graph.fragments()){
            const bool positive=fragment.material.value=="positive";
            for(const auto& [p,expected]:std::vector<std::pair<v::ExactPhysicalPoint,bool>>{
                {xyz({".045",".010",".024"}),false},{xyz({".047",".010",".024"}),true},
                {xyz({".045",".010",".026"}),true},{xyz({".046",".010",".026"}),true},
                {xyz({".047",".010",".025"}),true}}){
                const auto state=take(fragment.volume.query(p,budget)).state;
                check(state==(positive==expected?v::FragmentPointState::Interior:v::FragmentPointState::Outside),
                    "strict regions and eliminated auxiliary seams have exact physical volume membership");
            }
        }
        const auto two_workers=build_public(original,r35,2,material,2,budget);
        check(complete_shared(two_workers).signature()==first.snapshot->signature(),
            "worker count preserves the original canonical graph");
        for(const auto* expression:{"max(z-.025,((x-.040)^2+4*(y-.006)^2-.0001)/.020)+sqrt(y-.010)",
            "abs(y-.010)*max(z-.025,((x-.040)^2+4*(y-.006)^2-.0001)/.020)",
            "max(0,max(z-.025,((x-.040)^2+4*(y-.006)^2-.0001)/.020))"}){
            check(!build_public(definition(expression),ellipse,2,material,1,budget).snapshot,
                "invalid domain, touching factor and zero plateau require original bounded behavior");
        }
    }

    const auto disconnected=definition("max(z,x+(y*y-1)^2-.1)");
    const auto bays=signed_factor_grid({{{"0",".2"},{"-1.4","1.4"},{"-.2",".2"}}});
    for(bool material:{false,true}){
        const auto built=build_public(disconnected,bays,2,material,1,budget);
        const auto& graph=complete_shared(built);
        check(graph.fragments().size()==3&&std::count_if(graph.faces().begin(),graph.faces().end(),[](const auto& f){
            return f.role==g::FaceRole::MaterialInterface&&f.geometry.finite_support().piece_count()==2;
        })==2,"two real disconnected negative bays retain separate capped EB interfaces");
        for(const auto& fragment:graph.fragments())if(fragment.material.value=="negative"){
            const auto low=take(fragment.volume.query(xyz({".05","-1","-.1"}),budget));
            const auto high=take(fragment.volume.query(xyz({".05","1","-.1"}),budget));
            check((low.state==v::FragmentPointState::Interior)!=(high.state==v::FragmentPointState::Interior),
                "a disconnected region contains just its own physical bay");
        }
    }

    const auto bounded=[](const v::ImplicitTopologyOutcome& result,std::string_view code){
        const bool stopped=!result.snapshot&&std::any_of(result.failures.begin(),result.failures.end(),[&](const auto& failure){
            return std::any_of(failure.diagnostics.begin(),failure.diagnostics.end(),[&](const auto& d){return d.code==code;});
        });
        if(!stopped){
            std::cerr<<"snapshot="<<result.snapshot.has_value()<<" records="<<result.consumption.records<<'\n';
            for(const auto& failure:result.failures)for(const auto& issue:failure.diagnostics)
                std::cerr<<failure.stage<<' '<<issue.code<<' '<<issue.location<<' '<<issue.message<<'\n';
        }
        check(stopped,"curved rim publishes no partial owner after "+std::string(code));
    };
    v::MaterialTopologyRequest request;
    request.grid=ellipse;request.version="curved rim budget";request.geometry_version="original source";request.budget=budget;
    auto starved=request;starved.limits.maximum_source_bindings=1;
    bounded(take(v::build_material_topology(deformed,starved)),"TOPOLOGY_SOURCE_BINDING_BUDGET");
    starved=request;starved.limits.maximum_pieces=0;
    bounded(take(v::build_material_topology(deformed,starved)),"TOPOLOGY_PIECE_BUDGET");
    starved=request;starved.limits.maximum_faces=10;
    bounded(take(v::build_material_topology(deformed,starved)),"TOPOLOGY_FACE_BUDGET");
    v::ImplicitTopologyRequest implicit;
    implicit.version=request.version;
    auto& faces=implicit.boundary.preparation.faces;
    faces.grid=ellipse;faces.geometry_version=request.geometry_version;faces.source={"F"};faces.budget=budget;
    implicit.boundary.preparation.maximum_faces=0;
    bounded(take(v::build_implicit_topology(deformed,implicit)),"BOUNDARY_FACE_BUDGET");
    const auto full=take(v::build_material_topology(deformed,request));
    const auto& full_graph=complete_shared(full);
    starved=request;starved.budget.maximum_records=full.consumption.records-1;
    bounded(take(v::build_material_topology(deformed,starved)),"ANALYSIS_RECORD_BUDGET");
    check(complete_shared(take(v::build_material_topology(deformed,request))).signature()==full_graph.signature(),
        "healthy replay after stopped construction reproduces the exact original graph");
}

void section_sweep_grid(unsigned n=0){
    auto input=hall_channel_input();
    input.surfaces={{{"original-exit"},{"F"},g::MaterialId{"negative"},g::MaterialId{"positive"}}};
    const auto hall=take(v::check(input));const auto budget=double_cap_budget();
    const auto point=[](std::array<std::string,3> xyz){return v::ExactPhysicalPoint{v::Coordinates::XYZ,std::move(xyz)};};
    const auto check_complete=[](const v::ImplicitTopologyOutcome& out)->const v::ImplicitTopologySnapshot&{
        for(const auto& f:out.failures)for(const auto& d:f.diagnostics)
            std::cerr<<f.stage<<" "<<d.code<<"@"<<d.location<<" "<<d.message<<'\n';
        check(out.snapshot.has_value(),"original-factors grid supports the actual physical cell range");
        return *out.snapshot;
    };
    if(!n){
        const auto original=signed_factor_grid({{{".030",".035",".040"},{"-.007",".007"},{".005",".020"}}});
        auto swapped_input=input;
        auto& expression=swapped_input.functions[0].expression;
        const auto replace=[&](std::string_view from,std::string_view to){
            for(auto at=expression.find(from);at!=std::string::npos;at=expression.find(from,at+to.size()))
                expression.replace(at,from.size(),to);
        };
        replace("x*x","z*z");replace("z/c","x/c");
        const auto swapped=take(v::check(std::move(swapped_input)));
        for(bool exchanged:{false,true})for(bool material:{false,true}){
            auto grid=original;const auto& source=exchanged?swapped:hall;
            if(exchanged)std::swap(grid.edges[0],grid.edges[2]);
            const auto result=build_public(source,grid,exchanged?0:2,material,1,budget,1);
            const auto& graph=check_complete(result);
            check(graph.cells().size()==2&&graph.fragments().size()==4&&graph.faces().size()==20&&
                graph.incidences().size()==24,"tangent shared face has two true openings, two EB and sixteen exterior faces");
            auto points=std::array{point({"7/200","-1/500","1/100"}),point({"7/200","1/500","1/100"})};
            auto tangent=point({"7/200","0","1/100"});
            if(exchanged){
                for(auto& p:points)std::swap(p.values[0],p.values[2]);
                std::swap(tangent.values[0],tangent.values[2]);
            }
            std::array<std::optional<v::ImplicitFragmentId>,2> left,right;
            std::size_t openings=0;
            for(const auto& f:graph.faces())if(f.role==g::FaceRole::OrdinaryChannel){
                ++openings;
                check(f.geometry.grid_face()&&f.geometry.grid_face()->axis==(exchanged?2:0)&&f.sides[0].sigma==1&&f.sides[1].sigma==-1,
                    "each open tangent side uses the one actual shared x plane");
                const auto support=f.geometry.finite_support();
                check(&support.definition().input()==&source.input(),"a matched projected trace retains the checked original");
                unsigned hits=0;
                for(std::size_t i=0;i<points.size();++i){
                    const auto q=take(support.query(points[i],budget));
                    if(q.location!=v::FacePointState::Interior)continue;
                    ++hits;left[i]=f.sides[0].fragment;right[i]=f.sides[1].fragment;
                    for(const auto& side:f.sides)
                        check(take(graph.fragments()[side.fragment->ordinal()].volume.query(points[i],budget)).state==
                            v::FragmentPointState::Boundary,"on a positive-area opening both named physical bodies actually have that finite closure");
                }
                const auto closure=take(support.query(tangent,budget));
                check(hits==1&&closure.location==v::FacePointState::Boundary&&closure.lowest_atom_dimension==1,
                    "the touch line lies on both distinct opening boundaries and joins neither open region");
            }
            check(openings==2&&left[0]&&left[1]&&right[0]&&right[1]&&left[0]!=left[1]&&right[0]==right[1],
                "both shared open components have proved native ownership, including two separate same-material fragments");
        }
        auto named_input=input;
        named_input.functions.push_back({{"Comparison"},named_input.functions.front().expression});
        for(const char* expression:{"Comparison","2*(Comparison+1)-2"}){
            named_input.functions.front().expression=expression;
            const auto named_hall=take(v::check(named_input));
            for(bool material:{false,true}){
                const auto built=build_public(named_hall,original,2,material,1,budget,1);
                const auto& graph=check_complete(built);
                check(graph.fragments().size()==4&&graph.faces().size()==20&&graph.incidences().size()==24,
                    "a named axial comparison remains eligible after a truly zero-shift affine product wrapper");
                for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface)
                    check(&face.geometry.finite_support().piece(0).source(0).definition().input()==&named_hall.input(),
                        "the named comparison remains an original dependency of the selected F binding");
            }
        }

        const auto crossed=signed_factor_grid({{{"-.070","0",".070"},{".028",".065"},{".005",".020"}}});
        const auto shifted=definition("(2+abs(z))*max(z-.025,(x-.005)^2+4*(y-.002)^2-.0001)");
        const auto ellipse=signed_factor_grid({{{"-.015",".005",".025"},{"-.006",".010"},{".005",".020"}}});
        const std::array near_radii{point({"0","3/100","1/100"}),point({"0","1/25","1/100"}),point({"0","3/50","1/100"})};
        const std::array near_ellipse{point({"1/200","-1/200","1/100"}),point({"1/200","1/500","1/100"}),
            point({"1/200","9/1000","1/100"})};
        const auto retained_projection=[&](const v::ImplicitTopologyOutcome& outcome){
            if(!outcome.execution_report)return false;
            const auto& failures=outcome.execution_report->failures();
            return std::any_of(failures.begin(),failures.end(),[&](const auto& failure){
                return failure.stage=="adaptive mother actual leaf analysis"&&failure.cell&&failure.cell->grid==ellipse.id&&
                    std::any_of(failure.diagnostics.begin(),failure.diagnostics.end(),[](const auto& d){
                        return d.code=="ADAPTIVE_LOCAL_ADDRESS";
                    });
            });
        };
        for(bool mat:{false,true})for(bool elliptical:{false,true}){
            const auto result=build_public(elliptical?shifted:hall,elliptical?ellipse:crossed,2,mat,1,budget);
            const auto& graph=check_complete(result);std::array<std::optional<v::ImplicitFaceId>,3> openings;
            std::array<std::optional<v::ImplicitFragmentId>,2> first_owners,last_owners;
            const auto& points=elliptical?near_ellipse:near_radii;
            const std::array expected{"positive","negative","positive"};
            std::size_t count=0;
            for(const auto& f:graph.faces())if(f.role==g::FaceRole::OrdinaryChannel){
                ++count;unsigned hit=0;
                for(std::size_t i=0;i<points.size();++i){
                    const auto q=take(f.geometry.finite_support().query(points[i],budget));
                    if(q.location!=v::FacePointState::Interior)continue;
                    ++hit;openings[i]=f.id;
                    for(int side=0;side<2;++side){
                        const auto fragment=f.sides[side].fragment;
                        check(fragment&&graph.fragments()[fragment->ordinal()].material.value==expected[i],
                            "the local section determines each native open interval's original material");
                        if(i==0)first_owners[side]=fragment;
                        if(i==2)last_owners[side]=fragment;
                    }
                }
                check(hit==1,"every genuine transverse opening is disjoint from the other finite open supports");
            }
            check(count==3&&openings[0]&&openings[1]&&openings[2]&&openings[0]!=openings[1]&&openings[0]!=openings[2]&&openings[1]!=openings[2],
                "two true transverse crossings yield three separately queryable positive-area channels");
            check((first_owners==last_owners)==elliptical,
                "a pair of actual wall bodies can have two separate ordinary openings on the same physical face");
            if(elliptical){
                check(retained_projection(result),"successful independent sweep preserves the original projection attempt and physical leaf address");
                auto tight=budget;tight.maximum_records=result.consumption.records-1;
                const auto stopped=build_public(shifted,ellipse,2,mat,1,tight);
                check(!stopped.snapshot&&!stopped.failures.empty()&&
                    stopped.failures.front().kind==v::ImplicitTopologyFailureKind::BudgetExhausted&&
                    stopped.failures.front().diagnostics.front().code=="ANALYSIS_RECORD_BUDGET"&&retained_projection(stopped)&&
                    stopped.consumption.records==stopped.execution_report->consumption().records&&
                    stopped.boundary_failure&&stopped.boundary_failure->execution_report&&
                    stopped.boundary_failure->execution_report->failures().size()<stopped.execution_report->failures().size(),
                    "collective records exhaust in the retry and preserve both actual attempts with their original addresses");
            }
        }
        const auto starved=[](const v::ImplicitTopologyOutcome& out,std::string_view reason){
            check(!out.snapshot&&std::any_of(out.failures.begin(),out.failures.end(),[&](const auto& f){
                return std::any_of(f.diagnostics.begin(),f.diagnostics.end(),[&](const auto& d){return d.code==reason;});
            }),"the transverse route retains the actual stopped ledger and cannot publish an incomplete graph");
        };
        v::ImplicitTopologyRequest policy;policy.version="published";
        auto& f=policy.boundary.preparation.faces;f.grid=original;f.source={"F"};f.geometry_version="original source";f.budget=budget;
        policy.boundary.maximum_proofs=3;
        starved(take(v::build_implicit_topology(hall,policy)),"COMPLEX_PROOF_BUDGET");
        v::MaterialTopologyRequest material;material.grid=original;material.geometry_version="original source";
        material.version="published";material.budget=budget;material.limits.maximum_pieces=1;
        starved(take(v::build_material_topology(hall,material)),"TOPOLOGY_PIECE_BUDGET");
        return;
    }
    const std::vector<std::string> xy=n==2?std::vector<std::string>{"-.070","0",".070"}:
        n==4?std::vector<std::string>{"-.070","-.035","0",".035",".070"}:
        std::vector<std::string>{"-.070","-.0525","-.035","-.0175","0",".0175",".035",".0525",".070"};
    const std::vector<std::string> z=n==2?std::vector<std::string>{"0",".035",".070"}:
        n==4?std::vector<std::string>{"0",".0175",".035",".0525",".070"}:
        std::vector<std::string>{"0",".00875",".0175",".02625",".035",".04375",".0525",".06125",".070"};
    const auto grid=signed_factor_grid({{xy,xy,z}});
    const auto index=n==2?0u:n==4?1u:2u;
    // Each outer side lies entirely in the wall below the outlet. Only
    // the row crossing z = c contributes both a wall and a plasma patch.
    const std::array<std::size_t,3> plasma{8,64,448},wall{8,32,192},eb{8,32,128},
        open_p{12,140,1144},open_w{8,48,416},external{40,128,448},incidences{96,568,3824};
    for(bool material:{false,true}){
        const auto start=std::chrono::steady_clock::now();
        const auto result=build_public(hall,grid,2,material,1,budget);
        const auto& graph=check_complete(result);
        const auto two=std::chrono::steady_clock::now();
        const auto parallel=build_public(hall,grid,2,material,2,budget);
        const auto end=std::chrono::steady_clock::now();
        check(graph.signature()==check_complete(parallel).signature(),"one and two requested workers retain the original finite geometry identity");
        std::vector<std::size_t> parent(graph.fragments().size());std::iota(parent.begin(),parent.end(),0);
        const auto find=[&](std::size_t a){while(parent[a]!=a)a=parent[a];return a;};
        std::array<std::size_t,2> bodies{},open{},connected{};
        // An interior point near the square corner must belong only to the outer wall.
        auto corner = grid.first_cell;
        corner[0] += n-1;
        corner[1] += n-1;
        const auto probe = point({"69/1000", "69/1000", "1/200"});
        std::size_t owners = 0;
        for (const auto& cell : graph.cells()) if (cell.cell.index == corner) {
            for (const auto& id : cell.fragments) {
                const auto& fragment = graph.fragments()[id.ordinal()];
                const auto state = take(fragment.volume.query(probe, budget)).state;
                if (state == v::FragmentPointState::Outside) continue;
                check(state == v::FragmentPointState::Interior && fragment.material.value == "positive",
                      "near the corner below the outlet there is only wall");
                ++owners;
            }
        }
        check(owners == 1, "one wall owns the corner probe");
        std::size_t count_eb=0,count_exterior=0;
        for(const auto& f:graph.fragments())++bodies[f.material.value=="positive"];
        for(const auto& f:graph.faces()){
            if(f.role==g::FaceRole::MaterialInterface)++count_eb;
            if(f.role==g::FaceRole::PhysicalExterior)++count_exterior;
            if(f.role!=g::FaceRole::OrdinaryChannel)continue;
            check(f.geometry.grid_face()&&f.sides[0].fragment&&f.sides[1].fragment&&f.sides[0].sigma==1&&f.sides[1].sigma==-1,
                "ordinary channel has its actual physical plane and both owned incidences");
            const auto a=f.sides[0].fragment->ordinal(),b=f.sides[1].fragment->ordinal();
            const auto& lower=graph.fragments()[a];const auto& upper=graph.fragments()[b];
            check(lower.material==upper.material&&lower.cell!=upper.cell,"ordinary channels join the same original material across distinct physical cells");
            ++open[lower.material.value=="positive"];parent[find(b)]=find(a);
        }
        for(std::size_t p=0;p<parent.size();++p)if(parent[p]==p)++connected[graph.fragments()[p].material.value=="positive"];
        for(std::size_t i=0;i<2;++i){
            v::MaterialComponentsRequest request;request.material={i?"positive":"negative"};request.budget=budget;
            const auto components=take(graph.material_components(request));
            check(components.result&&components.result->components.size()==connected[i],
                "public material components agree with the independent occurrence graph");
        }
        const auto elapsed=[](const auto& duration){return std::chrono::duration<double>(duration).count();};
        std::cerr<<n<<" cubes "<<(material?"material":"implicit")<<" fragments "<<bodies[0]<<" "<<bodies[1]<<" interfaces "<<count_eb
            <<" openings "<<open[0]<<" "<<open[1]<<" exterior "<<count_exterior<<" incidence "<<graph.incidences().size()
            <<" connected "<<connected[0]<<" "<<connected[1]<<" records "<<result.consumption.records
            <<" seconds (1/2 requested workers) "<<elapsed(two-start)<<" "<<elapsed(end-two)<<'\n';
        check(graph.cells().size()==n*n*n&&bodies==std::array{plasma[index],wall[index]}&&count_eb==eb[index]&&
            open==std::array{open_p[index],open_w[index]}&&count_exterior==external[index]&&graph.incidences().size()==incidences[index]&&
            connected==std::array<std::size_t,2>{1,2},"exact original Hall grid and independent analytic connectivity agree");
    }
}

v::Input independent_sources(std::string axial,std::string transverse,bool reorder=false){
    v::Input input;
    input.functions={{{"p"},std::move(axial)},{{"q"},std::move(transverse)}};
    if(reorder)std::reverse(input.functions.begin(),input.functions.end());
    input.materials={{"A"},{"B"},{"C"},{"D"}};
    input.rules={{{"negative_both"},{"A"},"p<0&&q<0"},{{"negative_axial"},{"B"},"p<0&&q>0"},
        {{"positive_axial"},{"C"},"p>0&&q<0"},{{"positive_both"},{"D"},"p>0&&q>0"}};
    return input;
}
void section_sign_evidence(){
    using Sign=v::Sign;
    using State=v::MaterialState;
    d::AnalysisWork work{v::AnalysisBudget{},{}};
    d::AnalysisWork parent{v::AnalysisBudget{},{}};
    for(bool masked:{false,true}){
        auto in=independent_sources("x-.5","z-.5-y*(1-y)",true);
        in.rules.pop_back();
        in.rules.back()={{"right"},{"C"},masked?"p>0&&(q<0||q>0)":"p>0"};
        const auto def=take(v::check(std::move(in)));
        d::AnalysisScope scope(parent);
        const auto state=[&](Sign p,Sign q){
            const d::SectionSigns signs{p,q};
            check(!signs.quadrant(),"seam and unknown evidence never alias a strict region");
            return d::interpret_section_signs(def,{"p"},{"q"},signs,work).state;
        };
        check(state(Sign::Negative,Sign::Zero)==State::BoundaryCandidate,
            "the transverse boundary remains active on the negative axial side");
        check(state(Sign::Positive,Sign::Zero)==(masked?State::BoundaryCandidate:State::Interior),
            "strict labels alone cannot certify an inactive zero seam");
        check(state(Sign::Positive,Sign::Unresolved)==(masked?State::InsufficientEvidence:State::Interior),
            "an unknown sign is not a zero or a strict sign");
        check(state(Sign::Zero,Sign::Zero)==State::BoundaryCandidate,
            "a double zero needs an independent local decision");
        d::AnalysisWork counted{v::AnalysisBudget{},{}};
        auto expected=take(v::interpret_material(def,{{{"p"},Sign::Positive,v::Domain::Valid,{}},
            {{"q"},Sign::Zero,v::Domain::Valid,{}}})).consumption;
        ++expected.nodes;expected.records+=2;
        (void)d::interpret_section_signs(def,{"p"},{"q"},{Sign::Positive,Sign::Zero},counted);
        check(d::equal_consumption(counted.used,expected),"two source signs and one evaluation node are prepaid");
        d::AnalysisWork stopped{v::AnalysisBudget{},{}};
        stopped.budget.maximum_nodes=0;
        for(int pass=0;pass<2;++pass){
            try{
                (void)d::interpret_section_signs(def,{"p"},{"q"},{Sign::Positive,Sign::Zero},stopped);
                check(false,"a stopped section request must not borrow its parent's budget");
            }catch(const d::Failure& e){
                check(e.diagnostic.code=="ANALYSIS_NODE_BUDGET"&&stopped.failure&&
                    stopped.failure->code==e.diagnostic.code&&!stopped.used.nodes&&!stopped.used.records,
                    "the first budget cause is preserved without charging a retry");
            }
            stopped.budget.maximum_nodes=4096;
        }
    }
    check(work.used.nodes&&work.used.records&&d::equal_consumption(parent.used,v::AnalysisConsumption{}),
        "only the supplied section ledger is charged");
}
void repeated_section_graph(){
    v::MaterialTopologyRequest req;
    req.grid.id="section";req.grid.version="mesh";req.geometry_version="sources";req.version="regions";
    req.grid.edges={{{"0","1"},{"0","1"},{"0","1"}}};
    req.budget.maximum_nodes=1u<<22;req.budget.maximum_records=1u<<25;
    req.budget.maximum_comparisons=1u<<21;req.budget.maximum_traces=1u<<18;
    auto in=independent_sources("x-.5","z-.5-y*(1-y)");
    in.rules={{{"A"},{"A"},"p<0&&q<0"},{{"B"},{"B"},"p<0&&q>0"},{{"C"},{"C"},"p>0"}};
    const auto build=[&](std::size_t bodies,std::size_t interfaces,std::size_t openings){
        const auto def=take(v::check(in));
        auto out=take(v::build_material_topology(def,req));
        auto graph=complete_shared(out);
        const auto compact=take(v::build_material_topology(def,req,v::ConnectivityOnly{}));
        check(graph.fragments().size()==bodies&&compact.statistics().fragments==bodies&&
            compact.statistics().faces==graph.faces().size(),"physical pieces agree in both section views");
        for (const auto& cell : graph.cells()) {
            const auto local = compact.fragments_at(cell.cell.index);
            std::multiset<std::string> expected, actual;
            for (const auto& id : cell.fragments)
                expected.insert(take(graph.fragment(id))->material.value);
            for (std::size_t i = 0; i < local.size(); ++i)
                actual.insert(local[i].material.value);
            check(actual == expected, "each compact cell retains all its material sectors");
        }
        std::array<std::size_t,2> full{},sparse{};
        const auto count=[](auto& n,g::FaceRole role){
            if(role==g::FaceRole::MaterialInterface)++n[0];
            if(role==g::FaceRole::OrdinaryChannel)++n[1];
        };
        for(const auto& face:graph.faces())count(full,face.role);
        compact.for_each_face([&](const auto& f){count(sparse,f.role);});
        check(full==sparse&&full==std::array{interfaces,openings},"active sections and independent openings");
        return graph;
    };
    const auto three=build(3,3,0);
    std::size_t curves=0;
    for(const auto& f:three.features())if(f.fragments.size()==3){
        check(f.contact_pairs.empty(),"all three sectors are true face neighbors");
        if(f.dimension==1)++curves;
    }
    check(curves==1,"three active sheets meet on one physical curve");
    req.grid.edges[0]={"0",".625","1"};
    const auto split=build(4,3,1);
    for(const auto& f:split.faces())if(f.role==g::FaceRole::OrdinaryChannel){
        const auto hit=take(f.geometry.query(v::ExactPhysicalPoint{v::Coordinates::XYZ,{"5/8","1/2","3/4"}}));
        check(hit.location==v::FacePointState::Interior&&hit.lowest_atom_dimension==2&&!f.direction.source,
            "an inactive transverse trace lies inside the ordinary opening");
    }
    req.grid.edges[0]={"0","1"};
    in.rules.back().expression="p>0&&(q<0||q>0)";
    const auto blocked=take(v::check(in));
    const auto failed=take(v::build_material_topology(blocked,req));
    const auto rejected=v::build_material_topology(blocked,req,v::ConnectivityOnly{});
    check(!failed.snapshot&&!failed.failures.empty()&&
        failed.failures.front().diagnostics.at(0).code=="INDEPENDENT_SECTION_SEAM"&&!rejected&&
        rejected.diagnostics.at(0).code=="INDEPENDENT_SECTION_SEAM","an unproved zero sheet must not disappear");
    in.rules={{{"C"},{"C"},"(p<0&&q<0)||(p>0&&q>0)"},{{"A"},{"A"},"p<0&&q>0"},{{"B"},{"B"},"p>0&&q<0"}};
    // Equal materials across the diagonal meet only on the junction curve.
    const auto diagonal = build(4,4,0);
    std::multiset<std::string> labels;
    for (const auto& f : diagonal.fragments()) labels.insert(f.material.value);
    check(labels == std::multiset<std::string>{"A","B","C","C"}, "both C fragments survive");
    unsigned junctions = 0;
    for (const auto& feature : diagonal.features()) {
        if (feature.dimension != 1 || feature.fragments.size() != 4) continue;
        ++junctions;
        std::multiset<std::string> pairs;
        for (const auto& [a,b] : feature.contact_pairs) {
            check(a.ordinal() != b.ordinal(), "a contact requires distinct fragments");
            auto pair = take(diagonal.fragment(a))->material.value + take(diagonal.fragment(b))->material.value;
            std::sort(pair.begin(),pair.end());
            pairs.insert(pair);
        }
        check(pairs == std::multiset<std::string>{"AB","CC"}, "only opposite sectors are in line contact");
    }
    check(junctions == 1, "one physical four-sector junction curve");
    // Only the positive transverse sector touches this outer edge.
    in.functions[1].expression="z+y*(.5-y)";
    in.rules={{{"A"},{"A"},"p<0&&q<0"},{{"B"},{"B"},"p>0&&q<0"},{{"C"},{"C"},"q>0"}};
    const auto corner=build(3,3,0);
    std::size_t edges=0;
    for(const auto& f:corner.features()){
        if(!take(f.geometry.query({v::Coordinates::XYZ,{"1/2","0","0"}},req.budget)).hit)continue;
        check(f.dimension==1,"a redundant axial subdivision is not a corner");
        ++edges;
    }
    check(edges==1,"one outer edge continues through the auxiliary cut");
    // A transverse zero can touch one wall with no negative open area.
    // Inactive contact must neither split the wall nor hide an unknown point.
    in.functions[1].expression="z+(y-.5)^2";
    in.rules={{{"A"},{"A"},"p<0||(p<0&&q<0)"},{{"B"},{"B"},"p>0"}};
    const auto tangent=build(2,1,0);
    check(tangent.faces().size()==11&&tangent.features().size()==32,"one-sided inactive contact on a wall");
    std::size_t walls=0;
    for(const auto& face:tangent.faces()){
        if(face.role!=g::FaceRole::PhysicalExterior)continue;
        const auto hit=take(face.geometry.query(v::ExactPhysicalPoint{v::Coordinates::XYZ,{"1/4","1/2","0"}}));
        if(hit.location==v::FacePointState::Interior&&hit.lowest_atom_dimension==2)++walls;
    }
    check(walls==1,"transparent wall contact belongs to the open wall");
    in.rules={{{"C"},{"C"},"(p<0||p>0)||(q<0||q>0)"}};
    const auto unresolved=take(v::check(in));
    const auto point=take(v::build_material_topology(unresolved,req));
    const auto view=v::build_material_topology(unresolved,req,v::ConnectivityOnly{});
    check(!point.snapshot&&!point.failures.empty()&&
        point.failures.front().diagnostics.at(0).code=="INDEPENDENT_SECTION_SEAM"&&
        !view&&view.diagnostics.at(0).code=="INDEPENDENT_SECTION_SEAM","unproved common wall point");
    in.functions[1].expression="z+1+(y-.5)^2";
    check(build(1,0,0).faces().size()==6,"no zero in the closed box");
}
void independent_section_graph(){
    section_sign_evidence();
    repeated_section_graph();
    v::MaterialTopologyRequest request;
    request.grid.id="original planes and arcs";request.grid.version="physical";request.grid.first_cell={-3,12,-4};
    request.geometry_version="independent";request.version="four materials";
    request.budget.maximum_nodes=1<<22;request.budget.maximum_records=1<<25;
    request.budget.maximum_comparisons=1<<21;request.budget.maximum_traces=1<<18;
    for(const std::string split:{"",".5",".375"})for(bool p_reverse:{false,true})for(bool q_reverse:{false,true}){
        request.grid.edges={{{"0","1"},{"0","1"},{"0","1"}}};
        if(!split.empty())request.grid.edges[2].insert(request.grid.edges[2].begin()+1,split);
        auto original=independent_sources(p_reverse?"-2*(z-.5)":"z-.5",
            q_reverse?"-3*(x-.5+(y-.5)*(y-.5)/4)":"x-.5+(y-.5)*(y-.5)/4",q_reverse);
        original.surfaces={{{"axial source"},{"p"},{},{}},{{"transverse source"},{"q"},{},{}}};
        const auto actual=take(v::build_material_topology(take(v::check(original)),request));
        const auto& graph=complete_shared(actual);
        const bool through=split==".375";
        check(graph.cells().size()==(split.empty()?1u:2u)&&graph.fragments().size()==(through?6u:4u)&&
            graph.incidences().size()==(through?36u:24u),"actual grid, physical fragments and signed occurrence counts");
        std::array<std::size_t,3> roles{};
        std::set<std::string> neighbors;
        for(const auto& face:graph.faces()){
            if(face.role==g::FaceRole::MaterialInterface){
                ++roles[0];
                check(face.sides[0].fragment&&face.sides[1].fragment&&face.sides[0].sigma==1&&face.sides[1].sigma==-1,
                    "each original surface retains its two signed adjacent material fragments");
                std::string side=take(graph.fragment(*face.sides[0].fragment))->material.value+
                    take(graph.fragment(*face.sides[1].fragment))->material.value;
                std::sort(side.begin(),side.end());neighbors.insert(side);
                const auto source=face.direction.source;
                check(source&&(source->value=="p"||source->value=="q")&&face.surface_tags==std::vector<g::SurfaceTag>{
                    {source->value=="p"?"axial source":"transverse source"}},"each actual interface carries its original source and tag");
                if(source->value=="p")check(bool(face.geometry.grid_face())==(split==".5"),
                    "coincident axial source has one real grid carrier while an internal source uses its cell");
            }else if(face.role==g::FaceRole::OrdinaryChannel)++roles[1];
            else if(face.role==g::FaceRole::PhysicalExterior)++roles[2];
        }
        check(roles==(through?std::array<std::size_t,3>{5,2,22}:std::array<std::size_t,3>{4,0,16})&&
            neighbors==std::set<std::string>{"AB","AC","BD","CD"},"formal faces contain the exact analytic neighbors and no diagonal material adjacency");
        std::optional<v::FiniteFeatureRef> intersection;
        for(const auto& witness:std::array<std::array<std::string,3>,3>{{{"31/64","1/4","1/2"},
            {"1/2","1/2","1/2"},{"31/64","3/4","1/2"}}}){
            const v::ExactPhysicalPoint point{v::Coordinates::XYZ,witness};
            std::size_t owners=0;
            for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
                const auto hit=take(face.geometry.query(point));
                check(hit.state==v::GeometryQueryState::Complete&&hit.location.has_value(),
                    "normal default query budget suffices for an actual finite incidence");
                if(hit.location==v::FacePointState::Outside)continue;
                ++owners;
                check(hit.location==v::FacePointState::Boundary&&hit.lowest_atom_dimension==1,"the parabola meets its four surfaces in the true curve interior");
                const auto use=std::find_if(hit.boundary_occurrences.begin(),hit.boundary_occurrences.end(),[](const auto& row){return row.dimension()==1;});
                check(use!=hit.boundary_occurrences.end()&&use->feature(),"each original surface provides its physical intersection curve");
                const auto feature=*use->feature();
                if(intersection)check(intersection->same_owner(feature)&&intersection->key()==feature.key(),"all actual surfaces and charts refer to the one finite parabola");
                else intersection=feature;
                check(take(feature.query(point)).hit,"the finite curve accepts the actual physical parabolic witness");
                const auto directions=take(take(graph.finite_direction(face.id)).bindings());
                check(directions.state==v::GeometryQueryState::Complete&&!directions.sources.empty()&&
                    directions.sources.size()==face.geometry.finite_support().piece_count()&&
                    std::all_of(directions.sources.begin(),directions.sources.end(),[&](const auto& source){
                        return source.source.source()==*face.direction.source&&source.source_sides==std::array<unsigned,2>{0,1};
                    }),"every finite piece uses the correct original source and signed side slots");
                const auto source=take(directions.sources.front().source.query(point));
                check(source.exact_value=="0"&&source.exact_gradient.has_value(),"original face source at the real intersection has its exact value and gradient");
                const auto& gradient=*source.exact_gradient;
                if(face.direction.source->value=="p")check(gradient==v::ExactVector3{{"0","0",p_reverse?"-2":"1"}},
                    "planar face returns the physical gradient of its own independent source");
                else{
                    const auto dy=(located(witness[1])-d::Rational(1,2))/2;
                    check(located(gradient[0])==(q_reverse?-3:1)&&located(gradient[1])==dy*(q_reverse?-3:1)&&gradient[2]=="0",
                        "curved face retains the original physical derivative including its normalization factor");
                }
                const auto normals=take(graph.reference_normals(face.id,point));
                if(normals.state!=v::GeometryQueryState::Complete&&!normals.diagnostics.empty())
                    throw std::runtime_error("original reference normal: "+normals.diagnostics.front().code);
                check(normals.state==v::GeometryQueryState::Complete&&!normals.finite_normals.empty(),"original reference normal is queryable on the finite intersection");
            }
            check(owners==4,"four bounded EB closures contain every analytic parabolic witness");
        }
        check(intersection.has_value()&&!take(intersection->query({v::Coordinates::XYZ,{"7/16","1/2","1/2"}})).hit,
            "exact arc rejects the chord midpoint");
        const auto curve=std::find_if(graph.features().begin(),graph.features().end(),[&](const auto& f){return f.key==intersection->key();});
        check(curve!=graph.features().end()&&curve->faces.size()==4&&curve->fragments.size()==4&&curve->boundary_features.size()==2,
            "the formal curve has the four true occurrences, four real material volumes and two physical ends");
        std::set<std::string> y_ends;
        for(const auto& id:curve->boundary_features){
            const auto* end=take(graph.feature(id));
            const auto point=take(end->geometry.locate_vertex("1e-24",request.budget));
            check(point.target_reached&&point.exact[0]=="7/16"&&point.exact[1]&&point.exact[2]=="1/2",
                "finite curve endpoints are the exact original intersections with the two physical walls");
            y_ends.insert(*point.exact[1]);
        }
        check(y_ends==std::set<std::string>{"0","1"},"the two real outer endpoints bracket the complete parabola");
        std::set<std::string> contacts;
        for(const auto& [first,second]:curve->contact_pairs){
            std::string kinds=take(graph.fragment(first))->material.value+take(graph.fragment(second))->material.value;
            std::sort(kinds.begin(),kinds.end());contacts.insert(kinds);
        }
        check(contacts==std::set<std::string>{"AD","BC"},"opposite material quadrants meet only as the two actual low-dimensional pairs");
    }
    request.grid.edges={{{"2","3"},{"-2","-1"},{"4","5"}}};
    const auto shifted=take(v::check(independent_sources("-3*(x-2)+1","-2*(z-4.5+(y+1.5)^2/4)")));
    const auto result=take(v::build_material_topology(shifted,request));
    const auto& graph=complete_shared(result);
    const v::ExactPhysicalPoint at{v::Coordinates::XYZ,{"7/3","-7/4","287/64"}};
    unsigned owners=0;
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        const auto hit=take(face.geometry.query(at));
        if(hit.location==v::FacePointState::Outside)continue;
        ++owners;
        check(hit.lowest_atom_dimension==1,"nonterminating exact cap still meets the other original surface in a true curved edge");
    }
    check(owners==4&&graph.fragments().size()==4,"axis exchange and translation preserve exact finite incidence at the rational cap");
    request.grid.edges={{{"0","1"},{"0","1"},{"0","1"}}};
    const auto absent=take(v::check(independent_sources("z-.5","x+10+(y-.5)^2/4")));
    const auto absent_graph=take(v::build_material_topology(absent,request));
    if(absent_graph.snapshot)check(absent_graph.snapshot->fragments().size()==2&&std::none_of(absent_graph.snapshot->faces().begin(),
        absent_graph.snapshot->faces().end(),[](const auto& face){return face.direction.source==g::SourceId{"q"};}),
        "a transverse source of one strict sign provides neither an artificial face nor a missing-sign fragment");
    else check(!absent_graph.failures.empty(),"a request outside the product's finite support keeps an actual fallback diagnostic");
    request.grid.edges[2]={"0",".375","1"};
    const auto pole=take(v::check(independent_sources("z-.5","x-.5+(y-.5)^2/4+0*(1/(z-.5))")));
    const auto invalid=take(v::build_material_topology(pole,request));
    check(!invalid.snapshot&&std::any_of(invalid.failures.begin(),invalid.failures.end(),[&](const auto& failure){
        return failure.kind==v::ImplicitTopologyFailureKind::MaterialEvidence&&failure.source==g::SourceId{"q"}&&failure.cell&&
            failure.cell->index[2]==request.grid.first_cell[2]+1&&std::any_of(failure.diagnostics.begin(),failure.diagnostics.end(),[](const auto& d){
                return d.code=="DIVISION_DOMAIN"&&d.location.rfind("functions/q@",0)==0&&d.message.find("z=1/2")!=std::string::npos;
            });
    }),"the true original canceled pole is localized to its exact source and containing physical cell");
    const auto interval_only=take(v::check(independent_sources("z-.5","x-.5+0*(1/(z-z+1))")));
    const auto fallback=take(v::build_material_topology(interval_only,request));
    check(std::none_of(fallback.failures.begin(),fallback.failures.end(),[](const auto& failure){
        return std::any_of(failure.diagnostics.begin(),failure.diagnostics.end(),[](const auto& d){
            return d.code=="DIVISION_DOMAIN"&&d.message.find("exactly zero")!=std::string::npos;
        });
    }),"a wide interval around a positive original divisor is not an exact pole certificate");
}
void coupled_fiber_multiple_root_public(){
    v::MaterialTopologyRequest request;
    request.grid.id="actual Cartesian host";request.grid.version="cells";request.grid.first_cell={-7,11,-13};
    request.geometry_version="original p and q";request.version="four phases";
    request.budget.maximum_nodes=1<<22;request.budget.maximum_records=1<<24;
    request.budget.maximum_comparisons=1<<21;request.budget.maximum_traces=1<<17;
    struct Layout{
        std::vector<std::string> x,y,z;
        std::array<std::size_t,7> counts;
    };
    for(const auto& layout:std::array<Layout,6>{
        Layout{{"0",".25",".46875",".75","1"},{"0",".5","1"},{"0","1"},{24,20,16,11,0,50,144}},
        Layout{{"0",".4375",".5","1"},{"0",".5","1"},{"0","1"},{20,16,12,8,0,40,112}},
        Layout{{"0",".4375",".46875",".515625","1"},{"0",".5","1"},{"0","1"},{28,24,20,12,0,52,164}},
        Layout{{"0",".375",".46875",".5625","1"},{"0",".5","1"},{"0","1"},{24,20,16,11,0,50,144}},
        Layout{{"0",".4375",".5","1"},{"0",".5","1"},{"0",".375","1"},{30,20,18,12,10,52,172}},
        Layout{{"0",".4375",".5","1"},{"0",".25",".5",".75","1"},{"0",".375",".5",".625","1"},{74,42,42,50,34,96,432}}
    })for(int tilt:{-1,1})for(bool reverse:{false,true}){
        request.grid.edges={layout.x,layout.y,layout.z};
        const auto transverse=std::string("x-.5+(y-.5)^2/4")+(tilt>0?"+":"-")+"(z-.5)/8";
        auto input=independent_sources(reverse?"-2*(z-.5)":"z-.5",reverse?"-3*("+transverse+")":transverse);
        input.surfaces={{{"orig p"},{"p"},{},{}},{{"orig q"},{"q"},{},{}}};
        const auto definition=take(v::check(input));
        const auto output=take(v::build_material_topology(definition,request));
        const auto& graph=complete_shared(output);
        std::array<std::size_t,7> counts{graph.fragments().size(),0,0,0,0,0,graph.incidences().size()};
        for(const auto& face:graph.faces()){
            const auto finite=face.geometry.finite_support();
            check(finite.piece_count()==1&&finite.cycle_count()==1&&finite.cycle_use_count(0)==face.edge_uses.size(),
                "each logical finite face retains one actual bounded physical contour");
            if(face.role==g::FaceRole::PhysicalExterior){++counts[5];continue;}
            const auto* a=take(graph.fragment(*face.sides[0].fragment));
            const auto* b=take(graph.fragment(*face.sides[1].fragment));
            if(face.role==g::FaceRole::MaterialInterface){
                ++counts[1];
                check(a->material!=b->material&&finite.piece(0).source_count()==1&&finite.piece(0).source(0).source()==*face.direction.source,
                    "only the original p or q separates the distinct actual material components");
                continue;
            }
            const auto axis=*face.direction.axis;
            ++counts[2+axis];
            auto low=a->volume.scope().cell.index;
            const auto high=b->volume.scope().cell.index;
            ++low[axis];
            check(a->material==b->material&&low==high&&face.geometry.grid_face()->fixed_index==high[axis]&&finite.piece(0).source_count()==0,
                "ordinary openings retain their physical axis, actual neighbor identities and no source");
        }
        check(counts==layout.counts,"complete multi-root topology matches the actual three-dimensional count");
        const auto match=[&](const v::ExactPhysicalPoint& point,int dimension,std::size_t fragments){
            unsigned hits=0;
            for(const auto& feature:graph.features()){
                if(feature.dimension!=dimension||!take(feature.geometry.query(point,request.budget)).hit)continue;
                ++hits;
                check(feature.fragments.size()==fragments,"the shared physical entity has the correct material sectors");
                for(const auto& id:feature.fragments)
                    check(take(take(graph.fragment(id))->volume.query(point,request.budget)).state==v::FragmentPointState::Boundary,
                        "each named actual fragment contains the entity in its physical closure");
                if(dimension==1){
                    unsigned q=0,x=0;
                    for(const auto& id:feature.faces){
                        const auto* face=take(graph.face(id));
                        if(face->direction.source==g::SourceId{"q"})++q;
                        if(face->role==g::FaceRole::OrdinaryChannel&&face->direction.axis==0)++x;
                    }
                    check(q==2&&x==2&&feature.faces.size()==4,
                        "two distinct true q patches and two real x openings share the same physical curve");
                }
            }
            check(hits==1,"each analytic contact is represented by exactly one public entity");
        };
        if(layout.x==std::vector<std::string>{"0",".4375",".5","1"}&&layout.z.size()==2){
            match({v::Coordinates::XYZ,{"7/16","1/4",tilt>0?"7/8":"1/8"}},1,4);
            match({v::Coordinates::XYZ,{"1/2","1/4",tilt>0?"3/8":"5/8"}},1,4);
            match({v::Coordinates::XYZ,{"1/2","1/2","1/2"}},0,14);
            match({v::Coordinates::XYZ,{"7/16","0","1/2"}},0,7);
            match({v::Coordinates::XYZ,{"7/16","1","1/2"}},0,7);
        }
        if(layout.x==std::vector<std::string>{"0",".375",".46875",".5625","1"}){
            match({v::Coordinates::XYZ,{"3/8","0",tilt>0?"1":"0"}},0,3);
            match({v::Coordinates::XYZ,{"3/8","1",tilt>0?"1":"0"}},0,3);
            match({v::Coordinates::XYZ,{"9/16","1/2",tilt>0?"0":"1"}},0,6);
        }
    }
    request.grid.edges={{{"0",".40625",".421875",".4375",".453125",".46875",".484375",".5",".515625","1"},
        {"0",".5","1"},{"0","1"}}};
    const auto original=take(v::check(independent_sources("z-.5","x-.5+(y-.5)^2/4+(z-.5)/8")));
    const auto unsupported=take(v::build_material_topology(original,request));
    check(!unsupported.snapshot&&unsupported.failures.front().kind==v::ImplicitTopologyFailureKind::Unsupported&&
        unsupported.failures.front().diagnostics.front().code=="COUPLED_FIBER_ROOT_ROLE_UNSUPPORTED"&&
        unsupported.failures.front().diagnostics.front().location=="actual Cartesian host/cells/axis/0/face/1",
        "an unavailable eighth active root restriction points to the actual next physical host wall");

    request.grid.edges[0]={"0",".25",".39",".41",".43",".45",".47",".49",".51",".75","1"};
    const auto full=take(v::build_material_topology(original,request));
    const auto& graph=complete_shared(full);
    const auto opening_at=[&](std::int64_t plane){
        return std::find_if(graph.faces().begin(),graph.faces().end(),[&](const auto& face){
            const auto* grid_face=face.geometry.grid_face();
            return face.role==g::FaceRole::OrdinaryChannel&&grid_face&&grid_face->axis==0&&grid_face->fixed_index==plane&&
                grid_face->tangent_index==std::array<std::int64_t,2>{11,-13}&&
                take(graph.fragment(*face.sides[0].fragment))->material.value=="A";
        });
    };
    const auto opening=opening_at(-6);
    check(opening!=graph.faces().end(),"the far wall retains its real negative-phase opening in the seven-restriction atlas");
    const v::ExactPhysicalPoint at{v::Coordinates::XYZ,{"1/4","1/4","1/4"}};
    const auto hit=take(opening->geometry.query(at));
    check(hit.state==v::GeometryQueryState::Complete&&hit.location==v::FacePointState::Interior&&
        !hit.boundary&&!hit.outside_scope&&hit.pieces.size()==1&&hit.lowest_atom_dimension==2,
        "a strict uncut opening can answer within the ordinary default query allowance");
    const auto normal=take(graph.reference_normals(opening->id,at));
    check(normal.state==v::GeometryQueryState::Complete&&normal.finite_normals.size()==1&&
        normal.finite_normals[0].normal.exact_ray==v::ExactVector3{{"1","0","0"}},
        "the distant ordinary opening still has its real positive grid reference");
    for(const auto& use:graph.incidences())if(use.face==opening->id){
        const auto outward=take(graph.outward_normals(use.id,at));
        check(outward.state==v::GeometryQueryState::Complete&&outward.sigma==use.sigma&&
            outward.finite_normals.size()==1&&outward.finite_normals[0].normal.exact_ray==
                v::ExactVector3{{std::to_string(use.sigma),"0","0"}},
            "both real sides provide their signed outward direction at default allowance");
    }
    v::AnalysisBudget limited;
    limited.maximum_records=8;
    const auto stopped=take(opening->geometry.query(at,limited));
    check(stopped.state==v::GeometryQueryState::Stopped&&!stopped.location&&!stopped.diagnostics.empty()&&
        stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET"&&
        take(opening->geometry.query(at)).location==v::FacePointState::Interior,
        "a tiny ledger stops while a same-point retry uses the finite opening");
    for(const auto& point:{v::ExactPhysicalPoint{v::Coordinates::XYZ,{"1/4","1/4","1/2"}},
                           v::ExactPhysicalPoint{v::Coordinates::XYZ,{"1/4","1/2","1/4"}}}){
        const auto edge=take(opening->geometry.query(point,request.budget));
        check(edge.state==v::GeometryQueryState::Complete&&edge.location==v::FacePointState::Boundary&&
            !edge.boundary_occurrences.empty(),"original p and true tangent boundaries retain their actual finite occurrences");
    }
    const v::ExactPhysicalPoint other_phase{v::Coordinates::XYZ,{"1/4","1/4","3/4"}};
    const auto outside=take(opening->geometry.query(other_phase,request.budget));
    check(outside.state==v::GeometryQueryState::Complete&&outside.location==v::FacePointState::Outside&&!outside.outside_scope,
        "the other strict p phase is outside this patch while still in the physical scope");
    v::NormalQueryRequest invalid;
    invalid.maximum_component_width="0";
    const auto reject=graph.reference_normals(opening->id,at,invalid);
    check(!reject&&reject.diagnostics.front().code=="GEOMETRY_NORMAL_WIDTH","exact grid rays still validate the requested width");
    const auto absent=take(graph.reference_normals(opening->id,other_phase,
        v::NormalQueryRequest{"1e-12",64,request.budget}));
    check(absent.state==v::GeometryQueryState::Complete&&absent.finite_normals.empty(),
        "the grid ray is available only on the requested finite geometry");

    const auto crossed=opening_at(0);
    check(crossed!=graph.faces().end(),"the actually cut root wall has its real ordinary opening");
    const v::ExactPhysicalPoint near_q{v::Coordinates::XYZ,{"49/100","1/4","7/16"}};
    const auto original_hit=take(crossed->geometry.query(near_q));
    check(original_hit.location==v::FacePointState::Interior&&original_hit.state==v::GeometryQueryState::Complete,
        "the actually cut wall retains its original finite projection");
    for(const auto& use:graph.incidences())if(use.face==crossed->id){
        const auto normal=take(graph.outward_normals(use.id,near_q));
        check(normal.state==v::GeometryQueryState::Complete&&normal.finite_normals.size()==1&&
            normal.finite_normals[0].normal.exact_ray==v::ExactVector3{{std::to_string(use.sigma),"0","0"}}&&
            normal.finite_normals[0].normal.target_reached,
            "an already unit grid axis leaves the default allowance for true finite support on a cut wall");
    }
}
// At n=8 the four offset balls cut 294 grid edges for the union and
// six for the intersection. The surface is spherical in both cases.
// Each cut edge touches four arcs, so patches = crossings + 2 by Euler.
void intersecting_balls(){
    v::MaterialTopologyRequest r;
    r.grid.id="tetrahedron";r.grid.version=r.geometry_version=r.version="1";
    r.budget=double_cap_budget();
    for(auto& axis:r.grid.edges)axis={"-1","-.75","-.5","-.25","0",".25",".5",".75","1"};
    const auto ball=[](int i,int j,int k){
        const auto term=[](char name,int s){
            return std::string("(")+name+(s>0?"-.25)^2":"+.25)^2");
        };
        return term('x',i)+"+"+term('y',j)+"+"+term('z',k)+"-17/48";
    };
    for(bool join:{false,true}){
        const std::string op=join?"min(":"max(";
        const auto law=definition(op+op+ball(1,1,1)+","+ball(1,-1,-1)+"),"+
                                  op+ball(-1,1,-1)+","+ball(-1,-1,1)+"))");
        const auto graph=take(v::build_material_topology(law,r,v::ConnectivityOnly{}));
        const std::size_t crossings=join?294:6,patches=crossings+2;
        const auto& s=graph.statistics();
        check(s.fragments==512+patches&&s.faces==1728+patches+2*crossings&&
              s.incidences==3072+2*patches+4*crossings,"intersecting balls, exact topology");
        std::size_t eb=0,triple=0;
        graph.for_each_face([&](const auto& f){
            if(f.key.axis==3){
                ++eb;
                check(f.source&&f.source->value=="F"&&f.sides[0]&&f.sides[1]&&
                      graph.fragments_at(f.key.anchor)[f.sides[0]->local].material.value=="negative"&&
                      graph.fragments_at(f.key.anchor)[f.sides[1]->local].material.value=="positive",
                      "the envelope owns each EB, ordered by original source sign");
            }else if(f.key.local==2)++triple;
        });
        check(eb==patches&&triple==(join?12u:0u),"disjoint openings at the creases");
        auto cap=r;
        cap.budget.maximum_comparisons=s.work.comparisons;
        check(bool(v::build_material_topology(law,cap,v::ConnectivityOnly{})),"exact envelope comparison limit");
        --cap.budget.maximum_comparisons;
        const auto bad=v::build_material_topology(law,cap,v::ConnectivityOnly{});
        check(!bad&&bad.diagnostics.front().code=="ANALYSIS_COMPARISON_BUDGET","short comparison limit");
    }
    // A rigid rotation moves the creases across the grid. These counts come
    // from independent exact clipping of the four branch domains.
    for(bool join:{false,true}){
        auto rotated=r;
        rotated.grid.first_cell={-7,3,12};
        rotated.worker_count=4;
        const auto branch=[](int i,int j){
            const auto square=[](const char* coordinate,int sign){
                return std::string("(")+coordinate+(sign>0?"-.25)^2":"+.25)^2");
            };
            return square("((4*x+3*y)/5)",i)+"+"+square("((-3*x+4*y)/5)",j)+
                   "+"+square("z",i*j)+"-17/48";
        };
        const std::string op=join?"min(":"max(";
        const auto law=definition(op+op+branch(1,1)+","+branch(1,-1)+"),"+
                                  op+branch(-1,1)+","+branch(-1,-1)+"))");
        const auto graph=take(v::build_material_topology(law,rotated,v::ConnectivityOnly{}));
        std::size_t eb=0;
        graph.for_each_face([&](const auto& f){eb+=f.key.axis==3;});
        const auto& s=graph.statistics();
        check(s.fragments==(join?752u:520u)&&s.faces==(join?2444u:1748u)&&
              eb==(join?240u:8u),"rotated envelopes retain the regular and cut incidences");
    }
    // Recentring this sphere needs exact intermediate values larger than a word.
    for(auto& axis:r.grid.edges)axis={"0","1"};
    r.grid.edges[1]={"1000000000","1000000001"};
    const std::string q="x^2+(y-1000000000)^2+z^2-.5";
    check(take(v::build_material_topology(definition("max("+q+","+q+"-1)"),r,v::ConnectivityOnly{})).
          statistics().fragments==2,"wide integer envelope");
}

// Compare logical addresses rather than publication order or opaque snapshot IDs.
// On x=3/8, these two traces have identical endpoints. The test point
// is above the chord but below the parabola, so the actual opening changes.
void section_opening_support(v::MaterialTopologyRequest r){
    r.grid=signed_factor_grid({{{"0",".375","1"},{"0","1"},{"0","1"}}});
    for(bool curved:{false,true}){
        const auto input=independent_sources("x-.5",curved?"z-.5-y*(1-y)":"z-.5");
        const auto result=take(v::build_material_topology(take(v::check(input)),r));
        check(result.snapshot.has_value(),"shared trace has a complete graph");
        const auto& graph=*result.snapshot;
        const v::ExactPhysicalPoint point{v::Coordinates::XYZ,{"3/8","1/2","5/8"}};
        unsigned openings=0,hits=0;
        for(const auto& f:graph.faces())if(f.role==g::FaceRole::OrdinaryChannel){
            ++openings;
            const auto pos=take(f.geometry.query(point));
            check(pos.state==v::GeometryQueryState::Complete&&pos.location,"complete finite opening query");
            if(*pos.location==v::FacePointState::Outside)continue;
            ++hits;
            check(*pos.location==v::FacePointState::Interior,"probe is strictly inside one opening");
            for(const auto& s:f.sides){
                check(s.fragment.has_value(),"opening has both incident fragments");
                const auto body=take(graph.fragment(*s.fragment));
                check(body->material.value==(curved?"A":"B"),"finite support, not the chord, determines the owner");
            }
        }
        check(openings==2&&hits==1,"exactly one of two openings contains the probe");
    }
}

// On the shared x wall, z>1/2 connects the two banks of the positive
// opening. The zero line below its tip still bounds both the wall and EB.
void section_contact_banks(v::MaterialTopologyRequest r){
    r.grid=signed_factor_grid({{{"0",".5","1"},{"0","1"},{"0","1"}}});
    const auto source=definition("max(z-.5,(y-.5)^2-(x-.5))");
    const auto result=take(v::build_material_topology(source,r));
    check(result.snapshot.has_value(),"reconnected tangent wall has a complete graph");
    const auto& graph=*result.snapshot;
    const auto compact=take(v::build_material_topology(source,r,v::ConnectivityOnly{}));
    unsigned openings=0;
    compact.for_each_face([&](const auto& face){openings+=face.role==g::FaceRole::OrdinaryChannel;});
    check(openings==1&&compact.statistics().fragments==3&&graph.fragments().size()==3&&
          compact.statistics().faces==graph.faces().size(),"the trace creates no extra transport face");
    const v::ExactPhysicalPoint line{v::Coordinates::XYZ,{"1/2","1/2","1/4"}};
    const v::ExactPhysicalPoint tip{v::Coordinates::XYZ,{"1/2","1/2","1/2"}};
    const auto curve=std::find_if(graph.features().begin(),graph.features().end(),[&](const auto& f){
        return f.dimension==1&&take(f.geometry.query(line)).hit;
    });
    check(curve!=graph.features().end()&&curve->faces.size()==2&&curve->edge_uses.size()==4&&
          curve->fragments.size()==3&&curve->contact_pairs.size()==1,"one contact line has two banks on each face");
    const auto [a,b]=curve->contact_pairs.front();
    const auto& left=*take(graph.fragment(a));
    const auto& right=*take(graph.fragment(b));
    check(left.cell!=right.cell&&left.material!=right.material,"only the cross-wall unlike pair lacks an adjacent face");
    unsigned walls=0,interfaces=0;
    for(auto id:curve->faces){
        const auto& face=*take(graph.face(id));
        const auto q=take(face.geometry.query(line));
        const auto t=take(face.geometry.query(tip));
        check(q.location==v::FacePointState::Boundary&&q.lowest_atom_dimension==1&&!q.artificial_seam&&
              t.location==v::FacePointState::Boundary&&t.lowest_atom_dimension==0&&!t.artificial_seam,
              "the contact and its tip are true finite boundaries");
        for(const auto* hit:{&q,&t}){
            const auto& uses=hit->boundary_occurrences;
            check(uses.size()==2&&!uses[0].same_object(uses[1])&&
                  uses[0].feature()&&uses[1].feature()&&uses[0].feature()->key()==curve->key&&
                  uses[1].feature()->key()==curve->key&&
                  uses[0].parameter_direction().value_or(0)*uses[1].parameter_direction().value_or(0)==-1,
                  "two opposite uses of the same curve");
        }
        if(face.role==g::FaceRole::OrdinaryChannel){
            ++walls;
            const v::ExactPhysicalPoint above{v::Coordinates::XYZ,{"1/2","1/2","3/4"}};
            check(take(face.geometry.query(above)).location==v::FacePointState::Interior,"the upper passage stays open");
        }
        interfaces+=face.role==g::FaceRole::MaterialInterface;
    }
    check(walls==1&&interfaces==1,"one logical opening and one EB own the trace");
    unsigned tips=0;
    for(auto id:curve->boundary_features){
        const auto& point=*take(graph.feature(id));
        if(!take(point.geometry.query(tip)).hit)continue;
        ++tips;
        check(point.contact_pairs==curve->contact_pairs&&point.point_uses.size()==2,"both faces turn at the same tip");
        for(auto use:point.point_uses){
            const auto& branches=graph.point_uses()[use.ordinal()].branches;
            check(branches.size()==2&&branches[0].use!=branches[1].use&&
                  graph.edge_uses()[branches[0].use.ordinal()].feature==curve->id&&
                  graph.edge_uses()[branches[1].use.ordinal()].feature==curve->id,"a tip joins opposite banks");
        }
    }
    check(tips==1,"one common endpoint at the tip");

    // The lower end now meets four bodies below the grid plane and three
    // above it. Of 21 pairs, 4+2 within layers and 4 across them share a face.
    r.grid.edges[2]={"0",".125",".75","1"};
    const auto split=take(v::build_material_topology(source,r));
    check(split.snapshot.has_value(),"contact ending on another grid plane");
    const v::ExactPhysicalPoint foot{v::Coordinates::XYZ,{"1/2","1/2","1/8"}};
    unsigned ends=0;
    for(const auto& p:split.snapshot->features())if(p.dimension==0&&take(p.geometry.query(foot)).hit){
        ++ends;
        check(p.fragments.size()==7&&p.faces.size()==10&&p.contact_pairs.size()==11,"contacts use the endpoint's own star");
    }
    check(ends==1,"one physical point across the two layers");

    // A zero trace can touch the exterior without an EB inside the domain.
    r.grid.edges[2]={"0","1"};
    const auto outer=take(v::build_material_topology(definition("max(z-.5,(y-.5)^2+x)"),r));
    check(outer.snapshot&&outer.snapshot->fragments().size()==2,"exterior-only trace creates no new volume");
    const v::ExactPhysicalPoint wall{v::Coordinates::XYZ,{"0","1/2","1/4"}};
    unsigned traces=0;
    for(const auto& f:outer.snapshot->faces()){
        check(f.role!=g::FaceRole::MaterialInterface,"no invented EB");
        const auto hit=take(f.geometry.query(wall));
        if(hit.location==v::FacePointState::Outside)continue;
        ++traces;
        check(f.role==g::FaceRole::PhysicalExterior&&hit.location==v::FacePointState::Boundary&&
              hit.lowest_atom_dimension==1&&hit.boundary_occurrences.size()==2,"the exterior alone retains both banks");
    }
    check(traces==1,"one clipped exterior wall");
}

void closed_wall_openings(){
    namespace c=d::convex;
    v::MaterialTopologyRequest r;
    r.grid.id="closed";r.grid.version=r.geometry_version=r.version="1";
    r.grid.edges={{{"-1","1"},{"-1","1"},{"-1","0","1"}}};
    r.budget=double_cap_budget();
    for(bool two:{false,true}){
        const auto law=definition(two?"min((x+.5)^2+y^2+z^2-.0625,(x-.5)^2+y^2+z^2-.0625)":
            "x^2+x*y+2*y^2+3*z^2+abs(x)/2-.25");
        const auto graph=take(v::build_material_topology(law,r,v::ConnectivityOnly{}));
        const unsigned rings=two?2:1;
        const auto& s=graph.statistics();
        check(s.fragments==2*(rings+1)&&s.faces==11+3*rings&&s.incidences==12+6*rings,
              "finite disks, a perforated exterior, and two caps per loop");
        unsigned openings=0,negative=0;
        graph.for_each_face([&](const auto& f){
            if(f.role!=g::FaceRole::OrdinaryChannel)return;
            const auto& lo=*f.sides[0];const auto& hi=*f.sides[1];
            const auto a=graph.fragments_at(lo.cell)[lo.local];
            const auto b=graph.fragments_at(hi.cell)[hi.local];
            check(!f.source&&f.key.axis==2&&lo.cell[2]==0&&hi.cell[2]==1&&a.material==b.material,
                  "the two cells see the same finite wall");
            ++openings;negative+=a.material.value=="negative";
        });
        check(openings==rings+1&&negative==rings,"holes are distinct from the connected outer opening");
        // Inspect exactly the finite restrictions retained by the same
        // builder, after its temporary cone and adjacency data are gone.
        d::AnalysisWork build{r.budget,{}};
        const auto data=d::build_connectivity(law,r,build);
        check(data->convex&&data->convex->regions.size()==2,"both nonregular cells retain their support");
        d::AnalysisWork work{r.budget,{}};
        d::geometry_internal::Ledger ledger(work);
        const auto& geometry=*data->convex;
        std::size_t bindings=0;
        for(const auto& [row,region]:geometry.regions){
            for(const auto& eb:region.layout.surfaces)bindings+=eb.flags.size();
            const auto side=row?4u:5u;
            const auto& traces=region.layout.traces[side];
            check(traces.size()==rings,"no open endpoints on the common wall");
            for(const auto& trace:traces)
                check(trace.interior==c::LoopInterior::Negative&&trace.corners.size()==(two?0u:2u)&&
                      trace.flags.size()>trace.corners.size(),"only real branch folds are corners");
            const auto at=[&](c::Q x,c::Q y){
                return c::locate(geometry.field,region,{x,y,0},ledger.w);
            };
            if(two){
                const auto a=at(c::Q(-1,2),0),b=at(c::Q(1,2),0),gap=at(0,0);
                check(a.openings[side][0]&&b.openings[side][0]&&a.openings[side][0]!=b.openings[side][0]&&
                      gap.openings[side][1]&&!gap.surface&&gap.active.empty(),"two disks and a strict inactive tie");
            }else{
                const auto on=at(c::Q(1,4),c::Q(1,8));
                check(on.traces[side]&&on.surface&&on.active.size()==1&&on.volumes[0]&&on.volumes[1],
                      "exact curved trace and both physical closures");
                check(at(c::Q(1,4),c::Q(124,1000)).openings[side][0]&&
                      at(c::Q(1,4),c::Q(126,1000)).openings[side][1],"opposite sides of the true quadratic");
            }
        }
        check(work.used.location_calls==6,"one use per independent finite query");
        auto cap=r;
        cap.limits.maximum_source_bindings=bindings;
        check(bool(v::build_material_topology(law,cap,v::ConnectivityOnly{})),"one binding per actual EB piece");
        --cap.limits.maximum_source_bindings;
        const auto shortfall=v::build_material_topology(law,cap,v::ConnectivityOnly{});
        check(!shortfall&&shortfall.diagnostics.front().code=="TOPOLOGY_SOURCE_BINDING_BUDGET",
              "a missing EB binding prevents publication");
        cap=r;cap.limits.maximum_relations=s.template_cells+s.stored_faces-1;
        cap.budget.maximum_records=s.work.records-1;
        const auto limited=v::build_material_topology(law,cap,v::ConnectivityOnly{});
        check(!limited&&limited.diagnostics.front().code=="TOPOLOGY_RELATION_BUDGET",
              "check face relations before persistent records");
    }
    // Four overlapping lobes leave a central void on the shared face.
    // The two positive channels reach the same body away from the face.
    const auto ring=definition("x^2+y^2+z^2+3/32-max(abs(x),abs(y))");
    const auto graph=take(v::build_material_topology(ring,r,v::ConnectivityOnly{}));
    std::set<std::size_t> owners;
    unsigned positive=0;
    graph.for_each_face([&](const auto& face){
        if(face.role!=g::FaceRole::OrdinaryChannel)return;
        const auto& a=*face.sides[0];
        if(graph.fragments_at(a.cell)[a.local].material.value=="positive"){
            ++positive;owners.insert(a.local);
        }
    });
    check(positive==2&&owners.size()==1&&graph.statistics().fragments==4&&graph.statistics().faces==15,
          "two distinct positive channels of a single volume");
    d::AnalysisWork build{r.budget,{}},outer{r.budget,{}};
    const auto owner=d::build_connectivity(ring,r,build)->convex;
    const auto& local=owner->regions.at(0);
    const auto& curves=local.layout.traces[5];
    check(curves.size()==2&&curves[0].interior!=curves[1].interior&&
          curves[0].corners.size()==4&&curves[1].corners.size()==4,"nested rings with opposite inner signs");
    auto zero=r.budget;zero.maximum_location_calls=0;
    d::AnalysisWork denied{zero,{}};
    d::geometry_internal::Ledger ledger(denied);
    d::AnalysisScope parent(outer);
    for(int i=0;i<2;++i){
        try{
            (void)c::locate(owner->field,local,{0,0,0},ledger.w);
            check(false,"zero location budget was ignored");
        }catch(const d::Failure& error){
            check(error.diagnostic.code=="ANALYSIS_LOCATION_BUDGET"&&!outer.used.nodes,
                  "independent query scope and stable first cause");
        }
    }
}

void projected_double_roots(){
    namespace c=d::convex;
    v::MaterialTopologyRequest r;
    r.grid.id="profiles";r.grid.version=r.geometry_version=r.version="1";
    r.grid.edges={{{"-1","1"},{"-1","1"},{"-1","0","1"}}};
    r.budget=double_cap_budget();
    const std::string h="(cos(pi*x/2)+cos(pi*y/2)-3/2)/2";
    const auto law=definition("abs(z-1/8)-"+h);
    const auto graph=take(v::build_material_topology(law,r,v::ConnectivityOnly{}));
    std::size_t openings=0,eb=0;
    graph.for_each_face([&](const auto& f){
        openings+=f.role==g::FaceRole::OrdinaryChannel;
        eb+=f.role==g::FaceRole::MaterialInterface;
    });
    check(graph.statistics().fragments==4&&openings==2&&eb==2,"closed traces in the common grid face");
    const v::ExactPhysicalPoint fold{v::Coordinates::XYZ,{"2/3","0","1/8"}};
    const auto point=take(graph.locate({0,0,1},fold));
    check(point.fragments.size()==2&&point.faces.size()==1&&point.faces.front().source&&
          point.faces.front().reference_normals.size()==2,"physical fold retains both sides");
    unsigned signs=0;
    for(const auto& normal:point.faces.front().reference_normals){
        check(normal.target_reached&&normal.unit_components,"certified profile direction");
        const auto& z=normal.unit_components->at(2);
        if(located(z.lower)>0)signs|=1;
        if(located(z.upper)<0)signs|=2;
    }
    check(signs==3,"distinct rising and falling branches");
    v::NormalQueryRequest exact;
    exact.budget.maximum_records=point.consumption.records;
    check(bool(graph.locate({0,0,1},fold,exact)),"exact query budget");
    --exact.budget.maximum_records;
    const auto short_query=graph.locate({0,0,1},fold,exact);
    check(!short_query&&short_query.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET",
          "never publish a partial list of branches");
    d::AnalysisWork work{r.budget,{}};
    const auto data=d::build_connectivity(law,r,work);
    check(data->convex&&data->convex->regions.size()==2,"one retained partition per cell");
    const auto& geo=*data->convex;
    const auto& upper=geo.regions.at(1);
    const auto& traces=upper.layout.traces[4];
    check(traces.size()==1&&traces.front().interior==c::LoopInterior::Negative&&
          traces.front().corners.empty(),"the wall trace is smooth");
    d::AnalysisWork query{r.budget,{}};
    d::geometry_internal::Ledger ledger(query);
    const auto at=[&](c::Q x,c::Q z){return c::locate(geo.field,upper,{x,0,z},ledger.w);};
    // At x=1/2 both endpoints of the upper interval are positive,
    // yet two distinct crossings surround a negative interior point.
    check(at(c::Q(1,2),0).volumes[1]&&at(c::Q(1,2),1).volumes[1]&&
          at(c::Q(1,2),c::Q(1,8)).volumes[0],"same-sign caps do not certify an empty interval");
    const auto ridge=at(c::Q(2,3),c::Q(1,8));
    check(ridge.surface&&ridge.active.size()==2&&ridge.volumes[0]&&ridge.volumes[1]&&
          at(0,c::Q(3,8)).active.size()==1,"a real ridge retains both incident branches");
    auto budget=r.budget;
    budget.maximum_refinement_steps=0;
    d::AnalysisWork stopped{budget,{}};
    d::geometry_internal::Ledger tight(stopped);
    c::Q gap=1;
    mpq_div_2exp(gap.mpq(),gap.mpq(),240);
    const c::Point near{c::Q(2,3)+gap,0,c::Q(1,8)};
    check(!c::locate(geo.field,geo.regions.at(0),near,tight.w).surface&&!stopped.used.evaluations,
          "outside a finite cell the sign is irrelevant");
    try{
        (void)c::locate(geo.field,upper,near,tight.w);
        check(false,"an uncharged precision retry escaped the budget");
    }catch(const d::Failure& error){
        check(error.diagnostic.code=="ANALYSIS_REFINEMENT_BUDGET"&&stopped.used.evaluations==1,
              "the initial enclosure is charged before refinement");
    }
    const auto tangent=v::build_material_topology(definition("abs(z-1/4)-"+h),r,v::ConnectivityOnly{});
    check(!tangent&&tangent.diagnostics.front().code=="CONVEX_CONNECTIVITY_UNRESOLVED",
          "a zero at a partition vertex still requires a separate link proof");
}

void connectivity(){
    projected_double_roots();
    closed_wall_openings();
    intersecting_balls();
    using Index=v::ConnectivityIndex;
    using Key=std::tuple<Index,int,std::size_t>;
    using Face=std::tuple<Index,int,g::FaceRole,std::string,std::vector<std::string>,
                          std::optional<std::pair<Index,std::size_t>>,std::optional<std::pair<Index,std::size_t>>>;
    const auto tags=[](const auto& input){
        std::vector<std::string> out;
        for(const auto& t:input)out.push_back(t.value);
        return out;
    };
    const auto record=[&](const v::ConnectivityFace& f){
        Face face{f.key.anchor,f.key.axis,f.role,f.source?f.source->value:"",tags(f.surface_tags),{},{}};
        if(f.sides[0])std::get<5>(face)=std::pair{f.sides[0]->cell,f.sides[0]->local};
        if(f.sides[1])std::get<6>(face)=std::pair{f.sides[1]->cell,f.sides[1]->local};
        return face;
    };
    v::MaterialTopologyRequest r;
    r.geometry_version="original sources";r.version="graph";r.budget=double_cap_budget();
    auto compare=[&](const v::CheckedDefinition& source,bool unique_materials=false){
        auto full=take(v::build_material_topology(source,r));
        check(bool(full.snapshot),"complete geometry reference");
        const auto& ref=*full.snapshot;
        const auto graph=take(v::build_material_topology(source,r,v::ConnectivityOnly{}));
        const auto& stats=graph.statistics();
        check(stats.cells==ref.cells().size()&&stats.fragments==ref.fragments().size()&&
              stats.faces==ref.faces().size()&&stats.incidences==ref.incidences().size(),"all logical sizes");
        std::multiset<Face> expected,actual;
        std::map<Key,Face> keys;
        std::vector<std::pair<Index,std::size_t>> addresses(stats.fragments);
        for(const auto& cell:ref.cells()){
            const auto view=graph.fragments_at(cell.cell.index);
            check(view.size()==cell.fragments.size(),"per-cell fragments");
            for(std::size_t j=0;j<view.size();++j){
                const auto ordinal=cell.fragments[j].ordinal();
                const auto& body=ref.fragments()[ordinal];
                auto local=j;
                if(unique_materials){
                    // Dense and sparse backends have independent local numbering.
                    local=view.size();
                    for(std::size_t k=0;k<view.size();++k)if(view[k].material==body.material){
                        check(local==view.size(),"one fragment per material in this reference cell");
                        local=k;
                    }
                }
                addresses[ordinal]={cell.cell.index,local};
                check(local<view.size()&&view[local].material==body.material&&view[local].region_tags==body.region_tags,
                      "material and region tags");
            }
        }
        for(const auto& f:ref.faces()){
            int axis=3;Index anchor{};
            if(auto wall=f.geometry.grid_face()){
                axis=wall->axis;anchor[axis]=wall->fixed_index;
                for(int a=0,t=0;a<3;++a)if(a!=axis)anchor[a]=wall->tangent_index[t++];
            }else anchor=addresses.at(f.sides[0].fragment->ordinal()).first;
            Face face{anchor,axis,f.role,f.direction.source?f.direction.source->value:"",tags(f.surface_tags),{},{}};
            for(const auto& side:f.sides)if(side.fragment){
                const auto& body=addresses.at(side.fragment->ordinal());
                if(side.sigma==1)std::get<5>(face)=body;
                else std::get<6>(face)=body;
            }
            expected.insert(std::move(face));
        }
        graph.for_each_face([&](const auto& f){
            auto face=record(f);actual.insert(face);
            check(keys.emplace(Key{f.key.anchor,f.key.axis,f.key.local},face).second,"unique physical face");
        });
        check(expected==actual,"same openings, owners, directions, sources, materials and tags");
        std::set<std::pair<Key,unsigned>> uses;
        for(auto [cell,j]:addresses)graph.for_each_incident({cell,j},[&](const auto& f,unsigned side){
            const Key key{f.key.anchor,f.key.axis,f.key.local};
            check(keys.at(key)==record(f)&&uses.emplace(key,side).second&&f.sides[side]&&
                f.sides[side]->cell==cell&&f.sides[side]->local==j,"reciprocal owner");
        });
        check(uses.size()==stats.incidences,"no dropped incidences");
        return graph;
    };

    section_opening_support(r);
    section_contact_banks(r);
    // The ellipse crosses both y walls. Its two positive side regions
    // communicate through the pure layer only when it is in the same cell.
    for(bool reverse:{false,true})for(bool aligned:{false,true}){
        r.grid=signed_factor_grid({{{"0",".125","1"},{".45",".55"},{"0","1"}}});
        if(aligned)r.grid.edges[2]={"0",".5","1"};
        const auto cap=reverse?".5-z":"z-.5";
        const auto graph=compare(definition(std::string("max(")+cap+",(x-.5)^2+4*(y-.5)^2-.0625)"));
        auto cell=r.grid.first_cell;
        ++cell[0];
        if(aligned&&reverse)++cell[2];
        const auto bodies=graph.fragments_at(cell);
        std::size_t positive=0;
        for(std::size_t j=0;j<bodies.size();++j)positive+=bodies[j].material.value=="positive";
        check(positive==(aligned?2u:1u)&&bodies.size()==positive+1,"pure layer connects only inside its host");
    }

    auto input=hall_channel_input();
    input.surfaces={{{"skin"},{"F"},g::MaterialId{"negative"},g::MaterialId{"positive"}}};
    auto hall=take(v::check(input));
    r.grid=signed_factor_grid({{{".030",".035",".040"},{"-.007",".007"},{".005",".020"}}});
    auto tangent=compare(hall);
    std::size_t openings=0;
    tangent.for_each_face([&](const auto& f){openings+=f.role==g::FaceRole::OrdinaryChannel;});
    check(openings==2,"an exact tangent splits the shared face into two openings");
    r.grid.edges={{{"-.015",".005",".025"},{"-.006",".010"},{".005",".020"}}};
    const auto ellipse=compare(definition("(2+abs(z))*max(z-.025,(x-.005)^2+4*(y-.002)^2-.0001)"));
    std::map<std::pair<std::size_t,std::size_t>,std::set<std::size_t>> pairs;
    ellipse.for_each_face([&](const auto& f){
        if(f.role==g::FaceRole::OrdinaryChannel)pairs[{f.sides[0]->local,f.sides[1]->local}].insert(f.key.local);
    });
    check(pairs.size()==2&&std::any_of(pairs.begin(),pairs.end(),[](const auto& item){return item.second.size()==2;}),
        "two separate openings between the very same owners");
    auto opening=[&](int x,const char* y){
        const v::ExactPhysicalPoint p{v::Coordinates::XYZ,{"1/200",y,"1/100"}};
        const auto hit=take(ellipse.locate({x,-4,9},p));
        check(hit.faces.size()==1&&!hit.faces[0].source&&hit.faces[0].key.axis==0&&
              hit.faces[0].key.anchor==Index{3,-4,9},"one true opening in the shared wall");
        return hit.faces[0].key.local;
    };
    auto lo=opening(2,"-1/250"),hi=opening(2,"1/125");
    check(lo!=hi&&lo==opening(3,"-1/250")&&hi==opening(3,"1/125"),
          "opposite cells recover both openings without conflating their supports");
    auto visitor_graph=take(v::build_material_topology(hall,
        [&]{auto q=r;q.grid.edges={{{".030",".035",".040"},{"-.007",".007"},{".005",".020"}}};return q;}(),
        v::ConnectivityOnly{}));
    std::size_t original_faces=0;
    visitor_graph.for_each_face([&](const auto&){if(!original_faces++)visitor_graph=ellipse;});
    check(original_faces==tangent.statistics().faces,"callbacks retain the snapshot they started on");
    r.grid.edges={{{".012",".015",".032",".042",".054","0.06"},{"-.006",".004"},
                  {"0",".005",".010",".015",".020",".025",".035",".040",".050",".060"}}};
    auto aligned=compare(hall);
    check(aligned.statistics().derived_faces&&aligned.statistics().template_cells<aligned.statistics().cells,
        "reuse nonuniform runs and infer regular walls");
    r.grid.edges[2][5]=".027";
    auto cut=compare(hall);
    const v::ExactPhysicalPoint knot{v::Coordinates::XYZ,{"7/200","0","1/100"}};
    for(int k:{10,11}){
        const auto hits=take(cut.locate({4,-4,k},knot));
        check(hits.fragments.size()==2&&hits.faces.size()==3,"real knot in a repeated slab");
        std::size_t walls=0;
        for(const auto& f:hits.faces)
            walls+=f.key.axis==2&&f.key.anchor==Index{4,-4,11}&&!f.source;
        check(walls==2,"the lower and upper cells share the actual knot");
    }
    for(auto workers:{1u,4u}){
        r.worker_count=workers;
        auto again=compare(hall);
        check(again.statistics().work.records==cut.statistics().work.records,"deterministic work");
    }
    auto rejected=[&](const auto& request,const char* code){
        auto out=v::build_material_topology(hall,request,v::ConnectivityOnly{});
        check(!out&&out.diagnostics.front().code==code,"failed request returns no graph");
    };
    auto bad=r;bad.limits.maximum_faces=cut.statistics().faces-1;
    rejected(bad,"TOPOLOGY_FACE_BUDGET");
    bad=r;bad.limits.maximum_fragments=cut.statistics().fragments-1;
    rejected(bad,"TOPOLOGY_FRAGMENT_BUDGET");
    bad=r;bad.limits.maximum_incidences=cut.statistics().incidences-1;
    rejected(bad,"TOPOLOGY_INCIDENCE_BUDGET");
    bad=r;bad.worker_count=0;rejected(bad,"TOPOLOGY_INPUT_VERSION");
    bad=r;bad.limits.maximum_cells=cut.statistics().cells-1;rejected(bad,"TOPOLOGY_CELL_BUDGET");
    bad=r;bad.budget.maximum_records=cut.statistics().work.records-1;
    check(!v::build_material_topology(hall,bad,v::ConnectivityOnly{}),"work cannot underflow");
    bad=r;bad.budget.maximum_records=cut.statistics().work.records;
    check(bool(v::build_material_topology(hall,bad,v::ConnectivityOnly{})),"exact work limit succeeds");
    auto long_surface=input;
    long_surface.surfaces.front().tag.value.append(16384,'s');
    check(!v::build_material_topology(take(v::check(long_surface)),bad,v::ConnectivityOnly{}),
          "surface dictionary must pay for the original label");
    const std::vector<g::SurfaceTag>* pool=nullptr;
    cut.for_each_face([&](const auto& f){
        if(!f.source)return;
        if(!pool)pool=&f.surface_tags;
        check(pool==&f.surface_tags&&pool->size()==1&&pool->front().value=="skin",
              "all occurrences of an identical ordered selector share one dictionary entry");
    });
    bad.grid.edges[2][1]+="000000000";
    check(!v::build_material_topology(hall,bad,v::ConnectivityOnly{}),"original grid spellings count against budget");
    try{(void)cut.fragments_at({INT64_MIN,0,0});check(false,"cell bounds");}catch(const std::out_of_range&){}
    try{cut.for_each_incident({r.grid.first_cell,100},[](const auto&,unsigned){});
        check(false,"local bounds");}catch(const std::out_of_range&){}
    r.grid.edges={{{"0",".3",".7","1"},{"0","1"},{"0",".1",".22",".4",".5",".6",".75",".8","1"}}};
    auto four=independent_sources(".5-z","x-.5+(y-.5)*(y-.5)/4",true);
    four.surfaces={{{"cap-ac"},{"p"},g::MaterialId{"A"},g::MaterialId{"C"}},
                   {{"cap-bd"},{"p"},g::MaterialId{"B"},g::MaterialId{"D"}},{{"side"},{"q"},{},{}}};
    auto reverse=compare(take(v::check(four)));
    std::set<std::string> caps;
    reverse.for_each_face([&](const auto& f){
        if(!f.source||f.source->value!="p")return;
        const auto& minus=*f.sides[0];
        const auto& id=reverse.fragments_at(minus.cell)[minus.local].material;
        check(f.surface_tags.size()==1&&f.surface_tags.front().value==(id.value=="A"?"cap-ac":"cap-bd"),
              "same source distinguishes two ordered material selectors");
        caps.insert(f.surface_tags.front().value);
        check(f.key.axis==2&&f.key.anchor[2]==r.grid.first_cell[2]+4&&
              f.sides[0]->cell[2]==f.key.anchor[2]&&f.sides[1]->cell[2]+1==f.key.anchor[2],
              "p=.5-z has its negative owner above the aligned interface");
    });
    check(caps.size()==2,"both reversed axial selectors present");
    r.grid.edges[2][4]=".54";compare(take(v::check(four)));
    r.grid.edges={{{"0",".125",".25","1"},{"0",".1"},{"0",".5","1"}}};
    auto rim=compare(take(v::check(independent_sources("z-.5","x-.45+(y-.5)^2/4"))));
    // Only the two exterior z planes of the two strict columns have
    // closed support free of all events. Every lateral wall meets p=0.
    check(rim.statistics().derived_faces==4,"a coincident cap edge requires lateral wall evidence");
    const auto before=r;
    const auto compact=[&](std::string expression){
        return take(v::build_material_topology(definition(std::move(expression)),r,v::ConnectivityOnly{}));
    };
    check(compact("x+y+z-1").statistics().fragments==10,"oblique plane cuts four nonuniform cells");
    check(!v::build_material_topology(definition("x+y+z-1+0*((-1)^(x-x))"),r,v::ConnectivityOnly{}),
          "cancelled variable exponent cannot hide an undefined power");
    check(compact("x+y+z-1+0*((-1)^2)").statistics().fragments==10,"valid integer exponent");
    for(auto expression:{"x*y+z-1","x*x+y*y+z*z","x+y+z-1+0*(1/(x-.2))"})
        check(!v::build_material_topology(definition(expression),r,v::ConnectivityOnly{}),
              "uncertified cross term, singular zero or hidden pole");
    for(auto& axis:r.grid.edges)axis={"0",".5","1"};
    compare(definition("z-5/32-x/2-y/8"),true);
    const std::string squared="(x-.5)^2+(y-.5)^2+(z-.5)^2";
    auto sphere=definition(squared+"-.0625").input();
    sphere.surfaces=input.surfaces;
    compare(take(v::check(sphere)),true);
    for(auto& axis:r.grid.edges)axis={"0","1"};
    const auto center=r.grid.first_cell;
    for(auto expression:{"(x+y+z-1)/(1+x-x)","x+y+z-1+0*(1/(1+x-x))","x+y+z-1+0*((1/(1+x-x))^2)"}){
        const auto plane=compact(expression);
        check(plane.statistics().fragments==2&&plane.statistics().faces==10,"exactly constant nonzero divisor");
    }
    check(!v::build_material_topology(definition("(x+y+z-1)/(1+x-x)+0*((-1)^(x-x))"),r,v::ConnectivityOnly{}),
          "a resolvable divisor must not hide an independent invalid power");
    for(auto radius2:{".0625",".25",".6"}){
        const bool corners=std::string_view(radius2)==".6";
        const auto graph=compact(squared+"-"+radius2);
        const auto bodies=graph.fragments_at(center);
        check(bodies.size()==(corners?9:2)&&bodies[0].material.value=="negative","hidden sphere or eight corners");
        std::set<std::size_t> positive;
        std::size_t count=0,outer=0;
        graph.for_each_face([&](const auto& f){
            if(f.source){
                check(f.key.axis==3&&f.sides[0]->local==0&&f.sides[1]->local>0,"EB orientation");
                positive.insert(f.sides[1]->local);++count;
            }else{
                ++outer;
                if(!corners)check((f.sides[0]?f.sides[0]:f.sides[1])->local==1,"tangent has no negative opening");
            }
        });
        check(count==bodies.size()-1&&positive.size()==count&&outer==(corners?30:6),"independent EB and wall counts");
    }
    check(compact("x+y+z-1.00000000000000000000000000001").statistics().faces==13,
          "exact wide integers preserve three arbitrarily small exterior patches");
    r.grid.edges[0]={"0",".5","1"};
    const auto disk=compact(squared+"-.36");
    std::map<std::pair<std::size_t,std::size_t>,unsigned> disks;
    disk.for_each_face([&](const auto& f){
        if(f.role==g::FaceRole::OrdinaryChannel)++disks[{f.sides[0]->local,f.sides[1]->local}];
    });
    check(disks.size()==2&&disks[{0,0}]==1&&disks[{1,1}]==4,"four disjoint openings between the same two bodies");
    const auto& sizes=disk.statistics();
    const char* errors[]={"ANALYSIS_RECORD_BUDGET","ANALYSIS_NODE_BUDGET","TOPOLOGY_FRAGMENT_BUDGET",
        "TOPOLOGY_FACE_BUDGET","TOPOLOGY_INCIDENCE_BUDGET","TOPOLOGY_PIECE_BUDGET",
        "TOPOLOGY_SOURCE_BINDING_BUDGET","TOPOLOGY_RELATION_BUDGET"};
    for(int i=0;i<8;++i){
        auto q=r;
        if(i==0)q.budget.maximum_records=sizes.work.records-1;
        if(i==1)q.budget.maximum_nodes=sizes.work.nodes-1;
        if(i==2)q.limits.maximum_fragments=sizes.fragments-1;
        if(i==3)q.limits.maximum_faces=sizes.faces-1;
        if(i==4)q.limits.maximum_incidences=sizes.incidences-1;
        if(i==5)q.limits.maximum_pieces=0;
        if(i==6)q.limits.maximum_source_bindings=0;
        if(i==7)q.limits.maximum_relations=sizes.template_cells+sizes.stored_faces-1;
        // The logical capacities must be checked before charging the
        // persistent event records, even if those would also overflow.
        if(i>=2)q.budget.maximum_records=sizes.work.records-100;
        const auto out=v::build_material_topology(definition(squared+"-.36"),q,v::ConnectivityOnly{});
        check(!out&&out.diagnostics.front().code==errors[i],"first exhausted quota");
    }
    // Both neighbors of the block seam have four distinct positive
    // corner bodies. Each reaches one y and one z wall. The central
    // negative body touches all four walls (mask 15).
    r.grid.edges[0]={"0",".05",".1",".15",".2",".25",".3",".4",".5",".6"};
    const auto seam=compact(squared+"-.36");
    const auto corner=[&](v::FragmentAddress body){
        unsigned mask=0;
        seam.for_each_incident(body,[&](const auto& f,unsigned side){
            if(f.role==g::FaceRole::PhysicalExterior&&f.key.axis!=0)mask|=1u<<(2*(f.key.axis-1)+side);
        });
        return mask;
    };
    std::set<unsigned> corners;
    unsigned channels=0;
    seam.for_each_face([&](const auto& f){
        if(f.key.axis||f.key.anchor[0]!=center[0]+8)return;
        ++channels;
        check(f.role==g::FaceRole::OrdinaryChannel&&f.sides[0]&&f.sides[1],"block seam has two owners");
        const auto lhs=corner(*f.sides[0]),rhs=corner(*f.sides[1]);
        for(const auto& side:f.sides)check(seam.fragments_at(side->cell)[side->local].material.value==
             (lhs==15?"negative":"positive"),"material at a seam opening");
        check(lhs==rhs&&corners.insert(lhs).second,"block seam pairs the same physical corners");
    });
    check(channels==5&&corners==std::set<unsigned>{5,6,9,10,15},"one disk and four matching quadrants");
    r=before;
    // Extruded diagonals. A contact at a grid corner preserves the whole
    // interval. At .5 only the two z end caps gain an exterior patch.
    // At .75 six z end caps and two lateral panels gain a patch each.
    r.grid.edges={{{"0",".5","1"},{"0",".5","1"},{"0","1"}}};
    for(bool split:{false,true}){
        const auto graph=compare(definition(split?"x+y-.75":"x+y-.5"),true);
        std::array<unsigned,2> channels{};
        unsigned interfaces=0,exterior=0;
        graph.for_each_face([&](const auto& f){
            if(f.role==g::FaceRole::OrdinaryChannel){
                check(f.key.axis==0||f.key.axis==1,"a single z layer has no internal z wall");
                ++channels[f.key.axis];
            }else if(f.source)++interfaces;
            else ++exterior;
        });
        const unsigned expected=split?3:2;
        check(channels==std::array<unsigned,2>{expected,expected}&&interfaces==unsigned(split?3:1)&&
              exterior==unsigned(split?24:18),"full and subdivided edges retain their physical owners");
    }
    // The line crosses 15 internal knots per axis and cuts 31 cells.
    // Its two exterior intercepts and both z caps split exterior faces.
    {
        auto q=before;
        q.grid.first_cell={-8,7,-9};
        q.grid.edges={};
        for(int i=0;i<=16;++i)for(int a=0;a<2;++a)q.grid.edges[a].push_back(std::to_string(i));
        q.grid.edges[2]={"0","1"};
        auto in=definition("x+y-15.5").input();
        in.surfaces=input.surfaces;
        const auto line=take(v::check(std::move(in)));
        // Leave enough headroom to prepare a whole batch, including both
        // strict boxes and exact native intersections, on 64-bit hosts.
        q.budget.maximum_nodes=q.budget.maximum_records=q.budget.maximum_comparisons=
            std::numeric_limits<std::size_t>::max()/2;
        const auto snapshot=[&](const v::MaterialConnectivity& graph){
            std::vector<std::tuple<Index,std::size_t,std::string,std::vector<std::string>>> bodies;
            std::vector<std::pair<Key,unsigned>> incidences;
            for(auto i=-8;i<8;++i)for(auto j=7;j<23;++j){
                const auto at=graph.fragments_at({i,j,-9});
                for(std::size_t k=0;k<at.size();++k){
                    const auto f=at[k];
                    bodies.emplace_back(f.address.cell,f.address.local,f.material.value,tags(f.region_tags));
                    graph.for_each_incident(f.address,[&](const auto& face,unsigned side){
                        const auto address=face.sides.at(side);
                        check(address&&address->cell==f.address.cell&&address->local==k,"reverse incidence");
                        incidences.emplace_back(Key{face.key.anchor,face.key.axis,face.key.local},side);
                    });
                }
            }
            std::vector<std::pair<Key,Face>> faces;
            unsigned channels=0,eb=0,exterior=0;
            graph.for_each_face([&](const auto& f){
                faces.emplace_back(Key{f.key.anchor,f.key.axis,f.key.local},record(f));
                if(f.role==g::FaceRole::OrdinaryChannel)++channels;
                else if(f.source)++eb;
                else ++exterior;
            });
            check(bodies.size()==287&&channels==510&&eb==31&&exterior==640,"analytic diagonal counts");
            check(incidences.size()==2*(channels+eb)+exterior,"diagonal incidence count");
            return std::make_tuple(std::move(bodies),std::move(faces),std::move(incidences));
        };
        // Zero selects the original unbatched internal traversal used by
        // full snapshots. It is independent of the compact scheduler.
        {
            d::AnalysisWork setup{q.budget,{}};
            d::AnalysisScope scope(setup);
            const auto grid=take(d::shared_face_grid_with_work(q.grid,setup));
            const auto proof=d::prove_strict_section(line,{"F"},{"0","0","0"},{"16","16","1"},setup,true);
            check(proof&&proof->axis==2,"invariant z carrier");
            const auto atlas=[&](const auto& domain,std::size_t proofs,d::AnalysisWork& work,unsigned workers){
                return d::make_section_grid(*proof,domain,q.budget.maximum_records,proofs,work,workers);
            };
            d::AnalysisWork base{q.budget,{}},batch{q.budget,{}};
            const auto ref=atlas(grid,1000000,base,0);
            const auto result=atlas(grid,1000000,batch,4);
            check(d::equal_consumption(base.used,batch.used)&&ref.atlases.size()==result.atlases.size()&&
                  ref.arcs.size()==result.arcs.size()&&ref.points.size()==result.points.size(),"legacy atlas budget and size");
            for(std::size_t i=0;i<ref.atlases.size();++i){
                const auto& a=ref.atlases[i];const auto& b=result.atlases[i];
                check(a.points==b.points&&a.arcs==b.arcs&&a.walls==b.walls,"same endpoint and wall owners");
            }
            for(std::size_t i=0;i<ref.arcs.size();++i){
                const auto& a=ref.arcs[i];const auto& b=result.arcs[i];
                check(a.ends==b.ends&&a.area==b.area&&a.wall==b.wall&&a.branch==b.branch,"same directed supports");
            }
            auto bad=q.grid;
            bad.edges[1][8]="8."+std::string(130,'0');
            const auto late=take(d::shared_face_grid_with_work(bad,setup));
            for(unsigned workers:{0,1,4})for(std::size_t proofs:{0,1000000}){
                d::AnalysisWork work{q.budget,{}};
                try{
                    (void)atlas(late,proofs,work,workers);
                    check(false,"overlong original knot ignored");
                }catch(const d::Failure& e){
                    check(e.diagnostic.code==(proofs?"LINE_COEFFICIENT_BUDGET":"COMPLEX_PROOF_BUDGET"),
                          "earlier seam failure precedes a later invalid knot");
                }
            }
        }
        q.worker_count=1;
        const auto serial=take(v::build_material_topology(line,q,v::ConnectivityOnly{}));
        const auto reference=snapshot(serial);
        const auto paid=serial.statistics().work;
        for(unsigned workers:{2,4}){
            q.worker_count=workers;
            const auto graph=take(v::build_material_topology(line,q,v::ConnectivityOnly{}));
            check(snapshot(graph)==reference&&d::equal_consumption(graph.statistics().work,paid),
                  "transverse scheduling preserves addresses, sides, labels, order and cost");
        }
        // Tight budgets use the same proof without speculative retries.
        q.budget.maximum_nodes=paid.nodes;q.budget.maximum_records=paid.records;
        q.budget.maximum_comparisons=paid.comparisons;q.budget.maximum_traces=paid.line_analyses;
        const auto exact=take(v::build_material_topology(line,q,v::ConnectivityOnly{}));
        check(snapshot(exact)==reference&&d::equal_consumption(exact.statistics().work,paid),
              "exact transverse quota is sufficient");
        for(unsigned workers:{1,4})for(int i:{0,1}){
            auto shortfall=q;shortfall.worker_count=workers;
            if(i)--shortfall.budget.maximum_nodes;
            else --shortfall.budget.maximum_records;
            const auto failed=v::build_material_topology(line,shortfall,v::ConnectivityOnly{});
            check(!failed&&failed.diagnostics.front().code==errors[i],"deterministic transverse budget failure");
        }
    }
    r=before;
    r.limits.maximum_source_bindings=r.limits.maximum_pieces=r.limits.maximum_features=0;
    r.limits.maximum_signature_characters=r.limits.maximum_identity_characters=0;
    r.grid.first_cell={INT64_MIN,-8,INT64_MAX-2};
    auto block=take(v::build_material_topology(definition("2+sin(x)+y*y+z"),r,v::ConnectivityOnly{}));
    const auto& s=block.statistics();
    check(s.fragments==6&&s.cells==6&&s.template_cells==1&&!s.stored_faces&&s.derived_faces==29&&
          s.faces==29&&s.incidences==36,"one proven regular block, no exception records");
    std::size_t total=0;
    block.for_each_face([&](const auto& f){
        ++total;
        check(!f.source&&f.role!=g::FaceRole::MaterialInterface,"uniform block has no EB");
        for(const auto& side:f.sides)if(side)
            check(block.fragments_at(side->cell)[side->local].material.value=="positive","strict positive cell");
    });
    check(total==29,"all block faces visited once");
    auto long_label=definition("2+sin(x)+y*y+z").input();
    for(auto& rule:long_label.rules)rule.region.value.append(16384,'r');
    bad=r;bad.budget.maximum_records=s.work.records;
    check(!v::build_material_topology(take(v::check(long_label)),bad,v::ConnectivityOnly{}),
          "whole-block classification must prepay long region names");
    long_label.rules.back().region.value.append(2000000,'r');
    check(bool(v::build_material_topology(take(v::check(long_label)),r,v::ConnectivityOnly{})),
          "a label table uses the requested work allowance, independent of piecewise proof storage");
    auto pole=definition("1/(x-.2)");
    check(!v::build_material_topology(pole,r,v::ConnectivityOnly{}),"singularity cannot certify a uniform block");
}
} // namespace

int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("expected one test name");
    const std::string name = argv[1];
    if (name == "connectivity") {
        connectivity();
    } else if (name == "double_cap_graph") {
        double_cap_graph();
    } else if (name == "double_cap_controls") {
        double_cap_controls();
    } else if (name == "curved_rims") {
        curved_rims();
    } else if (name == "independent_section_graph") {
        independent_section_graph();
    } else if (name == "coupled_fiber_multiple_root_public") {
        coupled_fiber_multiple_root_public();
    } else if (name == "section_sweep_neighbors") {
        section_sweep_grid();
        section_sweep_grid(2);
    } else if (name == "section_sweep_grid4") {
        section_sweep_grid(4);
    } else throw std::runtime_error("unknown test: " + name);
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 19:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 00:04 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 15:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:43 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 17:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 17:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:48 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:04 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:23 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:25 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:27 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 15:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 15:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 16:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 16:25 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 16:32 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 16:35 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 16:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 16:50 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:23 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 12:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 16:13 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 17:36 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 17:47 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:40 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:48 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:12 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:36 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:57 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:35 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 02:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 02:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:34 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

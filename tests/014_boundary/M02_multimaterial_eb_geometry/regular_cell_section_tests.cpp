// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_support_detail.hpp"
#include <algoplasma/geometry/cartesian_faces.hpp>
#include <algoplasma/geometry/curve_view.hpp>
#include <algoplasma/geometry/implicit_topology.hpp>
#include <algoplasma/geometry/material_connectivity.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>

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

} // namespace

int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("expected one test name");
    const std::string name = argv[1];
    if (name == "connectivity") {
        intersecting_balls();
    } else if (name == "double_cap_graph") {
        double_cap_graph();
    } else if (name == "double_cap_controls") {
        double_cap_controls();
    } else throw std::runtime_error("unknown test: " + name);
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-12-27 15:04 +0800 | Kunpeng Zhong | edit (Codex-assisted)

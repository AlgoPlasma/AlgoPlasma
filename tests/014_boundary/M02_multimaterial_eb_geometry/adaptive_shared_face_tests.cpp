// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_shared_face.hpp"
#include "adaptive_closed_box.hpp"
#include "planar_affine_detail.hpp"
#include "adaptive_shared_curve_overlap.hpp"
#include "adaptive_curve_restrictions_detail.hpp"
#include "adaptive_mother_geometry.hpp"
#include "adaptive_shared_topology.hpp"
#include "planar_product_detail.hpp"
#include <algoplasma/geometry/curve_view.hpp>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace d=v::detail;
namespace {
std::size_t checks=0;
void check(bool condition,std::string_view message){++checks;if(!condition)throw std::runtime_error(std::string(message));}

std::string describe(const std::vector<g::Diagnostic>& diagnostics){
    std::string text;
    for(const auto& diagnostic:diagnostics)text+=diagnostic.code+" "+diagnostic.message+"\n";
    return text;
}

template<class T>T take(g::Result<T> result){
    if(!result)throw std::runtime_error(describe(result.diagnostics));
    return std::move(*result.value);
}

v::AnalysisBudget budget(){
    v::AnalysisBudget b;
    b.maximum_nodes=16777216;b.maximum_records=33554432;b.maximum_evaluations=4194304;
    b.maximum_comparisons=8388608;b.maximum_traces=32768;b.maximum_location_calls=2097152;
    b.line.maximum_refinement_steps=256;
    return b;
}

v::CheckedDefinition cylinder(bool reverse=false,int slope=0){
    v::Input input;
    const char* expression=slope<0?"(x-11/20+(y-1/2)/8)^2+(z+3/20)^2-1/16":
        slope>0?"(x-9/20-(y-1/2)/8)^2+(z+3/20)^2-1/16":"(x-9/20)^2+(z+3/20)^2-1/16";
    input.functions={{{"cylinder"},expression}};
    input.materials={{"inside"},{"outside"}};
    input.rules={{{"negative"},{reverse?"outside":"inside"},"cylinder<0"},
                 {{"positive"},{reverse?"inside":"outside"},"cylinder>0"}};
    return take(v::check(input));
}

v::ImplicitTopologyRequest request(bool high,bool abutting_only=false){
    v::ImplicitTopologyRequest out;out.version="original graph version";
    auto& faces=out.boundary.preparation.faces;
    faces.grid.id="physical grid";faces.grid.version="original grid version";
    faces.grid.first_cell={-8,6,-12+static_cast<int>(high)};
    faces.grid.edges={{{"0","1"},{"0","1"},high?std::vector<std::string>{"0.0","1"}:std::vector<std::string>{"-1","0"}}};
    if(abutting_only)faces.grid.edges[1]={"1","2"};
    faces.geometry_version="same physical geometry";faces.source={"cylinder"};faces.budget=budget();
    return out;
}

v::GridFaceKey key(){return {"physical grid","original grid version",{},2,-11,{-8,6}};}

v::ImplicitTopologyOutcome call(const v::CheckedDefinition& definition,const v::ImplicitTopologyRequest& r,bool material){
    const auto in=r.boundary.preparation.faces;
    if(!material)return take(v::build_implicit_topology(definition,r));
    v::MaterialTopologyRequest m;
    m.version=r.version;m.geometry_version=in.geometry_version;m.grid=in.grid;m.budget=in.budget;m.worker_count=in.worker_count;
    m.roi=in.roi;m.maximum_local_depth=r.maximum_local_depth;
    m.limits.maximum_cells=in.maximum_cells;m.limits.maximum_faces=r.maximum_faces;m.limits.maximum_incidences=r.maximum_incidences;
    m.limits.maximum_identity_characters=r.maximum_identity_characters;m.limits.maximum_signature_characters=r.maximum_signature_characters;
    return take(v::build_material_topology(definition,m));
}

v::ImplicitTopologySnapshot built(v::ImplicitTopologyOutcome q){
    if(!q.snapshot){
        std::string text="missing genuine local graph\n";
        for(const auto& failure:q.failures)text+=describe(failure.diagnostics);
        throw std::runtime_error(text);
    }
    return std::move(*q.snapshot);
}

v::ImplicitTopologySnapshot build(const v::CheckedDefinition& definition,const v::ImplicitTopologyRequest& r,bool material){
    return built(call(definition,r,material));
}

v::ImplicitTopologyRequest paired(std::size_t workers=1){
    auto original=request(false);auto& input=original.boundary.preparation.faces;
    input.grid.edges[2].push_back("1");input.worker_count=workers;return original;
}

void public_graph(bool material,std::size_t workers,int slope=0){
    const auto definition=cylinder(false,slope);
    const auto result=call(definition,paired(workers),material);
    const auto graph=built(result);
    check(graph.cells().size()==2&&graph.fragments().size()==4&&graph.faces().size()==19&&graph.incidences().size()==24,
        "complete real two-cell topology has four bodies, nineteen faces and twenty-four incidences");
    check(graph.cells()[0].cell.index[2]==-12&&graph.cells()[1].cell.index[2]==-11,
        "preserve both original grid-wide physical CellKeys");
    check(graph.backend()==v::ImplicitTopologyBackend::MaterialSupport&&
          (material?graph.material_build_request()&&graph.material_build_request()->grid.edges[2].size()==3:
                    graph.current_build_request()&&graph.current_build_request()->boundary.preparation.faces.grid.edges[2].size()==3),
        "the published owning request is the actual two-cell request");
    check(result.execution_report&&result.execution_report->cell_stage().total_tasks==2&&
          result.execution_report->cell_stage().requested_workers==workers&&result.execution_report->cell_stage().failed_tasks==1&&
          result.execution_report->face_stage().started_tasks==0&&
          d::equal_consumption(result.consumption,graph.consumption())&&
          d::equal_consumption(result.consumption,result.execution_report->consumption()),
        "the same work ledger preserves the actual initial task report and charged serial recovery");
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        const auto* source=d::ordered_face(face.geometry);
        const auto& owner=*source->mother()->owner;
        const auto& cover=owner.adaptive->faces.regions.cover();
        const bool low=owner.root.cell.index[2]==-12;
        const auto expected=low?(slope?57u:50u):1u;
        check(cover.leaves().size()==expected&&cover.statistics().partition_calls+1==cover.nodes().size(),
            "local cover performs only new child analyses and retains the completed or partial paid root");
        const auto& paid=d::FacesAccess::get(*result.execution_report).joined_roots[low?0:1];
        if(paid)check(d::CellAccess::get(paid->partition).context==d::CellAccess::get(*cover.nodes().front().attempt.partition).context,
            "each already started real original cell retains the same partition owner");
    }
    std::array<const v::ImplicitFaceRecord*,3> mouth{};
    const std::array<v::ExactPhysicalPoint,3> probes{{{v::Coordinates::XYZ,{"1/8","1/2","0"}},
        {v::Coordinates::XYZ,{slope<0?"11/20":"9/20","1/2","0"}},{v::Coordinates::XYZ,{"7/8","1/2","0"}}}};
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::OrdinaryChannel){
        check(face.geometry.grid_face()&&*face.geometry.grid_face()==key()&&face.direction.axis==2&&
              face.sides[0].sigma==1&&face.sides[1].sigma==-1,"canonical positive-axis geometry preserves opposite physical incidences");
        for(std::size_t i=0;i<probes.size();++i){
            const auto q=take(face.geometry.finite_support().query(probes[i],budget()));
            check(q.state==v::GeometryQueryState::Complete,"every shared face has an actual complete finite query");
            if(q.location!=v::FacePointState::Interior)continue;
            check(!mouth[i],"strict analytic probe has only one actual owner");mouth[i]=&face;
        }
    }
    check(mouth[0]&&mouth[1]&&mouth[2]&&mouth[0]->id!=mouth[2]->id&&
          mouth[0]->sides[0].fragment==mouth[2]->sides[0].fragment&&mouth[0]->sides[1].fragment==mouth[2]->sides[1].fragment,
        "the positive openings remain physically separate despite one common fragment pair");
    std::array<bool,2> rails{};
    std::array<std::optional<v::ImplicitFeatureId>,2> rail_ids;
    const std::array<const char*,2> parameters=slope<0?std::array{"0.35","0.75"}:std::array{"0.25","0.65"};
    const std::array<const char*,2> exact_parameters=slope<0?std::array{"7/20","3/4"}:std::array{"1/4","13/20"};
    const auto contains=[](const v::RationalInterval& bound,const char* exact){
        const d::Rational x(exact);
        return d::Rational(bound.lower)<=x&&x<=d::Rational(bound.upper);
    };
    for(const auto& feature:graph.features())if(feature.dimension==1){
        std::size_t eb=0,shared=0;
        for(auto id:feature.faces){
            const auto* face=take(graph.face(id));
            eb+=face->role==g::FaceRole::MaterialInterface;shared+=face->role==g::FaceRole::OrdinaryChannel;
        }
        if(eb!=2||shared!=2)continue;
        const auto view=take(feature.geometry.curve_view(budget()));
        check(view.capability()==v::CurveViewCapability::Complete,"both cells own one complete physical EB bound on the common plane");
        for(std::size_t c=0;c<view.chart_count();++c){
            const auto chart=view.chart(c);
            if(chart.parameter_axis()!=(slope?0:1))continue;
            for(std::size_t which=0;which<rails.size();++which){
                const auto q=take(chart.query(slope?parameters[which]:"0.5","1e-10",budget()));
                if(!q.position||!q.position->exact_bounds)continue;
                const auto& box=*q.position->exact_bounds;
                if(!contains(box[0],exact_parameters[which]))continue;
                check(q.position->target_reached&&contains(box[1],"1/2")&&q.position->exact[2]&&d::Rational(*q.position->exact[2])==0,
                    "curve chart lies on the actual analytic rail to the requested width");
                check(std::find(feature.faces.begin(),feature.faces.end(),mouth[which]->id)!=feature.faces.end()&&
                      std::find(feature.faces.begin(),feature.faces.end(),mouth[which+1]->id)!=feature.faces.end(),
                    "each physical rail retains the particular two adjacent openings");
                rails[which]=true;rail_ids[which]=feature.id;
            }
        }
    }
    check(rails[0]&&rails[1],"two different positive-length EB rails are retained and queried");
    if(slope){
        v::NormalQueryRequest normal;normal.budget=budget();
        for(const auto& incidence:graph.incidences())if(incidence.face==mouth[1]->id){
            const auto q=take(graph.outward_normals(incidence.id,probes[1],normal));
            check(q.state==v::GeometryQueryState::Complete&&!q.finite_normals.empty(),"a complete ordinary opening has two actual outward normals");
            for(const auto& n:q.finite_normals)check(n.normal.exact_ray&&d::Rational(n.normal.exact_ray->at(2))==incidence.sigma,
                "shared plane normals remain opposite and independent of curve parameter choice");
        }
        const std::array<std::array<const char*,2>,2> x_bounds=slope<0?
            std::array{std::array{"23/80","33/80"},std::array{"11/16","13/16"}}:
            std::array{std::array{"3/16","5/16"},std::array{"47/80","57/80"}};
        for(std::size_t which=0;which<rail_ids.size();++which){
            const auto& feature=*take(graph.feature(*rail_ids[which]));
            const auto view=take(feature.geometry.curve_view(budget()));
            check(view.chart_count()==1&&view.chart(0).parameter_axis()==0,"whole-side source provides the actual complete x chart");
            for(std::size_t i=0;i<2;++i){
                const auto end=take(view.chart(0).locate_end(i?v::ChartEnd::Upper:v::ChartEnd::Lower,"1e-10",budget()));
                check(end.position&&end.position->target_reached&&end.position->exact_bounds&&
                      contains(end.position->exact_bounds->at(0),x_bounds[which][i])&&
                      contains(end.position->exact_bounds->at(1),(slope>0)==(i!=0)?"1":"0"),
                    "the complete x chart has the exact analytic parameter interval and physical endpoints");
            }
            std::size_t surfaces=0;
            for(const auto& id:feature.faces){
                const auto& face=*take(graph.face(id));
                if(face.role!=g::FaceRole::MaterialInterface)continue;
                const v::ExactPhysicalPoint p{v::Coordinates::XYZ,{exact_parameters[which],"1/2","0"}};
                const auto q=take(graph.reference_normals(id,p,normal));
                check(q.state==v::GeometryQueryState::Complete&&!q.finite_normals.empty(),"each EB donor preserves a true original normal on the rail");
                const auto x=which?4:-4;
                for(const auto& n:q.finite_normals){
                    check(n.normal.exact_ray.has_value(),"the original inclined cylinder has a certified exact gradient ray");
                    const auto& ray=*n.normal.exact_ray;
                    const d::Rational z(ray[2]);
                    check(z>0&&3*d::Rational(ray[0])==x*z&&24*d::Rational(ray[1])==-slope*x*z,
                        "physical inclined-cylinder gradient retains both the tilted derivative and the original enclosing direction");
                }
                ++surfaces;
            }
            check(surfaces==2,"both original three-dimensional EB faces are attached to the one shared rail");
        }
    }
    std::size_t transported_rails=0;
    for(const auto& edge:graph.edge_uses()){
        const auto& actual=*take(graph.feature(edge.feature));
        check(edge.finite_occurrence.has_value(),"real curve occurrence is owned in the public graph");
        const auto finite=edge.finite_occurrence->feature();
        const auto& raw=std::get<d::OrderedFeatureRef>(d::ImplicitTopologyAccess::get(actual.geometry).support);
        const auto canonical=d::FiniteAccess::feature(std::make_shared<const d::OrderedFeatureRef>(raw));
        check(finite&&finite->same_owner(canonical)&&finite->key()==actual.geometry.key(),
            "every occurrence resolves the one formal finite curve owner and key");
        if(slope&&(actual.id==rail_ids[0]||actual.id==rail_ids[1])){
            const auto* face=take(graph.face(edge.face));
            const auto& source=*d::ordered_face(face->geometry)->mother()->owner;
            if(face->role==g::FaceRole::MaterialInterface&&source.root.cell.index[2]==-12){
                const auto& original=d::mother_occurrence(*edge.finite_occurrence);
                const auto* mapped=d::mother_feature_transport(source,original.feature);
                check(mapped&&mapped->direction==slope&&edge.finite_occurrence->parameter_direction()==original.parameter_direction*slope,
                    "each true lower EB source occurrence uses the certified signed parameter transport");
                const auto& low=source.adaptive->skeleton.curves[original.feature-source.adaptive->skeleton.points.size()];
                const auto& high=d::adaptive_mother_curve(mapped->target);
                check(low.charts.size()>1&&low.charts.front().axis==1&&high.charts.size()==1&&high.charts[0].axis==0,
                    "actual multiple y charts map to the one x chart through their finite support");
                ++transported_rails;
            }
        }
    }
    if(slope)check(transported_rails==2,"both finite rails reach the formal graph with their original signed transport");
    for(const auto& point:graph.point_uses()){
        const auto& actual=*take(graph.feature(point.feature));
        check(point.finite_occurrence.has_value(),"real point occurrence is owned in the public graph");
        const auto finite=point.finite_occurrence->feature();
        const auto& raw=std::get<d::OrderedFeatureRef>(d::ImplicitTopologyAccess::get(actual.geometry).support);
        const auto canonical=d::FiniteAccess::feature(std::make_shared<const d::OrderedFeatureRef>(raw));
        check(finite&&finite->same_owner(canonical)&&finite->key()==actual.geometry.key(),
            "each edge endpoint sector has the same finite point owner as its formal vertex");
        for(std::size_t i=0;i<point.branches.size();++i){
            const auto& branch=point.branches[i];
            const auto& edge=*take(graph.edge_use(branch.use));
            const auto coordinate=edge.finite_occurrence->parameter_direction();
            const auto& curve=*take(graph.feature(edge.feature));
            const auto end=static_cast<std::size_t>(coordinate&&((*coordinate>0)==(i==0)));
            check(coordinate&&branch.end_occurrence==end&&curve.boundary_features.at(end)==point.feature,
                "public curve direction transports the correct oriented endpoint to every original sector");
        }
    }
}

v::AlgebraicPointSupport exact_point(int u,int w){
    return {{{{0,1,"1"},{0,0,std::to_string(-w)}}},{{std::to_string(-u),"1"},std::to_string(u),std::to_string(u)},0};
}

void finite_arc_transport(){
    using d::AdaptiveSharedArcChart;
    d::AnalysisWork work{budget(),{}};d::AnalysisScope scope(work);d::JointMetrics metrics;
    d::AlgebraicJointWorkspace kernel(work,d::JointLimits{});
    const auto p=exact_point;
    const auto match=[&](const AdaptiveSharedArcChart& a,const AdaptiveSharedArcChart& b){
        return d::overlap_adaptive_shared_arcs(a,b,kernel,metrics);
    };
    const auto check_interval=[&](const std::array<v::AlgebraicRootAddress,2>& range,const char* lower,const char* upper){
        using namespace d::adaptive_curve_internal;
        check(order_roots(range[0],rational_root(lower),kernel,metrics)==0&&order_roots(range[1],rational_root(upper),kernel,metrics)==0,
            "each delivered finite range equals its independent exact parameter limits");
    };
    const d::JointArcSupport rising{{{{1,0,"2"},{0,1,"-1"},{0,0,"1"}}},{p(0,1),p(4,9)},false,0,{0,0}};
    const d::JointArcSupport rising_y{{{{1,0,"-1"},{0,1,"2"},{0,0,"1"}}},{p(1,0),p(9,4)},false,0,{0,0}};
    const auto part=match({rising,{0,1},{p(1,3),p(3,7)}},{rising_y,{1,0},{p(5,2),p(9,4)}});
    check(part.size()==1&&part[0].parameter_direction==1,"proper finite overlap keeps the rising algebraic branch");
    check_interval(part[0].ranges[0],"2","3");check_interval(part[0].ranges[1],"5","7");
    check(match({rising,{0,1},{p(0,1),p(1,3)}},{rising_y,{1,0},{p(5,2),p(7,3)}}).empty(),
        "equal original carriers with disjoint actual trim domains give no overlap");
    check(match({rising,{0,1},{p(0,1),p(1,3)}},{rising_y,{1,0},{p(3,1),p(5,2)}}).empty(),
        "a single real common finite endpoint does not give positive-length coverage");
    const d::JointArcSupport falling{{{{1,0,"2"},{0,1,"1"},{0,0,"-9"}}},{p(0,9),p(4,1)},false,0,{0,0}};
    const d::JointArcSupport falling_y{{{{1,0,"1"},{0,1,"2"},{0,0,"-9"}}},{p(1,4),p(9,0)},false,0,{0,0}};
    const auto reversed=match({falling,{0,1},{p(2,5),p(4,1)}},{falling_y,{1,0},{p(3,3),p(7,1)}});
    check(reversed.size()==1&&reversed[0].parameter_direction==-1,"a decreasing actual parameter map reverses the two finite ranges");
    check_interval(reversed[0].ranges[0],"2","3");check_interval(reversed[0].ranges[1],"3","5");
    const d::JointArcSupport parabola{{{{0,1,"1"},{2,0,"-1"}}},{p(-1,1),p(1,1)},false,0,{0,0}};
    const d::JointArcSupport parabola_left{{{{0,2,"1"},{1,0,"-1"}}},{p(0,0),p(1,-1)},false,0,{0,0}};
    const auto folded=match({parabola_left,{1,0},parabola_left.endpoints},{parabola,{0,1},parabola.endpoints});
    check(folded.size()==1&&folded[0].parameter_direction==-1,"true parabola fold is split at its exact original interior point before intersection");
    check_interval(folded[0].ranges[0],"0","1");check_interval(folded[0].ranges[1],"-1","0");
    // One parabola versus its two inverse charts. The turn separates
    // parameter intervals, but is not a gap in the physical support.
    const d::JointArcSupport parabola_right{parabola_left.carrier,{p(0,0),p(1,1)},false,1,{0,1}};
    const auto right=match({parabola_right,{1,0},parabola_right.endpoints},{parabola,{0,1},parabola.endpoints});
    check(right.size()==1&&right[0].parameter_direction==1,"the second inverse branch covers the other half");
    check_interval(right[0].ranges[0],"0","1");check_interval(right[0].ranges[1],"0","1");
    const d::JointArcSupport chord{{{{0,1,"1"},{0,0,"-1"}}},parabola.endpoints,false,0,{0,0}};
    const d::JointArcSupport perturbed{{{{2,0,"1000000000000000000000001"},
        {0,1,"-1000000000000000000000000"},{0,0,"-1"}}},parabola.endpoints,false,0,{0,0}};
    for(const auto* other:{&chord,&perturbed})
        check(match({parabola,{0,1},parabola.endpoints},{*other,{0,1},other->endpoints}).empty(),
            "two exact common endpoints cannot authorize replacing the original arc");
    const v::AlgebraicPolynomial circle{{{2,0,"1"},{0,2,"1"},{0,0,"-1"}}};
    const d::JointArcSupport upper{circle,{p(-1,0),p(1,0)},false,1,{0,0}},lower{circle,{p(-1,0),p(1,0)},false,0,{0,0}};
    check(match({upper,{0,1},upper.endpoints},{lower,{0,1},lower.endpoints}).empty(),
        "actual opposite circle branches sharing both true endpoints remain distinct");
    const auto rational_point=[&](const char* u,const char* w){
        using namespace d::adaptive_curve_internal;
        return encode_point({rational_root(u),rational_root(w)},work);
    };
    const v::AlgebraicPolynomial x_square{{{0,2,"1"},{1,0,"-1"}}};
    const d::JointArcSupport positive_y{x_square,{rational_point("1/16","1/4"),rational_point("1/4","1/2")},false,1,{1,1}};
    const d::JointArcSupport negative_y{parabola.carrier,{rational_point("-1/2","1/4"),rational_point("-1/4","1/16")},false,0,{0,0}};
    check(match({positive_y,{0,1},positive_y.endpoints},{negative_y,{1,0},negative_y.endpoints}).empty(),
        "opposite actual branches of x=y squared share the full x parameter interval without sharing an arc");
    try{
        (void)match({rising,{0,1},{p(0,1),p(5,11)}},{rising_y,{1,0},rising_y.endpoints});
        check(false,"a chart endpoint outside the genuine finite carrier must stop");
    }catch(const d::Failure& e){check(e.diagnostic.code=="ADAPTIVE_SHARED_CURVE_TRIM","finite binding failure preserves the actual trim cause");}

    auto limited=budget();limited.maximum_comparisons=0;
    d::AnalysisWork stopped{limited,{}};d::AnalysisScope limited_scope(stopped);d::JointMetrics limited_metrics;
    d::AlgebraicJointWorkspace limited_kernel(stopped,d::JointLimits{});
    try{
        (void)d::overlap_adaptive_shared_arcs({rising,{0,1},rising.endpoints},{rising_y,{1,0},rising_y.endpoints},limited_kernel,limited_metrics);
        check(false,"real cross-axis operations must stop on caller comparison exhaustion");
    }catch(const d::Failure& e){check(e.diagnostic.code=="ANALYSIS_COMPARISON_BUDGET"&&stopped.failure&&
          stopped.failure->code==e.diagnostic.code,"the first caller budget failure survives chart adaptation");}
}

bool code(const v::ImplicitTopologyOutcome& result,std::string_view expected){
    return !result.snapshot&&!result.failures.empty()&&std::any_of(result.failures.front().diagnostics.begin(),
        result.failures.front().diagnostics.end(),[&](const auto& e){return e.code==expected;});
}

void public_limits(){
    const auto definition=cylinder();
    auto exact=paired();
    exact.boundary.preparation.faces.maximum_faces=11;
    exact.boundary.preparation.maximum_edges=20;
    exact.boundary.preparation.maximum_analyses=20;
    exact.maximum_faces=19;exact.maximum_incidences=24;
    const auto pass=call(definition,exact,false);
    const auto graph=built(pass);
    check(pass.consumption.cache_hits>=4,"twenty distinct physical edge analyses include four genuine reused scalar owners");
    auto low=exact;low.boundary.preparation.maximum_edges=19;
    check(code(call(definition,low,false),"BOUNDARY_EDGE_BUDGET"),"nineteen canonical physical edges cannot describe two complete boxes");
    low=exact;low.boundary.preparation.maximum_edges=0;
    check(code(call(definition,low,false),"BOUNDARY_EDGE_BUDGET"),"zero physical edge quota cannot publish");
    low=exact;low.boundary.preparation.maximum_analyses=19;
    const auto scalar=call(definition,low,false);
    check(code(scalar,"BOUNDARY_ANALYSIS_BUDGET")&&scalar.failures.front().cell&&scalar.failures.front().cell->index[2]==-11&&
          code(scalar,"ADAPTIVE_LOCAL_ADDRESS"),"the twentieth different scalar analysis stops at its actual high cell and edge");
    low=exact;low.boundary.preparation.maximum_analyses=0;
    check(code(call(definition,low,false),"BOUNDARY_ANALYSIS_BUDGET"),"zero scalar analysis quota retains the first physical edge stop");
    low=exact;low.boundary.preparation.maximum_identity_characters=0;
    check(code(call(definition,low,false),"BOUNDARY_IDENTITY_BUDGET"),"a zero original definition cap takes effect independently of formal identity");
    low=exact;low.maximum_identity_characters=4194305;
    low.boundary.preparation.maximum_identity_characters=graph.faces().front().geometry.definition_key().size();
    check(build(definition,low,false).signature()==graph.signature(),"the exact original definition cap is independent of the formal identity ceiling");
    low=exact;low.boundary.preparation.maximum_address_characters=1;
    check(code(call(definition,low,false),"BOUNDARY_IDENTITY_BUDGET"),"physical scalar keys use their bounded original address encoding");
    low=exact;low.boundary.preparation.maximum_coordinate_bits=1;
    low.boundary.preparation.faces.grid.edges[1]={"0.125","1.125"};
    check(code(call(definition,low,false),"LINE_COEFFICIENT_BUDGET"),"physical exact fractional coordinates use the configured original bit cap");
    for(bool material:{false,true}){
        low=exact;--low.maximum_faces;
        check(code(call(definition,low,material),"TOPOLOGY_FACE_BUDGET"),"formal face capacity applies after the true physical face matching");
        low=exact;--low.maximum_incidences;
        check(code(call(definition,low,material),"TOPOLOGY_INCIDENCE_BUDGET"),"actual two-cell incidence capacity is respected");
        low=exact;low.maximum_local_depth=0;
        check(code(call(definition,low,material),"CELL_MONOTONICITY"),"depth zero preserves the original proof stop without adaptive publication");
        low=exact;low.maximum_local_depth=1;
        const auto stopped=call(definition,low,material);
        check(code(stopped,"CELL_MONOTONICITY")&&code(stopped,"ADAPTIVE_LOCAL_ADDRESS")&&
              stopped.failures.front().cell&&stopped.failures.front().cell->index[2]==-12,
            "a real exhausted child depth names the original lower physical cell and child box");
    }
}

void domain_and_ordinary(){
    auto raw=cylinder().input();
    raw.functions.front().expression="(x*x-x+3/10+z*z+3*z/10+1/40)/(z-1/2)^2";
    const auto pole=take(v::check(raw));
    for(bool material:{false,true})for(std::size_t workers:{1u,2u}){
        auto r=paired(workers);r.boundary.preparation.faces.grid.edges[1]={".125","1.125"};
        const auto stopped=call(pole,r,material);
        check(code(stopped,"CELL_ORIGINAL_DOMAIN")&&stopped.failures.front().cell&&stopped.failures.front().cell->index[2]==-11,
            "the original upper cell pole is preserved with one worker or two and cannot turn into a generic partial stop");
        check(stopped.execution_report&&std::any_of(stopped.execution_report->failures().begin(),stopped.execution_report->failures().end(),
            [](const auto& observed){
                return observed.cell&&observed.cell->index[2]==-11&&std::any_of(observed.diagnostics.begin(),observed.diagnostics.end(),
                    [](const auto& cause){return cause.code=="CELL_ORIGINAL_DOMAIN";});
            }),"actual high-cell attempts remain in the owning report for either physical worker schedule");
    }
    raw.functions.front().expression="x+(y-1/2)^2/4+z/8-1/2";
    const auto ordinary=take(v::check(raw));
    for(bool material:{false,true}){
        auto r=paired();r.maximum_local_depth=0;
        const auto first=build(ordinary,r,material);
        r.maximum_local_depth=8;
        const auto second=build(ordinary,r,material);
        check(first.identity_key()==second.identity_key()&&first.signature()==second.signature(),
            "an original ordinary two-cell curved graph retains identity at both configured depths");
    }
}

}

int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("expected one test name");
    const std::string name = argv[1];
    if (name == "public") {
        finite_arc_transport();
        public_graph(false,1);
        public_graph(true,2);
    } else if (name == "limits") {
        public_limits();
        domain_and_ordinary();
    } else throw std::runtime_error("unknown test: " + name);
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 10:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:18 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:25 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:13 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:27 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 15:05 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 17:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:12 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:33 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)

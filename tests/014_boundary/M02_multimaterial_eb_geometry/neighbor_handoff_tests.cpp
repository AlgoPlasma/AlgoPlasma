// SPDX-License-Identifier: GPL-3.0-only
// Observations and controls start from real public requests and factory handles.
#include <algoplasma/geometry/implicit_topology.hpp>
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <numeric>
#include <optional>
#include <cstdlib>
#include "boundary_handoff_detail.hpp"
#include "boundary_planned_detail.hpp"

namespace g = algoplasma::geometry;
namespace v = g::implicit;
namespace d=v::detail;
using J = nlohmann::json;
J diagnostics(const std::vector<g::Diagnostic>& ds) {
    J out=J::array();
    for(const auto& d:ds) out.push_back({{"code",d.code},{"message",d.message},{"location",d.location}});
    return out;
}
J used(const v::AnalysisConsumption& x) {
    return {{"nodes",x.nodes},{"evaluations",x.evaluations},{"records",x.records},
        {"traces",x.line_analyses},{"comparisons",x.comparisons},{"locations",x.location_calls},
        {"refinements",x.refinement_steps},{"cache",x.cache_hits}};
}
v::AnalysisBudget budget(const J& j) {
    v::AnalysisBudget b;
    b.maximum_nodes=j.at("nodes");b.maximum_evaluations=j.at("evaluations");
    b.maximum_records=j.at("records");b.maximum_traces=j.at("traces");
    b.maximum_comparisons=j.at("comparisons");b.maximum_location_calls=j.at("locations");
    b.line.maximum_refinement_steps=j.at("per_root_refinements");return b;
}
v::CheckedDefinition definition(const std::string& f) {
    v::Input input;input.functions={{{"f"},f}};input.materials={{"negative"},{"positive"}};
    input.rules={{{"negative_rule"},{"negative"},"f<0"},{{"positive_rule"},{"positive"},"f>0"}};
    auto checked=v::check(input);
    if(!checked) throw std::runtime_error(diagnostics(checked.diagnostics).dump());
    return std::move(*checked.value);
}

void require(bool value,const std::string& message){if(!value)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> result){
    if(!result)throw std::runtime_error(diagnostics(result.diagnostics).dump());
    return std::move(*result.value);
}
J key(const v::GridFaceKey& face){return {{"axis",face.axis},{"fixed_index",face.fixed_index},{"tangent_index",face.tangent_index},{"grid",face.grid},{"version",face.version}};}
J polynomial(const v::AlgebraicPolynomial& p){J result=J::array();for(const auto& t:p.terms)result.push_back({{"u",t.u},{"v",t.v},{"coefficient",t.coefficient}});return result;}
J coordinate(const v::BoundaryCoordinate& c){
    if(c.rational())return {{"kind","rational"},{"value",*c.rational()}};
    if(c.root()){const auto& root=*c.root();return {{"kind","root"},{"ordinal",root.ordinal()},{"axis",root.analysis().binding().axis},{"fixed",root.analysis().binding().fixed},{"lower",root.analysis().binding().lower},{"upper",root.analysis().binding().upper}};}
    const auto& view=*c.joint();const auto actual=d::joint_geometry(view.point);
    const auto& point=*actual.point;const auto& chart=*actual.chart;
    return {{"kind","joint"},{"axis",view.physical_axis},{"chart",{{"axis",chart.normal_axis},{"axes",chart.axes},{"fixed",chart.fixed}}},
        {"carrier",polynomial(point.carrier)},{"x",{{"polynomial",point.x.polynomial},{"lower",point.x.lower},{"upper",point.x.upper}}},{"fiber_ordinal",point.fiber_ordinal}};
}
J coordinates(const std::array<v::BoundaryCoordinate,3>& values){J out=J::array();for(const auto& c:values)out.push_back(coordinate(c));return out;}
J proofs(const std::array<v::CoordinateProof,3>& values){J out=J::array();for(const auto& proof:values)out.push_back({{"first",coordinate(proof.first)},{"second",coordinate(proof.second)},{"order",int(proof.order)},{"kind",int(proof.kind)}});return out;}
J occurrence(const d::RefinementUseOccurrence& p){return {{"input",p.input},{"original",p.original},{"ancestor",p.ancestor},{"walk",p.walk},{"use",p.use},{"direction",p.direction},{"isolated",p.isolated}};}
J evidence(const v::BoundaryComplex& complex){
    const auto& data=d::ComplexAccess::get(complex);J out={{"arcs",J::array()},{"boundary_points",J::array()},{"published",J::array()}};
    const auto& plan=data.input->planned->plan;
    for(const auto& face:plan.scope().faces())if(face.stars)for(const auto& point:face.stars->points())if(point.handoff){
        const auto& certificate=point.handoff->get();J branches=J::array();
        for(const auto& branch:certificate.branches){J row={{"atom",branch.end.atom},{"end",branch.end.end},{"target",branch.target},{"ports",branch.ports},{"side_binding",branch.side_binding?J(*branch.side_binding):J(nullptr)},{"occurrences",J::array()}};
            for(const auto& use:branch.occurrences)row["occurrences"].push_back({{"input",use.input},{"kind",int(use.kind)},{"entity",use.entity},{"ancestor",use.ancestor?J(*use.ancestor):J(nullptr)},{"walk",use.walk?J(*use.walk):J(nullptr)},{"use",use.use?J(*use.use):J(nullptr)}});
            if(branch.neighbor)row["neighbor"]={{"atom",branch.neighbor->arc.get().atom.id().value},{"own_face",key(branch.neighbor->arc.get().face)},{"end",branch.neighbor->end},{"point_to_neighbor",proofs(branch.neighbor->point_to_neighbor)}};
            branches.push_back(std::move(row));}
        J original_ends=J::array();for(const auto& original:certificate.ledger.points().at(certificate.point_class).ends)
            original_ends.push_back({{"input",original.input},{"atom",original.atom},{"end",original.end}});
        out["boundary_points"].push_back({{"original_ends",original_ends},{"face",key(face.key)},{"point",point.point_index},{"point_class",certificate.point_class},{"semantic_stop",certificate.semantic_stop},{"target_ports",certificate.target_ports},{"coordinates",proofs(certificate.coordinates)},{"branches",branches},{"isolated_count",certificate.isolated.size()}});
    }
    for(const auto& publication:data.planned_relations->neighbor_publications){
        const auto& source=publication->arc.get();const auto& ref=source.geometry.refinement();const auto& original=ref.sources()[source.source];
        J row={{"atom",source.atom.id().value},{"source",source.source},{"own_face",key(source.face)},{"domain",J::array({coordinate(source.domain[0]),coordinate(source.domain[1])})},{"occurrences",J::array()},{"pieces",J::array()},{"ends",J::array()}};
        for(auto index:source.occurrences)row["occurrences"].push_back({{"index",index},{"address",occurrence(original.occurrences()[index])}});
        for(const auto& address:source.pieces){const auto& backing=ref.micros()[address.micro].backings()[address.backing];row["pieces"].push_back({{"micro",address.micro},{"backing",address.backing},{"direction",backing.parameter_direction},{"domain",J::array({coordinate(backing.fragment.original_domain()[0]),coordinate(backing.fragment.original_domain()[1])})},{"proof",int(backing.fragment.proof_kind())}});}
        for(std::size_t end=0;end<2;++end)row["ends"].push_back({{"end",end},{"point",source.ends[end].point},{"ports",source.ends[end].ports},{"source_to_point",proofs(source.ends[end].source_to_point)}});
        row["atom_face"]=source.atom.face().id().value;
        row["atom_endpoints"]=J::array({coordinates(source.atom.endpoints()->at(0).coordinates()),coordinates(source.atom.endpoints()->at(1).coordinates())});
        row["original_occurrences"]=J::array();
        for(const auto& raw:original.occurrences())row["original_occurrences"].push_back(occurrence(raw));
        row["original_pieces"]=J::array();
        for(std::size_t m=0;m<ref.micros().size();++m)for(std::size_t k=0;k<ref.micros()[m].backings().size();++k){
            const auto& backing=ref.micros()[m].backings()[k];if(backing.source_ordinal==source.source)
                row["original_pieces"].push_back({{"micro",m},{"backing",k},{"source",backing.source_ordinal},{"direction",backing.parameter_direction},{"domain",J::array({coordinate(backing.fragment.original_domain()[0]),coordinate(backing.fragment.original_domain()[1])})}});
        }
        for(std::size_t end=0;end<2;++end){
            auto& record=row["ends"][end];record["actual_ports"]=J::array();
            const auto& transport=source.ends[end].transport;
            for(std::size_t index=0;index<transport.ports().size();++index){const auto& port=transport.ports()[index];
                record["actual_ports"].push_back({{"index",index},{"source",port.source},{"germ",port.germ},{"occurrence",port.occurrence},{"raw_fan",port.raw_fan},{"raw_branch",port.raw_branch},{"raw_occurrence",port.raw_occurrence},{"raw_sector",port.raw_sector},{"fan",port.fan},{"w",port.w},{"p",port.p},{"g",port.g},{"outgoing",port.outgoing},{"auxiliary",port.auxiliary}});
            }
        }
        out["arcs"].push_back(std::move(row));
        J actual={{"atom",source.atom.id().value},{"consumers",J::array()},{"pieces",J::array()},{"ends",J::array()}};
        for(const auto& consumer:publication->consumers)actual["consumers"].push_back({{"face",key(consumer.face)},{"point",consumer.point},{"end",consumer.end}});
        for(const auto& piece:publication->pieces){J uses=J::array();for(const auto& use:piece.uses){
            const auto& claim=plan.curves().at(use.plan_curve).use_proof().claims.at(use.claim);
            J restrictions=J::array();for(const auto& r:use.use.pieces)restrictions.push_back(r.id().value);
            J ports=J::array();for(const auto& port:claim.ports)ports.push_back({{"face",port.face},{"point",port.point},{"port",port.port}});
            uses.push_back({{"occurrence",use.occurrence},{"plan_curve",use.plan_curve},{"visit",use.visit},{"claim",use.claim},{"public_use",use.use.id.value},{"face",use.use.face.id().value},{"curve",use.use.curve.id().value},{"direction",use.use.parameter_direction},{"restrictions",restrictions},
                {"actual_claim",{{"visit_direction",plan.curves().at(use.plan_curve).visits().at(claim.visit).direction},{"face_key",key(plan.scope().faces().at(plan.curves().at(use.plan_curve).visits().at(claim.visit).face).key)},{"visit",claim.visit},{"backing",claim.backing},{"source",claim.source},{"coverage_piece",claim.coverage_piece},{"occurrence",claim.occurrence},{"w",claim.w},{"p",claim.p},{"directed",claim.directed},{"ports",ports}}}});
        }
            actual["pieces"].push_back({{"micro",piece.source.micro},{"backing",piece.source.backing},{"chart_backing",piece.chart_backing},{"curve",piece.restriction.curve().id().value},{"chart",piece.restriction.chart_index()},{"restriction",piece.restriction.id().value},{"direction",piece.restriction.parameter_direction()},{"domain",J::array({coordinate(piece.restriction.original_domain()[0]),coordinate(piece.restriction.original_domain()[1])})},{"uses",uses}});}
        for(const auto& end:publication->ends)actual["ends"].push_back({{"source_end",end.source_end},{"curve_end",end.curve_end},{"chart_end",int(end.chart_end)},{"curve",end.restriction.curve().id().value},{"chart",end.restriction.chart_index()},{"vertex",end.vertex.id().value},{"point_to_vertex",proofs(end.point_to_vertex)}});
        out["published"].push_back(std::move(actual));
    }
    return out;
}
v::ImplicitTopologyRequest request(const J& fixed,const std::string& scene,int axis,int workers=1){
    v::ImplicitTopologyRequest r;r.version="neighbor-handoff-topology-v1";
    auto& f=r.boundary.preparation.faces;f.source={"f"};f.geometry_version="neighbor-handoff-v1";
    f.grid.id="neighbor-handoff-grid";f.grid.version="r01";
    const auto canonical=fixed.at("scenes").at(scene).at("edges").get<std::array<std::vector<std::string>,3>>();
    std::array<int,2> projection{};for(int a=0,i=0;a<3;++a)if(a!=axis)projection[i++]=a;
    f.grid.edges[axis]=canonical[2];f.grid.edges[projection[0]]=canonical[0];f.grid.edges[projection[1]]=canonical[1];
    f.preferred_cell_axis=axis;f.worker_count=workers;f.budget=budget(fixed.at("budget"));
    f.budget.maximum_nodes=fixed.at("scenes").at(scene).value("maximum_nodes",f.budget.maximum_nodes);return r;
}
std::string expression(int axis,int sign){std::array<std::string,3> names{"x","y","z"};std::string f=names[axis];for(int a=0;a<3;++a)if(a!=axis)f+="+"+names[a]+"*"+names[a];return sign>0?f:"-("+f+")";}
J run_scene(const J& fixed,const std::string& scene,int axis=2,int sign=1,int workers=1){
    auto r=request(fixed,scene,axis,workers);auto def=definition(expression(axis,sign));
    auto result=v::build_implicit_topology(def,r);J out={{"scene",scene},{"normal_axis",axis},{"sign",sign},{"expression",expression(axis,sign)},{"edges",r.boundary.preparation.faces.grid.edges},{"budget",fixed.at("budget")},{"result",bool(result)},{"diagnostics",diagnostics(result.diagnostics)}};
    auto outcome=take(std::move(result));out["budget"]["nodes"]=r.boundary.preparation.faces.budget.maximum_nodes;out["used"]=used(outcome.consumption);out["complete"]=bool(outcome.snapshot);out["failures"]=J::array();
    for(const auto& failure:outcome.failures)out["failures"].push_back({{"stage",failure.stage},{"diagnostics",diagnostics(failure.diagnostics)}});
    if(outcome.boundary_failure)for(const auto& failure:outcome.boundary_failure->failures)out["failures"].push_back({{"stage",failure.stage},{"diagnostics",diagnostics(failure.diagnostics)}});
    if(!outcome.snapshot)return out;
    const auto& graph=*outcome.snapshot;const auto& expected=fixed.at("scenes").at(scene);
    out["counts"]={{"fragments",graph.fragments().size()},{"faces",graph.faces().size()},{"incidences",graph.incidences().size()}};
    require(graph.fragments().size()==expected.at("fragments")&&graph.faces().size()==expected.at("faces")&&graph.incidences().size()==expected.at("incidences"),"independent scene fragment/face/incidence counts");
    out["cells"]=J::array();for(const auto& cell:graph.cells())out["cells"].push_back({{"id",cell.id.ordinal()},{"index",cell.cell.index}});
    out["fragments"]=J::array();for(const auto& fragment:graph.fragments())out["fragments"].push_back({{"id",fragment.id.ordinal()},{"cell",fragment.cell.ordinal()},{"material",fragment.material.value},{"faces",J::array()}});
    out["faces"]=J::array();std::size_t outer=0,channels=0,roots=0;
    for(const auto& face:graph.faces()){
        J row={{"id",face.id.ordinal()},{"geometry",face.geometry.id().value},{"role",int(face.role)},{"sides",J::array()}};
        std::size_t sides=0;for(const auto& side:face.sides){row["sides"].push_back({{"kind",int(side.kind)},{"fragment",side.fragment?J(side.fragment->ordinal()):J(nullptr)},{"sigma",side.sigma}});if(side.fragment){++sides;out["fragments"][side.fragment->ordinal()]["faces"].push_back(face.id.ordinal());}}
        if(face.geometry.cell_root())++roots;
        else if(const auto* patch=face.geometry.grid_patch()){row["axis"]=patch->chart().normal_axis;row["fixed"]=patch->chart().fixed;row["sign"]=int(patch->sign());if(sides==2)++channels;else ++outer;}
        out["faces"].push_back(std::move(row));
    }
    require(outer==expected.at("outer_patches")&&channels==expected.at("ordinary_channels")&&roots==expected.at("root_faces"),"actual outer/shared/root partition");
    for(const auto& material:{"negative","positive"}){v::MaterialComponentsRequest q;q.material={material};q.budget=r.boundary.preparation.faces.budget;auto value=take(graph.material_components(q));require(value.result&&value.result->components.size()==1,"one whole-input component per actual strict material");}
    if(scene=="Q8"){
        out["origin_closures"]=J::array();
        for(const auto& fragment:graph.fragments()){
            auto q=take(fragment.volume.query({v::Coordinates::XYZ,{"0","0","0"}},r.boundary.preparation.faces.budget));
            out["origin_closures"].push_back({{"fragment",fragment.id.ordinal()},{"state",int(q.state)},{"used",used(q.consumption)}});
            require(q.state==v::FragmentPointState::Boundary,"origin belongs to all twelve actual local closures without becoming a strict channel");
        }
        require(out["origin_closures"].size()==12,"all original local fragments retain the shared0D closure");
    }
    out["evidence"]=evidence(*graph.boundary_complex());
    require(!out["evidence"]["published"].empty(),"neighbor proof is exercised by this actual case");
    return out;
}

struct Fixture {
    d::AnalysisWork work;d::ComplexData data;
    std::unique_ptr<d::ComplexBuilder> builder;
    std::unique_ptr<d::RefinementExecution> execution;
    std::unique_ptr<d::HandoffBuildContext> context;
    Fixture(const v::BoundaryPreparation& prep,const v::BoundaryComplexRequest& r):work{r.preparation.faces.budget,{}}{
        d::AnalysisScope scope(work);auto geometry=d::comparison_geometry(prep,work);
        data.input=std::make_shared<const d::ComplexInput>(d::ComplexInput{r,prep,std::move(geometry),{}});
        builder=std::make_unique<d::ComplexBuilder>(data,work);
        execution=std::make_unique<d::RefinementExecution>(work,d::planned_capacities());
        context=std::make_unique<d::HandoffBuildContext>(*builder,*execution);
        d::register_point_classes(*builder);d::collect_canonical_arcs(*builder);context->collect();
    }
};

J capacity_controls(const J& fixed){
    J output={{"complete",true},{"cases",J::array()}};
    for(const std::string scene:{"S8","Q8"}){
        auto r=request(fixed,scene,2);
        auto& limit=r.boundary.preparation.faces.budget.maximum_nodes;
        const auto positive_limit=limit;
        limit=fixed.at("resource_controls").at(scene).get<std::size_t>();
        require(limit==1048576,"both original 1M requests remain in this control");
        const auto def=definition(expression(2,1));
        auto outcome=take(v::build_implicit_topology(def,r));
        if(scene=="Q8"){
            // Faster carrier matching now finishes Q8 inside 1M. Compare the
            // complete result with the independent 4M run and exact limit.
            const auto nodes=outcome.consumption.nodes;
            require(outcome.snapshot&&!outcome.boundary_failure&&outcome.failures.empty()&&
                    nodes>0&&nodes<=limit&&positive_limit==4194304,"Q8 completes within the original request");
            const auto& graph=*outcome.snapshot;
            const auto& expected=fixed.at("scenes").at(scene);
            require(graph.fragments().size()==expected.at("fragments")&&graph.faces().size()==expected.at("faces")&&
                    graph.incidences().size()==expected.at("incidences"),"Q8 has the analytic body, face and incidence counts");
            for(auto cap:{positive_limit,nodes}){
                limit=cap;
                const auto comparison=take(v::build_implicit_topology(def,r));
                require(comparison.snapshot&&!comparison.boundary_failure&&comparison.failures.empty()&&
                        comparison.consumption.nodes==nodes&&comparison.consumption.nodes<=cap&&
                        comparison.snapshot->identity_key()==graph.identity_key()&&
                        comparison.snapshot->signature()==graph.signature(),
                        "1M, 4M and exact-budget Q8 builds must publish the same complete topology");
            }
            output["q8_complete_used"]=used(outcome.consumption);
            // The very last charge belongs to publication. Use a separate
            // earlier cutoff to keep the original closure failure covered.
            const auto stop_after_boundary=[&](std::size_t cap,const char* stage,const char* key){
                limit=cap;
                const auto stopped=take(v::build_implicit_topology(def,r));
                require(!stopped.snapshot&&!stopped.boundary_failure&&stopped.consumption.nodes==cap&&
                        !stopped.failures.empty()&&stopped.failures.front().stage==stage&&
                        !stopped.failures.front().diagnostics.empty()&&
                        stopped.failures.front().diagnostics.front().code=="ANALYSIS_NODE_BUDGET",
                        "Q8 reports the exact failed stage and first cause without a partial graph");
                output[std::string(key)+"_used"]=used(stopped.consumption);
                output[std::string(key)+"_failure"]=diagnostics(stopped.failures.front().diagnostics);
            };
            stop_after_boundary(nodes-1,"publication checks","publication");
            stop_after_boundary(967000,"formal uses and closure","closure");
            limit=900000;
            outcome=take(v::build_implicit_topology(def,r));
        }
        require(!outcome.snapshot&&outcome.consumption.nodes==r.boundary.preparation.faces.budget.maximum_nodes&&
                outcome.boundary_failure,"a stopped boundary publishes no graph");
        const auto& failures=outcome.boundary_failure->failures;
        require(!failures.empty()&&!failures.front().diagnostics.empty()&&failures.front().diagnostics.front().code=="ANALYSIS_NODE_BUDGET",
            "original resource first cause is preserved through the public topology entry");
        // Reuse a genuinely stopped caller work, rather than constructing a
        // new public request that would receive another independent budget.
        d::AnalysisWork work{r.boundary.preparation.faces.budget,{}};
        auto boundary=take(d::complex_with_work(def,r.boundary,work));
        require(!boundary.complex&&work.failure&&work.failure->code=="ANALYSIS_NODE_BUDGET","actual geometry path stops the same parent");
        const auto before=used(work.used);const auto first=*work.failure;
        const auto failure_json=[](const g::Diagnostic& x){return J{{"code",x.code},{"message",x.message},{"location",x.location}};};
        auto retry=take(d::complex_with_work(def,r.boundary,work));
        bool retained=false;
        for(const auto& failure:retry.failures)for(const auto& diagnostic:failure.diagnostics)
            retained|=failure_json(diagnostic)==failure_json(first);
        require(!retry.complex&&used(work.used)==before&&work.failure&&failure_json(*work.failure)==failure_json(first)&&
            used(retry.consumption)==used(v::AnalysisConsumption{})&&retained,
            "stopped full geometry retry retains the complete original failure, zero consumption and no graph");
        J retry_failures=J::array();for(const auto& failure:retry.failures)
            retry_failures.push_back({{"stage",failure.stage},{"diagnostics",diagnostics(failure.diagnostics)}});
        output["cases"].push_back({{"scene",scene},{"public_used",used(outcome.consumption)},{"public_failure",diagnostics(failures.front().diagnostics)},
            {"first_failure_before",failure_json(first)},{"first_failure_after",failure_json(*work.failure)},
            {"stopped_prefix",before},{"retry_used",used(retry.consumption)},{"retry_failures",retry_failures}});
    }
    return output;
}
int main(int argc,char** argv){
    J output;
    try{
        if (argc != 3) throw std::runtime_error("expected cases.json and Q8 or capacity");
        std::ifstream in(argv[1]);
        J fixed;
        in >> fixed;
        const std::string mode = argv[2];
        if (mode == "capacity") output = capacity_controls(fixed);
        else if (mode == "Q8") output = run_scene(fixed, mode);
        else throw std::runtime_error("unknown handoff case");
        std::cout<<output.dump(2)<<'\n';return output.value("complete",false)?0:1;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';if(!output.is_null())std::cout<<output.dump(2)<<'\n';return 1;}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:27 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 17:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// SPDX-License-Identifier: GPL-3.0-only
#include "cartesian_faces_detail.hpp"
#include <set>
namespace algoplasma::geometry::implicit::detail {
Result<AreaPointQuery> rectangle_query(const FaceContext& c,const std::array<std::string,3>& point,AnalysisWork& work){try {
    auto before=work.used;AnalysisScope scope(work);for(const auto& p:point)original_rational(p,4096);AreaPointQuery out;
    const auto& chart=c.seed.chart;if(!same_coordinate(point[chart.normal_axis],chart.fixed)){out.state=AreaPointState::Outside;return success(std::move(out));}
    std::array<int,2> lower{},upper{};
    // Prove full rectangle membership before emitting any boundary records.
    for(int a=0;a<2;++a){lower[a]=compare_parameters(point[chart.axes[a]],chart.lower[a]);upper[a]=compare_parameters(point[chart.axes[a]],chart.upper[a]);if(lower[a]<0||upper[a]>0){out.state=AreaPointState::Outside;out.consumption=difference(work.used,before);return success(std::move(out));}}
    for(int a=0;a<2;++a){if(!lower[a]){charge_record();out.request_edges.push_back(static_cast<RectangleEdge>(2*a));}if(!upper[a]){charge_record();out.request_edges.push_back(static_cast<RectangleEdge>(2*a+1));}}
    out.state=out.request_edges.empty()?AreaPointState::Interior:AreaPointState::Boundary;out.dimension=2-static_cast<int>(out.request_edges.size());charge_record();out.signs.push_back({{"canonical_face"},Sign::Zero});out.consumption=difference(work.used,before);return success(std::move(out));
}catch(const Failure& e){return failure<AreaPointQuery>(e);}}
void validate_assembly(const FaceAssemblyData& a){
    if(a.cells.size()!=a.input->cell_tasks()||a.faces.size()!=a.input->face_tasks())fail("FACE_ASSEMBLY_COUNTS","canonical physical grid coverage is incomplete","face validation");
    if(const auto& active=a.input->active){
        for(std::size_t row=0;row<a.cells.size();++row){
            charge_node();
            if(a.cells[row].id!=row||a.cells[row].key.index!=active->cells[row])
                fail("FACE_ASSEMBLY_KEYS","a cell task did not retain its active physical index","face validation");
        }
        std::size_t row=0;
        for(const auto& [carrier,sides]:active->faces){
            charge_node();
            const auto& face=a.faces[row++];
            if(std::tie(face.key.axis,face.key.fixed_index,face.key.tangent_index)!=carrier||face.cells!=sides)
                fail("FACE_ASSEMBLY_KEYS","a face task did not retain its active carrier and sides","face validation");
        }
    }
    std::set<GridFaceKey> seen;
    for(std::size_t i=0;i<a.faces.size();++i){const auto& f=a.faces[i];charge_record();charge_node();if(f.id!=i||!seen.insert(f.key).second||(!f.cells[0]&&!f.cells[1]))fail("FACE_ASSEMBLY_KEYS","canonical face identity or adjacency is inconsistent","face validation");
        if(f.whole_zero){if(!f.patches.empty()||*f.whole_zero>=a.zero.size()||a.zero[*f.whole_zero].face!=i||!f.analysis.whole_zero())fail("FACE_ASSEMBLY_ZERO","whole zero face branch is inconsistent","face validation");}
        else if(f.patches.empty()||f.analysis.whole_zero())fail("FACE_ASSEMBLY_STRICT","strict face must own all of its patches","face validation");
        auto check=[&](const std::array<FaceRegionSide,2>& sides){for(int s=0;s<2;++s){const auto& side=sides[s];if(f.cells[s]){const auto& c=a.cells.at(*f.cells[s]);if(side.kind!=FaceSideKind::Region||!side.cell||!(*side.cell==c.key)||!side.region||*side.region>=c.partition.regions().size()||!side.volume||side.volume->id()!=*side.region||side.sign!=c.partition.regions()[*side.region].sign)fail("FACE_ASSEMBLY_SIDE","face side does not identify its exact owning cell region","face validation");}else if(side.kind!=FaceSideKind::Exterior||side.cell||side.region||side.volume)fail("FACE_ASSEMBLY_EXTERIOR","physical exterior must have no fabricated cell region","face validation");if(side.grid_sigma!=(s? -1:1))fail("FACE_ASSEMBLY_ORIENTATION","grid incidence must use canonical normal","face validation");}};
        for(auto id:f.patches){const auto& p=a.patches.at(id);if(p.id!=id||p.face!=i||p.sign!=p.support.sign())fail("FACE_ASSEMBLY_PATCH","face patch registry is inconsistent","face validation");check(p.support.sides());}
        if(f.whole_zero)check(a.zero[*f.whole_zero].support.sides());
    }
}
}
namespace algoplasma::geometry::implicit {
const GridFaceKey& FaceAnalysis::key()const noexcept{return context_->seed.key;}const FaceChart& FaceAnalysis::chart()const noexcept{return context_->seed.chart;}const SourceId& FaceAnalysis::source()const noexcept{return context_->input->request.source;}AreaBackend FaceAnalysis::backend()const noexcept{return context_->backend;}
const PlanarPartition* FaceAnalysis::ordinary_partition()const noexcept{return context_->ordinary?&*context_->ordinary:nullptr;}const ProductPartition* FaceAnalysis::product_partition()const noexcept{return context_->product?&*context_->product:nullptr;}const AffinePartition* FaceAnalysis::affine_partition()const noexcept{return context_->affine?&*context_->affine:nullptr;}
const AlgebraicPartition* FaceAnalysis::algebraic_partition()const noexcept{return context_->algebraic?&*context_->algebraic:nullptr;}
const StratifiedSelection* FaceAnalysis::negative_selection()const noexcept{return context_->selections[0]?&*context_->selections[0]:nullptr;}const StratifiedSelection* FaceAnalysis::positive_selection()const noexcept{return context_->selections[1]?&*context_->selections[1]:nullptr;}
const std::vector<FaceRouteAttempt>& FaceAnalysis::attempts()const noexcept{return context_->attempts;}const std::optional<WholeZeroEvidence>& FaceAnalysis::whole_zero()const noexcept{return context_->zero;}const CellPartition* FaceAnalysis::neighbor(std::size_t s)const noexcept{return s<2&&context_->neighbors[s]?&context_->neighbors[s]->partition:nullptr;}
const GridFaceKey& FacePatchSupport::key()const noexcept{return data_->context->seed.key;}const FaceChart& FacePatchSupport::chart()const noexcept{return data_->context->seed.chart;}Sign FacePatchSupport::sign()const noexcept{return data_->sign;}const PlanarAreaSupport& FacePatchSupport::area()const noexcept{return data_->area;}const AreaWitness& FacePatchSupport::witness()const noexcept{return data_->witness;}const std::array<std::string,3>& FacePatchSupport::witness_point()const noexcept{return data_->point;}const std::array<FaceRegionSide,2>& FacePatchSupport::sides()const noexcept{return data_->sides;}
Result<AreaPointQuery> FacePatchSupport::query(const std::array<std::string,3>& p,const AnalysisBudget& b)const{try {for(const auto& x:p)detail::original_rational(x,4096);const auto& c=chart();if(!detail::same_coordinate(p[c.normal_axis],c.fixed)){AreaPointQuery out;out.state=AreaPointState::Outside;return detail::success(std::move(out));}detail::AnalysisWork work{b,{}};return detail::area_query_with_work(area(),{p[c.axes[0]],p[c.axes[1]]},work);}catch(const detail::Failure& e){return detail::failure<AreaPointQuery>(e);}}
const GridFaceKey& WholeZeroFaceSupport::key()const noexcept{return context_->seed.key;}const FaceChart& WholeZeroFaceSupport::chart()const noexcept{return context_->seed.chart;}const WholeZeroEvidence& WholeZeroFaceSupport::evidence()const noexcept{return *context_->zero;}FaceAnalysis WholeZeroFaceSupport::analysis()const{return detail::FacesAccess::analysis(context_);}const std::vector<FaceRectangleBoundary>& WholeZeroFaceSupport::boundary()const noexcept{return context_->rectangle;}const std::array<FaceRegionSide,2>& WholeZeroFaceSupport::sides()const noexcept{return context_->zero_sides;}const std::array<std::optional<Bounds>,2>& WholeZeroFaceSupport::normal_derivatives()const noexcept{return context_->normal_derivatives;}Result<AreaPointQuery> WholeZeroFaceSupport::query(const std::array<std::string,3>& p,const AnalysisBudget& b)const{detail::AnalysisWork work{b,{}};return detail::rectangle_query(*context_,p,work);}
const FaceStageExecution& FaceExecutionReport::cell_stage()const noexcept{return data_->cells;}
const FaceStageExecution& FaceExecutionReport::face_stage()const noexcept{return data_->faces;}
const AnalysisConsumption& FaceExecutionReport::serial_consumption()const noexcept{return data_->serial;}
const AnalysisConsumption& FaceExecutionReport::consumption()const noexcept{return data_->total;}
const std::vector<FaceAssemblyFailure>& FaceExecutionReport::failures()const noexcept{return data_->failures;}
const FaceExecutionReport& CartesianFaceAssembly::execution_report()const noexcept{return *data_->execution;}
const FaceAssemblyRequest& CartesianFaceAssembly::request()const noexcept{return data_->input->request;}const ExactGridDescriptor& CartesianFaceAssembly::descriptor()const noexcept{return data_->input->descriptor;}const std::vector<FaceAssemblyCell>& CartesianFaceAssembly::cells()const noexcept{return data_->cells;}const std::vector<CanonicalGridFace>& CartesianFaceAssembly::faces()const noexcept{return data_->faces;}const std::vector<CartesianFacePatch>& CartesianFaceAssembly::patches()const noexcept{return data_->patches;}const std::vector<CartesianWholeZeroFace>& CartesianFaceAssembly::whole_zero_faces()const noexcept{return data_->zero;}const AnalysisConsumption& CartesianFaceAssembly::consumption()const noexcept{return data_->used;}
Result<FaceAssemblyOutcome> detail::faces_with_work(const CheckedDefinition& definition,FaceAssemblyRequest request,AnalysisWork& work,const ParallelTaskOptions& options,const CartesianLeafSourceRef* leaf_source,SingleSourceMaterialQuota* quota,const ActiveCartesianCells* active){
    const auto before=work.used;FaceAssemblyOutcome result;FaceAssemblyFailure failed;failed.stage="grid";
    std::shared_ptr<FaceExecutionData> execution;
    auto finish=[&]{
        result.consumption=difference(work.used,before);
        if(execution) {
            execution->total=result.consumption;auto tasks=execution->cells.consumption;add_consumption(tasks,execution->faces.consumption);
            execution->serial=difference(execution->total,tasks);execution->failures=result.failures;
            result.execution_report=FacesAccess::report(execution);
        }
    };
    try {
        if(work.failure){failed.stage="parent work";fail(work.failure->code,work.failure->message,work.failure->location);}
        if(leaf_source)check_leaf_source_work(work);
        AnalysisScope scope(work);
        auto descriptor=validate_grid(definition,request,active!=nullptr);
        std::optional<ActiveCartesianGrid> plan;
        if(active){
            if(leaf_source)fail("FACE_ACTIVE_LEAF_SOURCE","active assembly requires its own cell evidence","active grid");
            plan=plan_active_cartesian_grid(request,descriptor,*active);
        }
        // Execution metadata is bounded by the validated grid and worker count.
        // It exists before every subsequent geometry precharge or allocation.
        execution=std::make_shared<FaceExecutionData>();initialize_execution(*execution,
            plan?plan->cells.size():descriptor.cell_count,plan?plan->faces.size():descriptor.face_count,request.worker_count);
        if(leaf_source){
            // No cell construction tasks ran in this request. Validation and
            // immutable reference import belong to the serial work delta.
            execution->cells=FaceStageExecution{};
            execution->cells.requested_workers=request.worker_count;
        }
        charge_record(leaf_source?3:2);
        auto input=std::make_shared<const FacesInput>(FacesInput{definition,std::move(request),std::move(descriptor),
            leaf_source?std::optional<CartesianLeafSourceRef>(*leaf_source):std::nullopt,std::move(plan)});
        auto data=std::make_shared<FaceAssemblyData>();data->input=input;
        failed.stage=leaf_source?"cached leaf import":"cell setup";
        bool cells_ready=false;
        if(leaf_source){data->cells=import_cartesian_leaf_source(*leaf_source,definition,input->request,input->descriptor,work);cells_ready=true;}
        else cells_ready=construct_cells(*data,*execution,work,options,quota);
        if(!cells_ready)result.failures=execution->failures;
        else {
            failed.stage="face setup";
            if(!construct_faces(*data,*execution,work,options,quota))result.failures=execution->failures;
            else {
                failed.stage="validation";validate_assembly(*data);
                if(work.failure)fail(work.failure->code,work.failure->message,"face assembly");
                data->used=difference(work.used,before);data->execution=FacesAccess::report(execution);
                result.assembly=FacesAccess::assembly(std::move(data));
            }
        }
        finish();return success(std::move(result));
    }catch(const Failure& e){
        if(execution||work.failure||e.diagnostic.code.find("_BUDGET")!=std::string::npos) {
            failed.diagnostics.push_back(e.diagnostic);result.failures.push_back(std::move(failed));finish();return success(std::move(result));
        }
        return failure<FaceAssemblyOutcome>(e);
    }catch(const std::bad_alloc&){throw;}
    catch(const std::exception& e){
        if(!execution)throw;
        failed.diagnostics.push_back({"FACE_EXECUTION_EXCEPTION",e.what(),failed.stage});result.failures.push_back(std::move(failed));finish();return success(std::move(result));
    }
}
Result<FaceAssemblyOutcome> assemble_cartesian_faces(const CheckedDefinition& definition,FaceAssemblyRequest request){detail::AnalysisWork work{request.budget,{}};return detail::faces_with_work(definition,std::move(request),work);}

} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

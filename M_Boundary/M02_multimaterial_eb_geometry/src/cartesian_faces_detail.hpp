// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cartesian_cell_detail.hpp"
#include "backend_failure_detail.hpp"
#include "parallel_tasks.hpp"
#include <algoplasma/geometry/cartesian_faces.hpp>
#include <map>
#include <set>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
struct CartesianLeafSourceData;
struct CartesianLeafSourceAccess;
/// An immutable, complete tensor cache of real accepted CellPartitions. It owns
/// the exact checked-definition instance and all supports; no scratch/work is held.
class CartesianLeafSourceRef {
public:
    const CheckedDefinition& definition()const noexcept;
    const FaceAssemblyRequest& request()const noexcept;
    const ExactGridDescriptor& descriptor()const noexcept;
    const std::vector<FaceAssemblyCell>& cells()const noexcept;
    /// Sum of the actual cached partitions' construction counters. This is
    /// history, never an allowance or an increment of a later caller's work.
    const AnalysisConsumption& historical_consumption()const noexcept;
private:
    explicit CartesianLeafSourceRef(std::shared_ptr<const CartesianLeafSourceData> p):data_(std::move(p)){}
    std::shared_ptr<const CartesianLeafSourceData> data_;
    friend struct CartesianLeafSourceAccess;
};
struct CartesianLeafSourceOutcome {
    std::optional<CartesianLeafSourceRef> source;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
Result<CartesianLeafSourceOutcome> make_cartesian_leaf_source_with_work(
    const CheckedDefinition&,FaceAssemblyRequest,const std::vector<FaceAssemblyCell>&,AnalysisWork&);
/// Prelaunch only: an exhausted-but-healthy resource is legal. An existing
/// local/shared first failure is propagated before validation/storage work.
void check_leaf_source_work(AnalysisWork&);
std::vector<FaceAssemblyCell> import_cartesian_leaf_source(
    const CartesianLeafSourceRef&,const CheckedDefinition&,const FaceAssemblyRequest&,
    const ExactGridDescriptor&,AnalysisWork&);
using ActiveCartesianCells=std::vector<std::array<std::int64_t,3>>;
using CartesianCarrierIndex=std::tuple<int,std::int64_t,std::array<std::int64_t,2>>;
struct CartesianCarrierLess {
    bool operator()(const CartesianCarrierIndex&,const CartesianCarrierIndex&)const;
};
struct ActiveCartesianGrid {
    ActiveCartesianCells cells;
    std::map<CartesianCarrierIndex,std::array<std::optional<std::size_t>,2>,CartesianCarrierLess> faces;
    std::set<CartesianCarrierIndex,CartesianCarrierLess> edges;
};
struct FacesInput {
    CheckedDefinition definition;FaceAssemblyRequest request;ExactGridDescriptor descriptor;
    std::optional<CartesianLeafSourceRef> leaf_source=std::nullopt;
    std::optional<ActiveCartesianGrid> active=std::nullopt;
    std::size_t cell_tasks()const noexcept{return active?active->cells.size():descriptor.cell_count;}
    std::size_t face_tasks()const noexcept{return active?active->faces.size():descriptor.face_count;}
};
struct FaceSeed {GridFaceKey key;FaceChart chart;std::array<std::optional<std::size_t>,2> cells;};
struct FaceContext {
    std::shared_ptr<const FacesInput> input;FaceSeed seed;
    std::array<std::optional<FaceAssemblyCell>,2> neighbors;
    AreaBackend backend=AreaBackend::Ordinary;
    std::optional<PlanarPartition> ordinary;
    std::optional<ProductPartition> product;
    std::optional<AffinePartition> affine;
    std::optional<AlgebraicPartition> algebraic;
    std::array<std::optional<StratifiedSelection>,2> selections;
    std::vector<std::pair<Sign,PlanarAreaSupport>> areas;
    std::vector<FaceRouteAttempt> attempts;
    std::optional<WholeZeroEvidence> zero;
    std::vector<FaceRectangleBoundary> rectangle;
    std::array<FaceRegionSide,2> zero_sides;
    std::array<std::optional<Bounds>,2> normal_derivatives;
};
struct FacePatchData {
    std::shared_ptr<const FaceContext> context;
    Sign sign;PlanarAreaSupport area;AreaWitness witness;
    std::array<std::string,3> point;
    std::array<FaceRegionSide,2> sides;
    std::string association_basis;
};
struct FaceAssemblyData {
    std::shared_ptr<const FacesInput> input;
    std::vector<FaceAssemblyCell> cells;
    std::vector<CanonicalGridFace> faces;
    std::vector<CartesianFacePatch> patches;
    std::vector<CartesianWholeZeroFace> zero;
    AnalysisConsumption used;
    std::optional<FaceExecutionReport> execution;
};
struct FaceExecutionData {
    FaceStageExecution cells,faces;
    AnalysisConsumption serial,total;
    std::vector<FaceAssemblyFailure> failures;
    std::optional<FaceAssemblyCell> unresolved_root; // The already-paid original physical cell.
    std::vector<std::optional<FaceAssemblyCell>> joined_roots; // Actual paid outputs of a stopped physical strip, indexed by original cell task.
};
struct FacesAccess {
    static FaceAnalysis analysis(const FacePatchSupport& p){return analysis(p.data_->context);}
    static const FaceAssemblyData& get(const CartesianFaceAssembly& p){return *p.data_;}
    static std::shared_ptr<const FaceAssemblyData> owned(const CartesianFaceAssembly& p){return p.data_;}
    static FaceAnalysis analysis(std::shared_ptr<const FaceContext> p){return FaceAnalysis(std::move(p));}
    static FacePatchSupport patch(std::shared_ptr<const FacePatchData> p){return FacePatchSupport(std::move(p));}
    static WholeZeroFaceSupport zero(std::shared_ptr<const FaceContext> p){return WholeZeroFaceSupport(std::move(p));}
    static CartesianFaceAssembly assembly(std::shared_ptr<const FaceAssemblyData> p){return CartesianFaceAssembly(std::move(p));}
    static FaceExecutionReport report(std::shared_ptr<const FaceExecutionData> p){return FaceExecutionReport(std::move(p));}
    static const FaceExecutionData& get(const FaceExecutionReport& p){return *p.data_;}
};
Result<FaceAssemblyOutcome> faces_with_work(const CheckedDefinition&,FaceAssemblyRequest,AnalysisWork&,
    const ParallelTaskOptions& = {},const CartesianLeafSourceRef* =nullptr,SingleSourceMaterialQuota* =nullptr,
    const ActiveCartesianCells* =nullptr);
ExactGridDescriptor validate_grid(const CheckedDefinition&,const FaceAssemblyRequest&,bool has_active_cells=false);
ActiveCartesianGrid plan_active_cartesian_grid(const FaceAssemblyRequest&,const ExactGridDescriptor&,const ActiveCartesianCells&);
std::vector<FaceSeed> grid_faces(const FacesInput&);
CellKey grid_cell_key(const FacesInput&,std::size_t);
FaceAssemblyCell grid_cell(const FacesInput&,std::size_t,AnalysisWork&,FaceAssemblyFailure&,SingleSourceMaterialQuota* =nullptr,
    std::optional<FaceAssemblyCell>* =nullptr);
void initialize_execution(FaceExecutionData&,std::size_t cells,std::size_t faces,std::size_t workers);
bool construct_cells(FaceAssemblyData&,FaceExecutionData&,AnalysisWork&,const ParallelTaskOptions&,SingleSourceMaterialQuota* =nullptr);
bool construct_faces(FaceAssemblyData&,FaceExecutionData&,AnalysisWork&,const ParallelTaskOptions&,SingleSourceMaterialQuota* =nullptr);
void analyze_face(FaceContext&,AnalysisWork&,SingleSourceMaterialQuota* =nullptr,SingleSourceMaterialQuota* =nullptr);
std::shared_ptr<const FacePatchData> associate_patch(std::shared_ptr<const FaceContext>,Sign,const PlanarAreaSupport&,AnalysisWork&);
void associate_whole_zero(FaceContext&,AnalysisWork&);
void validate_assembly(const FaceAssemblyData&);
std::array<std::string,3> lift_face(const FaceChart&,const std::array<std::string,2>&);
Result<AreaPointQuery> rectangle_query(const FaceContext&,const std::array<std::string,3>&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)

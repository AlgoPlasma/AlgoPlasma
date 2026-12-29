// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/cartesian_cell.hpp>
#include <algoplasma/geometry/topology.hpp>
#include <cstdint>
namespace algoplasma::geometry::implicit {
struct CellKey {std::string grid,version;LayerKey layer;std::array<std::int64_t,3> index{};};
struct GridFaceKey {std::string grid,version;LayerKey layer;int axis=0;std::int64_t fixed_index=0;std::array<std::int64_t,2> tangent_index{};};
struct GridEdgeKey {std::string grid,version;LayerKey layer;int axis=0;std::int64_t interval_index=0;std::array<std::int64_t,2> fixed_index{};};
bool operator==(const CellKey&,const CellKey&);bool operator<(const CellKey&,const CellKey&);
bool operator==(const GridFaceKey&,const GridFaceKey&);bool operator<(const GridFaceKey&,const GridFaceKey&);
struct CartesianGrid3 {
    std::string id,version;
    LayerKey layer;
    std::array<std::vector<std::string>,3> edges; ///< Full physical domain, original finite SI decimals.
    std::array<std::int64_t,3> first_cell{};
    bool periodic=false,halo=false;
};
struct ExactGridDescriptor {
    CartesianGrid3 original;
    std::array<std::vector<std::string>,3> exact_edges; ///< Canonical rational values, preserving original strings above.
    std::array<std::size_t,3> cell_shape{};
    std::size_t cell_count=0,face_count=0;
};
/// Equal grid/version/layer with inconsistent descriptor content is an input error.
Result<bool> compatible_grid_descriptors(const ExactGridDescriptor&,const ExactGridDescriptor&);
struct GridCellRange {std::array<std::int64_t,3> lower{},upper{};}; ///< Half-open cell index range.
struct FaceAssemblyRequest {
    SourceId source;
    std::string geometry_version;
    CartesianGrid3 grid;
    std::optional<GridCellRange> roi; ///< Only absent or exactly the full physical cell range is supported.
    std::optional<int> preferred_cell_axis;
    AnalysisBudget budget; ///< Assembly examples explicitly supply the larger parent budget.
    std::size_t maximum_cells=4096,maximum_faces=16384,maximum_patches=65536;
    std::size_t worker_count=1; ///< Total workers, including the calling thread; must be positive.
};
struct FaceChart {int normal_axis=0;std::array<int,2> axes{1,2};std::string fixed;std::array<std::string,2> lower,upper;};
enum class FaceSideKind { Region, Exterior };
struct FaceRegionSide {
    FaceSideKind kind=FaceSideKind::Exterior;
    std::optional<CellKey> cell;
    std::optional<std::size_t> region;
    std::optional<VolumeSupport> volume; ///< Owns actual cell support independently of assembly lifetime.
    Sign sign=Sign::Unresolved;
    int grid_sigma=0; ///< Outward incidence against +normal_axis; material orientation is deferred.
};
struct FaceRouteAttempt {AreaBackend backend=AreaBackend::Ordinary;int fiber_axis=-1;LineCompleteness completeness=LineCompleteness::Partial;AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;};
struct WholeZeroEvidence {SourceId source;AreaBackend backend=AreaBackend::Product;std::size_t zero_layer=0;std::string basis;};
struct FaceRectangleBoundary {std::size_t id=0;int dimension=0;std::vector<RectangleEdge> edges;std::vector<std::array<std::string,3>> vertices;};
namespace detail {struct FaceContext;struct FacePatchData;struct FaceAssemblyData;struct FaceExecutionData;struct FacesAccess;}
/// Read-only backend/neighbor pointers remain valid while this owning handle lives.
class FaceAnalysis {
public:
    const GridFaceKey& key() const noexcept;
    const FaceChart& chart() const noexcept;
    const SourceId& source() const noexcept;
    AreaBackend backend() const noexcept;
    const PlanarPartition* ordinary_partition() const noexcept;
    const ProductPartition* product_partition() const noexcept;
    const AffinePartition* affine_partition() const noexcept;
    /// Read-only pointer valid for this owning analysis handle's lifetime.
    const AlgebraicPartition* algebraic_partition() const noexcept;
    const StratifiedSelection* negative_selection() const noexcept;
    const StratifiedSelection* positive_selection() const noexcept;
    const std::vector<FaceRouteAttempt>& attempts() const noexcept;
    const std::optional<WholeZeroEvidence>& whole_zero() const noexcept;
    const CellPartition* neighbor(std::size_t low_high_slot) const noexcept;
private:
    explicit FaceAnalysis(std::shared_ptr<const detail::FaceContext> p):context_(std::move(p)){}
    std::shared_ptr<const detail::FaceContext> context_;
    friend struct detail::FacesAccess;
};
class FacePatchSupport {
public:
    const GridFaceKey& key() const noexcept;
    const FaceChart& chart() const noexcept;
    Sign sign() const noexcept;
    const PlanarAreaSupport& area() const noexcept;
    const AreaWitness& witness() const noexcept;
    const std::array<std::string,3>& witness_point() const noexcept;
    /// Slots are low-coordinate cell then high-coordinate cell; no epsilon offsets.
    const std::array<FaceRegionSide,2>& sides() const noexcept;
    /// Finite-decimal physical coordinates; Interior/Boundary dimensions are
    /// relative to this actual face support. Outside/Unresolved have dimension -1.
    Result<AreaPointQuery> query(const std::array<std::string,3>& original_physical_point,const AnalysisBudget& = {}) const;
private:
    explicit FacePatchSupport(std::shared_ptr<const detail::FacePatchData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::FacePatchData> data_;
    friend struct detail::FacesAccess;
};
class WholeZeroFaceSupport {
public:
    const GridFaceKey& key() const noexcept;
    const FaceChart& chart() const noexcept;
    const WholeZeroEvidence& evidence() const noexcept;
    FaceAnalysis analysis() const;
    const std::vector<FaceRectangleBoundary>& boundary() const noexcept;
    const std::array<FaceRegionSide,2>& sides() const noexcept;
    const std::array<std::optional<Bounds>,2>& normal_derivatives() const noexcept;
    Result<AreaPointQuery> query(const std::array<std::string,3>& original_physical_point,const AnalysisBudget& = {}) const;
private:
    explicit WholeZeroFaceSupport(std::shared_ptr<const detail::FaceContext> p):context_(std::move(p)){}
    std::shared_ptr<const detail::FaceContext> context_;
    friend struct detail::FacesAccess;
};
struct FaceAssemblyCell {std::size_t id=0;CellKey key;CellPartition partition;};
struct CanonicalGridFace {std::size_t id=0;GridFaceKey key;FaceChart chart;std::array<std::optional<std::size_t>,2> cells;FaceAnalysis analysis;std::vector<std::size_t> patches;std::optional<std::size_t> whole_zero;};
struct CartesianFacePatch {std::size_t id=0,face=0;Sign sign=Sign::Unresolved;FaceRole role=FaceRole::OrdinaryChannel;FacePatchSupport support;};
struct CartesianWholeZeroFace {std::size_t id=0,face=0;WholeZeroFaceSupport support;};
struct FaceAssemblyFailure {std::string stage;std::optional<CellKey> cell;std::optional<GridFaceKey> face;std::vector<Diagnostic> diagnostics;std::vector<CellBackendAttempt> cell_attempts;std::vector<FaceRouteAttempt> face_attempts;};
enum class FaceTaskState { Succeeded, Failed, NotStarted, DependencyBlocked };
/// Half-open canonical task index range [first,first+count). Ranges cover the
/// entire stage without overlap. Cell and face indices use publication order.
struct FaceTaskStateRange {std::size_t first=0,count=0;FaceTaskState state=FaceTaskState::NotStarted;};
struct FaceStageExecution {
    /// actual_workers counts loops actually entered, including caller slot zero
    /// only if it entered. A launch failure can leave it below effective_workers.
    std::size_t requested_workers=1,effective_workers=0,actual_workers=0;
    std::size_t total_tasks=0,started_tasks=0,succeeded_tasks=0,failed_tasks=0;
    AnalysisConsumption consumption; ///< Sum of task and coordinator local increments, exactly the shared gate delta.
    std::vector<FaceTaskStateRange> states;
    /// Worker slot zero is the caller. Other slots follow creation order.
    /// Length is effective_workers. Uncreated slots and slots that claimed no
    /// task are zero; an entered worker can also be zero after cancellation.
    std::vector<std::size_t> worker_tasks;
    std::size_t patches_reserved=0; ///< Accepted global patch quota; not refunded if a later step fails.
};
/// Owning immutable execution metadata. It does not own an assembly or depend
/// on its lifetime. Failure records preserve actual positions and attempts.
class FaceExecutionReport {
public:
    const FaceStageExecution& cell_stage() const noexcept;
    const FaceStageExecution& face_stage() const noexcept;
    /// Grid validation, serial precharges, seeds, canonical publication and validation.
    const AnalysisConsumption& serial_consumption() const noexcept;
    const AnalysisConsumption& consumption() const noexcept;
    const std::vector<FaceAssemblyFailure>& failures() const noexcept;
private:
    explicit FaceExecutionReport(std::shared_ptr<const detail::FaceExecutionData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::FaceExecutionData> data_;
    friend struct detail::FacesAccess;
};
class CartesianFaceAssembly {
public:
    const FaceAssemblyRequest& request() const noexcept;
    const ExactGridDescriptor& descriptor() const noexcept;
    const std::vector<FaceAssemblyCell>& cells() const noexcept;
    const std::vector<CanonicalGridFace>& faces() const noexcept;
    const std::vector<CartesianFacePatch>& patches() const noexcept;
    const std::vector<CartesianWholeZeroFace>& whole_zero_faces() const noexcept;
    const AnalysisConsumption& consumption() const noexcept;
    const FaceExecutionReport& execution_report() const noexcept;
private:
    explicit CartesianFaceAssembly(std::shared_ptr<const detail::FaceAssemblyData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::FaceAssemblyData> data_;
    friend struct detail::FacesAccess;
};
struct FaceAssemblyOutcome {std::optional<CartesianFaceAssembly> assembly;std::vector<FaceAssemblyFailure> failures;AnalysisConsumption consumption;std::optional<FaceExecutionReport> execution_report;};
/// Complete assembly of canonical faces and body sides, not a formal TopologySnapshot.
Result<FaceAssemblyOutcome> assemble_cartesian_faces(const CheckedDefinition&,FaceAssemblyRequest);
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

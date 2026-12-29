// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/planar_area.hpp>
namespace algoplasma::geometry::implicit {
struct CellRequest {
    SourceId source;
    std::array<std::string,3> lower,upper;
    std::optional<int> preferred_axis;
    AnalysisBudget budget;
};
enum class CellRoute { Unresolved, Pure, MonotoneProduct, MonotoneAffine, MonotoneAlgebraic, MonotoneOrdinary };
struct CellMonotonicity { int axis=0; Bounds derivative; bool increasing=true; };
struct CellBackendAttempt { AreaBackend backend=AreaBackend::Product; LineCompleteness completeness=LineCompleteness::Partial; AnalysisConsumption consumption; std::vector<Diagnostic> diagnostics; int axis=-1; };
enum class CellPointState { Interior, Boundary, Outside, Unresolved };
struct CellPointQuery {
    CellPointState state=CellPointState::Unresolved;
    Sign sign=Sign::Unresolved;
    std::vector<std::size_t> interior_regions,boundary_regions,interior_surfaces,boundary_surfaces;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
struct CellSupportQuery {
    CellPointState state=CellPointState::Unresolved;
    int dimension=-1;
    Sign sign=Sign::Unresolved;
    std::vector<std::size_t> region_closures,surface_closures;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
enum class CellRootState { InteriorRoot, BoundaryParameter, OutsideTrim, Unresolved };
struct CellRootLocation {
    CellRootState state=CellRootState::Unresolved;
    std::size_t surface=0;
    bool parameter_boundary=false;
    SourceId source;
    LineBinding binding;
    std::optional<RootSupport> root;
    std::optional<RootLocation> location;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
struct CellGradient { FunctionRange original_range; AnalysisConsumption consumption; };
namespace detail { struct CellContext; struct CellData; struct CellAccess; }
class VolumeSupport {
public:
    std::size_t id() const noexcept;
    Sign sign() const noexcept;
    const CellRequest& request() const noexcept;
    const PlanarAreaSupport* projection() const noexcept; ///< Null for a pure whole cell.
    Result<CellSupportQuery> query(const std::array<std::string,3>& original_point,const AnalysisBudget& = {}) const;
private:
    VolumeSupport(std::shared_ptr<const detail::CellContext> p,std::size_t id):context_(std::move(p)),id_(id){}
    std::shared_ptr<const detail::CellContext> context_;std::size_t id_=0;
    friend struct detail::CellAccess;
};
class RootSurfaceSupport {
public:
    std::size_t id() const noexcept;
    const CellRequest& request() const noexcept;
    const PlanarAreaSupport& projection() const noexcept;
    const std::vector<AreaBoundaryRef>& projection_boundary() const noexcept;
    /// Original three-dimensional source and gradient, directed negative to positive.
    const SourceId& gradient_source() const noexcept;
    Result<CellSupportQuery> query(const std::array<std::string,3>& original_point,const AnalysisBudget& = {}) const;
    Result<CellRootLocation> locate(const std::array<std::string,2>& original_projection_point,
                                    const std::string& maximum_width,const AnalysisBudget& = {}) const;
    /// Reads the original 3D derivative at a closed-cell point, not a projected normal.
    Result<CellGradient> gradient(const std::array<std::string,3>& original_point,const AnalysisBudget& = {}) const;
private:
    RootSurfaceSupport(std::shared_ptr<const detail::CellContext> p,std::size_t id):context_(std::move(p)),id_(id){}
    std::shared_ptr<const detail::CellContext> context_;std::size_t id_=0;
    friend struct detail::CellAccess;
};
struct CellRegion { std::size_t id=0; Sign sign=Sign::Unresolved; std::optional<std::size_t> projection_component; VolumeSupport support; };
struct CellRootSurface { std::size_t id=0,negative_region=0,positive_region=0,projection_component=0; RootSurfaceSupport support; };
class CellPartition {
public:
    LineCompleteness completeness() const noexcept;
    const CellRequest& request() const noexcept;
    CellRoute route() const noexcept;
    const std::optional<FunctionRange>& source_range() const noexcept;
    const std::optional<CellMonotonicity>& monotonicity() const noexcept;
    const std::array<int,2>& projection_axes() const noexcept;
    const std::vector<int>& axis_attempts() const noexcept;
    const std::vector<CellRegion>& regions() const noexcept;
    const std::vector<CellRootSurface>& root_surfaces() const noexcept;
    const std::optional<ProductPartition>& product_partition() const noexcept;
    const std::optional<AffinePartition>& affine_partition() const noexcept;
    /// Owning original endpoint arrangement; only the accepted backend is present.
    const std::optional<AlgebraicPartition>& algebraic_partition() const noexcept;
    const std::optional<StratifiedSelection>& negative_selection() const noexcept;
    const std::optional<StratifiedSelection>& positive_selection() const noexcept;
    const std::optional<StratifiedSelection>& root_selection() const noexcept;
    const std::vector<std::size_t>& negative_region_map() const noexcept;
    const std::vector<std::size_t>& positive_region_map() const noexcept;
    const std::vector<CellBackendAttempt>& backend_attempts() const noexcept;
    const AnalysisConsumption& consumption() const noexcept;
    const std::vector<Diagnostic>& diagnostics() const noexcept;
    Result<CellPointQuery> query(const std::array<std::string,3>& original_point,const AnalysisBudget& = {}) const;
private:
    explicit CellPartition(std::shared_ptr<const detail::CellData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::CellData> data_;
    friend struct detail::CellAccess;
};
/// Complete accounts for one cell's single-source local partition, not a formal graph.
Result<CellPartition> partition_cartesian_cell(const CheckedDefinition&,CellRequest);
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

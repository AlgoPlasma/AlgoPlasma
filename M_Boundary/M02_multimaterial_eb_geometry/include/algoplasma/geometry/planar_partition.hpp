// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/trace_overlay.hpp>
namespace algoplasma::geometry::implicit {
struct PlanarRequest {
    SourceId source;
    std::array<int,2> axes{0,1};
    std::string fixed="0"; ///< The third source coordinate, in its original decimal form.
    std::array<std::string,2> lower,upper;
    int preferred_fiber=1; ///< Request-local index; the other direction may be selected if necessary.
    AnalysisBudget budget;
};
struct ProjectionComponent {
    EndpointRef lower,upper;
    std::vector<std::size_t> intervals,interior_events;
};
struct PlanarRegion {
    std::size_t id=0;
    Sign sign=Sign::Unresolved;
    ProjectionComponent projection;
};
enum class CurveQueryState { InteriorRoot, BoundaryParameter, OutsideTrim, Unresolved };
struct CurveQuery {
    CurveQueryState state=CurveQueryState::Unresolved;
    std::optional<RootSupport> root;
    std::optional<RootLocation> location;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
namespace detail { struct CurveData; struct PlanarData; }
class CurveSupport {
public:
    std::size_t id() const noexcept;
    int parameter_axis() const noexcept;
    int fiber_axis() const noexcept;
    const ProjectionComponent& projection() const noexcept;
    Result<CurveQuery> locate_at(const std::string& original_decimal_parameter,
                                const std::string& maximum_width,const AnalysisBudget& = {}) const;
private:
    explicit CurveSupport(std::shared_ptr<const detail::CurveData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::CurveData> data_;
    friend struct detail::PlanarAccess;
};
struct PlanarCurve {
    std::size_t id;
    CurveSupport support;
    std::size_t negative_region,positive_region;
    std::array<std::size_t,2> endpoints;
};
enum class RectangleEdge { FirstLower,FirstUpper,SecondLower,SecondUpper };
struct BoundaryIntervalIncidence {
    std::size_t interval=0;
    std::optional<std::size_t> negative_region,positive_region,zero_layer;
};
struct PlanarBoundaryTrace {
    RectangleEdge edge; TraceKey trace; LinePartition partition;
    std::vector<BoundaryIntervalIncidence> incidence={};
};
struct BoundaryPointCoordinate {
    std::optional<std::string> decimal;
    std::optional<RootSupport> root;
};
struct CurveEndpointBranch { std::size_t curve; bool parameter_upper; };
struct PlanarBoundaryPoint {
    std::size_t id=0;
    std::array<BoundaryPointCoordinate,2> coordinates;
    std::vector<RectangleEdge> edges;
    std::vector<TraceRootRef> roots;
    Sign source_sign=Sign::Unresolved;
    std::vector<CurveEndpointBranch> curves;
    std::vector<std::size_t> negative_regions,positive_regions;
};
enum class PlanarPointState { InteriorRegion, ZeroLayer, InteriorCurve, Boundary, Outside, Unresolved };
struct PlanarPointQuery {
    PlanarPointState state=PlanarPointState::Unresolved;
    int dimension=-1;
    std::optional<std::size_t> region,curve,zero_layer,boundary_point;
    std::vector<RectangleEdge> edges;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
struct PlanarZeroLayer { std::size_t id=0; std::array<std::string,2> lower,upper; };
struct PlanarUnresolved { std::array<std::string,2> lower,upper; std::string reason; };
struct MonotoneEvidence { int source_axis=0; Bounds derivative; bool increasing=true; };
class PlanarPartition {
public:
    LineCompleteness completeness() const noexcept;
    const PlanarRequest& request() const noexcept;
    int parameter_index() const noexcept;
    int fiber_index() const noexcept;
    const std::optional<TraceOverlay>& projection_partition() const noexcept;
    const std::vector<PlanarRegion>& regions() const noexcept;
    const std::vector<PlanarCurve>& curves() const noexcept;
    const std::vector<PlanarZeroLayer>& zero_layers() const noexcept;
    const std::vector<PlanarBoundaryTrace>& boundary_traces() const noexcept;
    const std::vector<PlanarBoundaryPoint>& boundary_points() const noexcept;
    const std::vector<PlanarUnresolved>& unresolved_spans() const noexcept;
    const std::optional<MonotoneEvidence>& monotonicity() const noexcept;
    const std::vector<Diagnostic>& diagnostics() const noexcept;
    const AnalysisConsumption& consumption() const noexcept;
    Result<PlanarPointQuery> query(const std::array<std::string,2>& original_decimal_point,
                                  const AnalysisBudget& = {}) const;
private:
    explicit PlanarPartition(std::shared_ptr<const detail::PlanarData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::PlanarData> data_;
    friend struct detail::PlanarAccess;
};
Result<PlanarPartition> partition_planar(const CheckedDefinition&,PlanarRequest);
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

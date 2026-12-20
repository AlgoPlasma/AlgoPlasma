// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/planar_partition.hpp>
#include <algoplasma/geometry/planar_product.hpp>
#include <algoplasma/geometry/planar_affine.hpp>
#include <algoplasma/geometry/planar_algebraic.hpp>
namespace algoplasma::geometry::implicit {
enum class AreaBackend { Ordinary, Product, Affine, Algebraic };
struct AreaEmbedding { int fixed_axis=2; std::string fixed; };
enum class AreaPointState { Interior, Boundary, Outside, Unresolved };
enum class AreaBoundaryKind { OrdinaryCurve, RequestInterval, RequestPoint, Stratum };
struct AreaPointQuery {
    AreaPointState state=AreaPointState::Unresolved;
    int dimension=-1;
    std::optional<std::size_t> entity; ///< Interior: ordinary region or selected stratum; Boundary: tagged below.
    std::optional<AreaBoundaryKind> boundary_kind;
    std::vector<RectangleEdge> request_edges;
    std::vector<std::size_t> associated_components;
    std::vector<TraceSign> signs;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
namespace detail { struct AreaData; struct AreaBoundaryData; struct AreaAccess; }
class AreaBoundaryRef {
public:
    AreaBoundaryKind kind() const noexcept;
    int dimension() const noexcept;
    std::size_t entity() const noexcept;
    const std::vector<RectangleEdge>& request_edges() const noexcept;
    const std::vector<std::size_t>& associated_components() const noexcept;
    const PlanarCurve* ordinary_curve() const noexcept;
    const PlanarBoundaryTrace* ordinary_trace() const noexcept;
    const OpenInterval* ordinary_interval() const noexcept;
    const PlanarBoundaryPoint* ordinary_point() const noexcept;
    const StratifiedCell* stratum() const noexcept;
    const ProductCellSupport* product_support() const noexcept;
    const AffineCellSupport* affine_support() const noexcept;
    const AlgebraicCellSupport* algebraic_support() const noexcept;
    /// Returned read-only pointers remain valid while this reference owns its data.
    const PlanarPartition* ordinary_partition() const noexcept;
    const ProductPartition* product_partition() const noexcept;
    const AffinePartition* affine_partition() const noexcept;
    const AlgebraicPartition* algebraic_partition() const noexcept;
private:
    explicit AreaBoundaryRef(std::shared_ptr<const detail::AreaBoundaryData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::AreaBoundaryData> data_;
    friend struct detail::AreaAccess;
};
struct AreaWitnessBudget {
    AnalysisBudget work;
    std::size_t maximum_candidates=64,maximum_dyadic_bits=256,maximum_coordinate_bits=4096,maximum_coordinate_characters=256;
};
struct AreaWitness {
    bool certified=false;
    std::array<std::string,2> point;
    std::size_t component=0;
    std::optional<std::size_t> entity;
    /// Point/stratum certificate only; OR components may contain other sign vectors.
    std::vector<TraceSign> signs;
    std::size_t candidates=0;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
class PlanarAreaSupport {
public:
    AreaBackend backend() const noexcept;
    const std::array<int,2>& axes() const noexcept;
    const std::array<std::string,2>& lower() const noexcept;
    const std::array<std::string,2>& upper() const noexcept;
    std::size_t component() const noexcept;
    const std::vector<PlaneTraceSpec>& traces() const noexcept;
    /// Joint projection domains have no single fixed-coordinate embedding.
    const std::optional<AreaEmbedding>& embedding() const noexcept;
    const std::vector<AreaBoundaryRef>& boundary() const noexcept;
    const AnalysisConsumption& consumption() const noexcept;
    Result<AreaPointQuery> query(const std::array<std::string,2>& exact_point,const AnalysisBudget& = {}) const;
    Result<AreaWitness> witness(const AreaWitnessBudget& = {}) const;
private:
    explicit PlanarAreaSupport(std::shared_ptr<const detail::AreaData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::AreaData> data_;
    friend struct detail::AreaAccess;
};
Result<PlanarAreaSupport> area_support(const PlanarPartition&,std::size_t region,const AnalysisBudget& = {});
Result<PlanarAreaSupport> area_support(const ProductPartition&,const ProductSelection&,std::size_t component,const AnalysisBudget& = {});
Result<PlanarAreaSupport> area_support(const AffinePartition&,const AffineSelection&,std::size_t component,const AnalysisBudget& = {});
Result<PlanarAreaSupport> area_support(const AlgebraicPartition&,const AlgebraicSelection&,std::size_t component,const AnalysisBudget& = {});
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/stratified_partition.hpp>
#include <algoplasma/geometry/planar_partition.hpp>
namespace algoplasma::geometry::implicit {
struct AlgebraicRequest {
    std::array<int,2> axes{0,1};
    std::array<std::string,2> lower,upper;
    std::vector<PlaneTraceSpec> planes;
    AnalysisBudget budget;
    std::size_t maximum_planes=8,maximum_degree=8,maximum_terms=128,maximum_degree_sum=32,maximum_entities=65536;
    std::size_t maximum_input_bits=512,maximum_coefficient_bits=512,maximum_derived_bits=8192;
};
struct AlgebraicTerm { unsigned u=0,v=0; std::string coefficient; };
/// Sparse rational coefficients, ordered by (u,v); no native library objects.
struct AlgebraicPolynomial { std::vector<AlgebraicTerm> terms; };
struct AlgebraicAnalysis {
    SourceId source;
    std::string fixed;
    AlgebraicPolynomial numerator,denominator;
    std::vector<AlgebraicPolynomial> original_denominators;
    std::string evidence;
};
struct AlgebraicPlaneEntry { PlaneTraceSpec spec; std::size_t analysis=0; };
/// One real root of the integer polynomial in increasing powers. The exact
/// closed rational isolating interval contains exactly one distinct root; a
/// rational root may have equal bounds. Refined bounds are not identity keys.
struct AlgebraicRootAddress { std::vector<std::string> polynomial; std::string lower,upper; };
/// x denotes local u. fiber_ordinal starts at zero and orders distinct real v
/// roots increasingly. carrier(u,v) is nonzero as a polynomial in v at this u,
/// including vertical-arc endpoints. All stratum indices belong to this owner.
struct AlgebraicPointSupport {
    AlgebraicPolynomial carrier;
    AlgebraicRootAddress x;
    std::size_t fiber_ordinal=0;
};
struct AlgebraicArcSupport {
    AlgebraicPolynomial carrier;
    bool vertical=false;
    /// Point strata in increasing u (or v if vertical). Their exact parameter
    /// coordinates define the open domain; isolation enclosures are not trims.
    std::array<std::size_t,2> endpoints{};
    /// Nonvertical: zero-based increasing-v distinct root ordinal of carrier on
    /// the open u interval. Endpoint ordinals use the exact endpoint u fibers.
    /// Vertical arcs do not use fiber branch ordinals: all three are -1.
    int interior_branch=-1;
    std::array<int,2> endpoint_branches{-1,-1};
};
/// +/-1 is relative to increasing local u, or increasing local v if vertical.
struct AlgebraicDirectedUse { std::size_t stratum=0; int direction=1; };
struct AlgebraicFaceSupport {
    /// Every walk has this face on its left; holes and touching walks are retained.
    std::vector<std::vector<AlgebraicDirectedUse>> walks;
    std::vector<std::size_t> isolated_points;
    std::array<std::string,2> interior_point; ///< Exact rational certificate, not the support definition.
};
struct AlgebraicCellSupport {
    std::size_t stratum=0;
    std::optional<AlgebraicPointSupport> point;
    std::optional<AlgebraicArcSupport> arc;
    std::optional<AlgebraicFaceSupport> face;
    std::vector<RectangleEdge> request_edges; ///< Certified whole-stratum containment.
};
struct AlgebraicBranch { std::size_t arc=0; int direction=1; }; ///< Outgoing from this event, in canonical arc direction or its reverse.
struct AlgebraicSector { std::optional<std::size_t> face; }; ///< Empty means outside the closed request.
struct AlgebraicEvent {
    std::size_t point=0;
    /// Counterclockwise outgoing occurrences. sectors[i] is between branches[i]
    /// and branches[(i+1)%n]. A face may occur repeatedly; isolated points have no branches.
    std::vector<AlgebraicBranch> branches;
    std::vector<AlgebraicSector> sectors;
    std::optional<std::size_t> isolated_face;
};
struct AlgebraicZeroLayer { TraceKey trace; int dimension=2; };
struct AlgebraicConsumption {
    AnalysisConsumption work;
    std::size_t plane_analyses=0,plane_cache_hits=0,native_calls=0,reconstructions=0;
    std::size_t points=0,arcs=0,faces=0;
};
struct AlgebraicPosition {
    bool target_reached=false;
    /// Local u,v. Either both axes are empty, or both axes have reliable exact
    /// bounds. target_reached requires both widths <= the positive requested width.
    std::array<std::string,2> lower,upper;
    AnalysisConsumption consumption;
    std::size_t native_calls=0,reconstructions=0;
    std::vector<Diagnostic> diagnostics;
};
struct AlgebraicPointQuery : StratifiedPointQuery { std::size_t native_calls=0,reconstructions=0; };
using AlgebraicSelection=StratifiedSelection;
namespace detail { struct AlgebraicData; struct AlgebraicAccess; }
class AlgebraicPartition {
public:
    LineCompleteness completeness() const noexcept;
    const AlgebraicRequest& request() const noexcept;
    const std::vector<AlgebraicPlaneEntry>& planes() const noexcept;
    const std::vector<AlgebraicAnalysis>& analyses() const noexcept;
    const std::vector<StratifiedCell>& strata() const noexcept;
    /// Index records must be consumed with this owning partition. No native handles persist.
    const std::vector<AlgebraicCellSupport>& supports() const noexcept;
    const std::vector<AlgebraicEvent>& events() const noexcept;
    const std::vector<AlgebraicZeroLayer>& zero_layers() const noexcept;
    const AlgebraicConsumption& consumption() const noexcept;
    const std::vector<Diagnostic>& diagnostics() const noexcept;
    /// Bounded original decimals or exact decimal-digit integer/integer coordinates.
    /// After metering starts, failures return an unresolved value with actual
    /// consumption. Precondition errors may return a failed Result.
    Result<AlgebraicPointQuery> query(const std::array<std::string,2>& exact_point,const AnalysisBudget& = {}) const;
    Result<AlgebraicPosition> locate_point(std::size_t point_stratum,const std::string& width,const AnalysisBudget& = {}) const;
    /// Parameter is exact u for nonvertical arcs, exact v for vertical arcs;
    /// it must lie in the open parameter domain, not merely in an enclosing box.
    Result<AlgebraicPosition> locate_arc(std::size_t arc_stratum,const std::string& exact_parameter,
                                       const std::string& width,const AnalysisBudget& = {}) const;
private:
    explicit AlgebraicPartition(std::shared_ptr<const detail::AlgebraicData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::AlgebraicData> data_;
    friend struct detail::AlgebraicAccess;
};
Result<AlgebraicPartition> partition_algebraic(const CheckedDefinition&,AlgebraicRequest);
Result<AlgebraicSelection> select_algebraic(const AlgebraicPartition&,StrictSelector,const AnalysisBudget& = {});
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/stratified_partition.hpp>
namespace algoplasma::geometry::implicit {
struct AffineRequest {
    std::array<int,2> axes{0,1};
    std::array<std::string,2> lower,upper;
    std::vector<PlaneTraceSpec> planes;
    AnalysisBudget budget;
    std::size_t maximum_planes=8,maximum_scratch_entities=4096;
    std::size_t maximum_input_bits=512,maximum_coefficient_bits=512,maximum_derived_bits=8192;
};
struct AffineCoefficients {
    SourceId source;
    std::string fixed;
    std::array<std::string,3> coefficients; ///< Canonical rational a,b,c for a*u+b*v+c.
    std::string evidence;
};
struct AffinePlaneEntry { PlaneTraceSpec spec; std::size_t analysis=0; };
struct RationalPoint2 { std::array<std::string,2> coordinates; };
/// Exact point/open-segment/open-convex-polygon support; consume with its owner.
struct AffineCellSupport { std::size_t stratum=0; std::vector<RationalPoint2> vertices; };
struct AffineZeroLayer { TraceKey trace; int dimension=2; };
struct AffineConsumption {
    AnalysisConsumption work;
    std::size_t plane_analyses=0,plane_cache_hits=0,zero_lines=0;
    std::size_t vertex_bound=0,edge_bound=0,bounded_face_bound=0,scratch_entity_bound=0;
    std::size_t vertices=0,edges=0,bounded_faces=0,maximum_coordinate_bits=0;
};
using AffinePointState=StratifiedPointState;
using AffinePointQuery=StratifiedPointQuery;
using AffineSelection=StratifiedSelection;
namespace detail { struct AffineData; struct AffineAccess; }
class AffinePartition {
public:
    LineCompleteness completeness() const noexcept;
    const AffineRequest& request() const noexcept;
    const std::vector<AffinePlaneEntry>& planes() const noexcept;
    const std::vector<AffineCoefficients>& analyses() const noexcept;
    const std::vector<StratifiedCell>& strata() const noexcept;
    const std::vector<AffineCellSupport>& supports() const noexcept;
    const std::vector<AffineZeroLayer>& zero_layers() const noexcept;
    const AffineConsumption& consumption() const noexcept;
    const std::vector<Diagnostic>& diagnostics() const noexcept;
    /// Bounded original decimals or exact integer/integer; integer digits are decimal.
    Result<AffinePointQuery> query(const std::array<std::string,2>& exact_point,
                                  const AnalysisBudget& = {}) const;
private:
    explicit AffinePartition(std::shared_ptr<const detail::AffineData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::AffineData> data_;
    friend struct detail::AffineAccess;
};
Result<AffinePartition> partition_affine(const CheckedDefinition&,AffineRequest);
Result<AffineSelection> select_affine(const AffinePartition&,StrictSelector,const AnalysisBudget& = {});
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

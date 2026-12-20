// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "analysis_budget_detail.hpp"
#include <algoplasma/geometry/implicit.hpp>
namespace algoplasma::geometry::implicit::detail {
struct PiecewiseAffineLimits {
    std::size_t candidates=256,constraints=256,choices=256,coefficient_bits=512;
};
struct PiecewiseAffineRequest {
    SourceId source;
    std::array<std::string,3> lower,upper; // Original finite SI decimals.
    PiecewiseAffineLimits limits;
};
using Affine3Coefficients=std::array<std::string,4>; // ax+by+cz+d, exact rationals.
enum class PiecewiseRelation {LessEqualZero,GreaterEqualZero};
struct PiecewiseConstraint {
    Affine3Coefficients coefficients;
    PiecewiseRelation relation;
    std::size_t node;
    std::vector<unsigned> occurrence; // Root-to-use child slots, not a node map.
};
struct PiecewiseChoice {
    std::size_t node,operand;
    std::string operation,location;
    int factor=1;
    unsigned alternative=0;
    std::vector<unsigned> occurrence;
};
struct PiecewiseAffineCandidate {
    Affine3Coefficients coefficients; // Complete original root expression.
    std::vector<PiecewiseConstraint> constraints;
    std::vector<PiecewiseChoice> choices;
};
struct PiecewiseAffineStatistics {
    std::size_t ast_nodes=0,expanded_nodes=0,candidates_created=0,peak_candidates=0;
    std::size_t constraints_created=0,choices_created=0;
};
struct PiecewiseAffineData;
class PiecewiseAffineBuilder;
class PiecewiseAffineRef {
public:
    const CheckedDefinition& definition()const noexcept;
    const SourceId& source()const noexcept;
    std::size_t root_node()const noexcept;
    const std::array<std::string,3>& lower()const noexcept;
    const std::array<std::string,3>& upper()const noexcept;
    const PiecewiseAffineLimits& limits()const noexcept;
    const std::vector<PiecewiseAffineCandidate>& candidates()const noexcept;
    const PiecewiseAffineStatistics& statistics()const noexcept;
private:
    explicit PiecewiseAffineRef(std::shared_ptr<const PiecewiseAffineData> p):data_(std::move(p)){}
    std::shared_ptr<const PiecewiseAffineData> data_;
    friend class PiecewiseAffineBuilder;
};
/// Coverage of all original function values, not feasible cells or interfaces.
/// No candidate carries a nonemptiness, dimension, material or normal claim.
enum class PiecewiseAffineState {CandidateCoverage,NotApplicable,InvalidDomain,UnresolvedDomain,Stopped};
struct PiecewiseAffineOutcome {
    PiecewiseAffineState state=PiecewiseAffineState::Stopped;
    std::optional<PiecewiseAffineRef> proof;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
};
enum class PiecewisePointState {Value,Outside,Unresolved};
struct PiecewiseAffinePointOutcome {
    PiecewisePointState state=PiecewisePointState::Unresolved;
    std::optional<std::string> value;
    std::vector<std::size_t> active;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
};
PiecewiseAffineOutcome piecewise_affine_with_work(const CheckedDefinition&,
    const PiecewiseAffineRequest&,AnalysisWork&);
/// Metered arithmetic preflight used by Cartesian candidate products. Caller
/// binds AnalysisScope; this worker allocates no candidate storage.
std::size_t piecewise_affine_product_bound(std::size_t,std::size_t,std::size_t);
/// Independent scratch, original decimal or bounded integer/integer input.
/// Optional consumer binding checks require the actual owning AST snapshot.
PiecewiseAffinePointOutcome piecewise_affine_query_with_work(const PiecewiseAffineRef&,
    const std::array<std::string,3>&,AnalysisWork&,
    const CheckedDefinition* expected_owner=nullptr,const SourceId* expected_source=nullptr);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

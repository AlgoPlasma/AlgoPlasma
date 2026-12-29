// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/planar_algebraic.hpp>
#include <variant>
namespace algoplasma::geometry::implicit::detail {
struct AnalysisWork;
struct RootRelationLimits {
    std::size_t degree=8,terms=128,input_bits=512,coefficient_bits=512,derived_bits=8192;
};
struct RootRelationTerm {std::array<unsigned,3> exponent{};std::string coefficient;};
using RootRelationPolynomial=std::vector<RootRelationTerm>;
struct RootRelationInterval {std::string lower,upper;};
struct RootRelationDivisor {
    std::size_t original_node=0;
    RootRelationPolynomial numerator;
    RootRelationInterval nonzero_range;
};
struct RootRelationSource {
    SourceId source;
    int increasing=1;
    RootRelationPolynomial numerator,denominator;
};
struct HorizontalRootOrderProof {std::string height;AlgebraicPartition partition;};
struct RootRelationAttempt {std::string positive_lambda;std::optional<RootRelationInterval> quotient_range;};
struct ResidualRootOrderProof {
    // The original definition/root owners and their closed-domain proofs remain
    // owned by OrderedRootContext. This value contains no topology or back-link.
    std::array<RootRelationSource,2> sources; // Lower root, then upper root.
    std::array<std::string,3> lower,upper;
    std::string positive_lambda;
    RootRelationPolynomial p,q,residual,denominator_product;
    RootRelationInterval denominator_range,residual_numerator_range,quotient_range;
    std::vector<RootRelationDivisor> original_divisors;
    std::vector<RootRelationAttempt> attempts;
    RootRelationLimits limits;
};
using RootOrderProof=std::variant<HorizontalRootOrderProof,ResidualRootOrderProof>;
struct RootRelationInput {
    const CheckedDefinition& definition;
    const SourceId& lower_source;
    const SourceId& upper_source;
    int lower_increasing,upper_increasing;
    const std::array<std::string,3>& lower;
    const std::array<std::string,3>& upper;
};
struct RootRelationOutcome {
    std::optional<ResidualRootOrderProof> proof;
    std::vector<Diagnostic> diagnostics;
    std::vector<RootRelationAttempt> attempts; // On success these move into proof.
    AnalysisConsumption consumption;
};
// Caller separately proves original domain, strict monotonicity and full roots.
// This function proves only the sufficient residual inequality. Private limits
// produce a healthy non-certificate; parent work/numeric errors propagate.
RootRelationOutcome prove_root_order_residual(const RootRelationInput&,AnalysisWork&,const RootRelationLimits& = {});
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

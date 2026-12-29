// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_support_detail.hpp"
#include <algoplasma/geometry/material_logic.hpp>
namespace algoplasma::geometry::implicit::detail {
/// Unknown is original three-valued evidence, never a synonym for False.
enum class RuleTruth { False,True,Unknown };
struct RuleTruthEntry { RegionTag region; MaterialId material; RuleTruth truth=RuleTruth::Unknown; };
struct RuleTruthTrace {
    MaterialInterpretation interpretation;
    std::vector<RuleTruthEntry> rules; ///< Original Region declaration order, including False rules.
};
/// Observes the original engine once. Supplied signs may be hypothetical logical
/// evidence; this result does not certify geometric reachability or source relevance.
/// A work stop clears all rules; interpretation.complete alone reports completion.
Result<RuleTruthTrace> observe_rules_with_work(const CheckedDefinition&,const std::vector<SourceEvidence>&,AnalysisWork&);
MaterialQuery execute_rules(const Definition&,const std::vector<SourceEvidence>& declaration_order);
Result<MaterialInterpretation> interpret_with_work(const CheckedDefinition&,const std::vector<SourceEvidence>&,AnalysisWork&);
Result<RuleSources> rule_sources_with_work(const CheckedDefinition&,AnalysisWork&);
Result<SurfaceInterpretation> surfaces_with_work(const CheckedDefinition&,const SourceId&,const MaterialId&,const MaterialId&,AnalysisWork&);
Result<SurfaceInterpretation> surfaces_with_work(const CheckedDefinition&,const SourceId&,const SurfaceSideEvidence&,const SurfaceSideEvidence&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/analysis_budget.hpp>
namespace algoplasma::geometry::implicit {
/// Logical evidence input only: this interpreter does not certify geometry.
struct SourceEvidence { SourceId source; Sign sign=Sign::Unresolved; Domain domain=Domain::Unresolved; std::vector<Diagnostic> diagnostics; };
struct MaterialInterpretation { MaterialQuery query; AnalysisConsumption consumption; bool complete=true; };
struct RuleSources { std::vector<SourceId> sources; AnalysisConsumption consumption; bool complete=true; std::vector<Diagnostic> diagnostics; };
struct SurfaceInterpretation { std::vector<SurfaceTag> tags; AnalysisConsumption consumption; bool complete=true; std::vector<Diagnostic> diagnostics; };
enum class SurfaceSideKind { KnownMaterial, Exterior, Unresolved };
/// Logical side evidence only. Exterior is neither a material nor a wildcard.
struct SurfaceSideEvidence {
    SurfaceSideKind kind=SurfaceSideKind::Unresolved;
    std::optional<MaterialId> material;
};
Result<MaterialInterpretation> interpret_material(const CheckedDefinition&,const std::vector<SourceEvidence>&,const AnalysisBudget& = {});
Result<RuleSources> rule_sources(const CheckedDefinition&,const AnalysisBudget& = {});
/// Filters declarations for an already certified negative/positive material pair.
Result<SurfaceInterpretation> matching_surfaces(const CheckedDefinition&,const SourceId&,const MaterialId& negative,const MaterialId& positive,const AnalysisBudget& = {});
/// Arguments always describe original source-negative/source-positive sides.
Result<SurfaceInterpretation> matching_surfaces(const CheckedDefinition&,const SourceId&,
    const SurfaceSideEvidence& negative,const SurfaceSideEvidence& positive,const AnalysisBudget& = {});
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

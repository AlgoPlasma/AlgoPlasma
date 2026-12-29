// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_logic_detail.hpp"
#include <array>
#include <memory>
#include <optional>
#include <vector>

namespace algoplasma::geometry::implicit::detail {
enum class LocalRuleContext { Face=0,Minus=1,Plus=2 };
enum class LocalRuleSupportKind { Supported,Unsupported };
struct LocalRuleSupportRequest {
    std::vector<SourceEvidence> face,minus,plus;
    std::vector<SourceId> regular_geometry_candidates;
};
struct LocalRuleSourceSlot { SourceId source;std::size_t declaration_index; };
struct LocalRuleRegion { RegionTag region;MaterialId material;std::size_t rule_index; };
struct LocalRuleSymbolBinding { std::size_t universe_index;Sign sign; };
struct LocalRuleSupportWitness {
    /// Complete assignment of U except the tested source, in U order.
    std::vector<LocalRuleSymbolBinding> other_signs;
    unsigned adjacent_region; ///< 0: actual minus Region; 1: actual plus Region.
    RuleTruth negative_truth,positive_truth;
};
struct LocalRuleSupportRecord {
    std::size_t universe_index;
    LocalRuleSupportKind kind;
    std::size_t assignments_examined;
    bool exhaustive;
    std::optional<LocalRuleSupportWitness> witness;
};
/// Counts only: a stopped outcome never publishes a partial decision or witness.
struct LocalRuleSupportProgress {
    std::size_t completed_candidates=0,completed_pairs=0;
    unsigned observations_in_current_pair=0;
};
struct LocalRuleSupportData;
class LocalRuleSupportBuilder;
class LocalRuleSupportRef {
public:
    const CheckedDefinition& definition()const noexcept;
    bool matches_definition(const CheckedDefinition&)const noexcept;
    const std::vector<LocalRuleSourceSlot>& universe()const noexcept;
    const std::array<std::vector<Sign>,3>& signs()const noexcept;
    const std::array<RuleTruthTrace,3>& actual_contexts()const noexcept;
    const std::array<LocalRuleRegion,2>& adjacent_regions()const noexcept;
    const std::vector<std::vector<Sign>>& alphabets()const noexcept;
    const std::vector<LocalRuleSupportRecord>& decisions()const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    explicit LocalRuleSupportRef(std::shared_ptr<const LocalRuleSupportData> p):data_(std::move(p)){}
    std::shared_ptr<const LocalRuleSupportData> data_;
    friend class LocalRuleSupportBuilder;
};
struct LocalRuleSupportOutcome {
    bool complete=false;
    std::optional<LocalRuleSupportRef> support;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
    LocalRuleSupportProgress progress;
};
/// Logical evidence only. The caller supplies the actual finite geometry binding.
/// Hypothetical combinations do not reclassify the actual material sides.
Result<LocalRuleSupportOutcome> local_rule_support_with_work(
    const CheckedDefinition&,const LocalRuleSupportRequest&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

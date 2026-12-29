// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/stratified_partition.hpp>
#include "analysis_budget_detail.hpp"
#include <variant>
namespace algoplasma::geometry::implicit::detail {
struct ProductData;struct AffineData;struct AlgebraicData;
using StratifiedOwner=std::variant<std::shared_ptr<const ProductData>,std::shared_ptr<const AffineData>,std::shared_ptr<const AlgebraicData>>;
struct SelectionData {
    StratifiedOwner base;
    StrictSelector selector;
    LineCompleteness completeness=LineCompleteness::Partial;
    std::vector<SelectedComponent> components;
    std::vector<SelectionBoundary> boundary;
    std::vector<std::optional<std::size_t>> membership;
    AnalysisConsumption used;
    std::vector<Diagnostic> diagnostics;
};
struct SelectionAccess {
    static StratifiedSelection selection(std::shared_ptr<const SelectionData> p){return StratifiedSelection(std::move(p));}
    static std::shared_ptr<const SelectionData> owned(const StratifiedSelection& p){return p.data_;}
};
Result<StratifiedSelection> select_owner_with_work(StratifiedOwner,StrictSelector,AnalysisWork&);
Result<SelectionPointQuery> selection_query_with_work(const StratifiedSelection&,const std::array<std::string,2>&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

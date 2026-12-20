// SPDX-License-Identifier: GPL-3.0-only
#include "root_budget_detail.hpp"
#include "implicit_support_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
RootLocationAllowance root_location_allowance(const RootSupport& root,std::size_t fiber_start,const AnalysisWork& work) {
    auto remaining=[](std::size_t limit,std::size_t used){return used>=limit?std::size_t(0):limit-used;};
    RootLocationAllowance allowance;
    allowance.steps=std::min(work.budget.line.maximum_refinement_steps,remaining_resource(work,AnalysisResource::Refinements));
    const auto& data=SupportAccess::get(root);
    allowance.interval=data.rational.empty()&&data.coefficients.empty();
    if(!allowance.interval)return allowance;
    if(!data.source)fail("CELL_ROOT_KIND","interval root lacks its original restricted source","cell root");
    auto fiber_used=work.used.evaluations>=fiber_start?work.used.evaluations-fiber_start:std::size_t(0);
    auto line_left=remaining(work.budget.line.maximum_evaluations,fiber_used);
    auto parent_left=remaining_resource(work,AnalysisResource::Evaluations);
    // The unchanged general locator performs at most two engine calls per
    // iteration. Exact rational/CORE roots above have no such engine loop.
    auto evaluation_steps=std::min(line_left,parent_left)/2;
    if(evaluation_steps<allowance.steps) {
        allowance.line_evaluation_limited=line_left<=parent_left;
        allowance.parent_evaluation_limited=parent_left<=line_left;
        allowance.steps=evaluation_steps;
    }
    return allowance;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/analysis_budget.hpp>
#include <algorithm>
#include <array>
#include <limits>
#include <optional>

namespace algoplasma::geometry::implicit::detail {

// A caller may request a starting budget for one complete grid. This is
// independent of the actual ledger, which always enforces the supplied limits.
// These counts are cumulative work records, never allocations or RSS in bytes.
enum class AnalysisRoute { Connectivity, Snapshot, Cylinder };
struct AnalysisEstimate {
    std::size_t cells{},faces{},incidences{},axis_records{},table_records{};
    AnalysisBudget suggested;
    std::size_t minimum_records() const {return axis_records+table_records;}
};

// Use the very same formula at grid construction and during estimation.
// An empty result means the physical table cannot be indexed by size_t.
inline std::optional<std::size_t> cylindrical_table_records(
    std::size_t names,std::size_t cells,std::size_t faces,std::size_t incidences,
    std::size_t sectors,std::size_t axes){
    constexpr auto cap=std::numeric_limits<std::size_t>::max();
    if(names>cap-16)return {};
    std::size_t total=0;
    const auto reserve=[&](std::size_t n,std::size_t cost){
        if(n>(cap-total)/cost)return false;
        total+=n*cost;
        return true;
    };
    if(!reserve(cells,16+names)||!reserve(faces,10+names)||!reserve(incidences,2)||
       !reserve(sectors,6)||!reserve(axes,2))return {};
    return total;
}

// For a validated decimal-edge grid. names counts grid id and version bytes.
// edge_chars includes every physical decimal knot, once per stored axis.
// No angular tokens are needed for a uniform full turn. Both Cartesian
// representations charge axis copies, even when no cut cells are produced.
inline std::optional<AnalysisEstimate> estimate_analysis(AnalysisRoute route,
    std::array<std::size_t,3> n,std::size_t names,std::size_t edge_chars,
    std::size_t expression_nodes,bool has_axis=false){
    constexpr auto cap=std::numeric_limits<std::size_t>::max();
    // The saturation sentinel stays private. Reject the whole estimate if
    // any physical count or suggested work allowance reaches that sentinel.
    const auto plus=[&](std::size_t a,std::size_t b){return b>cap-a?cap:a+b;};
    const auto times=[&](std::size_t a,std::size_t b){return a&&b>cap/a?cap:a*b;};
    const auto [i,j,k]=n;
    if(!i||!j||!k)return {};
    AnalysisEstimate result;
    const bool cylinder=route==AnalysisRoute::Cylinder;
    const auto cells=result.cells=times(times(i,j),k);
    if(cells>cap/6)return {};
    const auto axis_panel=cylinder&&has_axis?j*k:0;
    result.faces=plus(plus(3*cells,i*j),plus(j*k-axis_panel,cylinder?0:i*k));
    result.incidences=6*cells-axis_panel;
    const auto knots=plus(plus(i,k),cylinder?2:plus(j,3));
    result.axis_records=plus(plus(names,edge_chars),times(2,knots));
    if(cylinder){
        result.axis_records=plus(result.axis_records,24);
        auto table=cylindrical_table_records(names,cells,result.faces,result.incidences,j,has_axis?k:0);
        if(!table)return {};
        result.table_records=*table;
    }
    if(plus(result.axis_records,result.table_records)==cap)return {};

    // Empirical work allowances for candidate generation and exact proofs.
    // Compact grids store runs, snapshots construct per-cell arrangements.
    // Round to batches of 16 syntax nodes and allow for long identifiers.
    // No estimate changes the topology quotas or a caller's per-line caps.
    const auto batches=1+(expression_nodes?expression_nodes-1:0)/16;
    const auto units=times(batches,plus(cells,knots));
    const bool full=route==AnalysisRoute::Snapshot;
    auto& start=result.suggested;
    const auto allowance=[&](std::size_t base,std::size_t rate){return plus(base,times(units,rate));};
    start.maximum_records=plus(result.minimum_records(),
        allowance(1u<<20,full?1u<<18:cylinder?1u<<14:1u<<12));
    start.maximum_nodes=allowance(1u<<20,full?1u<<15:1u<<12);
    start.maximum_comparisons=allowance(1u<<18,full?1u<<14:1u<<11);
    start.maximum_evaluations=allowance(1u<<16,1u<<10);
    start.maximum_traces=allowance(1u<<10,128);
    start.maximum_location_calls=allowance(1u<<16,1u<<10);
    start.maximum_refinement_steps=allowance(1u<<20,1u<<10);
    start.line.maximum_refinement_steps=std::max<std::size_t>(start.line.maximum_refinement_steps,256);
    // Records have the largest base and rate on every route.
    if(start.maximum_records==cap)return {};
    return result;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)

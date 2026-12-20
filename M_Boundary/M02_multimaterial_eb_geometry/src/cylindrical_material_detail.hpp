// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_point_detail.hpp"

namespace algoplasma::geometry::implicit::detail {

struct CylindricalPureFragment {
    std::size_t cell;
    MaterialId material;
    RegionTag region;
    std::size_t component;
};
struct CylindricalPureFace {
    std::size_t grid_face;
    /// Fragment ordinals follow the two physical slots; a full-turn self-face has both.
    std::array<std::optional<CylindricalOccurrence>,2> incidences;
    bool ordinary()const noexcept{return incidences[0].has_value()&&incidences[1].has_value();}
};
struct CylindricalAlignedSupport;
struct CylindricalChannelSupport;
struct CylindricalHeightSupport;
struct CylindricalAngularSupport;
struct CylindricalPureTopology {
    CheckedDefinition definition;
    CylindricalGrid grid;
    std::shared_ptr<const Prepared> prepared;
    std::vector<std::size_t> active_sources;
    std::vector<bool> periodic_sources; ///< Indexed in the original function declaration order.
    std::vector<CylindricalPureFragment> fragments;
    std::vector<CylindricalPureFace> faces;
    std::size_t component_count=0;
    std::shared_ptr<const CylindricalAlignedSupport> aligned{};
    std::shared_ptr<const CylindricalChannelSupport> channel{};
    std::shared_ptr<const CylindricalHeightSupport> height{};
    std::shared_ptr<const CylindricalAngularSupport> angular{};
};

/// Publishes a complete pure geometry only when the original rule certifies every closed cell.
Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_pure_with_work(
    const CheckedDefinition&,const CylindricalGridRequest&,AnalysisWork&);
Result<FunctionRange> cylindrical_pure_source_with_work(
    const CylindricalPureTopology&,const SourceId&,const CylindricalPoint&,AnalysisWork&);
Result<FunctionRange> cylindrical_pure_source_with_work(
    const CylindricalPureTopology&,const SourceId&,const CylindricalPointAddress&,AnalysisWork&);
}

// 2026-12-02 17:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 01:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)

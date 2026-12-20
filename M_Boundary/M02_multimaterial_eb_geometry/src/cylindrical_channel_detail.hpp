// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_channel_proof.hpp"
#include "cylindrical_material_detail.hpp"

namespace algoplasma::geometry::implicit::detail {

struct CylindricalChannelFragment {
    std::size_t host;
    MaterialId material;
    std::vector<RegionTag> regions;
    std::vector<std::size_t> cells;
    std::vector<std::size_t> faces;
};
struct CylindricalChannelPiece {
    std::size_t grid_face;
    int orientation=1; ///< Relative to the native increasing-axis normal.
    std::optional<SourceId> source={};
    int source_to_face=1;
};
struct CylindricalChannelFace {
    std::optional<std::size_t> host;
    std::array<std::optional<std::size_t>,2> fragments;
    std::optional<SourceId> source; ///< Common original reference, if shared by all pieces.
    std::vector<SurfaceTag> tags;
    std::vector<CylindricalChannelPiece> pieces;
    bool embedded()const noexcept{return pieces.front().source.has_value();}
};
struct CylindricalChannelSupport {
    CylindricalGrid host;
    CylindricalRZProof proof;
    std::vector<CylindricalChannelFragment> fragments;
    std::vector<CylindricalChannelFace> faces;
};
enum class CylindricalChannelAdmission { Orthogonal,HostRadialSquare };
Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_channel_with_work(
    const CheckedDefinition&,const CylindricalGridRequest&,AnalysisWork&,const std::vector<Rational>& support={},unsigned support_axis=0,
    CylindricalChannelAdmission=CylindricalChannelAdmission::Orthogonal,CylindricalCapProbe* cap_probe=nullptr);
Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_active_channel_with_work(
    const CheckedDefinition&,const CylindricalGridRequest&,const std::vector<bool>& active_hosts,AnalysisWork&);

}

// 2026-12-02 23:45 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-03 14:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 17:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)

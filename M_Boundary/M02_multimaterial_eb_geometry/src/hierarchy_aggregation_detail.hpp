// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_topology_detail.hpp"
#include <map>

namespace algoplasma::geometry::implicit::detail {
enum class HierarchyPurpose { MLInheritance, MGCoarsening };
enum class HierarchySideKind { ParentFragment, OtherFineFragment, PhysicalExterior, NeedsNeighbor };
enum class HierarchyFaceDisposition { Retained, Internalized };
struct HierarchyLimits {
    std::size_t cells=65536,fragments=65536,faces=131072,relations=1048576,identity_bytes=16777216;
};
struct HierarchyAggregationRequest {
    HierarchyPurpose purpose;
    std::string source_identity,source_signature,geometry_version;
    LayerKey source_layer;
    /// Explicit registration of a standalone ML0/MG0 discovery graph at this logical level.
    bool standalone_source=false;
    CartesianGrid3 parent_grid;
    std::array<std::int64_t,3> parent_index,first_fine;
    std::array<std::size_t,3> ratio;
    std::vector<ImplicitCellId> effective_cells;
    HierarchyLimits limits;
};
struct HierarchyShellFace {
    int axis,side; ///< Low (−1) or high (+1) side of the exact parent cell.
    bool physical_exterior;
};
struct HierarchyFaceSide {
    HierarchySideKind kind;
    ImplicitFaceSide original;
    std::optional<std::size_t> parent_fragment;
};
struct HierarchyFaceRecord {
    ImplicitFaceId source;
    GeometricFaceRef geometry;
    FaceRole original_role;
    ImplicitFaceDirection direction;
    HierarchyFaceDisposition disposition;
    std::optional<HierarchyShellFace> shell;
    std::array<HierarchyFaceSide,2> sides;
};
struct HierarchyVolumePiece {
    ImplicitFragmentId source;
    ImplicitCellId cell;
    FragmentVolumeRef volume;
};
struct HierarchyFragment {
    MaterialId material;
    std::vector<HierarchyVolumePiece> pieces;
    std::vector<std::size_t> retained_faces,internalized_faces;
};
struct HierarchyAggregation {
    ImplicitTopologySnapshot source;
    HierarchyPurpose purpose;
    LayerKey actual_source_layer,source_layer;
    FragmentCellScope parent;
    GridCellRange fine_range;
    std::array<std::size_t,3> ratio;
    std::string layout_key; ///< Identity also includes the owned original source namespace and signature.
    std::vector<ImplicitCellId> cells;
    std::vector<HierarchyFragment> fragments;
    std::map<std::size_t,std::size_t> source_to_parent; ///< Source fragment ordinal → local parent region.
    std::vector<HierarchyFaceRecord> faces;
    AnalysisConsumption consumption;
    bool same_identity(const HierarchyAggregation& other)const noexcept{
        return layout_key==other.layout_key&&source.identity_key()==other.source.identity_key()&&
            source.signature()==other.source.signature();
    }
};
Result<std::shared_ptr<const HierarchyAggregation>> aggregate_hierarchy_parent_with_work(
    const ImplicitTopologySnapshot&,const HierarchyAggregationRequest&,AnalysisWork&);
Result<FragmentPointQuery> hierarchy_volume_query_with_work(
    const HierarchyAggregation&,std::size_t,const PhysicalPoint&,AnalysisWork&);
}

// 2026-12-02 18:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

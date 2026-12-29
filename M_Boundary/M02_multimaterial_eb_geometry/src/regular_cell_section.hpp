// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "cartesian_cell_detail.hpp"
#include <algoplasma/geometry/cartesian_faces.hpp>
#include <map>

namespace algoplasma::geometry::implicit::detail {

/// Both partitions belong to the original physical lower and upper planes.
struct RegularCellSection {
    std::array<PlanarPartition,2> caps;
    std::array<PlanarAreaSupport,2> volumes; // negative, positive
    std::size_t pure_end;
    Sign pure_sign;
    CellMonotonicity fiber;

    std::size_t cut_end() const noexcept { return 1-pure_end; }
    const PlanarAreaSupport& root_projection() const noexcept {
        return volumes[pure_sign==Sign::Negative?1:0];
    }
};

struct RegularCellSectionOutcome {
    std::optional<RegularCellSection> section;
    std::array<std::optional<CellBackendAttempt>,2> attempts;
    std::array<bool,2> reused_caps{};
    std::optional<std::size_t> stopped_end;
    std::vector<Diagnostic> diagnostics;
};

/// The serial cell phase is the sole writer. Only actual interior grid faces are indexed.
struct RegularCellCapCache {
    struct Less {
        bool operator()(const GridFaceKey& a,const GridFaceKey& b)const{charge_comparison();return a<b;}
    };
    std::map<GridFaceKey,PlanarPartition,Less> faces;
};
struct RegularCellCapUse {
    RegularCellCapCache& cache;
    const CellKey& cell;
    std::array<std::array<bool,2>,3> interior;
};

/// Uses the validated closed-cell range and its already selected fiber axis.
RegularCellSectionOutcome regular_cell_section_with_work(const CellContext&,AnalysisWork&,
    const RegularCellSection* paid_neighbor=nullptr,const RegularCellCapUse* grid=nullptr);
Result<CellPartition> cell_with_regular_caps(const CheckedDefinition&,CellRequest,AnalysisWork&,
    SingleSourceMaterialQuota*,const RegularCellCapUse*);
struct FacesInput;
FaceAssemblyCell grid_cell_with_regular_caps(const FacesInput&,std::size_t,AnalysisWork&,FaceAssemblyFailure&,
    SingleSourceMaterialQuota*,std::optional<FaceAssemblyCell>*,RegularCellCapCache*);
/// Signs are ordered by physical coordinate for the original fiber root factory.
std::array<Sign,2> regular_cell_endpoint_signs_with_work(const RegularCellSection&,
    const std::array<std::string,2>&,AnalysisWork&);
TraceKey regular_cell_endpoint_key(const CellMonotonicity&,bool physical_upper);

const PlanarPartition* matching_regular_cell_cap(const RegularCellSection&,const CheckedDefinition&,
    const SourceId&,const FaceChart&,AnalysisWork&);

struct RegularCellLiftPoint {
    std::size_t planar_point;
    std::array<BoundaryPointCoordinate,3> coordinates;
    std::optional<TraceKey> endpoint;
};
struct RegularCellLift {
    std::array<std::optional<RegularCellLiftPoint>,2> points;
    std::optional<TraceKey> endpoint;
    std::optional<RectangleEdge> side;
    int parameter_axis=-1;
};

/// Lifts one certified original occurrence from the cut cap area of this cell.
/// A caller with a registered physical edge can supply the corner fiber root from its inventory.
RegularCellLift regular_cell_lift_with_work(const CellContext&,const RegularCellSection&,
    const AreaBoundaryRef&,AnalysisWork&,bool locate_corners=true);
/// A finite side arc queries a unique original fiber only within its certified side interval.
std::optional<RootSupport> regular_cell_side_root_with_work(const CellContext&,const RegularCellSection&,
    const AreaBoundaryRef&,const std::string& parameter,AnalysisWork&);

} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "curved_rim_topology.hpp"
#include "independent_section_proof.hpp"
#include "coupled_section_detail.hpp"
#include "mother_geometry_detail.hpp"
#include "curve_view_detail.hpp"
#include <tuple>

namespace algoplasma::geometry::implicit::detail {
struct SectionArea {
    Sign sign;
    std::optional<std::size_t> cap;
    std::vector<AlgebraicDirectedUse> boundary;
    std::size_t footprint=0;
};
struct SectionArc {
    std::size_t stratum;
    std::array<std::optional<std::size_t>,2> area; // Left, right, relative to native parameter.
    std::optional<RectangleEdge> wall;
    std::optional<std::size_t> branch;
};
struct SectionAreaIncidence {
    std::optional<std::size_t> interior;
    std::vector<std::size_t> closure;
};
struct SectionAtlas {
    AlgebraicPartition partition;
    std::vector<SectionArea> areas;
    std::vector<SectionArc> arcs;
    std::vector<std::optional<std::size_t>> arc_index;
    std::vector<SectionAreaIncidence> membership;
};
struct ProjectedAddress {std::size_t footprint,stratum;};
struct ProjectedPoint {ProjectedAddress native;Sign sign;};
struct SectionLine {
    int normal; // Local projected axis.
    std::size_t knot,tangent_cell;
    bool operator==(const SectionLine& other)const noexcept{
        return std::tie(normal,knot,tangent_cell)==std::tie(other.normal,other.knot,other.tangent_cell);
    }
    bool operator!=(const SectionLine& other)const noexcept{return !(*this==other);}
};
struct ProjectedArc {
    ProjectedAddress native;
    std::array<std::optional<std::size_t>,2> area;
    std::array<std::size_t,2> ends;
    std::optional<SectionLine> wall;
    std::optional<std::size_t> branch;
    std::optional<ProjectedAddress> other;
};
struct ProjectedAtlas {
    AlgebraicPartition partition;
    std::vector<std::optional<std::size_t>> points,arcs;
    std::vector<SectionAreaIncidence> membership;
    std::array<std::vector<std::size_t>,4> walls;
};
struct SectionGrid {
    std::array<int,2> axes;
    std::array<std::size_t,2> shape;
    std::vector<ProjectedAtlas> atlases;
    std::vector<SectionArea> areas;
    std::vector<ProjectedPoint> points;
    std::vector<ProjectedArc> arcs;
    std::size_t matched_endpoints=0; // Shared-wall proofs already charged to the complex.
    bool has_isolated_points=false;
};
bool regular_section_joint(const AlgebraicPartition&,std::size_t point,std::size_t first_arc,
                           std::size_t second_arc,AnalysisWork&);
SectionGrid make_section_grid(const SeparableSectionProof&,const ExactGridDescriptor&,std::size_t maximum_candidates,
    std::size_t maximum_proofs,AnalysisWork&,std::size_t connectivity_workers=0);

enum class SweepPatchKind { Area, Side };
enum class SweepEdgeKind { Horizontal, Vertical };
struct SweepEdge {
    SweepEdgeKind kind;
    std::size_t stratum,level;
    bool operator==(const SweepEdge& x)const noexcept{return kind==x.kind&&stratum==x.stratum&&level==x.level;}
    bool operator<(const SweepEdge& x)const noexcept{return std::tie(kind,stratum,level)<std::tie(x.kind,x.stratum,x.level);}
};
struct SweepPoint {
    std::size_t stratum,level;
    bool operator==(const SweepPoint& x)const noexcept{return stratum==x.stratum&&level==x.level;}
    bool operator<(const SweepPoint& x)const noexcept{return std::tie(level,stratum)<std::tie(x.level,x.stratum);}
};
struct SweepPatch {
    SweepPatchKind kind;
    std::size_t stratum,level; // Area index at a level, or arc index across a slab.
    std::optional<std::size_t> branch; // Original cap or side branch by kind.
    bool independent_axis=false; ///< This finite cap uses the other original source.
};
struct SweepAngle {SweepEdge edge;int direction;};
struct SweepFeature {
    std::optional<SweepPoint> point;
    std::vector<SweepAngle> spans;
};
struct SweepVolumeAtom {std::size_t area,slab;};
struct SectionSweepGeometry {
    std::shared_ptr<const SeparableSectionProof> proof;
    SectionGrid atlas;
    std::vector<std::string> levels; ///< Canonical exact rational positions, including an interior cut.
    std::vector<SweepPatch> patches;
    std::vector<SweepFeature> features;
    std::vector<std::vector<SweepVolumeAtom>> bodies;
    std::vector<FragmentCellScope> scopes;
    std::vector<std::size_t> body_cells;
    std::vector<std::vector<std::size_t>> cell_bodies;
    std::optional<IndependentSectionAxis> independent{};
    std::shared_ptr<const CoupledSectionProof> coupled{};
};

const SourceId& sweep_patch_source(const SectionSweepGeometry&,const SweepPatch&) noexcept;

std::optional<Result<ImplicitTopologyOutcome>> try_section_sweep_with_work(const CheckedDefinition&,
    const ImplicitTopologyRequest&,const MaterialTopologyRequest*,BoundaryComplexOutcome&,AnalysisWork&,
    const AnalysisConsumption&,SingleSourceMaterialQuota*,const FaceExecutionReport* prior_execution=nullptr);
Result<FiniteFaceQuery> sweep_face_query(const FiniteFaceSupportRef&,const MotherFaceAddress&,const MotherP3&,AnalysisWork&);
Result<FragmentPointQuery> sweep_volume_query(const MotherVolumeAddress&,const MotherP3&,AnalysisWork&);
Result<PiecewiseFeatureQuery> sweep_feature_query(const MotherFeatureAddress&,const MotherP3&,AnalysisWork&);
Result<BoundaryPosition> sweep_point_position(const MotherFeatureAddress&,const std::string&,AnalysisWork&);
void sweep_build_curve_view(CurveViewData&,const MotherFeatureAddress&,AnalysisWork&);
void sweep_chart_location(CurveChartLocation&,const MotherFeatureAddress&,std::size_t,const std::string*,ChartEnd,
    const std::string&,AnalysisWork&);
Result<FiniteOriginalNormalQuery> sweep_normals_with_work(const FiniteFaceSupportRef&,const MotherFaceAddress&,
    const MotherP3&,const NormalQueryRequest&,AnalysisWork&);
Result<FiniteSourceQuery> sweep_source_with_work(const SeparableSectionProof&,const MotherP3&,AnalysisWork&);
Result<FiniteSourceQuery> sweep_branch_with_work(const SeparableSectionProof&,bool,std::size_t,const MotherP3&,AnalysisWork&);
std::array<SweepPoint,2> sweep_edge_endpoints(const SectionSweepGeometry&,const SweepEdge&);
}

// 2026-12-01 22:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:38 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:48 +0800 | Kunpeng Zhong | edit (Codex-assisted)

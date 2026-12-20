// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "adaptive_curve_restrictions.hpp"
#include "adaptive_region_components.hpp"
#include "mother_geometry_fwd.hpp"

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveMotherPatch {
    std::size_t leaf,original; // Leaf-local EB surface or finite face patch.
    std::optional<std::size_t> finite_face;
    std::optional<std::size_t> physical_plane; // 2 * axis + (upper ? 1 : 0).
    std::array<std::optional<std::size_t>,2> volumes;
    std::variant<RootSurfaceSupport,FacePatchSupport> support;
};

struct AdaptiveMotherFace {
    std::optional<std::size_t> physical_plane;
    std::array<std::optional<std::size_t>,2> volumes; // EB negative/positive, exterior low/high.
    std::array<int,2> sigma{1,-1};
    std::vector<std::size_t> patches;
};

struct AdaptiveMotherExteriorSeam {
    int parameter_axis;
    std::array<AlgebraicRootAddress,2> limits;
    std::array<std::size_t,2> boundaries; // Original area boundary offsets in the two owning patches.
    std::size_t interface_face;
};

struct AdaptiveMotherSeam {
    std::array<std::size_t,2> patches;
    std::variant<std::size_t,AdaptiveMotherExteriorSeam> support; // Finite adaptive curve ID or strict exterior interval.
};

struct AdaptiveMotherShellBoundary {
    std::size_t patch,occurrence;
    int normal,parameter_axis;
    std::string fixed;
    std::array<AlgebraicRootAddress,2> limits;
};

struct AdaptiveMotherEdgeAddress {
    int axis;
    std::array<std::string,3> fixed; // Canonical exact fixed coordinates; active slot empty.
    std::array<AlgebraicRootAddress,2> limits;
};

struct AdaptiveMotherEdgeStar {
    AdaptiveMotherEdgeAddress edge;
    std::array<std::size_t,4> rays; // Actual finite curve piece IDs, indexed by transverse normal and ray side.
    std::array<std::size_t,4> leaves; // Actual quadrants, first transverse high bit then second.
    std::array<std::optional<std::size_t>,4> halves; // EB patch IDs in the two opposite actual quadrants.
    std::array<Bounds,2> transverse_derivatives;
};

struct AdaptiveMotherWallLine {
    AdaptiveMotherEdgeAddress edge;
    std::size_t plane,root_ray,inside_ray;
    std::array<std::size_t,2> wall_rays; // Real finite occurrences on the two transverse sides of the wall.
    std::array<std::size_t,2> leaves; // Real interior leaves, ordered by the wall's transverse coordinate.
    Bounds wall_derivative;
};

struct AdaptiveMotherFacesOutcome {
    explicit AdaptiveMotherFacesOutcome(AdaptiveRegionPartitionRef source):regions(std::move(source)){}
    AdaptiveRegionPartitionRef regions;
    std::vector<AdaptiveMotherPatch> patches;
    std::vector<AdaptiveMotherFace> faces;
    std::vector<AdaptiveMotherSeam> seams;
    std::vector<AdaptiveMotherEdgeStar> edge_stars;
    std::vector<AdaptiveMotherWallLine> wall_lines;
    std::vector<std::size_t> parent;
    std::vector<std::vector<std::size_t>> eb_source; // Indexed by leaf and its actual surface.
    std::vector<std::vector<std::size_t>> exterior_source; // Indexed by finite face and its actual area patch.
    std::vector<std::vector<AdaptiveMotherShellBoundary>> shell_boundaries;
    std::optional<std::size_t> failed_face;
    std::optional<AdaptiveMotherEdgeAddress> failed_edge_star;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
    bool complete=false;
};

Result<AdaptiveMotherFacesOutcome> build_adaptive_mother_faces_with_work(
    const AdaptiveLeafFacesOutcome&,const AdaptiveRegionPartitionRef&,const AdaptiveCurveOutcome&,
    const MotherTopologyRequest&,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

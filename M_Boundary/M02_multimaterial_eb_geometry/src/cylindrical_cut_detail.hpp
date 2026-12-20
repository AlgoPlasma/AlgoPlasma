// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_section_proof.hpp"
#include <algoplasma/geometry/planar_algebraic.hpp>

namespace algoplasma::geometry::implicit::detail {
struct CylindricalSectionArea {
    MaterialId material;
    RegionTag region;
    std::vector<CylindricalLocation> membership; ///< Closed owner incidence by native stratum.
};
struct CylindricalSectionFootprint {
    AlgebraicPartition partition;
    std::array<std::optional<CylindricalSectionArea>,2> areas; ///< Original negative then positive.
};
enum class CylindricalCutFaceKind { Embedded, Radial, Angular, Axial };
struct CylindricalCutFace {
    CylindricalCutFaceKind kind;
    std::optional<std::size_t> grid_face;
    std::size_t sector,level; ///< Axial knot on caps and slab index on extruded faces.
    std::size_t area=0;
    std::vector<std::size_t> arcs; ///< Actual owner-local CAD strata for extruded faces.
    std::vector<std::size_t> other_arcs; ///< Additional canonical low-sector scope on a common ray.
    std::optional<std::array<Rational,2>> radius; ///< Exact interval on angular openings.
    std::array<std::optional<std::size_t>,2> incidences;
    bool multiple_circle_runs=false;
};
struct CylindricalCutIncidence {
    std::size_t fragment,face;
    int sigma;
};
struct CylindricalCutFragment {
    std::size_t cell,area,component;
    std::vector<std::size_t> incidences;
};
struct CylindricalCutTopology {
    CheckedDefinition definition;
    CylindricalGrid grid;
    CylindricalSectionPlane plane;
    ::algoplasma::geometry::implicit::Prepared prepared;
    std::vector<CylindricalSectionFootprint> footprints;
    std::vector<CylindricalCutFragment> fragments;
    std::vector<CylindricalCutFace> faces;
    std::vector<CylindricalCutIncidence> incidences;
    std::size_t component_count=0;
};
/// Actual four quarter-disk sections and their vertical extrusion. Face slots follow the
/// background directions, except EB slots follow the sign of the actual original source.
Result<std::shared_ptr<const CylindricalCutTopology>> build_cylindrical_cut_with_work(
    const CheckedDefinition&,const CylindricalGridRequest&,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_cut_fragment_location_with_work(
    const CylindricalCutTopology&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_cut_face_location_with_work(
    const CylindricalCutTopology&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
Result<Box> cylindrical_cut_face_normal_with_work(
    const CylindricalCutTopology&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
struct CylindricalCutSourceRange {
    FunctionRange original;
    Box physical_gradient;
};
Result<CylindricalCutSourceRange> cylindrical_cut_source_with_work(
    const CylindricalCutTopology&,const SourceId&,const CylindricalPointAddress&,AnalysisWork&);
AlgebraicRootAddress cylindrical_rational_root(const Rational&);
std::vector<CylindricalSectionFootprint> cylindrical_footprints(
    const CheckedDefinition&,const CylindricalGrid&,const CylindricalSectionPlane&,AnalysisWork&);
}

// 2026-12-02 17:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

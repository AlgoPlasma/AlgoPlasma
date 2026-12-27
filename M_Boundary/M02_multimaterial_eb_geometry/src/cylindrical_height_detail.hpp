// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_height_proof.hpp"
#include "cylindrical_material_detail.hpp"

namespace algoplasma::geometry::implicit::detail {

enum class CylindricalHeightTrim { Whole, Below, Above, Surface };
struct CylindricalHeightSpan {
    std::size_t lower,upper;
    explicit operator bool()const noexcept{return lower<upper;}
};
struct CylindricalHeightFace {
    CylindricalHeightTrim trim;
    std::size_t carrier; // Actual background face, or actual owner cell for Surface.
    std::array<std::optional<std::size_t>,2> fragments;
    std::optional<CylindricalHeightSpan> span{}; ///< Certified radial or angular projection, according to the proof.
    std::optional<CylindricalHeightSpan> trace{}; ///< Lifted part of the boundary on a background side opening.
    std::optional<std::size_t> chord_edge{}; ///< A connected side patch backed by part of a native lateral face.
    std::optional<std::size_t> chord_region{}; ///< One physical projected region of this face's annular sector.
    std::vector<std::size_t> chord_edges{}; ///< Complete lateral support for a native annular side.
    std::optional<std::size_t> chord_component{}; ///< Connected projection after eliminating internal band subdivisions.
};
struct CylindricalMeridian;
namespace polar {struct Atlas;}
struct CylindricalHeightSupport {
    CylindricalHeightProof proof;
    std::vector<CylindricalHeightTrim> volumes;
    std::vector<CylindricalHeightFace> faces;
    std::vector<std::optional<std::size_t>> volume_chord_regions{};
    std::vector<std::optional<std::size_t>> volume_chord_components{};
    std::vector<CylindricalHeightChordComponent> chord_components{};
    std::shared_ptr<const CylindricalMeridian> meridian{};
    std::shared_ptr<const polar::Atlas> polar{};
};
Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_height_with_work(
    const CheckedDefinition&,const CylindricalGridRequest&,AnalysisWork&);
enum class HeightContact { Axisymmetric, CompleteCaps, RectangularBlock };
Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_active_height_with_work(
    const CheckedDefinition&,const CylindricalGridRequest&,const std::vector<bool>&,AnalysisWork&,HeightContact);
bool cylindrical_height_is_axisymmetric(const CylindricalHeightProof&);
Result<CylindricalPointLocation> cylindrical_height_volume_with_work(const CylindricalPureTopology&,
    std::size_t,const CylindricalPointAddress&,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_height_face_with_work(const CylindricalPureTopology&,
    std::size_t,const CylindricalPointAddress&,AnalysisWork&);
/// Original sign is exact or separated by directed intervals. Ambiguity is a retryable diagnostic.
Sign cylindrical_height_sign(const CylindricalHeightLaw&,const CylindricalPointAddress&,AnalysisWork&);
bool cylindrical_height_contains(const CylindricalHeightLaw&,CylindricalHeightTrim,Sign) noexcept;
bool cylindrical_chord_lateral_edge(const CylindricalHeightChordEdge&,const CylindricalFace&) noexcept;
/// Sign of query radius minus this endpoint's radius, on its actual ray.
int cylindrical_chord_radius_order(const CylindricalHeightProof&,const CylindricalGrid&,std::size_t,
    const CylindricalPointAddress&,AnalysisWork&);
CylindricalLocation cylindrical_chord_edge_location(const CylindricalHeightProof&,const CylindricalGrid&,
    std::size_t,const CylindricalPointAddress&,AnalysisWork&,const std::array<std::size_t,2>* limits=nullptr);
}

// 2026-12-26 17:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)

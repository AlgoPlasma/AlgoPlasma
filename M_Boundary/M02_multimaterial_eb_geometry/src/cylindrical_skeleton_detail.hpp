// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_cut_detail.hpp"
#include "cylindrical_material_detail.hpp"
#include <variant>

namespace algoplasma::geometry::implicit::detail {

struct CylindricalNativeVertex {
    std::size_t sector,stratum;
};
struct CylindricalSquaredProjection {
    Rational radius_squared;
    CylindricalTurn turn;
};
struct CylindricalAngularProjection {
    Rational radius;
    std::size_t knot; ///< Interior ray of the certified angular partition.
};
struct CylindricalChordProjection {
    std::size_t vertex; ///< Original bounded vertex in the offset chord certificate.
    std::optional<Rational> radius_squared;
};
struct CylindricalProjectedPoint {
    std::optional<CylindricalPoint> polar; ///< Height is zero in the planar projection.
    std::optional<CylindricalNativeVertex> native;
    std::optional<SourceId> source_zero={}; ///< Original zero locus through this exact projected point.
    std::optional<std::size_t> height_cap={}; ///< On the actual height surface at this exact axial knot.
    std::optional<CylindricalSquaredProjection> squared={}; ///< Height intersection, including a nonrational radius.
    std::optional<CylindricalAngularProjection> angular={};
    std::optional<CylindricalChordProjection> chord={};
};
enum class CylindricalProjectedCurveKind { Ray, Circle, Chord };
struct CylindricalProjectedCurve {
    CylindricalProjectedCurveKind kind;
    std::size_t sector;
    std::array<std::optional<std::size_t>,2> endpoints;
    std::vector<std::size_t> contacts; ///< A true occurrence in the open/closed curve interior.
    std::vector<std::size_t> native_arcs;
    std::optional<Rational> radius_squared;
    std::vector<std::size_t> cut_faces; ///< Actual extrusion faces by axial slab, if present.
    std::optional<SourceId> source_zero={}; ///< True original source on the full projected chord.
    std::optional<bool> angular_above={}; ///< Short circle arc on one strict side of the middle cap.
    std::optional<std::size_t> height_cap={}; ///< This complete ray lifts to an actual axial grid level.
    std::optional<std::size_t> chord_edge={};
    std::optional<std::array<std::size_t,2>> chord_limits={}; ///< Finite closure across merged intervals on the same physical carrier.
};
enum class CylindricalFeatureKind { Horizontal, Vertical, HeightTrace, VerticalBelowHeight, VerticalAboveHeight };
struct CylindricalSkeletonCurve {
    CylindricalFeatureKind kind;
    std::size_t projected,level;
    std::array<std::optional<std::size_t>,2> endpoints;
    std::vector<std::size_t> contacts;
    std::vector<std::size_t> uses;
    bool height_source=false;
};
struct CylindricalSkeletonPoint {
    std::size_t projected,level;
    std::vector<std::size_t> uses;
};
enum class CylindricalFeatureRelation { Boundary, Interior };
struct CylindricalSkeletonEdgeUse {
    std::size_t face,curve;
    CylindricalFeatureRelation relation;
    int direction=0; ///< +/− on boundary; zero for an interior association.
    bool crease=false; ///< A true change of tangent plane within one formal face.
};
struct CylindricalSkeletonBranch {
    std::size_t edge_use;
    std::optional<std::size_t> end; ///< Empty for a real interior contact, such as the full-turn seam.
    int parameter_direction;
};
struct CylindricalSkeletonPointUse {
    std::size_t face,point;
    CylindricalFeatureRelation relation;
    std::vector<CylindricalSkeletonBranch> branches;
};
struct CylindricalSkeletonFace {
    std::vector<std::size_t> edges,points;
};
using CylindricalSkeletonOwner=std::variant<std::shared_ptr<const CylindricalPureTopology>,
    std::shared_ptr<const CylindricalCutTopology>>;
struct CylindricalSkeleton {
    CylindricalSkeletonOwner geometry;
    std::vector<CylindricalProjectedPoint> projected_points;
    std::vector<CylindricalProjectedCurve> projected_curves;
    std::vector<CylindricalSkeletonPoint> points;
    std::vector<CylindricalSkeletonCurve> curves;
    std::vector<CylindricalSkeletonFace> faces;
    std::vector<CylindricalSkeletonEdgeUse> edge_uses;
    std::vector<CylindricalSkeletonPointUse> point_uses;
    std::vector<std::size_t> ordinary_face_rows{}; ///< Selected true native grid faces in a finite geometry-only view.
    bool joined_horizontal_intervals=false;
};
Result<std::shared_ptr<const CylindricalSkeleton>> build_cylindrical_skeleton_with_work(
    CylindricalSkeletonOwner,AnalysisWork&);
Result<std::shared_ptr<const CylindricalSkeleton>> build_cylindrical_ordinary_face_view_with_work(
    std::shared_ptr<const CylindricalPureTopology>,std::vector<std::size_t> native_faces,CylindricalAxis,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_skeleton_point_location_with_work(
    const CylindricalSkeleton&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_skeleton_curve_location_with_work(
    const CylindricalSkeleton&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
/// Borrowed original source binding, valid while the owning skeleton survives.
const SourceId* cylindrical_skeleton_curve_source(const CylindricalSkeleton&,std::size_t) noexcept;
struct CylindricalFeaturePosition {
    bool target_reached=false;
    std::array<std::string,3> lower,upper;
    std::vector<Diagnostic> diagnostics;
};
Result<CylindricalFeaturePosition> cylindrical_skeleton_point_position_with_work(
    const CylindricalSkeleton&,std::size_t,const std::string& maximum_width,AnalysisWork&);

}

// 2026-12-02 18:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 01:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 12:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-03 12:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

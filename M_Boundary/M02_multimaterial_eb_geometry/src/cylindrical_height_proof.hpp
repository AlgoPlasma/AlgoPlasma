// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_point_detail.hpp"

namespace algoplasma::geometry::implicit::detail {

using CylindricalHeightInterval=std::array<Rational,2>;
struct CylindricalHeightLaw {
    SourceId source;
    Rational axial;
    Rational constant,x,y,radial_squared,anisotropy,xy;
    // F = axial*z + constant + x*X + y*Y + radial_squared*r²
    //     + anisotropy*(X²-Y²) + xy*X*Y. Coefficients retain original magnitude.
};
struct CylindricalHeightMaterial {
    MaterialId material;
    RegionTag region;
};
struct CylindricalHeightKnot {
    Rational radius_squared,height;
    std::optional<std::size_t> axial_level; ///< Exact h(r) on a real axial grid edge.
};
struct CylindricalHeightRadialPartition {
    std::vector<CylindricalHeightKnot> knots;
    std::vector<std::size_t> host_radial_knots;
    std::vector<std::optional<std::size_t>> cap_radii;
};
struct CylindricalHeightAngularKnot {
    std::size_t sector; ///< Native ray ordinal, or the containing sector of an interior ray.
    bool on_interface; ///< All positive radii on the ray have height equal to the middle grid edge.
    std::optional<std::array<Rational,2>> inserted_ray; ///< Oriented XY direction when strictly inside the sector.
};
struct CylindricalHeightAngularSector {
    std::size_t first,last; ///< Ordered projected knots. The final upper knot wraps to zero.
    std::array<std::optional<std::size_t>,2> bands; ///< Below/above the middle edge, each a knot and its successor.
};
struct CylindricalHeightAngularPartition {
    CylindricalHeightInterval height;
    std::vector<CylindricalHeightAngularKnot> knots;
    std::vector<CylindricalHeightAngularSector> sectors;
};
struct CylindricalChordSquaredXY {
    std::array<Rational,2> square;
    std::array<int,2> sign; ///< Each physical coordinate is sign * sqrt(square).
};
struct CylindricalChordNativeRay {
    CylindricalTurn turn;
    std::optional<std::size_t> radial_interval; ///< Strict interior root on the original cutoff, otherwise a fixed circle.
    std::optional<std::array<CylindricalHeightInterval,2>> xy{}; ///< Immutable verified original-root enclosure.
    int quadratic_branch=0; ///< Signed fixed Cartesian coordinate of an original parabolic cap secant.
};
struct CylindricalHeightChordPoint {
    std::array<Rational,2> base,radical; ///< Physical XY = base + radical * sqrt(discriminant), unless squared_xy is present.
    std::optional<Rational> radius_squared;
    std::optional<CylindricalChordSquaredXY> squared_xy{};
    std::optional<CylindricalChordNativeRay> ray{};
    bool axis()const noexcept{return radius_squared&&*radius_squared==0;}
};
enum class CylindricalHeightChordEdgeKind {Ray,Circle,Chord};
struct CylindricalHeightChordEdge {
    CylindricalHeightChordEdgeKind kind;
    std::size_t carrier; ///< Angular knot for a ray, containing host sector otherwise.
    std::array<std::size_t,2> endpoints;
    bool above{}; ///< Strict height side along a ray or circle segment.
    std::optional<std::size_t> radial{}; ///< Fixed radial knot on a circle, host interval on a ray or chord.
    std::size_t band{}; ///< Strict axial band of a ray or circle segment, in an annular projection.
    std::optional<std::size_t> cap{}; ///< Actual fixed axial grid edge on a chord.
};
struct CylindricalHeightChordUse {
    std::size_t edge;
    bool forward;
};
struct CylindricalHeightChordRegion {
    std::size_t band;
    std::vector<CylindricalHeightChordUse> boundary;
    std::array<std::size_t,2> angular_limits; ///< Points carrying the two extreme physical rays.
};
struct CylindricalHeightChordComponent {
    std::vector<std::size_t> regions;
    std::vector<CylindricalHeightChordUse> boundary;
    std::array<std::size_t,2> angular_limits;
};
struct CylindricalHeightChordPartition {
    CylindricalHeightInterval height;
    std::size_t cap;
    Rational discriminant;
    std::vector<CylindricalHeightChordPoint> points;
    std::vector<CylindricalHeightChordEdge> edges;
    /// Counterclockwise closures of positive-area projections, below/above the actual cap height.
    std::array<std::array<std::vector<CylindricalHeightChordUse>,2>,4> sectors;
    /// The radial case stores all connected regions of each true annular sector.
    std::vector<std::vector<std::vector<CylindricalHeightChordRegion>>> rings{};
    std::vector<Rational> point_discriminants{};
    std::vector<std::size_t> caps{}; ///< Actual axial grid edge ordinals delimiting the bands.
    std::vector<std::optional<std::size_t>> point_caps{};
    std::optional<std::size_t> parabolic_coordinate{}; ///< The fixed coordinate on each projected parabolic chord.

    bool joined_regions()const noexcept{return caps.size()>1||parabolic_coordinate.has_value();}
    // With truncated physical ends the partition includes these two actual
    // knots. The outer projection bands have no corresponding volume slab.
    bool physical_end_bands()const noexcept{return !caps.empty()&&caps.front()==0;}
    std::size_t slab_band(std::size_t slab)const noexcept{return slab+physical_end_bands();}
    const Rational& discriminant_at(std::size_t point)const noexcept{
        return point_discriminants.empty()?discriminant:point_discriminants[point];
    }
};
struct CylindricalHeightChordContact {
    CylindricalHeightChordPoint point;
    Rational discriminant; ///< Square root used by this particular contact, if algebraic.
    std::optional<std::size_t> radial_knot,angular_knot;
    std::optional<std::size_t> angular_sector{}; ///< True sector interior when the circle crossing is between native rays.
};
struct CylindricalHeightChordSegment {
    std::array<std::size_t,2> endpoints; ///< Consecutive physical contact addresses.
    std::array<std::size_t,2> cell; ///< Radial and angular host offsets.
};
struct CylindricalHeightChordTrace {
    CylindricalHeightInterval height;
    std::size_t cap;
    std::vector<Rational> circle_discriminants; ///< Negative, zero or positive for each real radial knot.
    std::vector<CylindricalHeightChordContact> contacts; ///< Ordered along the oriented physical chord.
    std::vector<CylindricalHeightChordSegment> segments;
};
struct CylindricalParabolicHeightCap {
    CylindricalHeightInterval height; ///< Exact global height interval over the complete annulus or disk.
    std::size_t coordinate; ///< The only Cartesian coordinate in the quadratic height law.
    std::size_t cap; ///< The original axial grid face for both chords.
    bool higher_outside; ///< True when H > z(cap) lies outside the two lines.
    Rational root_squared;
    std::optional<Rational> root;
    std::array<std::size_t,4> sector_trace; ///< Negative or positive branch for each physical quadrant.
    std::array<CylindricalHeightChordTrace,2> traces;
};
struct CylindricalHeightProof {
    CheckedDefinition definition;
    CylindricalHeightLaw law;
    std::array<CylindricalHeightMaterial,2> materials; ///< Original negative, positive.
    std::size_t slab; ///< Used when no radial partition is required.
    CylindricalHeightInterval height; ///< All roots in the closed radial/angular domain.
    std::optional<CylindricalHeightRadialPartition> radial{};
    std::optional<CylindricalHeightAngularPartition> angular{};
    std::optional<CylindricalHeightChordPartition> chord{};
};
struct CylindricalHeightEvaluation {
    CylindricalHeightInterval value,height;
    std::array<CylindricalHeightInterval,3> gradient; ///< Original physical Cartesian gradient.
    Sign sign=Sign::Unresolved;
    std::vector<Diagnostic> diagnostics;
};
Result<CylindricalHeightLaw> cylindrical_height_law_with_work(
    const CheckedDefinition&,const SourceId&,bool includes_axis,AnalysisWork&);
Result<CylindricalHeightProof> prove_cylindrical_height_with_work(
    const CheckedDefinition&,const CylindricalGrid&,AnalysisWork&);
Result<CylindricalHeightAngularPartition> cylindrical_angular_height_partition_with_work(
    const CylindricalHeightLaw&,const CylindricalGrid&,AnalysisWork&);
Result<CylindricalHeightChordPartition> cylindrical_height_chord_partition_with_work(
    const CylindricalHeightLaw&,const CylindricalGrid&,std::size_t cap,AnalysisWork&);
/// Certify every finite chord interval and real circle/ray contact in the host grid.
Result<CylindricalHeightChordTrace> cylindrical_height_chord_trace_with_work(
    const CylindricalHeightLaw&,const CylindricalGrid&,std::size_t cap,AnalysisWork&);
/// Prove the two actual parallel sections of a centered coordinate parabola.
Result<CylindricalParabolicHeightCap> cylindrical_parabolic_height_cap_with_work(
    const CylindricalHeightLaw&,const CylindricalGrid&,std::size_t cap,AnalysisWork&);
Result<CylindricalHeightChordPartition> cylindrical_height_chord_regions_with_work(
    const CylindricalHeightLaw&,const CylindricalGrid&,std::size_t cap,AnalysisWork&);
Result<CylindricalHeightChordPartition> cylindrical_height_multiple_chords_with_work(
    const CylindricalHeightLaw&,const CylindricalGrid&,AnalysisWork&);
Result<std::vector<CylindricalHeightChordComponent>> cylindrical_height_chord_components_with_work(
    const CylindricalHeightChordPartition&,std::size_t radial,std::size_t azimuth,
    std::size_t first_band,std::size_t last_band,AnalysisWork&);
/// Compare one coordinate of a physical point to an algebraic chord vertex.
int cylindrical_compare_chord_coordinate_with_work(const CylindricalHeightChordPoint&,const Rational& discriminant,
    std::size_t axis,const CylindricalPointAddress&,AnalysisWork&);
/// Counterclockwise sign of the query direction relative to a physical ray in the same quadrant.
int cylindrical_compare_chord_ray_with_work(const CylindricalHeightChordPoint&,const Rational& discriminant,
    const CylindricalPointAddress&,AnalysisWork&);
/// Sign of the exact determinant of two certified rays in one physical quadrant.
int cylindrical_compare_chord_rays_with_work(const CylindricalHeightChordPartition&,std::size_t,
    const CylindricalHeightChordPartition&,std::size_t,AnalysisWork&);
/// Each strict side intersects a positive radial ray in at most one interval.
bool cylindrical_height_chord_has_radial_intervals(const CylindricalHeightProof&);
Result<CylindricalHeightEvaluation> cylindrical_height_at_with_work(
    const CylindricalHeightLaw&,const CylindricalPointAddress&,AnalysisWork&);
/// Root at a transverse physical position enclosure with known exact squared radius.
Result<CylindricalHeightInterval> cylindrical_height_root_with_work(
    const CylindricalHeightLaw&,const std::array<CylindricalHeightInterval,2>&,const Rational& radius_squared,AnalysisWork&);
}

// 2026-12-03 00:57 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-03 12:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-03 12:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 12:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:24 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

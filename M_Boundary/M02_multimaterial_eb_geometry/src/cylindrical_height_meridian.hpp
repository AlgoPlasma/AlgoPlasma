// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_height_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
// On each host edge a circle event has one rational coordinate and
// one directed square root. Endpoints share identifiers across the grid.
struct MeridianLevel {
    Rational base,radicand{};
    int branch=0;
    // On a trigonometric branch this is an enclosure [base,base+offset].
    // The defining operand is retained to certify tighter position queries.
    struct Inverse {
        Rational low,high;
        Rational scale,shift,arg;
        bool radius; // event(r)=(shift + acospi(arg))/scale, or z=shift+scale*cospi(arg)
    };
    std::shared_ptr<const Inverse> event{};
};
struct MeridianKnot {
    MeridianLevel r,z;
    bool source;
    bool axis()const{return r.base==0&&!r.branch&&!r.event;}
};
enum class MeridianKind {Vertical,Horizontal,Arc,Wave,Segment};
struct MeridianCurve {
    MeridianKind kind; // Up, right, or counterclockwise in the RZ plane.
    std::optional<std::array<std::size_t,2>> endpoints; // A closed meridian has no artificial vertex.
    bool axis=false;
};
struct MeridianUse {std::size_t curve;int direction;};
struct MeridianRegion {
    bool inside;
    std::vector<MeridianUse> boundary;
    std::array<bool,4> corners{}; // Strict exterior corner witnesses of this one connected component.
    struct Slice {
        MeridianLevel low,high;
        Rational bottom,top;
        bool follows_profile;
    };
    std::vector<Slice> slices{}; // Original cap wall fibers over the certified monotone events.
};
struct MeridianSweep {
    std::size_t sector;
    std::optional<std::size_t> curve; // Empty on an actual angular wall.
    std::size_t region; // RZ carrier on an angular wall, adjacent region otherwise.
};
struct NodalMeridian;
struct CylindricalMeridian {
    Rational radius_center,height_center,square;
    int orientation; // Original negative-to-positive normal relative to the outward disk normal.
    std::vector<MeridianKnot> knots;
    std::vector<MeridianCurve> curves;
    std::vector<MeridianRegion> regions;
    std::vector<std::size_t> bodies;
    std::vector<MeridianSweep> faces;
    struct Profile {Rational datum,amplitude,frequency;}; // G.T-certified bounded cosine chart.
    std::optional<Profile> profile;
    // Retained proof law for point queries only. Surface preparation uses profile.
    std::optional<CylindricalHeightLaw> source_law;
    std::shared_ptr<const NodalMeridian> nodal{};
};

std::shared_ptr<const CylindricalMeridian> build_meridian(CylindricalPureTopology&,CylindricalHeightSupport&,AnalysisWork&);
CylindricalLocation meridian_curve_location(const CylindricalMeridian&,std::size_t,
    const CylindricalPointAddress&,AnalysisWork&);
bool meridian_region_contains(const CylindricalMeridian&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
int meridian_radius_order(const Rational& square,const MeridianLevel&,AnalysisWork&);
int meridian_height_order(const Rational& height,const MeridianLevel&,AnalysisWork&);
std::array<Rational,2> meridian_wave_bounds(const MeridianLevel::Inverse&,std::size_t,AnalysisWork&);
CylindricalHeightInterval meridian_trigonometric(const Rational& phase,bool cosine,std::size_t precision,AnalysisWork&);
CylindricalHeightInterval meridian_pi_bounds(std::size_t precision,AnalysisWork&);
}

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)

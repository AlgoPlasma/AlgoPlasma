// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_height_detail.hpp"
#include "cylindrical_skeleton_detail.hpp"

namespace algoplasma::geometry::implicit::detail::polar {
using Index=std::array<std::size_t,3>;
using Vector=std::array<Rational,2>;
using Bound=CylindricalHeightInterval;
struct Ray {
    Vector direction; // Positive multiple of the unit direction, in physical XY.
    Rational projection_squared; // (centre dot unit direction)^2
    int sign;                    // Sign of that projection.
};
struct Cut {
    Bound radius;
    unsigned changed; // Simultaneous edge events, numbered phi + 2*z.
    unsigned inside;  // Certified sector corners immediately after this event.
};
struct Box {
    Index lower;
    // Corners numbered r + 2*phi + 4*z, bits set for geometric INSIDE.
    unsigned inside;
    // Strict radial order. Equal algebraic roots share one event.
    std::vector<Cut> radial_cuts{};
};
struct Panel {
    std::size_t box;
    int axis;    // 0,1,2: physical wall. 3: embedded patch in this box.
    int upper;   // wall is on the low (0) or high (1) side of the box
    int sign;    // -1 inside, +1 outside for walls. 0 for the embedded patch.
};
struct Vertex {
    Index knot;
    int along; // 3: native knot. Otherwise the unique zero on this edge.
    bool operator<(const Vertex& other)const{return std::tie(knot,along)<std::tie(other.knot,other.along);}
};
struct Segment {
    Index knot;
    int along;       // Physical grid edge, or normal of the grid wall for a trace.
    int sign;        // As for Panel. 0 denotes a trace.
};
struct Chain {
    std::vector<Segment> pieces;
    std::array<std::optional<std::size_t>,2> ends;
    std::vector<std::pair<std::size_t,int>> uses; // Published face, directed incidence.
};
struct Atlas {
    // (X-a)^2 + (Y-b)^2 + axial_weight*(Z-c)^2 = square
    std::array<Rational,3> centre;
    Rational axial_weight,square,offset_squared;
    int orientation; // +1 if increasing original source points outward
    std::vector<Rational> radius_squared,z;
    std::vector<Ray> rays; // Increasing angle, starts at 0, last entry is 2*pi.
    std::vector<Box> boxes;
    std::vector<std::vector<std::size_t>> bodies;
    std::vector<std::vector<Panel>> faces;
    std::vector<Vertex> points;
    std::vector<Chain> curves;
};
std::shared_ptr<const Atlas> build(CylindricalPureTopology&,CylindricalHeightSupport&,AnalysisWork&);
CylindricalPointLocation in_body(const CylindricalHeightSupport&,std::size_t,const CylindricalPointAddress&,
    CylindricalPointLocation,AnalysisWork&);
CylindricalPointLocation on_face(const CylindricalHeightSupport&,std::size_t,const CylindricalPointAddress&,
    CylindricalPointLocation,AnalysisWork&);
CylindricalLocation at_vertex(const CylindricalHeightSupport&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
CylindricalLocation on_curve(const CylindricalHeightSupport&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
CylindricalFeaturePosition position(const Atlas&,std::size_t,const Rational&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail::polar

// 2026-12-26 18:43 +0800 | Kunpeng Zhong | create (Codex-assisted)

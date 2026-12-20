// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_grid_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
/// Exact XYZ metres or nonnegative radius, principal radians and metres.
struct CylindricalPhysicalPoint {
    Coordinates coordinates;
    std::array<Rational,3> values;
};
struct CylindricalPointAddress {
    CylindricalPhysicalPoint original;
    Rational radius_squared;
    Bounds radians;
    std::size_t sectors;
    /// The containing angular sector, or the knot ordinal when on a ray.
    std::size_t angular;
    bool angular_knot;
    // Counts alone cannot distinguish a private partition from a uniform host.
    std::shared_ptr<const std::vector<CylindricalTurn>> angular_edges{};
    bool belongs(const CylindricalGrid& g)const{
        return sectors==g.shape[1]&&angular_edges==g.angular_edges;
    }
    bool axis()const{return radius_squared==0;}
    bool seam()const{return !axis()&&angular_knot&&angular==0;}
    const Rational& height()const{return original.values[2];}
};
Result<CylindricalPointAddress> cylindrical_locate_point_with_work(
    const CylindricalGrid&,const CylindricalPhysicalPoint&,AnalysisWork&);
Result<Box> cylindrical_source_point_box_with_work(const CylindricalPointAddress&,Coordinates,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_cell_location_with_work(
    const CylindricalGrid&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_face_location_with_work(
    const CylindricalGrid&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
Result<CylindricalPointLocation> cylindrical_axis_location_with_work(
    const CylindricalGrid&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
Result<Box> cylindrical_face_normal_with_work(
    const CylindricalGrid&,std::size_t,const CylindricalPointAddress&,AnalysisWork&);
}

// 2026-12-02 17:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)

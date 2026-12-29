// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "convex_shell.hpp"
#include "curve_view_detail.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
struct RadicalPoint {
    Point base,direction;
    Q radicand; // base + direction * sqrt(radicand)
};
struct Ellipse {
    // X(s,t)=center+u*s+v*t, A*s^2+B*t^2=R. Here s is the
    // displacement along the nominated physical coordinate.
    Point center,u,v;
    Q A,B,R;
};
struct PhysicalChart {
    std::optional<std::size_t> ellipse; // Absent along a straight grid edge.
    std::array<std::size_t,2> limits;   // Increasing physical coordinate.
    unsigned axis;
    int direction,branch;
};
struct Atlas {
    Shell shell;
    std::vector<RadicalPoint> nodes;
    std::vector<Ellipse> ellipses;
    std::vector<std::vector<PhysicalChart>> charts;
};
Atlas parameterize(Shell,Work&);
BoundaryPosition locate_node(const Atlas&,std::size_t,const Q& width,Work&);
void curve_view(CurveViewData&,const Atlas&,std::size_t,Work&);
void chart_location(CurveChartLocation&,const Atlas&,std::size_t,std::size_t,
                    const std::string*,ChartEnd,const std::string&,Work&);
bool node_hit(const Atlas&,std::size_t,const Point&,Work&);
int curve_hit(const Atlas&,std::size_t,const Point&,Work&);
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 17:59 +0800 | Kunpeng Zhong | create (Codex-assisted)

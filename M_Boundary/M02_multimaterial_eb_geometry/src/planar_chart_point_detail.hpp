// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "piecewise_support_internal.hpp"

namespace algoplasma::geometry::implicit::detail::support_internal {
inline bool simple_chart_atom(const DcelFaceRecord& face){
    return !face.unbounded&&face.outer_cycles.size()==1&&face.inner_cycles.empty()&&face.isolated_vertices.empty();
}

/// Exact point incidence in a real bounded chart atom with one simple CCB.
inline std::optional<SupportAtlasHit> locate_simple_atom(const ChartRecord& chart,std::size_t chart_id,
    std::size_t face,const P2& p,Work& w){
    constexpr auto open=2;
    bool interior=false;
    for(auto ordinal:chart.cycles.at(chart.faces.at(face).outer_cycles.front()).halfedges){
        w.node();
        const auto& edge=chart.halfedges.at(ordinal);
        const auto& a=chart.vertices.at(edge.source).point2;
        const auto& b=chart.vertices.at(edge.target).point2;
        w.comparison();
        if(p==a)return SupportAtlasHit{chart_id,0,edge.source};
        if(p==b)return SupportAtlasHit{chart_id,0,edge.target};
        const auto dx=w.add(b[0],-a[0]),dy=w.add(b[1],-a[1]);
        const auto px=w.add(p[0],-a[0]),py=w.add(p[1],-a[1]);
        const auto side=w.add(w.mul(dx,py),-w.mul(dy,px));
        w.comparison();
        if(side==0&&p[0]>=std::min(a[0],b[0])&&p[0]<=std::max(a[0],b[0])&&
            p[1]>=std::min(a[1],b[1])&&p[1]<=std::max(a[1],b[1]))return SupportAtlasHit{chart_id,1,ordinal};
        // The half-open vertical test counts a ray through a vertex only once.
        w.comparison();
        if((a[1]>p[1])!=(b[1]>p[1])&&(side>0)==(dy>0))interior=!interior;
    }
    if(interior)return SupportAtlasHit{chart_id,open,face};
    return std::nullopt;
}
}

// 2026-12-02 22:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

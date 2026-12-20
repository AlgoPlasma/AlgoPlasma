// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "material_connectivity_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
// One request owns the accounting scope for membership and directions.
// Every key is physical, even when a backend uses a repeated template.
struct ConnectivityLocation {
    const ConnectivityData& data;
    const LocalIndex index;
    const geometry_internal::P3 point;
    const NormalQueryRequest& request;
    geometry_internal::Work& w;
    ConnectivityPoint result{};
    unsigned walls=0;
    bool prepare(ConnectivityIndex);
    void volume(std::size_t);
    ConnectivityFaceHit& face(unsigned side,std::size_t local,const SourceId* source=nullptr);
    void whole();
    FiniteNormalValue normal(const geometry_internal::P3&) const;
    void resolve();
};
void locate_convex(ConnectivityLocation&);
void locate_section(ConnectivityLocation&);
void locate_quadratic(ConnectivityLocation&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-20 01:41 +0800 | Kunpeng Zhong | create (Codex-assisted)

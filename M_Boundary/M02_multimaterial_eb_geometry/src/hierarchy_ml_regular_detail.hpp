// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "hierarchy_ml_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
/// Tangential cell ranges of actual fine grid rectangles, independent of material.
struct MLFineTiling {
    std::array<std::pair<std::int64_t,std::int64_t>,2> indices;
    std::size_t count=1;
};
MLFineTiling ml_fine_tiling(const MLInterfaceJoin&,const MLGrid&,const MLInterfaceRectangle*,geometry_internal::Work&);
MLInterfaceRectangle ml_fine_rectangle(const MLInterfaceJoin&,const MLGrid&,const MLFineTiling&,
    const MLInterfaceDonor&);
bool ordered_ml_face(const GeometricFaceRef&)noexcept;
bool envelope_ml_face(const GeometricFaceRef&)noexcept;
std::vector<MLInterfacePiece> join_envelope_ml_interface(const CheckedDefinition&,const MLInterfaceJoin&,
    const MLGrid&,geometry_internal::Work&,const MLInterfaceRectangle*);
bool envelope_ml_contains_patch(const MLInterfaceJoin&,const MLInterfacePiece&,const MLInterfacePiece&,
    geometry_internal::Work&);
std::vector<MLInterfacePiece> join_ordered_ml_interface(const CheckedDefinition&,const MLInterfaceJoin&,
    const MLGrid&,geometry_internal::Work&,const MLInterfaceRectangle*);
bool ordered_ml_contains_patch(const MLInterfaceJoin&,const MLInterfacePiece&,const MLInterfacePiece&,geometry_internal::Work&);

// Borrowed keys live for the duration of one contact group's publication.
struct RegularMLLocations {
    std::map<const void*,std::map<const PlanarAreaSupport*,std::size_t>> components;
};
/// Compare two contact pieces already admitted by the complete regular join.
/// The actual parent tile is selected separately from the host cell map.
bool regular_ml_contains_patch(const MLInterfaceJoin&,const MLInterfacePiece& parent,
    const MLInterfacePiece& child,RegularMLLocations&,geometry_internal::Work&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 18:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "integration_support.hpp"
#include "quadratic_envelope_support.hpp"

namespace algoplasma::geometry::implicit::detail::convex {struct Geometry;struct ProfileCover;struct Shell;}
namespace algoplasma::geometry::implicit::detail::integration {
Surface convex_surface(const convex::Geometry&,std::size_t row,int axis,bool upper,std::size_t local);
Surface finite_convex_surface(const convex::Shell&,std::size_t ordinal);
Surface profile_surface(const convex::ProfileCover&,int axis,bool upper,std::size_t local);
Surface envelope_surface(const quad::EnvelopeSupport&,int axis,bool upper,const quad::Part&,bool positive);
}

// 2026-12-26 18:11 +0800 | Kunpeng Zhong | create (Codex-assisted)

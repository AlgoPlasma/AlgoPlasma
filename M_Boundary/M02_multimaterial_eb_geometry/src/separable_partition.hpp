// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "convex_partition.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
// The exact affine branches carry all changes of the one-sided derivative.
// The smooth common part is an additive sum of independent cosine profiles.
std::optional<Field> lower_profiles(const CheckedDefinition&,const SourceId&,root_relation::Algebra&);
std::array<Q,2> harmonic_slope(const Harmonic&,const Q&,std::size_t precision,Work&);
int profile_sign(const Profiles&,const Q& affine,const Point&,Work&);
Cell profile_partition(const Field&,const Box&,Work&);
// Six order simplices on a box with certified coordinate directions.
// Only its faces lying on the host wall become grid openings.
void append_monotone_box(const Field&,const Box& host,const Box&,std::size_t term,unsigned low,Cell&,Work&);
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-20 00:26 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-20 01:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)

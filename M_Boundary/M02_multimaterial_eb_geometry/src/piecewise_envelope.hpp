// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "piecewise_affine_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
/// Exact on the proof's closed box. +1 means the source equals the maximum
/// of all retained affine coefficients, -1 the minimum. Zero is no claim.
int envelope_sense(const PiecewiseAffineRef&) noexcept;
}

// 2026-12-26 19:27 +0800 | Kunpeng Zhong | create (Codex-assisted)

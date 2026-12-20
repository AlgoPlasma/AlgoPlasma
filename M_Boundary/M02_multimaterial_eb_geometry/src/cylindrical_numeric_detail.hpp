// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_support_detail.hpp"
#include "scoped_mpfr_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
// A published CORE rational is immutable. Its intrusive ownership count is
// not atomic, so a reader requesting a value must copy the exact GMP payload.
inline Rational cylindrical_rational_value(const Rational& value){return Rational(value.get_mp());}
}

// 2026-12-02 17:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

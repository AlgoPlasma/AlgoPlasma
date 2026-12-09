# Original HEMPT algorithm and scripts by Zhaoyan Tian.
"""04 — One physical hard constraint: strict J_body below J_BODY_LIMIT.

Geometry, finite field data and an identifiable objective branch are numerical
validity requirements. B0, mirrors, wall fields and axis position are diagnostic.
"""
from __future__ import annotations

import math
import numpy as np

J_BODY_LIMIT = 0.01
CONSTRAINT_COUNT = 1
CONSTRAINT_ORDER = ("J_body",)


def check_axis_location(z0_mm, exit_z_mm):
    """Record position without imposing an upstream/downstream restriction."""
    z0, exit_z = float(z0_mm), float(exit_z_mm)
    if not math.isfinite(z0) or not math.isfinite(exit_z):
        raise ValueError("Axis null and exit must be finite")
    delta = z0 - exit_z
    return {
        "axis_zero_z_mm": z0, "exit_z_mm": exit_z, "delta_z0_mm": delta,
        "axis_downstream_of_exit": delta >= 0.0,
        "constraint_enabled": False,
        "criterion": "diagnostic only; no axis-position hard constraint",
    }


def body_constraint(j_body):
    """Use a <= 0 residual to enforce the strict configured J_body limit."""
    value = float(j_body)
    if not math.isfinite(value) or not 0.0 <= value <= 1.0 + 1e-12:
        raise ValueError("J_body must be finite and between 0 and 1")
    return value - math.nextafter(J_BODY_LIMIT, -math.inf)


def constraint_values(diagnostics):
    """Exactly one residual; no baseline or other magnetic metric is used."""
    return np.asarray([body_constraint(diagnostics["J_body"])], dtype=float)


def margin_summary(diagnostics):
    value = float(diagnostics["J_body"])
    return {
        "J_body_limit": J_BODY_LIMIT,
        "J_body_margin": J_BODY_LIMIT - value,
        "J_body_passes": body_constraint(value) <= 0.0,
    }

# Contributor: Codex (supplement packaging), 2026-12-07 12:20 +0800
# 2026-12-07 12:20 +08:00 | Yinjian Zhao | supplement packaging (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)
# 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted)

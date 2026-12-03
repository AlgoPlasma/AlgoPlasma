"""One-dimensional EUV mask plasma, first pulse."""

from .common import ModelParams, ModelResult
from .ab import solve_ab


def solve_ts(params, z_m, t_s):
    """Evaluate the trajectory-corrected model at the requested times and heights."""
    from .ts import solve_ts as trajectory_solution

    return trajectory_solution(params, z_m, t_s)


__all__ = ["ModelParams", "ModelResult", "solve_ab", "solve_ts"]

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:46 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

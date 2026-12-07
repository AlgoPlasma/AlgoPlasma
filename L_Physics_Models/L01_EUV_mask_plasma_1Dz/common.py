"""Shared SI inputs and sampled outputs for the first-pulse AB and TS models."""

from dataclasses import dataclass, field
from collections.abc import Mapping

import numpy as np


UNITS = {
    **dict.fromkeys(("ne", "ni", "nHp", "nH2", "nH3"), "m^-3"),
    **dict.fromkeys(("Ge", "GHp", "GH2", "GH3"), "m^-2 s^-1"),
    **dict.fromkeys(("ue", "uHp", "uH2", "uH3"), "m s^-1"),
    **dict.fromkeys(("Te", "THp", "TH2", "TH3"), "eV"),
    "phi": "V",
    "Ez": "V m^-1",
}
Z_REF_M = 0.009842
PERIOD_S = 20e-6


@dataclass(frozen=True)
class ModelParams:
    pressure_pa: float = 5.0
    pulse_width_s: float = 100e-9
    pulse_energy_j: float = 1e-3

    def __post_init__(self):
        for name in ("pressure_pa", "pulse_width_s", "pulse_energy_j"):
            value = getattr(self, name)
            if (
                isinstance(value, (bool, np.bool_))
                or not isinstance(value, (int, float, np.integer, np.floating))
                or not np.isfinite(value)
                or value <= 0
            ):
                raise ValueError(f"{name} must be a positive finite number")
        if self.pulse_width_s >= PERIOD_S:
            raise ValueError("The first pulse must end before the 20 microsecond period.")


def _axis(samples, name, upper):
    values = np.atleast_1d(np.asarray(samples, dtype=float))
    if values.ndim != 1 or values.size == 0 or not np.isfinite(values).all():
        raise ValueError(f"{name} must be a nonempty finite one-dimensional axis")
    if np.any(np.diff(values) <= 0) or values[0] < 0 or values[-1] > np.nextafter(upper, np.inf):
        raise ValueError(f"{name} must increase strictly within [0, {upper}]")
    return np.minimum(values, upper)


def prepare(params, z_m, t_s):
    if params is None:
        params = ModelParams()
    elif isinstance(params, Mapping):
        params = ModelParams(**params)
    if not isinstance(params, ModelParams):
        raise TypeError("params must be ModelParams, a mapping of SI inputs, or None")
    return params, _axis(z_m, "z_m", 0.020), _axis(t_s, "t_s", PERIOD_S)


@dataclass
class ModelResult:
    model: str
    z_m: np.ndarray
    t_s: np.ndarray
    fields: dict
    diagnostics: dict = field(default_factory=dict)

    @classmethod
    def empty(cls, model, z_m, t_s):
        shape = (len(t_s), len(z_m))
        return cls(model, z_m, t_s, {key: np.full(shape, np.nan) for key in UNITS})

    @property
    def units(self):
        return UNITS.copy()

    @property
    def valid(self):
        """Field-wise Boolean arrays on the same requested time and height axes."""
        return {key: np.isfinite(values) for key, values in self.fields.items()}


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:35 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 19:45 +0800

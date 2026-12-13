"""Measure cold-electron oscillation frequency and field amplitude."""
import argparse
import csv
import json
import math
from pathlib import Path

import numpy as np
from scipy.optimize import least_squares, minimize_scalar

from run_study import COLD_OMEGA


def read_trace(path, completed_steps):
    trace = np.atleast_1d(np.genfromtxt(path / "modes.csv", delimiter=",", names=True))
    for name in ("step", "t", "e_real", "er_rms"):
        if name not in trace.dtype.names or not np.all(np.isfinite(trace[name])):
            raise ValueError(f"{path}: missing or non-finite {name}")
    if not len(trace) or np.max(trace["step"]) != completed_steps:
        raise ValueError(f"{path}: trajectory end does not match the run record")
    return trace


def cold_frequency(t, signal):
    """Continuous-frequency sine/cosine least squares near the strongest FFT peak."""
    u = (t - t[0]) / (t[-1] - t[0])
    y = signal - signal.mean()
    if np.linalg.norm(y) <= np.finfo(float).tiny:
        raise ValueError("Cold mode has no measurable amplitude")
    freq = np.fft.rfftfreq(4 * len(y), np.median(np.diff(u)))
    power = abs(np.fft.rfft(y * np.hanning(len(y)), n=4 * len(y)))
    k = np.argmax(power[1:]) + 1

    def error(cycles):
        basis = np.column_stack((np.ones(len(y)), np.cos(2*np.pi*cycles*u), np.sin(2*np.pi*cycles*u)))
        fitted = basis @ np.linalg.lstsq(basis, y, rcond=None)[0]
        return float(np.sum((y - fitted)**2) / np.sum(y*y))

    fit = minimize_scalar(error, bounds=(freq[k - 1], freq[min(k + 1, len(freq) - 1)]), method="bounded")
    return 2 * np.pi * fit.x / (t[-1] - t[0]), 1 - fit.fun


def cold_row(case, meta, trace):
    settings = meta["settings"]
    h = COLD_OMEGA * settings["dt"]
    e = trace["e_real"]
    erms = trace["er_rms"]
    if erms[0] <= 0:
        raise ValueError(f"{case}: missing initial RMS field")
    peak = float(np.max(erms) / erms[0])
    completed = meta.get("completed_steps", 0) >= settings["steps"]
    status = "bounded" if peak < 10 and completed else ("amplified" if peak >= 10 else "short")
    kappa = 1 if settings["method"] == "explicit" else 1+h*h
    theory = 2/h * math.asin(h / (2 * math.sqrt(kappa))) if h < 2*math.sqrt(kappa) else None
    ratio, r2 = (None, None)
    if status == "bounded":
        omega, r2 = cold_frequency(trace["t"], e)
        ratio = omega / COLD_OMEGA
    frequency_quality = "unavailable" if r2 is None else ("good" if r2 >= 0.9 else "low single-frequency fit quality")
    return dict(case=case, method=settings["method"], dt_ps=settings["dt"]*1e12, h=h, status=status,
                frequency_quality=frequency_quality,
                steps=meta["completed_steps"], peak_rms_ratio=peak, measured_omega_ratio=ratio,
                model_omega_ratio=theory, fit_r2=r2, elapsed_s=meta["wall_s"],
                loop_ms_per_step=1e3*meta["field_loop_s"]/max(meta["completed_steps"], 1),
                max_rel_charge_error=meta["max_rel_charge_error"])


def fit_wave(t, signals):
    """Fit one complex exponent with a separate complex amplitude and offset per column."""
    span = t[-1] - t[0]
    if len(t) < 24 or span <= 0:
        return None
    u = (t - t[-1]) / span
    centered = signals - signals.mean(axis=0)
    norm = np.linalg.norm(centered, axis=0)
    if np.any(norm <= np.maximum(np.linalg.norm(signals, axis=0) * 1e-13, 1e-50)):
        return None
    y = centered / norm

    def projected(v):
        w = np.exp((v[0] - 2j*np.pi*v[1]) * u)
        w -= w.mean()
        if np.linalg.norm(w) < 1e-12:
            return np.zeros_like(y)
        a = w.conj() @ y / np.vdot(w, w).real
        return w[:, None] * a

    def residual(v):
        v = projected(v) - y
        return np.concatenate((v.real.ravel(), v.imag.ravel()))

    nfft = 4*len(t)
    cycles = -np.fft.fftfreq(nfft, d=np.median(np.diff(u)))
    limit = min(20., len(t)/8)
    band = np.flatnonzero(abs(cycles) <= limit - 0.1)
    powers = abs(np.fft.fft(y*np.hanning(len(t))[:, None], n=nfft, axis=0))
    seeds = [cycles[band[np.argmax(powers[band, col])]] for col in range(y.shape[1])]
    tests = [least_squares(residual, [1., x], bounds=([-4., -limit], [12., limit]),
                           ftol=1e-8, xtol=1e-8, max_nfev=60) for x in (*seeds, 0.01)]
    best = min(tests, key=lambda fit: fit.cost)
    r2 = 1 - np.sum(abs(projected(best.x)-y)**2, axis=0)
    return dict(efolds=float(best.x[0]), cycles=float(best.x[1]),
                growth_s=float(best.x[0] / span), frequency_hz=float(best.x[1] / span),
                r2=r2)


def joint_wave(t, signals):
    result = fit_wave(t, signals)
    if result is None:
        return None
    r2 = result.pop("r2")
    result.update(ion_hz=result.pop("frequency_hz"), ion_cycles=result.pop("cycles"),
                  field_r2=float(r2[0]), ion_r2=float(r2[1]))
    return result


def common_lab_frequency(t, signals):
    """Independent E and density fits over the main and overlapping subwindows."""
    n = len(t)
    bands = [slice(None), slice(0, 3*n//4), slice(n//4, n)]
    fits = [[fit_wave(t[s], signals[s, col:col+1]) for col in range(2)] for s in bands]
    if any(fit is None for pair in fits for fit in pair):
        return dict(common_lab_supported=False, common_lab_reason="unresolved frequency")
    main = np.array([fit["frequency_hz"] for fit in fits[0]])
    center = main.mean()
    span = t[-1]-t[0]
    limit = max(0.15/span, 0.10*abs(center))
    subwindow_delta = max(abs(fit["frequency_hz"]-main[col])
                          for pair in fits[1:] for col, fit in enumerate(pair))
    min_r2 = min(float(fit["r2"][0]) for pair in fits for fit in pair)
    reasons = [
        message for condition, message in (
            (abs(center)*span >= .75, "under 0.75 lab-frame cycles"),
            (min_r2 >= .70, "an independent fit R^2 is below 0.70"),
            (abs(main[0]-main[1]) <= limit, "electric and ion frequencies disagree"),
            (subwindow_delta <= limit, "frequency changes across overlapping windows"),
        ) if not condition
    ]
    return dict(common_lab_supported=not reasons, common_lab_reason="; ".join(reasons),
                common_lab_estimate_hz=float(center), common_lab_electric_hz=float(main[0]),
                common_lab_ion_density_hz=float(main[1]), common_lab_min_r2=min_r2,
                common_lab_max_subwindow_shift_hz=float(subwindow_delta))


def save_table(folder, name, rows):
    if not rows:
        return
    columns = list(dict.fromkeys(key for row in rows for key in row))
    with (folder / f"{name}.csv").open("w", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=columns)
        writer.writeheader()
        writer.writerows(rows)


def cold_plot(rows, out):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    fig, axes = plt.subplots(1, 2, figsize=(9.4, 3.6), layout="constrained")
    for name, label, color in [("explicit", "Explicit", "#275476"), ("ep", "Semi-implicit EP", "#b24c2f")]:
        subset = sorted((row for row in rows if row["method"] == name), key=lambda row: row["h"])
        axes[0].plot([r["h"] for r in subset], [r["model_omega_ratio"] for r in subset], "--", color=color)
        good = [r for r in subset if r["frequency_quality"] == "good"]
        weak = [r for r in subset if r["measured_omega_ratio"] is not None and r not in good]
        axes[0].plot([r["h"] for r in good], [r["measured_omega_ratio"] for r in good], "o", label=label, color=color)
        axes[0].plot([r["h"] for r in weak], [r["measured_omega_ratio"] for r in weak], "o", color=color, mfc="none")
        axes[1].semilogy([r["h"] for r in subset], [r["peak_rms_ratio"] for r in subset], "o-", label=label, color=color)
    axes[0].set(xlabel=r"$\omega_0 \Delta t$", ylabel=r"Frequency ratio $\omega/\omega_0$")
    axes[1].set(xlabel=r"$\omega_0 \Delta t$", ylabel="Peak / initial RMS field")
    axes[1].axhline(10, color="0.5", ls=":")
    axes[0].legend(frameon=False)
    axes[0].set_title("Dashed: linear model. Open: weak fit.", size=9)
    axes[1].set_title("Dotted line: early-stop threshold", size=9)
    fig.savefig(out, dpi=160, metadata={
        "Author": "2026-12-07 00:13 +08:00 | Zhijun Zhou | edit (Codex-assisted)",
        "Contributor": "2026-12-13 19:35 +08:00 | Zhijun Zhou | edit (Codex-assisted)",
    })
    plt.close(fig)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("out", type=Path, help="Study output directory from run_study.py")
    p.add_argument("--plots", action="store_true")
    args = p.parse_args()
    cold = []
    for path in sorted(args.out.iterdir()):
        case_file = path / "case.json"
        if not case_file.is_file():
            continue
        meta = json.loads(case_file.read_text())
        if meta["settings"]["case_kind"] != "cold":
            continue
        if meta["returncode"] != 0:
            raise RuntimeError(f"{path}: inspect failed run before comparing")
        trace = read_trace(path, meta["completed_steps"])
        cold.append(cold_row(path.name, meta, trace))
    if not cold:
        p.error(f"No cold-electron case records in {args.out}")
    save_table(args.out, "cold_summary", cold)
    (args.out / "summary.json").write_text(json.dumps(dict(cold=cold), indent=2, allow_nan=False) + "\n")
    if args.plots:
        cold_plot(cold, args.out / "cold_comparison.png")


if __name__ == "__main__":
    main()

# 2026-12-07 00:13 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# 2026-12-07 00:15 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# 2026-12-07 00:17 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# 2026-12-07 00:22 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# 2026-12-07 12:37 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit (Codex-assisted)

"""Reproduce the documentation figure from the MPI regression's stdout."""
import argparse
from pathlib import Path
import re

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    text = args.log.read_text(encoding="utf-8")
    rows = [list(map(float, line.split()[2:])) for line in text.splitlines()
            if line.startswith("annulus profile")]
    errors = re.findall(r"annulus cells=\s*(\d+) max_error=\s*(\S+)", text)
    if len(rows) != 32 or len(errors) != 3 or "D08 HYPRE field step: PASS" not in text:
        parser.error("expected a complete passing annulus run at three resolutions")
    radius, voltage, _ = np.array(rows).T
    counts, error = np.array(errors, dtype=float).T
    plt.rcParams.update({"font.size": 12, "legend.fontsize": 10, "xtick.labelsize": 10, "ytick.labelsize": 10})
    fig, (profile, refinement) = plt.subplots(1, 2, figsize=(8, 3.65), constrained_layout=True)
    dense = np.linspace(1., 2., 200)
    profile.plot(dense, 2/dense-1, color="#223347", label="Exact")
    profile.plot(radius, voltage, "o", mfc="white", mec="#275476", ms=4, label="D08, 32 cells")
    profile.set(xlabel="Radius / inner radius", ylabel="Potential (V)")
    profile.legend(frameon=False)
    refinement.loglog(counts, error, "o-", color="#275476", label="Measured")
    refinement.loglog(counts, error[0]*(counts[0]/counts)**2, "--", color="#494949", label="Second order")
    refinement.set(xlabel="Radial cells", ylabel="Max. error (V)")
    refinement.set_xticks(counts, labels=[str(int(x)) for x in counts])
    refinement.set_yticks([2e-6, 5e-6, 1e-5, 2e-5],
                          labels=[r"$2\times10^{-6}$", r"$5\times10^{-6}$", r"$10^{-5}$", r"$2\times10^{-5}$"])
    refinement.minorticks_off()
    refinement.legend(frameon=False)
    fig.savefig(args.output, dpi=180, metadata={
        "Author": "2026-12-06 23:22 +08:00 | Zhijun Zhou | edit",
        "Contributor": "2026-12-13 19:35 +08:00 | Zhijun Zhou | edit",
    })
    plt.close(fig)


if __name__ == "__main__":
    main()

# 2026-12-06 23:22 +08:00 | Zhijun Zhou | edit
# 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
# 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit

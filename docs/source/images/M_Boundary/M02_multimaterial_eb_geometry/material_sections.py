"""Material sections of the M02 double-cap example, using SI lengths."""

from math import log, sqrt

import matplotlib.pyplot as plt
from matplotlib.patches import Arc, Wedge


length = 1.0  # metres
fig, axes = plt.subplots(1, 2, figsize=(7.0, 3.35), layout="constrained")
for ax, height in zip(axes, (0.0, length / 8)):
    # At fixed z, f < 0 is a quarter disk of radius L sqrt(log(5/4 - z/L)).
    radius = length * sqrt(log(1.25 - height / length))
    ax.set_facecolor("#f2e4cb")
    ax.add_patch(Wedge((0, 0), radius, 0, 90, facecolor="#80c7dc", edgecolor="none"))
    ax.add_patch(Arc((0, 0), 2 * radius, 2 * radius, theta1=0, theta2=90,
                     color="#183b4b", linewidth=1.8))
    ax.text(0.13, 0.10, "Plasma", ha="center", va="center", color="#133544")
    ax.text(0.63, 0.60, "Wall", ha="center", va="center", color="#4c4030")
    ax.set(xlim=(0, length), ylim=(0, length), aspect="equal",
           xlabel="x (m)", ylabel="y (m)", title=f"z = {height:g} m")
    ax.set_xticks([0, length], ["0", "1"])
    ax.set_yticks([0, length], ["0", "1"])
    ax.tick_params(length=0)
    ax.grid(False)
    for spine in ax.spines.values():
        spine.set_visible(False)

# 2026-12-01 16:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

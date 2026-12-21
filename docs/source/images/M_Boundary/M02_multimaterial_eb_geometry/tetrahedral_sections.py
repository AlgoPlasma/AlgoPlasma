"""Analytical orthographic views of the two envelopes in intersecting_balls()."""
import matplotlib.pyplot as plt
import numpy as np

centres = np.array([(1, 1, 1), (1, -1, -1), (-1, 1, -1), (-1, -1, 1)]) / 4
radius2 = 17 / 48
# Each colour identifies the sphere supplying the visible surface.
palette = np.array([[62, 160, 194], [234, 157, 73], [101, 178, 148], [164, 133, 202]])
view = np.array([1.14, 1.0, 0.86])
view /= np.linalg.norm(view)
right = np.cross([0, 0, 1], view)
right /= np.linalg.norm(right)
basis = np.stack((right, np.cross(view, right), view), axis=1)
u, v, w = (centres @ basis).T
fig, axes = plt.subplots(1, 2, figsize=(7.6, 3.85), layout="constrained")
for ax, common, span in zip(axes, [True, False], [0.345, 1.105]):
    y, x = np.mgrid[span:-span:650j, -span:span:650j]
    # The intersection of four ray intervals has the largest entry and smallest exit.
    d2 = radius2 - (x[..., None] - u)**2 - (y[..., None] - v)**2
    half = np.sqrt(np.maximum(d2, 0))
    far = w + half
    if common:
        visible = (d2 >= 0).all(axis=2) & ((w - half).max(axis=2) <= far.min(axis=2))
        k = far.argmin(axis=2)
    else:
        visible = (d2 >= 0).any(axis=2)
        k = np.where(d2 >= 0, far, -np.inf).argmax(axis=2)
    light = (-0.40*(x-u[k]) + 0.56*(y-v[k]) +
             0.72*np.sqrt(np.maximum(0, radius2-(x-u[k])**2-(y-v[k])**2))) / np.sqrt(radius2)
    rgb = palette[k] * (0.50 + 0.55*np.maximum(0, light[..., None]))
    edge = (np.diff(k, axis=0, prepend=k[:1]) != 0) | (np.diff(k, axis=1, prepend=k[:, :1]) != 0)
    rgb[edge] = [23, 53, 80]
    rgb[~visible] = 255
    ax.imshow(rgb.astype(np.uint8), extent=[-span, span, -span, span])
    ax.set_title("Intersection  ·  max" if common else "Union  ·  min", color="#173550")
    scale = 0.1 if common else 0.5
    ax.plot([-0.83*span, -0.83*span+scale], [-0.93*span]*2, lw=2.6, color="#173550")
    ax.text(-0.83*span+scale/2, -0.88*span, f"{scale} m", ha="center", color="#173550")
    ax.axis("off")

# 2026-12-21 10:51 +0800 | Kunpeng Zhong
# 2026-12-21 11:06 +0800 | Kunpeng Zhong | edit (Codex-assisted)

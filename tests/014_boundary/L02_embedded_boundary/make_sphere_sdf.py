#!/usr/bin/env python3
"""Write a deterministic EB_SDF_V1 solid-sphere fixture.

Standard library only.  The payload is x-fastest little-endian binary32 with
positive levels in gas and negative levels in solid.  The generated binary is
a test artifact and should stay in the build directory.
"""

import argparse
import os
import sys
from array import array


def write_sphere(path, n, radius, center=(0.0, 0.0, 0.0)):
    if n < 3:
        raise SystemExit("--n must be at least 3")
    if n % 2 == 0:
        raise SystemExit("--n must be odd so the unit interval is sampled symmetrically")
    if not radius > 0.0:
        raise SystemExit("--radius must be positive")
    spacing = 1.0 / float(n - 1)
    origin = (-0.5, -0.5, -0.5)
    cx, cy, cz = center

    header = (
        "EB_SDF_V1\n"
        f"{n} {n} {n}\n"
        f"{origin[0]:.17g} {origin[1]:.17g} {origin[2]:.17g}\n"
        f"{spacing:.17g} {spacing:.17g} {spacing:.17g}\n"
    )

    values = array("f")
    for k in range(n):
        z = origin[2] + k * spacing - cz
        for j in range(n):
            y = origin[1] + j * spacing - cy
            for i in range(n):
                x = origin[0] + i * spacing - cx
                # Positive in gas outside the solid sphere.
                values.append((x * x + y * y + z * z) ** 0.5 - radius)

    if values.itemsize != 4:
        raise SystemExit("this Python build does not use 4-byte floats")
    if sys.byteorder != "little":
        raise SystemExit("this script writes little-endian payloads only")

    parent = os.path.dirname(os.path.abspath(path))
    os.makedirs(parent, exist_ok=True)
    with open(path, "wb") as stream:
        stream.write(header.encode("ascii"))
        values.tofile(stream)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, help="output EB_SDF_V1 path")
    parser.add_argument("--n", type=int, default=65, help="samples per axis (odd)")
    parser.add_argument("--radius", type=float, default=0.25, help="solid sphere radius")
    args = parser.parse_args()
    write_sphere(args.output, args.n, args.radius)
    print(args.output)


if __name__ == "__main__":
    main()

# L02 contribution history (Git author dates; edit times include timezone).
# 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
# 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)

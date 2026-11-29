#!/usr/bin/env python3
"""Write deterministic small CARTEB01/02/03 fixtures for the L02 CEB tests.

Standard library only.  The fixtures contain a few x-z compressed columns,
nonuniform physical axes, one cut component with a hole, one two-component
column, covered columns, surface labels, a floating embedded-mask catalogue
and deliberately corrupt variants used by the negative tests.
"""

import argparse
import math
import struct
from pathlib import Path

HEADER_SIZE = 1024
COL_COVERED = 1
COL_CUT = 2
COL_REGULAR = 4
COL_MULTI = 8
COMP_REGULAR = 1
COMP_HOLES = 2
COMP_EB = 4
MASK_FLOATING = 2
EMBEDDED_SURFACE = 13
SCRIPT_VERSION = "l02-ceb-fixture-1"
SOURCE_SHA = "1e536011b1bc8ac1f90dd38964c1183e05d397ba627b651463574661da8d88c0"
AXES_SHA = "afa41da37c9203161a72da5abe4f51749824aabea432de3e6131e08311c88753"


def pack(fmt, *values):
    return struct.pack("<" + fmt, *values)


def polygon_area_centroid(points):
    area = 0.0
    cx = 0.0
    cz = 0.0
    for i, (x0, z0) in enumerate(points):
        x1, z1 = points[(i + 1) % len(points)]
        cross = x0 * z1 - x1 * z0
        area += cross
        cx += (x0 + x1) * cross
        cz += (z0 + z1) * cross
    area *= 0.5
    if abs(area) > 0.0:
        cx /= 6.0 * area
        cz /= 6.0 * area
    return area, cx, cz


def component_measure(outer, holes):
    area, cx, cz = polygon_area_centroid(outer)
    moment_x = area * cx
    moment_z = area * cz
    for hole in holes:
        h_area, h_cx, h_cz = polygon_area_centroid(hole)
        area += h_area
        moment_x += h_area * h_cx
        moment_z += h_area * h_cz
    if area <= 0.0:
        raise SystemExit("component has non-positive area")
    return area, moment_x / area, moment_z / area


def edge_normal(a, b):
    dx = b[0] - a[0]
    dz = b[1] - a[1]
    length = math.hypot(dx, dz)
    if length <= 0.0:
        raise SystemExit("zero-length EB segment")
    return (dz / length, -dx / length)


def rect(x0, x1, z0, z1):
    # Counter-clockwise in the x-z plane.
    return [(x0, z0), (x1, z0), (x1, z1), (x0, z1)]


def hole_rect(x0, x1, z0, z1):
    # Clockwise, so signed areas subtract naturally.
    return [(x0, z0), (x0, z1), (x1, z1), (x1, z0)]


def polygon_eb(points, surface_id):
    edges = []
    for i, a in enumerate(points):
        b = points[(i + 1) % len(points)]
        edges.append({"a": a, "b": b, "normal": edge_normal(a, b),
                      "surface_id": surface_id})
    return edges


def make_regular(axes, ix, iz):
    x0, x1 = axes[0][ix], axes[0][ix + 1]
    z0, z1 = axes[2][iz], axes[2][iz + 1]
    return {
        "regular": True,
        "area": (x1 - x0) * (z1 - z0),
        "cx": 0.5 * (x0 + x1),
        "cz": 0.5 * (z0 + z1),
        "outer": [],
        "holes": [],
        "xlo": [(z0, z1)],
        "xhi": [(z0, z1)],
        "zlo": [(x0, x1)],
        "zhi": [(x0, x1)],
        "eb": [],
    }


def make_cut(axes, ix, iz):
    x0, x1 = axes[0][ix], axes[0][ix + 1]
    z0, z1 = axes[2][iz], axes[2][iz + 1]
    outer = [
        (x0 + 0.02 * (x1 - x0), z0 + 0.10 * (z1 - z0)),
        (x1, z0 + 0.22 * (z1 - z0)),
        (x1, z1),
        (x0, z1),
        (x0, z0 + 0.10 * (z1 - z0)),
    ]
    hole = hole_rect(
        x0 + 0.45 * (x1 - x0),
        x0 + 0.60 * (x1 - x0),
        z0 + 0.55 * (z1 - z0),
        z0 + 0.70 * (z1 - z0),
    )
    eb = [{"a": outer[0], "b": outer[1],
           "normal": edge_normal(outer[0], outer[1]), "surface_id": 10}]
    eb.extend(polygon_eb(hole, 10))
    area, cx, cz = component_measure(outer, [hole])
    return {
        "regular": False,
        "area": area,
        "cx": cx,
        "cz": cz,
        "outer": outer,
        "holes": [hole],
        "xlo": [(z0 + 0.10 * (z1 - z0), z1)],
        "xhi": [(z0 + 0.22 * (z1 - z0), z1)],
        "zlo": [(x0, x0 + 0.02 * (x1 - x0))],
        "zhi": [(x0, x1)],
        "eb": eb,
    }


def make_multi(axes, ix, iz):
    x0, x1 = axes[0][ix], axes[0][ix + 1]
    z0, z1 = axes[2][iz], axes[2][iz + 1]
    left_x1 = x0 + 0.32 * (x1 - x0)
    right_x0 = x0 + 0.52 * (x1 - x0)
    left_outer = rect(x0, left_x1, z0, z1)
    right_outer = rect(right_x0, x1, z0, z1)
    left_area, left_cx, left_cz = component_measure(left_outer, [])
    right_area, right_cx, right_cz = component_measure(right_outer, [])
    left = {
        "regular": False, "area": left_area, "cx": left_cx, "cz": left_cz,
        "outer": left_outer, "holes": [],
        "xlo": [(z0, z1)], "xhi": [],
        "zlo": [(x0, left_x1)], "zhi": [(x0, left_x1)],
        "eb": [{"a": (left_x1, z0), "b": (left_x1, z1),
                "normal": (1.0, 0.0), "surface_id": 10}],
    }
    right = {
        "regular": False, "area": right_area, "cx": right_cx, "cz": right_cz,
        "outer": right_outer, "holes": [],
        "xlo": [], "xhi": [(z0, z1)],
        "zlo": [(right_x0, x1)], "zhi": [(right_x0, x1)],
        "eb": [{"a": (right_x0, z0), "b": (right_x0, z1),
                "normal": (-1.0, 0.0), "surface_id": 10}],
    }
    return [left, right]


def build_columns(axes, variant):
    nx = len(axes[0]) - 1
    nz = len(axes[2]) - 1
    columns = []
    for iz in range(nz):
        for ix in range(nx):
            if variant == "nanoscale":
                comps = ([make_regular(axes, ix, iz)]
                         if (ix == 0 and iz == 0) else [])
            elif variant == "uniform":
                comps = [] if (ix == 3 and iz == 3) else [make_regular(axes, ix, iz)]
            elif (ix == 3 and iz == 4) or (ix == 3 and iz == 0):
                comps = []
            elif ix == 1 and iz == 1:
                comps = [make_cut(axes, ix, iz)]
            elif ix == 2 and iz == 2:
                comps = make_multi(axes, ix, iz)
            else:
                comps = [make_regular(axes, ix, iz)]
            columns.append((ix, iz, comps))
    return columns


def write_packet(path, axes, variant, version, mask):
    columns = build_columns(axes, variant)
    nx = len(axes[0]) - 1
    ny = len(axes[1]) - 1
    nz = len(axes[2]) - 1
    surfaces = [(0, "CARTESIAN_CUT_INTERFACE"),
                (10, "L02:test_embedded_wall"),
                (EMBEDDED_SURFACE, "L02:floating_reticle")]

    rings = []
    ring_points = []
    faces = []
    eb_segments = []
    components = []
    column_records = []
    for column_index, (ix, iz, comps) in enumerate(columns):
        comp_off = len(components)
        for local_id, comp in enumerate(comps):
            gid = len(components)
            ring_off = len(rings)
            ring_count = 0
            if not comp["regular"]:
                for outer in [comp["outer"]]:
                    rings.append((len(ring_points), len(outer), gid, 0))
                    ring_points.extend(outer)
                    ring_count += 1
                for hole in comp["holes"]:
                    rings.append((len(ring_points), len(hole), gid, 1))
                    ring_points.extend(hole)
                    ring_count += 1
            side_offsets = {}
            for side in ("xlo", "xhi", "zlo", "zhi"):
                side_offsets[side] = (len(faces), len(comp[side]))
                faces.extend((s0, s1, gid) for s0, s1 in comp[side])
            eb_off = len(eb_segments)
            eb_segments.extend(dict(edge, component=gid) for edge in comp["eb"])
            flags = 0
            if comp["regular"]:
                flags |= COMP_REGULAR
            if comp["holes"]:
                flags |= COMP_HOLES
            if comp["eb"]:
                flags |= COMP_EB
            components.append({
                "column": column_index, "local_id": local_id,
                "ring_off": ring_off, "ring_count": ring_count,
                "eb_off": eb_off, "eb_count": len(comp["eb"]),
                "xlo": side_offsets["xlo"], "xhi": side_offsets["xhi"],
                "zlo": side_offsets["zlo"], "zhi": side_offsets["zhi"],
                "flags": flags, "area": comp["area"],
                "cx": comp["cx"], "cz": comp["cz"],
            })
        cell_area = ((axes[0][ix + 1] - axes[0][ix]) *
                     (axes[2][iz + 1] - axes[2][iz]))
        gas_area = sum(comp["area"] for comp in comps)
        if comps:
            cx = sum(comp["area"] * comp["cx"] for comp in comps) / gas_area
            cz = sum(comp["area"] * comp["cz"] for comp in comps) / gas_area
        else:
            cx = 0.5 * (axes[0][ix] + axes[0][ix + 1])
            cz = 0.5 * (axes[2][iz] + axes[2][iz + 1])
        flags = 0
        if not comps:
            flags |= COL_COVERED
        if any(not comp["regular"] for comp in comps):
            flags |= COL_CUT
        if comps and all(comp["regular"] for comp in comps):
            flags |= COL_REGULAR
        if len(comps) > 1:
            flags |= COL_MULTI
        column_records.append({
            "ix": ix, "iz": iz, "comp_off": comp_off,
            "comp_count": len(comps), "flags": flags,
            "cell_area": cell_area, "gas_area": gas_area,
            "cx": cx, "cz": cz,
        })

    physical = [(e["a"][0], e["a"][1], e["b"][0], e["b"][1],
                 e["normal"][0], e["normal"][1], e["surface_id"])
                for e in eb_segments]
    physical.append((mask["x0"], mask["plane_z"], mask["x1"], mask["plane_z"],
                     0.0, 1.0, EMBEDDED_SURFACE))
    if version == 1:
        physical = []

    gas_area = sum(c["gas_area"] for c in column_records)
    domain_area = (axes[0][-1] - axes[0][0]) * (axes[2][-1] - axes[2][0])
    gas_volume = gas_area * (axes[1][-1] - axes[1][0])
    domain_volume = domain_area * (axes[1][-1] - axes[1][0])
    covered = sum(1 for c in column_records if c["flags"] & COL_COVERED)
    cut = sum(1 for c in column_records if c["flags"] & COL_CUT)
    multi = sum(1 for c in column_records if c["flags"] & COL_MULTI)

    header = bytearray(HEADER_SIZE)
    off = 0

    def put(fmt, *values):
        nonlocal off
        data = pack(fmt, *values)
        header[off:off + len(data)] = data
        off += len(data)

    header[0:8] = ("CARTEB%02d" % version).encode("ascii")
    off = 8
    put("I", version)
    put("I", HEADER_SIZE)
    put("Q", nx)
    put("Q", ny)
    put("Q", nz)
    put("Q", len(column_records))
    put("Q", len(components))
    put("Q", len(rings))
    put("Q", len(ring_points))
    put("Q", len(faces))
    put("Q", len(eb_segments))
    put("Q", len(surfaces))
    put("Q", covered)
    put("Q", cut)
    put("Q", multi)
    put("I", MASK_FLOATING)
    put("I", 0)
    put("I", 0)
    put("I", 0)
    put("Q", len(physical))
    put("d", axes[0][0])
    put("d", axes[0][-1])
    put("d", axes[1][0])
    put("d", axes[1][-1])
    put("d", axes[2][0])
    put("d", axes[2][-1])
    put("d", mask["x0"])
    put("d", mask["x1"])
    put("d", mask["y0"])
    put("d", mask["y1"])
    put("d", mask["plane_z"])
    put("d", max(0.0, domain_area - gas_area))
    put("d", 0.0)
    put("d", gas_area)
    put("d", gas_volume)
    put("d", domain_area)
    put("d", domain_volume)
    put("d", gas_area)
    put("d", gas_volume)
    header[off:off + 65] = SOURCE_SHA.encode()[:64] + b"\0"
    off += 65
    header[off:off + 65] = AXES_SHA.encode()[:64] + b"\0"
    off += 65
    script = SCRIPT_VERSION.encode()[:31]
    header[off:off + 32] = script + b"\0" * (32 - len(script))
    off += 32
    if version >= 3:
        struct.pack_into("<i", header, 520, EMBEDDED_SURFACE)

    body = bytearray()
    for axis in axes:
        body += struct.pack("<" + "d" * len(axis), *axis)
    for surface_id, label in surfaces:
        encoded = label.encode()
        body += pack("iI", surface_id, len(encoded))
        body += encoded
    axis_bytes = sum(8 * len(axis) for axis in axes)
    surface_bytes = sum(8 + len(label.encode()) for _, label in surfaces)
    component_offset = (HEADER_SIZE + axis_bytes + surface_bytes +
                        len(column_records) * 56)
    for record in column_records:
        body += pack("IIIIII", record["ix"], record["iz"],
                     record["comp_off"], record["comp_count"],
                     record["flags"], 0)
        body += struct.pack("<4d", record["cell_area"], record["gas_area"],
                            record["cx"], record["cz"])
    for comp in components:
        body += pack("IIIIIIIIIIIIIIII",
                     comp["column"], comp["local_id"],
                     comp["ring_off"], comp["ring_count"],
                     comp["eb_off"], comp["eb_count"],
                     comp["xlo"][0], comp["xlo"][1],
                     comp["xhi"][0], comp["xhi"][1],
                     comp["zlo"][0], comp["zlo"][1],
                     comp["zhi"][0], comp["zhi"][1],
                     comp["flags"], 0)
        body += struct.pack("<3d", comp["area"], comp["cx"], comp["cz"])
    for point_off, point_count, component, is_hole in rings:
        body += pack("IIII", point_off, point_count, component, is_hole)
    for x, z in ring_points:
        body += struct.pack("<2d", x, z)
    for s0, s1, component in faces:
        body += pack("ddII", s0, s1, component, 0)
    for e in eb_segments:
        body += struct.pack("<6dIi", e["a"][0], e["a"][1],
                            e["b"][0], e["b"][1],
                            e["normal"][0], e["normal"][1],
                            e["component"], int(e["surface_id"]))
    if version >= 2:
        for ax, az, bx, bz, nx, nz, surface_id in physical:
            body += struct.pack("<6dIi", ax, az, bx, bz, nx, nz,
                                int(surface_id), 0)
    path.write_bytes(header + body)
    if version >= 2:
        data = bytearray(path.read_bytes())
        fingerprint = 0xcbf29ce484222325
        for byte in data[HEADER_SIZE:]:
            fingerprint = ((fingerprint ^ byte) * 0x100000001b3) & 0xffffffffffffffff
        struct.pack_into("<Q", data, 512, fingerprint)
        path.write_bytes(data)
    return {"component_offset": component_offset, "version": version}


def refresh_fingerprint(data):
    if struct.unpack_from("<I", data, 8)[0] < 2:
        return data
    fingerprint = 0xcbf29ce484222325
    for byte in data[HEADER_SIZE:]:
        fingerprint = ((fingerprint ^ byte) * 0x100000001b3) & 0xffffffffffffffff
    struct.pack_into("<Q", data, 512, fingerprint)
    return data


def write_corrupt_variants(out_dir, valid_path, meta):
    data = bytearray(valid_path.read_bytes())
    bad = bytearray(data)
    bad[7] = ord("2")
    (out_dir / "bad_magic.ceb").write_bytes(bad)
    (out_dir / "truncated.ceb").write_bytes(data[:-100])
    bad = bytearray(data)
    bad[-1] ^= 0xFF
    (out_dir / "bad_body_fnv.ceb").write_bytes(bad)
    bad = bytearray(data)
    struct.pack_into("<Q", bad, 40, 0xFFFFFFFF)
    (out_dir / "bad_count.ceb").write_bytes(bad)
    bad = bytearray(data)
    struct.pack_into("<I", bad, meta["component_offset"] + 8, 0xFFFFFFF0)
    (out_dir / "bad_offset.ceb").write_bytes(refresh_fingerprint(bad))
    bad = bytearray(data)
    first_axis = struct.unpack_from("<d", bad, HEADER_SIZE)[0]
    struct.pack_into("<d", bad, HEADER_SIZE + 8, first_axis)
    (out_dir / "bad_axes.ceb").write_bytes(refresh_fingerprint(bad))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", required=True)
    args = parser.parse_args()
    out = Path(args.output_dir)
    out.mkdir(parents=True, exist_ok=True)

    main_axes = [
        [-0.5, -0.4, -0.15, 0.05, 0.5],
        [-0.5, -0.1, 0.2, 0.5],
        [-0.5, -0.2, -0.05, 0.1, 0.3, 0.5],
    ]
    main_mask = {"x0": -0.4, "x1": 0.05, "y0": -0.5, "y1": 0.5,
                 "plane_z": 0.0}
    meta = write_packet(out / "ceb_v3.ceb", main_axes, "main", 3, main_mask)
    write_packet(out / "ceb_v2.ceb", main_axes, "main", 2, main_mask)
    write_packet(out / "ceb_v1.ceb", main_axes, "main", 1, main_mask)

    uniform_axes = [
        [-0.5, -0.25, 0.0, 0.25, 0.5],
        [-0.5, -0.25, 0.0, 0.25, 0.5],
        [-0.5, -0.25, 0.0, 0.25, 0.5],
    ]
    uniform_mask = {"x0": -0.5, "x1": 0.5, "y0": -0.5, "y1": 0.5,
                    "plane_z": 0.0}
    write_packet(out / "ceb_uniform_v3.ceb", uniform_axes, "uniform", 3,
                 uniform_mask)

    nanoscale_axes = [
        [-2.0e-8, -1.0e-8, 0.0, 1.0e-8, 2.0e-8],
        [-2.0e-8, -1.0e-8, 0.0, 1.0e-8, 2.0e-8],
        [-2.0e-8, -1.0e-8, 0.0, 1.0e-8, 2.0e-8],
    ]
    nanoscale_mask = {"x0": -2.0e-8, "x1": 2.0e-8, "y0": -2.0e-8,
                      "y1": 2.0e-8, "plane_z": 0.0}
    write_packet(out / "ceb_nanoscale_v3.ceb", nanoscale_axes, "nanoscale", 3,
                 nanoscale_mask)
    write_corrupt_variants(out, out / "ceb_v3.ceb", meta)
    print(out)


if __name__ == "__main__":
    main()

# L02 contribution history (Git author dates; edit times include timezone).
# 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
# 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)

# Original HEMPT algorithm and scripts by Zhaoyan Tian.
"""01 — Terminal-ring taper, dimensions and conforming polygon partition.

All dimensions are in millimeters. The ceramic exit is flush with the
downstream face of the third magnet, as specified for this model.
"""
from dataclasses import dataclass, replace
from itertools import product
import math


@dataclass(frozen=True)
class DesignParameters:
    magnet_inner_radius_mm: float = 11.0
    magnet_outer_radius_mm: float = 16.0
    ceramic_radius_mm: float = 9.0
    magnet1_length_mm: float = 6.0
    magnet2_length_mm: float = 6.0
    magnet3_length_mm: float = 30.0
    iron1_axial_length_mm: float = 2.0
    iron2_axial_length_mm: float = 2.0
    iron1_radial_thickness_mm: float = 2.0
    iron2_radial_thickness_mm: float = 2.0
    t_up_mm: float | None = None
    t_exit_mm: float | None = None
    s_start_mm: float = 0.0
    s_end_mm: float | None = None

    @property
    def magnet_radial_thickness_mm(self):
        return self.magnet_outer_radius_mm - self.magnet_inner_radius_mm

    @property
    def magnet3_start_mm(self):
        return (self.magnet1_length_mm + self.iron1_axial_length_mm +
                self.magnet2_length_mm + self.iron2_axial_length_mm)

    @property
    def magnet_exit_mm(self):
        return self.magnet3_start_mm + self.magnet3_length_mm

    @property
    def ceramic_exit_mm(self):
        """Channel exit (mm): this geometry keeps ceramic flush with magnet 3."""
        return self.magnet_exit_mm

    @property
    def magnet3_midpoint_mm(self):
        """Reference z (mm) for the centre of the fixed terminal stage."""
        return self.magnet3_start_mm + self.magnet3_length_mm / 2.0

    @property
    def upstream_thickness_mm(self):
        return self.magnet_radial_thickness_mm if self.t_up_mm is None else self.t_up_mm

    @property
    def exit_thickness_mm(self):
        return self.magnet_radial_thickness_mm if self.t_exit_mm is None else self.t_exit_mm

    @property
    def slope_start_z_mm(self):
        return self.magnet3_start_mm + self.s_start_mm

    @property
    def slope_end_offset_mm(self):
        return self.magnet3_length_mm if self.s_end_mm is None else self.s_end_mm

    @property
    def slope_end_z_mm(self):
        return self.magnet3_start_mm + self.slope_end_offset_mm

    def outer_radius_at(self, z_mm):
        fraction = min(1.0, max(0.0, z_mm - self.slope_start_z_mm)
                       / (self.slope_end_offset_mm - self.s_start_mm))
        return (self.magnet_inner_radius_mm + self.upstream_thickness_mm
                + (self.exit_thickness_mm - self.upstream_thickness_mm) * fraction)

    def validate(self):
        for name, value in vars(self).items():
            if name in ("t_up_mm", "t_exit_mm", "s_end_mm") and value is None:
                continue
            if (not isinstance(value, (int, float)) or not math.isfinite(value)
                    or (value < 0 if name == "s_start_mm" else value <= 0)):
                raise ValueError(f"{name} must be finite and {'nonnegative' if name == 's_start_mm' else 'positive'} (mm)")
        if not (2.0 < self.ceramic_radius_mm < self.magnet_inner_radius_mm <
                self.magnet_outer_radius_mm):
            raise ValueError("Require 2 < ceramic radius < magnet inner radius < outer radius; model must fit in the domain")
        width = self.magnet_radial_thickness_mm
        if not (self.iron1_radial_thickness_mm < width and self.iron2_radial_thickness_mm < width):
            raise ValueError("Each iron radial thickness must be smaller than the magnet radial thickness")
        if max(self.upstream_thickness_mm, self.exit_thickness_mm) > width:
            raise ValueError("Terminal taper must stay within the original outer radius")
        if not 0 <= self.s_start_mm < self.slope_end_offset_mm <= self.magnet3_length_mm:
            raise ValueError("Require 0 <= slope start < slope end <= terminal length")
        return self


DEFAULT_DESIGN = DesignParameters()

# 两端厚度、斜面起止位置的范围和步长只在这里设置，其他模块直接读取。
THICKNESS_MIN_MM = 2.0
THICKNESS_MAX_MM = 5.0
THICKNESS_STEP_MM = 0.5
START_MIN_MM = 0.0
START_STEP_MM = 1.0
START_MAX_MM = DEFAULT_DESIGN.magnet3_length_mm - START_STEP_MM
END_STEP_MM = START_STEP_MM
END_MIN_MM = START_MIN_MM + END_STEP_MM
END_MAX_MM = DEFAULT_DESIGN.magnet3_length_mm
ORIGINAL_THICKNESS_MM = DEFAULT_DESIGN.magnet_radial_thickness_mm
VARIABLE_COLUMNS = ("t_up_mm", "t_exit_mm", "s_start_mm", "s_end_mm")
BOUNDS = ((THICKNESS_MIN_MM, THICKNESS_MAX_MM),) * 2 + ((START_MIN_MM, START_MAX_MM), (END_MIN_MM, END_MAX_MM))
VARIABLE_STEPS_MM = (THICKNESS_STEP_MM,) * 2 + (START_STEP_MM, END_STEP_MM)
BASELINE = (ORIGINAL_THICKNESS_MM, ORIGINAL_THICKNESS_MM, 0.0, DEFAULT_DESIGN.magnet3_length_mm)


def integer_grid_bounds(bounds, step):
    """Return integer indices; reject bounds not aligned to the configured step."""
    low, high = bounds
    if not all(math.isfinite(v) for v in (low, high, step)) or step <= 0 or low > high:
        raise ValueError("Invalid variable bounds or step")
    indices = tuple(round(value / step) for value in bounds)
    if any(not math.isclose(value / step, index, rel_tol=0, abs_tol=1e-8)
           for value, index in zip(bounds, indices)):
        raise ValueError("Variable bounds must align with the configured step")
    return indices


def grid_values(bounds, step):
    low, high = integer_grid_bounds(bounds, step)
    return tuple(index * step for index in range(low, high + 1))


THICKNESS_VALUES_MM = grid_values(BOUNDS[1], THICKNESS_STEP_MM)


# 由上面的结构尺寸生成轴对称计算域与磁路几何。
# Comparable background mesh near the physical circuit and channel.
# Extra-fine 0.00625 mm axis refinement remains local to the exit null.
PHYSICAL_REGION_MESH_MM = 0.2
EXIT_AIR_MESH_MM = 0.1


@dataclass(frozen=True)
class Domain:
    r_max_mm: float = 290.0
    z_min_mm: float = -180.0
    z_max_mm: float = 370.0


def _reference_partition(p, domain=Domain()):
    """Original uncut partition, preserving baseline node/segment/label order."""
    p.validate()
    ri = p.magnet_inner_radius_mm
    ro = p.magnet_outer_radius_mm
    rc = p.ceramic_radius_mm
    l1, l2 = p.magnet1_length_mm, p.magnet2_length_mm
    d1, d2 = p.iron1_axial_length_mm, p.iron2_axial_length_mm
    t1, t2 = p.iron1_radial_thickness_mm, p.iron2_radial_thickness_mm

    # 沿轴向依次为：一级磁环、一级纯铁、二级磁环、二级纯铁、三级磁环。
    a = l1
    b = l1 + d1
    c = l1 + d1 + l2
    d = p.magnet3_start_mm
    ze = p.ceramic_exit_mm
    if not all(math.isfinite(value) for value in (
            domain.r_max_mm, domain.z_min_mm, domain.z_max_mm)):
        raise ValueError("Domain dimensions must be finite")
    if not (domain.z_min_mm <= 0 < ze < domain.z_max_mm and ro < domain.r_max_mm):
        raise ValueError("The entire magnet assembly must fit inside the computational domain")

    r_edges = sorted(set(
        [0., rc, ri, ri + t1, ri + t2, ro, domain.r_max_mm]
    ))
    z_extra = [ze - 5., ze + 4., ze + 9., ze + 50.]
    # Each clipped cell must lie entirely on one linear part of the wall.
    # Split at both corners; preserve the old partition when end=L3.
    if p.upstream_thickness_mm != p.exit_thickness_mm:
        if p.s_start_mm > 0:
            z_extra.append(p.slope_start_z_mm)
        if p.slope_end_offset_mm < p.magnet3_length_mm:
            z_extra.append(p.slope_end_z_mm)
    z_edges = sorted(set(
        [domain.z_min_mm, 0., a, b, c, d, ze, domain.z_max_mm]
        + [z for z in z_extra if domain.z_min_mm < z < domain.z_max_mm]
    ))
    for edges in (r_edges, z_edges):
        if min(high - low for low, high in zip(edges[:-1], edges[1:])) < 1e-7:
            raise ValueError("Geometry boundaries are too close; check design dimensions")

    nr, nz = len(r_edges), len(z_edges)
    nodes = [(r, z) for z in z_edges for r in r_edges]

    def node_index(ir, iz):
        return iz * nr + ir

    # 仅计算域外边界和轴线施加A=0，内部区域分界不施加磁边界。
    segments = []
    for iz in range(nz):
        for ir in range(nr - 1):
            segments.append((node_index(ir, iz), node_index(ir + 1, iz),
                             int(iz in (0, nz - 1))))
    for ir in range(nr):
        for iz in range(nz - 1):
            segments.append((node_index(ir, iz), node_index(ir, iz + 1),
                             int(ir in (0, nr - 1))))

    labels = []
    for za, zb in zip(z_edges[:-1], z_edges[1:]):
        z = (za + zb) / 2
        for ra, rb in zip(r_edges[:-1], r_edges[1:]):
            r = (ra + rb) / 2
            material, angle, mesh = "Air", 0.0, -1.0

            if ri < r < ro:
                # 1. 第一级永磁体：单独定义，磁化方向90度。
                if 0 < z < a:
                    material, angle = "yong", 90.0
                # 2. 第一级纯铁。
                elif a < z < b and r < ri + t1:
                    material = "Pure Iron"
                # 3. 第二级永磁体：磁化方向270度。
                elif b < z < c:
                    material, angle = "yong", 270.0
                # 4. 第二级纯铁。
                elif c < z < d and r < ri + t2:
                    material = "Pure Iron"
                # 5. 原始第三级永磁体。
                elif d < z < ze:
                    material, angle = "yong", 90.0

            # 网格设置适用于每个区域，不能缩进到上面的磁环径向判断内。
            if material in ("yong", "Pure Iron") or (
                    material == "Air" and r < ri and 0 <= z <= ze + 50):
                mesh = PHYSICAL_REGION_MESH_MM
            if material == "Air" and r < ri and ze - 5 <= z <= ze + 9:
                mesh = EXIT_AIR_MESH_MM
            labels.append((r, z, material, mesh, angle))

    return nodes, segments, labels


def _area(polygon):
    """Signed area; all faces are counterclockwise convex polygons."""
    return sum(a[0]*b[1] - b[0]*a[1]
               for a, b in zip(polygon, polygon[1:] + polygon[:1])) / 2


def _clip(polygon, p, inside):
    """Clip against the exact slanted outer wall, without a staircase."""
    def distance(point):
        value = point[0] - p.outer_radius_at(point[1])
        return value if inside else -value

    clipped = []
    for a, b in zip(polygon, polygon[1:] + polygon[:1]):
        da, db = distance(a), distance(b)
        if da <= 0:
            clipped.append(a)
        if (da < 0 < db) or (db < 0 < da):
            t = da / (da - db)
            clipped.append((a[0] + t*(b[0]-a[0]), a[1] + t*(b[1]-a[1])))
    unique = list(dict.fromkeys((round(r, 10), round(z, 10)) for r, z in clipped))
    return unique if len(unique) >= 3 and _area(unique) > 1e-9 else []


def _partition_faces(p, domain):
    """Split only terminal-ring cells into magnet and surrounding air."""
    nodes, _, labels = _reference_partition(p, domain)
    rs, zs = sorted({r for r, _ in nodes}), sorted({z for _, z in nodes})
    faces = []
    for iz, (za, zb) in enumerate(zip(zs, zs[1:])):
        for ir, (ra, rb) in enumerate(zip(rs, rs[1:])):
            _, z, material, mesh, angle = labels[iz*(len(rs)-1) + ir]
            polygon = [(ra, za), (rb, za), (rb, zb), (ra, zb)]
            if material == "yong" and p.magnet3_start_mm < z < p.magnet_exit_mm:
                for inside in (True, False):
                    part = _clip(polygon, p, inside)
                    if part:
                        faces.append((part, "yong" if inside else "Air",
                                      mesh if inside else -1.0, angle if inside else 0.0))
            else:
                faces.append((polygon, material, mesh, angle))
    return faces


def build_geometry(p, domain=Domain()):
    """Return FEMM nodes, conforming segments and one label per closed face."""
    p.validate()
    if (p.upstream_thickness_mm == p.magnet_radial_thickness_mm
            and p.exit_thickness_mm == p.magnet_radial_thickness_mm):
        return _reference_partition(p, domain)

    faces = _partition_faces(p, domain)
    nodes = list(dict.fromkeys(point for polygon, *_ in faces for point in polygon))
    indices = {point: index for index, point in enumerate(nodes)}
    segments, seen, labels = [], set(), []
    for polygon, material, mesh, angle in faces:
        # A vertex mean lies strictly inside a nondegenerate convex face.
        r = sum(point[0] for point in polygon) / len(polygon)
        z = sum(point[1] for point in polygon) / len(polygon)
        labels.append((r, z, material, mesh, angle))
        for a, b in zip(polygon, polygon[1:] + polygon[:1]):
            dr, dz = b[0]-a[0], b[1]-a[1]
            length2 = dr*dr + dz*dz
            # Split both neighbours at every shared vertex, including where
            # the slope meets a horizontal or vertical reference-grid line.
            on_edge = []
            for point, index in indices.items():
                t = ((point[0]-a[0])*dr + (point[1]-a[1])*dz) / length2
                cross = (point[0]-a[0])*dz - (point[1]-a[1])*dr
                if -1e-12 <= t <= 1+1e-12 and abs(cross) <= 1e-9*math.sqrt(length2):
                    on_edge.append((t, index))
            on_edge.sort()
            boundary = int((a[0] == b[0] and a[0] in (0, domain.r_max_mm)) or
                           (a[1] == b[1] and a[1] in (domain.z_min_mm, domain.z_max_mm)))
            for (_, first), (_, second) in zip(on_edge, on_edge[1:]):
                key = tuple(sorted((first, second)))
                if key not in seen:
                    seen.add(key)
                    segments.append((first, second, boundary))
    return nodes, segments, labels


def canonical_geometry(variables):
    """Validate and normalize physical millimetres on the configured grid."""
    if len(variables) != len(VARIABLE_COLUMNS):
        raise ValueError("Four variables required: t_up, t_exit, s_start, s_end")
    result = []
    for value, bounds, step in zip(variables, BOUNDS, VARIABLE_STEPS_MM):
        value = float(value)
        if not math.isfinite(value):
            raise ValueError("Nonfinite design variable")
        index = round(value / step)
        if abs(value / step - index) > 1e-8:
            raise ValueError(f"Variable must align with {step:g} mm: {variables}")
        normalized = index * step
        if not bounds[0] <= normalized <= bounds[1]:
            raise ValueError(f"Variable out of range {bounds}: {variables}")
        result.append(normalized)
    if result[2] >= result[3]:
        raise ValueError("Slope start must be smaller than slope end")
    if result[0] == result[1]:
        result[2:] = [0.0, DEFAULT_DESIGN.magnet3_length_mm]
        # Both corner positions are irrelevant for a uniform ring.
    return tuple(result)


def make_design(variables):
    t_up, t_exit, start, end = canonical_geometry(variables)
    return replace(DEFAULT_DESIGN, t_up_mm=t_up, t_exit_mm=t_exit,
                   s_start_mm=start, s_end_mm=end).validate()


def discrete_geometries():
    """Baseline first; ordered corner pairs, merging all uniform rings."""
    grids = [grid_values(bounds, step) for bounds, step in zip(BOUNDS, VARIABLE_STEPS_MM)]
    points = list(dict.fromkeys(canonical_geometry(point) for point in product(*grids)
                               if point[2] < point[3]))
    if BASELINE not in points:
        raise ValueError("Original baseline must be included in the thickness grid")
    return [BASELINE] + [point for point in points if point != BASELINE]


def preflight_geometry_space():
    """Check every planar partition without opening FEMM."""
    for point in discrete_geometries():
        design = make_design(point)
        nodes, segments, labels = build_geometry(design)
        if len(nodes) != len(set(nodes)):
            raise ValueError(f"Duplicate nodes: {point}")
        edges = {tuple(sorted((a, b))) for a, b, _ in segments}
        if len(edges) != len(segments) or any(a == b for a, b in edges):
            raise ValueError(f"Duplicate or zero-length segments: {point}")
        if not labels or len(nodes) - len(segments) + len(labels) != 1:
            raise ValueError(f"Inconsistent planar partition: {point}")
        faces = _partition_faces(design, Domain())
        # Area of the tapered annulus in the meridional cross-section.
        area = sum(_area(poly) for poly, material, _, _ in faces
                   if material == "yong" and
                   min(z for _, z in poly) >= design.magnet3_start_mm)
        expected = (design.s_start_mm * design.upstream_thickness_mm
                    + (design.slope_end_offset_mm - design.s_start_mm)
                    * (design.upstream_thickness_mm + design.exit_thickness_mm) / 2
                    + (design.magnet3_length_mm - design.slope_end_offset_mm)
                    * design.exit_thickness_mm)
        if not math.isclose(area, expected, rel_tol=1e-10, abs_tol=1e-7):
            raise ValueError(f"Incorrect terminal magnet area: {point}")
    return len(discrete_geometries())

# Contributor: Codex (supplement packaging), 2026-12-07 12:20 +0800
# 2026-12-07 12:20 +08:00 | Yinjian Zhao | supplement packaging (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)
# 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted)

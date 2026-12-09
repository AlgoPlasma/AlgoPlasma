# Original HEMPT algorithm and scripts by Zhaoyan Tian.
"""01 — Two-parameter geometry, dimensions and axisymmetric partition.

All dimensions are in millimeters. The ceramic exit is flush with the
downstream face of the third magnet, as specified for this model.
"""
from dataclasses import dataclass, replace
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
    magnet3_cut_thickness_mm: float = 0.0
    magnet3_cut_length_mm: float = 0.0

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

    def validate(self):
        for name, value in vars(self).items():
            minimum = 0 if name in ("magnet3_cut_thickness_mm", "magnet3_cut_length_mm") else None
            if (not isinstance(value, (int, float)) or not math.isfinite(value)
                    or (value < 0 if minimum == 0 else value <= 0)):
                raise ValueError(f"{name} must be a positive finite number (mm)")
        if not (2.0 < self.ceramic_radius_mm < self.magnet_inner_radius_mm <
                self.magnet_outer_radius_mm):
            raise ValueError("Require 2 < ceramic radius < magnet inner radius < outer radius; model must fit in the domain")
        width = self.magnet_radial_thickness_mm
        if not (self.iron1_radial_thickness_mm < width and self.iron2_radial_thickness_mm < width):
            raise ValueError("Each iron radial thickness must be smaller than the magnet radial thickness")
        if self.magnet3_cut_thickness_mm >= width:
            raise ValueError("Magnet 3 cut thickness must be smaller than its radial thickness")
        if self.magnet3_cut_length_mm > self.magnet3_length_mm:
            raise ValueError("Magnet 3 cut length cannot exceed its axial length")
        return self


DEFAULT_DESIGN = DesignParameters()

# 设计变量只在此处设置；范围、离散网格和基准参数均由此派生。
LENGTH_MIN_MM = 0
LENGTH_MAX_MM = DEFAULT_DESIGN.magnet3_length_mm
LENGTH_STEP_MM = 1
THICKNESS_MIN_MM = 2.0
THICKNESS_MAX_MM = 4.0
THICKNESS_STEP_MM = 0.5
ORIGINAL_THICKNESS_MM = DEFAULT_DESIGN.magnet_radial_thickness_mm
VARIABLE_COLUMNS = ("Ls_mm", "ts_mm")
BOUNDS = ((LENGTH_MIN_MM, LENGTH_MAX_MM), (THICKNESS_MIN_MM, THICKNESS_MAX_MM))
VARIABLE_STEPS_MM = (LENGTH_STEP_MM, THICKNESS_STEP_MM)
BASELINE = (0, ORIGINAL_THICKNESS_MM)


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


LENGTH_VALUES_MM = grid_values(BOUNDS[0], LENGTH_STEP_MM)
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


def build_geometry(p, domain=Domain()):
    """生成节点、线段和区域标签；各级磁环独立判断，台阶仅作用于第三级。"""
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

    cut = p.magnet3_cut_thickness_mm
    cut_length = p.magnet3_cut_length_mm
    active_cut = cut > 0 and cut_length > 0
    r_edges = sorted(set(
        [0., rc, ri, ri + t1, ri + t2, ro, domain.r_max_mm]
        + ([ro - cut] if active_cut else [])
    ))
    z_extra = [ze - 5., ze + 4., ze + 9., ze + 50.]
    z_edges = sorted(set(
        [domain.z_min_mm, 0., a, b, c, d, ze, domain.z_max_mm]
        + [z for z in z_extra if domain.z_min_mm < z < domain.z_max_mm]
        + ([ze - cut_length] if active_cut else [])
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
                # 5. 第三级永磁体：单独定义，只有这里应用出口端台阶。
                elif d < z < ze:
                    if not (active_cut and z > ze - cut_length and r > ro - cut):
                        material, angle = "yong", 90.0

            # 网格设置适用于每个区域，不能缩进到上面的磁环径向判断内。
            if material in ("yong", "Pure Iron") or (
                    material == "Air" and r < ri and 0 <= z <= ze + 50):
                mesh = PHYSICAL_REGION_MESH_MM
            if material == "Air" and r < ri and ze - 5 <= z <= ze + 9:
                mesh = EXIT_AIR_MESH_MM
            labels.append((r, z, material, mesh, angle))

    return nodes, segments, labels


def canonical_geometry(x):
    """Normalize configured grid values; zero-length steps share the reference."""
    if len(x) != 2:
        raise ValueError("two design variables required")
    a, b = map(float, x)
    if not math.isfinite(a) or not math.isfinite(b):
        raise ValueError("nonfinite design variables")
    length_index, thickness_index = round(a / LENGTH_STEP_MM), round(b / THICKNESS_STEP_MM)
    if (abs(a / LENGTH_STEP_MM-length_index) > 1e-8 or
            abs(b / THICKNESS_STEP_MM-thickness_index) > 1e-8):
        raise ValueError(f"expected variable increments {VARIABLE_STEPS_MM} mm, got {x}")
    L = length_index * LENGTH_STEP_MM
    if L == BASELINE[0] and b == BASELINE[1]:
        return BASELINE
    if not (BOUNDS[0][0] <= L <= BOUNDS[0][1] and BOUNDS[1][0] <= b <= BOUNDS[1][1]):
        raise ValueError(f"dimensions out of range: {x}")
    return BASELINE if L == BASELINE[0] else (L, thickness_index * THICKNESS_STEP_MM)


def make_design(variables):
    """Map configured step variables onto the fixed reference magnet."""
    length, remaining = canonical_geometry(variables)
    return replace(
        DEFAULT_DESIGN,
        magnet3_cut_length_mm= float(length),
        magnet3_cut_thickness_mm= ORIGINAL_THICKNESS_MM - remaining,
    ).validate()


def discrete_geometries():
    """Enumerate the configured grid, merging all uncut references."""
    return [BASELINE] + [(length, thickness)
                         for length in LENGTH_VALUES_MM if length != BASELINE[0]
                         for thickness in THICKNESS_VALUES_MM]


def preflight_geometry_space():
    """Validate every distinct partition without opening FEMM."""
    for variables in discrete_geometries():
        nodes, segments, labels = build_geometry(make_design(variables))
        if len(nodes) != len(set(nodes)):
            raise ValueError(f"Duplicate geometry nodes: {variables}")
        edges = set()
        for first, second, _boundary in segments:
            edge = tuple(sorted((first, second)))
            if first == second or edge in edges:
                raise ValueError(f"Zero-length or duplicate segment: {variables}")
            edges.add(edge)
        if not labels:
            raise ValueError(f"Missing region labels: {variables}")
    return len(discrete_geometries())

# Contributor: Codex (supplement packaging), 2026-12-07 12:20 +0800
# 2026-12-07 12:20 +08:00 | Yinjian Zhao | supplement packaging (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)
# 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted)

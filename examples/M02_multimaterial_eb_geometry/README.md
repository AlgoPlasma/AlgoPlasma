# M02 geometry examples

[简体中文](README.zh-CN.md)

## Read physical moments from a Hall channel

Run from the repository root after configuring the [C++ dependencies](../../M_Boundary/M02_multimaterial_eb_geometry/README.md). The plot uses Python 3.10+ and Matplotlib 3.6+.

```bash
bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh --moments
```

The [C++ example](hall_channel/hall_moments.cpp) reads radial moments of degrees 0–8 on a [three-level mesh](topology_gallery/hall_levels.cpp). Look for `hall_moments.csv` and `hall_moments.png` in `hall_channel_results/`. Set `ALGOPLASMA_EB_BUILD_DIR` or `ALGOPLASMA_EB_OUTPUT_DIR` to change the build or output directory.

| CSV column | Domain and weight | Unit |
|---|---|---|
| `volume` | All plasma in the MG parent, including the downstream plume, weighted by rᵖ | m^(3+p) |
| `outlet` | The 16 plasma openings at z = 25 mm, weighted by rᵖ | m^(2+p) |
| `wall_nr` | All plasma–wall interfaces, weighted by rᵖ nᵣ with the outward plasma normal | m^(2+p) |

![Channel section, moments against analytic integrals and relative errors by degree](../../docs/source/images/M_Boundary/M02_multimaterial_eb_geometry/hall_moments.svg)

Lines show analytic annular integrals. Markers show C++ results. Each series is scaled by its analytic zeroth moment and (70 mm)ᵖ. The lower plot compares the original integrals. At degree zero, `wall_nr` equals outer wall area minus inner wall area. The [checker](hall_channel/moments.py) requires relative error at most 5×10⁻¹¹ for every entry. To verify with only the standard library, run `python3 examples/M02_multimaterial_eb_geometry/hall_channel/moments.py hall_channel_results/hall_moments.csv`.

## Read mixed moments from the same table

Use `mg` and `ml` from the example. Here `body` is a coarse fragment and `i` is the original interface row of an outlet opening. The calls select a cubic mixed volume moment, a fourth-degree area moment and a cubic normal moment.

```cpp
const auto v = checked(mg.rz_volume(body.id));
const auto f = checked(ml.rz_interface_piece(i));
const double M21 = checked(v.at({2, 1}));
const double A40 = checked(f.area({4, 0}));
const auto N30 = checked(f.normal({3, 0}));
```

`M21` integrates (r − r₀)²(z − z₀) about `v.center()`. The face moments use `f.center()`. The components of `N30` are ordered (r, φ, z) along the reference normal. Multiply by the chosen side’s `sigma` for the outward integral. The analytic comparison covers the three radial series in the table.

## Other entry points

| Task | Example |
|---|---|
| Build one cell and traverse incident faces | [Sphere and double cap](material_topology_getting_started.cpp) |
| Integrate x² and its gradient using XYZ moments | [Sphere moments](material_moments_getting_started.cpp) |
| Advance a nodal field in the host and rebuild | [Level set step](level_set_step.cpp) |
| Inspect Cartesian cut cells and connectivity | [Hall sections](hall_channel/hall_channel_case.cpp), using `4 4 4` in place of `--moments` above |
| Inspect interlevel links and multimaterial openings | [Hall hierarchy](topology_gallery/hall_levels.cpp) and [four materials in two cells](topology_gallery/four_materials.cpp) |

See the [getting started guide](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples.rst) for the other build commands and expected results.

<!-- 2026-12-27 15:12 +0800 | Kunpeng Zhong | create (Codex-assisted) -->

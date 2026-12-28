# M02 Embedded boundary geometry

[简体中文](README.zh-CN.md)

A single Cartesian3 cell, `[0,1] × [0,1] × [0,1/8]` in metres, is cut by `f = z + exp(x*x + y*y) - 5/4`, evaluated on the numerical coordinates in metres. The material rules assign plasma to `f < 0` and wall to `f > 0`. The original surface intersects both z caps in quarter-circle arcs. The lower and upper radii are `sqrt(log(5/4))` and `sqrt(log(9/8))` metres. Two more original curves on the `x=0` and `y=0` side faces complete the boundary of one EB face.

## Run independently

The runner uses `python3` (standard library only) to check the Hall output. With the [M02 build dependencies](../../../M_Boundary/M02_multimaterial_eb_geometry/README.md#build-and-test-independently) installed, run from the repository root.

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh
```

From another working directory, invoke the script by its path. The script finds M02 relative to itself and uses `.build-m02` at the repository root by default. `ALGOPLASMA_EB_BUILD_DIR` selects another build directory. Relative overrides are resolved from the directory where you invoke the script. Additional arguments go to CMake configuration.

```bash
ALGOPLASMA_EB_BUILD_DIR=/tmp/algoplasma-m02 \
  bash /path/to/AlgoPlasma/tests/014_boundary/M02_multimaterial_eb_geometry/run.sh \
  "-DCMAKE_PREFIX_PATH=$GEOMETRY_DEPS;$IBEX_PREFIX"
```

The runner builds `regular_cell_section_tests`, `material_topology_getting_started`, `hall_channel_case` and `hall_moments` with at most two build jobs. It runs `cell_regular_section_double_cap_graph` and `cell_regular_section_double_cap_controls` serially via CTest, then runs the public example in `double-cap` mode. The expected example output is:

```text
physical_cells=1 fragments=2 eb_faces=1 faces=11 incidences=12
```

Ten exterior face pieces have one fragment incidence each. The EB face has two, one for each material. The CTests exercise both public topology builders, original curve membership, orientation under sign reversal and axis permutations, and diagnostics when depth, work or admissibility is insufficient. This case covers the regular double-cap route in one physical ML0/MG0 cell. Local analysis seams are removed before the graph is published.

[Public C++ example and its request budget](../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp)

The runner checks the 4³ Hall mesh coordinates in metres and the exported C++ graph. The bottom corner cell contains a sliver of channel plasma sharing one EB face with the wall. The grid has 64 plasma and 32 wall fragments, 188 ordinary openings and 32 EB faces. Ordinary openings connect one plasma region and two wall regions. The runner also checks that all four bottom corners on an 8³ mesh contain only wall material. The JSON check uses the Python standard library. [Hall thruster channel example](../../../M_Boundary/M02_multimaterial_eb_geometry/README.md#hall-thruster-channel)

The [cylindrical Hall example](../../../examples/M02_multimaterial_eb_geometry/README.md) uses three mesh levels. The runner compares volume, outlet area and signed wall normal moments of degrees 0–8 with annular integrals. All 27 values must be finite with relative error at most 5×10⁻¹¹ each. This check needs no plotting package.

## Regression suites

The 14 default tests cover input, floating-point state, double caps, four balls, XYZ/RZ moments, ML/MG conservation and nodal evolution. The 25 extra tests cover compatibility, near tangency, projection, resource limits and concurrent queries. See the [test inventory](../../../docs/maintenance/M02_multimaterial_eb_geometry/Testing.md).

To run the default suite, use these commands from the repository root. Add `-DALGOPLASMA_EB_EXTENDED_TESTS=ON` at configure time for all 39 tests. The standalone script covers only the double cap and example checks above.

```bash
cmake -S M_Boundary/M02_multimaterial_eb_geometry -B .build-m02-tests -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build .build-m02-tests --config Release --parallel 2
ctest --test-dir .build-m02-tests -C Release --parallel 4 --output-on-failure --no-tests=error
```

<!-- 2026-12-28 12:04 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

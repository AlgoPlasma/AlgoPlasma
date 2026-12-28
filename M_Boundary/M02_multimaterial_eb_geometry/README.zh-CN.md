# M02 多材料嵌入边界几何

[English](README.md) · [边界模块](../README.zh-CN.md) · [图解教程](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry.rst)

M02 在已有网格上，用隐函数和材料规则构建静态的材料连通图。一个格子内，同一种材料的每个连通区域称为一个 **材料体（fragment）**。沿普通开口可以找到相邻格中的同种材料，沿嵌入边界（EB）可以查到界面两侧的材料体。

宿主提供网格并管理加密区域。M02 负责几何与连接关系。固定几何下可以反复查询同一张图，电势、密度等物理量由调用方单独保存。

## 运行单格算例

从仓库根目录运行。首次使用请先核对[构建依赖](#独立构建与测试)。

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh
.build-m02/material_topology_getting_started
```

第一条命令构建示例并检查双端面切割和霍尔通道。第二条命令运行[单格球面示例](../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp)。在边长 1 m 的立方体 `[0,1]³` 中，令 `f = x*x + y*y + z*z - 1/4`，坐标用米的数值。规定 `f < 0` 为等离子体，`f > 0` 为壁材。

![球面把一格分成两个材料体。三个过原点的格面各切成两片，另外三个格面保持完整。](../../docs/source/images/M_Boundary/M02_multimaterial_eb_geometry/octant.svg)

```text
material=plasma incidences=4
material=wall incidences=7
physical_cells=1 fragments=2 eb_faces=1 faces=10 incidences=11
```

格子外侧有 9 片面，内部有 1 张球面，共 10 张面。每个材料体与它接触的每张面构成一条关联。球面由两个材料体共用，因此共有 11 条关联。

## 读取物理矩

引入 [moments.hpp](include/algoplasma/geometry/moments.hpp)，对支持的图调用一次 `prepare_moments(graph, request)`。返回对象持有只读原图和矩表，沿用原来的体、面标识。默认 XYZ 次数为 (3, 3, 2)，`volume(id)` 可查到三次体矩，`face(id)` 可查到三次面积矩和二次法向矩。每行给出自己的展开中心。紧凑图的规则格按幂次共享预先算好的值。裁剪截面和二次曲面包络需要图中保留可用的有限分片。支持的有限曲面、柱坐标及层级规则见[物理矩指南](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/moments.rst)。

配置 M02 后运行[球面算例](../../examples/M02_multimaterial_eb_geometry/material_moments_getting_started.cpp)。它检查 `x²` 在等离子体内的平均值 (1/20)、在球面上的积分 (π/96) 以及外向梯度通量 (π/24)。

```bash
cmake --build .build-m02 --target material_moments_getting_started
.build-m02/material_moments_getting_started
```

## 准备可演化边界

完整笛卡尔网格可用 [topology_resources.hpp](include/algoplasma/geometry/topology_resources.hpp) 的 `make_topology_request(grid, geometry_version, version, def, TopologyRoute::Connectivity)`。整周柱网格用 `make_topology_options(grid, geometry_version, version, def)`。两者按网格和表达式估计工作量，返回可修改的请求。显式上限仍然生效，估计值不能保证所有构型都能完成证明。

物理查询先继续使用原解析图。[初始转换](include/algoplasma/geometry/level_set_projection.hpp) `project_level_set` 适用于单源双材料，检查定义域、符号和每个物理格的插值质量，默认拒绝未证格。[节点场](include/algoplasma/geometry/level_set.hpp) 采用连续分片一次重构。笛卡尔紧凑图读取 XYZ 节点，整周柱快照读取同一份轴对称 RZ 节点，两者都是 z 最快。每次物理推进后用新版本建图，调用 [compare_level_sets](include/algoplasma/geometry/level_set_change.hpp) 核对两张节点图。节点变号时不返回位移上界。即使符号全相同，也要重新准备矩表。

[单步示例](../../examples/M02_multimaterial_eb_geometry/level_set_step.cpp) 给定平面法速，先检验转换偏差，再切换矩表。时间推进、物理误差门槛、状态转移和统一发布由宿主控制。适用条件及接口变化见[用户说明](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/level-set.rst)。

```bash
cmake --build .build-m02 --target level_set_step
.build-m02/level_set_step
```

## 输入与接口选择

新算例推荐 [Schema v2](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/implicit-input.md)。可以在 C++ 中填写 `Input`，也可以用 `read_json_file` 读取 [JSON 示例](../../tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/implicit_three_materials.json)。用 `check` 校验定义后，再传入网格建图。

- 坐标可选 `xyz` 或 `r_phi_z`，长度用米，角度用弧度。表达式支持算术运算、`abs`、`min`、`max`、`sin`、`cos` 等。多个函数可通过符号条件组合成材料规则。
- 每个内部区域应有唯一的材料归属。函数为零时，程序根据两侧规则确认是否形成材料界面。[Schema v1](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/affine-v1.md) 保留用于已有的二维仿射输入和验证算例。

下表的函数位于 `algoplasma::geometry::implicit`，其中 `def` 是已校验的定义，`req` 是建图请求。对于支持的单层、非周期、全域三维笛卡尔网格，查询材料和面邻接时优先使用紧凑图。

| 用途 | C++ 入口 | 结果 |
| --- | --- | --- |
| [紧凑图](include/algoplasma/geometry/material_connectivity.hpp) | `build_material_topology(def, req, ConnectivityOnly{})` | 规则邻接按索引生成，切割区可查询材料体、开口和 EB |
| [完整快照](include/algoplasma/geometry/implicit_topology.hpp) | `build_material_topology(def, req)` | 显式记录体、面、边、点及其关联 |
| [整周柱坐标网格](include/algoplasma/geometry/cylindrical_grid.hpp) | `build_material_topology(def, grid, options)` | 读取宿主的径向和轴向格边、均匀扇区，处理周期接缝和轴线 |
| [多层网格（ML）](include/algoplasma/geometry/hierarchy_topology.hpp) | `build_ml_material_topology(def, grids, coverage, options)` | 按层查询拓扑，追踪跨层面片实际连接的两个材料体 |
| [多重网格（MG）](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/hierarchy.rst) | `coarsen_material_topology(fine, target, step)` | 在同一 ML 层内粗化已有图，保留粗体和粗面的细层来源 |

[单格示例](../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp) 中的 `definition` 已通过校验，`request` 包含网格、版本与分析预算。取得紧凑图后可直接查询格内材料体。

```cpp
const auto built = build_material_topology(definition, request, ConnectivityOnly{});
if (!built) { diagnostics(built.diagnostics); return 2; }
const auto& graph = *built.value;
const auto bodies = graph.fragments_at(request.grid.first_cell);
```

用 `for_each_face` 遍历每张面一次，用 `for_each_incident` 查询某个材料体的所有关联。地址和 ID 只在所属图内有效。重新建图后，需重新绑定物理量。

各入口支持的几何条件不同。使用完整快照时，先检查返回结果，再检查 `built.value->snapshot`。快照为空时，从 `failures` 查找失败阶段、格子和原因。即使隐函数能够求值，建图也可能因几何条件或计算预算不足而失败。详见[接口范围与诊断](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/reference.rst)。

用 `.build-m02/material_topology_getting_started double-cap` 运行完整快照示例。曲面把上下两个端面都切开，结果为 11 张面、12 条关联。

## 更多算例

### 霍尔推力器通道

[霍尔物理矩示例](../../examples/M02_multimaterial_eb_geometry/README.zh-CN.md)提供一条命令，绘制 0–8 阶等离子体体矩、出口面积矩和壁面法向矩，与解析积分逐项比较。

```bash
bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh --moments
```

[笛卡尔算例](../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_channel_case.cpp)和[整周柱坐标算例](../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp)共用[通道隐函数](../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_geometry.hpp)。通道内外半径为 35 和 50 mm，出口位于 `z = 25 mm`。运行以下命令查看 8³ 笛卡尔网格的紧凑图统计。

```bash
.build-m02/hall_channel_case 8 8 8 --connectivity
```

预期有 640 个材料体、1560 个普通开口和 128 张 EB。柱坐标算例使用三层网格，出口处 ML0 与 ML2 直接相接，共有 16 个等离子体开口和 32 张 EB。

### 两格四材料

[四材料算例](../../examples/M02_multimaterial_eb_geometry/topology_gallery/four_materials.cpp)用一个平面和一张曲面切割两个相邻格。共享面上有五个开口，其中两个分别把左格的两个 B 材料体连到右格的同一个 B 材料体。

[运行与绘图](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples.rst) · [算例与验证](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/validation.rst) · [建图性能](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/implementation.rst)

## 独立构建与测试

需要 C++17、CMake ≥ 3.20、CGAL 5.6（含 Core）、Boost、GMP/GMPXX、MPFR ≥ 4.2.0、nlohmann JSON ≥ 3.11 和 IBEX 2.9.1。测试脚本还需要 Python 3 标准库。CMake 会核对 CGAL 版本和[指定头文件的散列值](notices/THIRD_PARTY_NOTICES.md)。

验证配置使用 GCC 13.3、CMake 3.28.3、Ubuntu CGAL `5.6-1build3`、Boost 1.83、GMP 6.3、MPFR 4.2.1、nlohmann JSON 3.11.3，以及静态链接的 IBEX 和 GAOL（`-DINTERVAL_LIB=gaol -DLP_LIB=none`）。

请在支持 SSE2 的 Linux x86-64 上使用兼容 GNU 的链接器，并通过下文的 CMake 目标接入。使用静态 M02 时，最终链接可执行程序的选项会在 GAOL 初始化和清理前后保护宿主舍入模式。直接链接 M02 静态库会遗漏这些选项。保护范围包括此次链接中所有尚未绑定的对应 GAOL 调用，含宿主直接调用。其他目标文件或共享库内部已绑定的调用不在此范围。独立使用区间运算时，需要自行设置计算环境。

若依赖安装在非标准路径，将 `GEOMETRY_DEPS` 和 `IBEX_PREFIX` 分别设为通用依赖与 IBEX 的安装前缀，改用以下命令运行脚本。

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh \
    "-DCMAKE_PREFIX_PATH=$GEOMETRY_DEPS" \
    "-DIBEX_DIR=$IBEX_PREFIX/share/ibex/cmake"
```

脚本默认使用 `.build-m02`。多配置生成器的可执行文件位于 `.build-m02/Release/`。脚本完成后，运行全部默认回归。

```bash
cmake --build .build-m02 --config Release --parallel 2
ctest --test-dir .build-m02 -C Release --parallel 4 --output-on-failure --no-tests=error
```

[测试指南](../../tests/014_boundary/M02_multimaterial_eb_geometry/README.zh-CN.md)列出独立检查的预期结果。配置时启用 `ALGOPLASMA_EB_EXTENDED_TESTS=ON` 可在 14 项默认测试以外增加 25 项[扩展回归](../../tests/014_boundary/M02_multimaterial_eb_geometry/Regression.cmake)。

## 接入宿主程序

若宿主项目以仓库根目录为 CMake 源目录，在定义求解器目标后加入以下两行。将 `my_solver` 换成实际目标名。

```cmake
add_subdirectory(M_Boundary/M02_multimaterial_eb_geometry)
target_link_libraries(my_solver PRIVATE AlgoPlasma::M02_EB_Geometry)
```

[公共头文件](include/algoplasma/geometry/) · [源码分组](cmake/GeometrySources.cmake) · [GPL-3.0-only](LICENSE) · [第三方声明](notices/THIRD_PARTY_NOTICES.md) · [文件贡献记录](notices/FILE_HISTORY.md)

<!-- 2026-12-28 12:04 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

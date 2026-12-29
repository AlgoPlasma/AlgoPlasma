# M02 嵌入边界几何

[English](README.md)

单个三维笛卡尔格为 `[0,1] × [0,1] × [0,1/8]`，坐标单位为米。用以米计的坐标数值计算 `f = z + exp(x*x + y*y) - 5/4`，材料规则将 `f < 0` 指派为等离子体，将 `f > 0` 指派为壁面材料。原曲面与两个 z 端面各相交于一条四分之一圆弧。下端和上端的半径分别为 `sqrt(log(5/4))` 和 `sqrt(log(9/8))` 米。两条位于 `x=0` 和 `y=0` 侧面上的原曲线与这两条圆弧共同围成一片嵌入边界面（EB）。

## 独立运行

脚本用 `python3` 标准库校验霍尔算例输出。安装 [M02 构建依赖](../../../M_Boundary/M02_multimaterial_eb_geometry/README.zh-CN.md#独立构建与测试)后，在仓库根目录执行以下命令。

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh
```

从其他工作目录调用时，指定脚本所在路径。脚本根据自身位置定位 M02，默认使用仓库根目录下的 `.build-m02`。可用 `ALGOPLASMA_EB_BUILD_DIR` 指定其他构建目录，其中相对路径以调用时的工作目录为基准。其余参数传给 CMake 配置步骤。

```bash
ALGOPLASMA_EB_BUILD_DIR=/tmp/algoplasma-m02 \
  bash /path/to/AlgoPlasma/tests/014_boundary/M02_multimaterial_eb_geometry/run.sh \
  "-DCMAKE_PREFIX_PATH=$GEOMETRY_DEPS;$IBEX_PREFIX"
```

脚本最多并行两个编译任务，用于构建 `regular_cell_section_tests`、`material_topology_getting_started`、`hall_channel_case` 和 `hall_moments`。它通过 CTest 串行运行 `cell_regular_section_double_cap_graph` 和 `cell_regular_section_double_cap_controls`，然后以 `double-cap` 模式运行公开示例。示例的预期输出如下。

```text
physical_cells=1 fragments=2 eb_faces=1 faces=11 incidences=12
```

10 个外面片各有一个材料片关联。EB 面有两个关联，分别对应两种材料。CTest 覆盖两个公开拓扑构建入口、原曲线归属、整体变号和换轴下的方向，以及深度、工作额度或几何条件不足时的诊断。此算例覆盖单个 ML0/MG0 物理格内的规则双端切割。局部分析缝在拓扑图发布前消去。

[公开 C++ 示例与请求额度](../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp)

脚本核对 4³ 霍尔网格的米制坐标及 C++ 导出的图。底层角格中的一小片通道等离子体与壁材共用一张 EB 面。整图有 64 个等离子体 fragment、32 个壁材 fragment、188 个普通开口及 32 张 EB 面。沿普通开口追踪，等离子体连成一块，壁材分成两块。8³ 网格底层的四个角格都只含壁材。JSON 检查仅使用 Python 标准库。[M02 霍尔推力器算例](../../../M_Boundary/M02_multimaterial_eb_geometry/README.zh-CN.md#霍尔推力器通道)

柱坐标的[霍尔示例](../../../examples/M02_multimaterial_eb_geometry/README.zh-CN.md)复用三层网格。脚本用环形区域的解析积分核对 0–8 阶体矩、出口面积矩和有向壁面法向矩。27 个值都必须有限，各自的相对误差须不超过 5×10⁻¹¹。此处无需绘图库。

## 回归测试

默认 14 项覆盖输入、宿主浮点状态、双端面、四球、XYZ/RZ 矩、ML/MG 守恒和节点场演化。扩展配置增加 25 项，包括兼容性、近相切、投影、资源不足和并发读取。逐项说明见[检查清单](../../../docs/maintenance/M02_multimaterial_eb_geometry/Testing.md)。

在仓库根目录按下列命令运行默认回归。配置时追加 `-DALGOPLASMA_EB_EXTENDED_TESTS=ON` 可运行全部 39 项。独立脚本只执行上面的双端面和示例检查。

```bash
cmake -S M_Boundary/M02_multimaterial_eb_geometry -B .build-m02-tests -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build .build-m02-tests --config Release --parallel 2
ctest --test-dir .build-m02-tests -C Release --parallel 4 --output-on-failure --no-tests=error
```

<!-- 2026-12-28 12:04 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

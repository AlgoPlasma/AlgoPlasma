# M02 几何示例

[English](README.md)

## 从霍尔通道读取物理矩

在仓库根目录运行。先按[模块说明](../../M_Boundary/M02_multimaterial_eb_geometry/README.zh-CN.md)配置 C++ 依赖，绘图使用 Python 3.10+ 和 Matplotlib 3.6+。

```bash
bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh --moments
```

[示例源码](hall_channel/hall_moments.cpp)从[三层网格](topology_gallery/hall_levels.cpp)读取 0–8 阶径向矩。程序在 `hall_channel_results/` 下写出 `hall_moments.csv` 和 `hall_moments.png`。设置 `ALGOPLASMA_EB_BUILD_DIR` 或 `ALGOPLASMA_EB_OUTPUT_DIR` 可指定构建或输出目录。

| CSV 列 | 积分范围与权重 | 单位 |
|---|---|---|
| `volume` | 粗化后整个等离子体，包括出口下游，权重 rᵖ | m^(3+p) |
| `outlet` | z = 25 mm 处的 16 张等离子体开口，权重 rᵖ | m^(2+p) |
| `wall_nr` | 全部等离子体与壁材的界面，权重 rᵖ nᵣ，法向朝外 | m^(2+p) |

![通道剖面、径向矩与解析值的比较和逐阶相对误差](../../docs/source/images/M_Boundary/M02_multimaterial_eb_geometry/hall_moments.svg)

实线由环形区域的解析积分给出，标记来自 C++。上图按各自零阶解析值及 (70 mm)ᵖ 归一化，下图比较原始积分。零阶 `wall_nr` 是外壁面积减去内壁面积。[核对脚本](hall_channel/moments.py)逐项要求相对误差不超过 5×10⁻¹¹。用 `python3 examples/M02_multimaterial_eb_geometry/hall_channel/moments.py hall_channel_results/hall_moments.csv` 可仅用标准库复核。

## 从同一张表读取混合矩

沿用示例中的 `mg` 和 `ml`，`body` 取自粗层的材料体，`i` 是出口公共片在原图中的行号。下面直接读取三阶混合体矩、四阶面积矩和三阶法向矩。

```cpp
const auto v = checked(mg.rz_volume(body.id));
const auto f = checked(ml.rz_interface_piece(i));
const double M21 = checked(v.at({2, 1}));
const double A40 = checked(f.area({4, 0}));
const auto N30 = checked(f.normal({3, 0}));
```

`M21` 的被积函数为 (r − r₀)²(z − z₀)，中心由 `v.center()` 给出。面矩使用 `f.center()`。`N30` 按 (r, φ, z) 返回三个分量，方向沿面的参考法向。求某一侧的外向积分时乘该侧的 `sigma`。径向矩的解析核对只覆盖表中的三列。

## 其他入口

| 任务 | 示例 |
|---|---|
| 从单格建图，沿材料体查询面 | [球面与双端面](material_topology_getting_started.cpp) |
| 用 XYZ 矩计算 x² 的平均值和通量 | [球面矩](material_moments_getting_started.cpp) |
| 由宿主推进节点场并重新建图 | [水平集单步](level_set_step.cpp) |
| 检查笛卡尔网格中的切格和邻接关系 | [霍尔截面](hall_channel/hall_channel_case.cpp)，运行上面的脚本并将 `--moments` 换成 `4 4 4` |
| 查看跨层连接和多材料开口 | [三层霍尔通道](topology_gallery/hall_levels.cpp)与[两格四材料](topology_gallery/four_materials.cpp) |

其他示例的构建命令和预期输出见[入门指南](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples.rst)。

<!-- 2026-12-27 15:12 +0800 | Kunpeng Zhong | create (Codex-assisted) -->

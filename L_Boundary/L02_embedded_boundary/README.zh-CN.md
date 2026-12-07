# L02 嵌入边界几何与局部重构

[English](README.md)

L02 在等距笛卡尔网格上计算切格体积、开放面和壁面几何，提供局部壁面法向系数和虚拟插值。宿主按自身的方程和边界条件消费这些数据，负责全局装配与求解。

## 构建与接入

需要 CMake 3.20、C++17、MPI 和 OpenMP。测试另外用 Python 3 生成合成 SDF。从 AlgoPlasma 根目录执行。

```bash
cmake -S L_Boundary/L02_embedded_boundary -B build-l02-eb -DCMAKE_BUILD_TYPE=Release
cmake --build build-l02-eb -j
cmake -S tests/014_boundary/L02_embedded_boundary -B build-l02-eb-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-l02-eb-tests -j
ctest --test-dir build-l02-eb-tests --output-on-failure
```

宿主也可以用 `add_subdirectory(L_Boundary/L02_embedded_boundary)` 加入源码并链接 `AlgoPlasma::L02_EB`。

## 取切格和壁面数据

`eb/eb_geometry.hpp` 提供 `build_local_geometry()`。每个 rank 用同一 communicator、网格和几何集体进入。下面用解析隐函数描述一块斜壁，正值一侧为气体。自定义回调应支持并发读取，推荐使用有长度量纲的连续近似距离。

```cpp
using namespace eb::parallel;
CaseDefinition plane;
plane.name = "slanted-wall";
plane.level = [](const Vec3& p) { return p[2] - 0.17 * p[0] + 0.08; };
auto geometry = build_local_geometry(
    /*n=*/64, EBCase::ExternalAnalytic, /*trim_covered=*/false, /*halo=*/4,
    MPI_COMM_WORLD, /*alignment=*/1, /*weighted_partition=*/false,
    /*sdf_input=*/nullptr, /*canonical_full_faces=*/true, &plane);
```

坐标原点为 `(-0.5,-0.5,-0.5)`，间距为 `1/n`。自定义 `domain_cells` 可设各轴不同的格数，零表示沿该轴使用 `n`。所有坐标、面积和体积以同一几何单位计量。宿主使用物理单位时应按相应长度比例换算。

- 用 `geometry.cell_at(i,j,k)` 取气体体积、体心与壁面数据。用 `partition.owns(i,j,k)` 区分本 rank 拥有格与 halo。
- 用 `geometry.face_surface(axis,q,t0,t1)` 取开放面积和质心。切向轴按 `(axis+1)%3`、`(axis+2)%3` 排列，查询位置应处于本地几何范围。
- 用 `eb/eb_boundary.hpp` 的 `build_wall_stencils()` 取拥有格的 EB 壁面法向导数系数。列号是全局格号 `(k*n+j)*n+i`，可以引用活动 halo。向外法向导数为 `wall_coefficient * wall_value` 加上各格心值与对应系数的乘积。乘以 `normal_area` 得到局部积分导数。

## CEB 数据包几何

`load_ceb_geometry(path)` 读取完整的 `CARTEB01/02/03` 数据包，不进行 MPI 调用；每个调用 rank 都得到同一份全域视图。它不会分配 `nx*ny*nz` 个格：物理且可能非均匀的坐标轴与 x-z 列保持压缩存储。气体体积只在查询时按 `A_xz*dy` 导出，壁面面积按 `length*dy` 导出。

```cpp
#include "eb/eb_ceb.hpp"
auto geometry = load_ceb_geometry("geometry.ceb");
CellData cell = geometry.cell_geometry(i, j, k);  // 聚合体积/质心/壁面
const CebGeometry& ceb = *geometry.ceb_geometry();
const CebColumn& column = ceb.column(ix, iz);
for (std::uint32_t gid : column.component_ids) {
    const CebComponent& component = ceb.component(gid);
    // 外环、孔洞、单侧开口区间和 component.eb 线段
}
```

`cell_geometry()` 同样适用于解析和 SDF 几何。CEB 的 `center()` 与 `face_surface()` 使用物理坐标和共享开口面积。CEB 坐标轴及导出的面积、体积单位为米、平方米和立方米。`cell_at()`、`vertex_level()`、`level_at()` 和 `build_wall_stencils()` 会明确拒绝 CEB，因为它们依赖旧的均匀格模型；`build_wall_stencils()` 仍只适用于均匀网格模板。CEB 的 `n` 与 `h` 只是占位值；请使用 `domain_cells`、`box_n`、`center()` 或 `ceb.axes()`。

读取过程刻意保持本地且不进行 MPI 调用：每个调用 rank 都得到同一份全域副本，调用方不得跨 rank 重复累加同一批 CEB 格。聚焦测试命令为 `ctest --test-dir build-l02-ceb-tests --output-on-failure`。可选的 `L02_EB_ceb_real_packet` 测试仅在配置 `-DL02_EB_REAL_CEB_PACKET=<路径>` 时启用，并检查归档参考 CEB 数据包的精确计数和目标值；它不是通用数据包模式测试。

## CEB 壁面通量

`eb/eb_ceb_wall_flux.hpp` 提供距离加权三次电势重构的逐壁段接口。用壁段的两端和从气体指向固体的法向构造 `wall`，并取壁段所属背景格的 `h = sqrt(dx*dz)`。

```cpp
#include "eb/eb_ceb_wall_flux.hpp"

using namespace eb::parallel;

const WallSampleXZ owner{owner_id, owner_position};
const auto stencil =
    build_ceb_wall_flux_stencil(wall, h, owner, connected_samples);
```

调用方从同一 `y` 层的连通气相中选点，将邻点的电势编号和坐标按选取顺序放入 `connected_samples`。壁段所属气相的样点通过 `owner` 单独传入，总数为 6 至 12 个。几何或样点不可用，或矩条件欠秩时返回 `std::nullopt`，调用方可使用自己的低阶通量。

将气相和壁面系数分别乘以对应电势并求和，得到壁段平均外法向导数。系数单位为 1/长度，导数单位为电势/长度。再乘 `-epsilon*A` 得到积分通量。三维挤出几何取 `A = wall.length()*dy`，二维算例按单位 `y` 厚度取 `A = wall.length()`。段内等势的固定和浮置导体共用这组系数。

配置时用 `-DL02_EB_ENABLE_CEB_WALL_FLUX=ON` 启用接口。CMake 优先使用 `Eigen3::Eigen`，也支持通过 `-DL02_EB_EIGEN_INCLUDE_DIR=<包含 Eigen/SVD 的目录>` 指定 Eigen 头文件。启用时导出 `ALGOPLASMA_L02_EB_HAVE_CEB_WALL_FLUX=1`，测试构建会注册 `L02_EB_ceb_wall_flux`。

## CEB 高阶重构

`eb/eb_ceb_high_order.hpp` 根据物理坐标构造截面三次重构和轴向四次重构的有限体积系数。宿主提供连通气相样点、局部零电位平面和初始系数，并负责全局装配与求解。

```cpp
#include "eb/eb_ceb_high_order.hpp"

using namespace eb::parallel;

const auto flux =
    build_ceb_cubic_face_flux(face, h, samples, zero_walls, flux_seed);
const auto integral = build_ceb_cubic_cell_integral(
    component, origin, h, samples, zero_walls, integral_seed);
const auto axis = build_ceb_quartic_axis(faces);
```

面系数是无量纲的，乘电势并求和得到单位轴向厚度上的 `-∫ ∂φ/∂n ds`。共享面计算一份系数，相邻控制体取相反符号。截面积分系数单位为 m²，乘电势并求和得到气相多边形上的积分，孔洞从外环中扣除。面和截面积分各用一组与其输出量纲相符的初始系数。每个 `zero_walls` 平面贡献一个有符号距离因子，强制重构在该平面上为零。

轴向可用不等距的物理格面坐标。样点列 0 和 n+1 对应两个已知端值，其间的列对应 n 个格心。模板给出各面沿正轴的导数和各格的积分系数。宿主用相邻两面导数之差装配轴向通量项。输入几何或样点不可用、矩阵欠秩时返回 `std::nullopt`。

配置时用 `-DL02_EB_ENABLE_CEB_HIGH_ORDER=ON` 启用。Eigen 的配置方式和壁面通量接口相同。启用的目标导出 `ALGOPLASMA_L02_EB_HAVE_CEB_HIGH_ORDER=1`，测试构建会注册 `L02_EB_ceb_high_order`。

## 近壁虚拟插值

`eb/virtual_interpolation.hpp` 根据选定壁面、目标点、最多八个已有格心和网格间距预计算权重。它用同一壁面的有符号法距拟合局部线性斜率，样点秩不足时退化为常斜率。给定壁面电位 `wall_value` 可随时间变化。

```cpp
const auto interpolation = make_virtual_interpolation(
    cut_cell.boundary, target, centers, count, geometry.h);
if (interpolation.valid()) {
    const double reconstructed = interpolation.apply(cell_values, wall_value);
    // Supply reconstructed to the host field or ghost-cell operator.
}
```

权重适用于选定的局部壁面。靠近壁面交角时，由宿主选择单个面或使用自身的交角处理。几何每个背景格提供一个气体体积记录，窄缝和薄结构的解析取决于网格分辨率。

## EB_SDF_V1 文件

用 `eb::SampledSdf::open(path)` 打开文件，将共享指针包装为 `SampledSdfInput`，并以 `EBCase::SampledSdf` 调用几何入口。文件开头是四行以 LF 结束的 ASCII，第 4 行后紧接小端 IEEE 754 `float32` 距离数组。索引 `(k*ny+j)*nx+i` 中 x 变化最快。

```text
EB_SDF_V1
nx ny nz
ox oy oz
dx dy dz
```

每轴至少两个节点，间距为正，正值为气体。SDF 至少覆盖 `[-0.5,0.5]^3`，壁面碰到计算箱时可向外多留一层供投影查询。小端 Linux/WSL 上，各 rank 映射同一份只读文件。保持文件内容稳定，直到几何与依赖其 SDF 的查询结束。[合成球形 SDF 脚本](../../tests/014_boundary/L02_embedded_boundary/make_sphere_sdf.py)

<!-- L02 contribution history (Git author dates; edit times include timezone).
2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)
-->

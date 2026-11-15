# L02 嵌入边界几何与局部重构

[English](README.en.md)

L02 在等距笛卡尔网格上计算切格体积、开放面和壁面几何，提供局部壁面法向系数和虚拟插值。宿主按自身的方程和边界条件消费这些数据，负责全局装配与求解。

## 构建与接入

需要 CMake 3.20、C++17、MPI 和 OpenMP。测试另外用 Python 3 生成合成 SDF。从 AlgoPlasma 根目录执行。

```bash
cmake -S L_Boundary/L02_embedded_boundary -B build-l02-eb -DCMAKE_BUILD_TYPE=Release
cmake --build build-l02-eb -j
cmake -S tests/013_boundary/L02_embedded_boundary -B build-l02-eb-tests -DCMAKE_BUILD_TYPE=Release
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
auto geometry = build_local_geometry(64, EBCase::ExternalAnalytic,
    false, 4, MPI_COMM_WORLD, 1, false, nullptr, true, &plane);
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

读取过程刻意保持本地且不进行 MPI 调用：每个调用 rank 都得到同一份全域副本，调用方不得跨 rank 重复累加同一批 CEB 格。聚焦测试命令为 `ctest --test-dir build-l02-ceb-tests --output-on-failure`。可选的 `L02_EB_ceb_real_packet` 测试仅在配置 `-DL02_EB_REAL_CEB_PACKET=<路径>` 时启用，并检查归档的 Kerkhof 数据包的精确计数和目标值；它不是通用数据包模式测试。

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

每轴至少两个节点，间距为正，正值为气体。SDF 至少覆盖 `[-0.5,0.5]^3`，壁面碰到计算箱时可向外多留一层供投影查询。小端 Linux/WSL 上，各 rank 映射同一份只读文件。保持文件内容稳定，直到几何与依赖其 SDF 的查询结束。[合成球形 SDF 脚本](../../tests/013_boundary/L02_embedded_boundary/make_sphere_sdf.py)

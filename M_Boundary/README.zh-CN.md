# M_Boundary

[English](README.md)

M01 提供笛卡尔切格度量和局部壁面重构。M02 在支持的笛卡尔和柱坐标网格上识别材料区域、界面及层间连接。两个库独立构建。网格、全局装配和场求解由宿主管理。

## 目录分工

| 目录 | 算法内容 | 主要输出 |
| --- | --- | --- |
| [`M01_embedded_boundary`](M01_embedded_boundary/README.zh-CN.md) | 三维等距网格 EB 切格几何（解析隐函数 / `EB_SDF_V1`）、压缩拉伸 CEB 数据包（`CARTEB01/02/03`）、壁面法向导数模板、近壁虚拟插值，以及可选高阶 CEB 重构系数 | 切格气相体积、开放面面积与质心、壁面几何，以及局部导数、积分与插值权重 |
| [`M02_multimaterial_eb_geometry`](M02_multimaterial_eb_geometry/README.zh-CN.md) | 隐函数与符号规则定义的多材料 EB 几何 | 格内材料体、开口、界面、ML/MG 来源与点查询 |

**材料符号约定**　M01 把隐函数正值一侧视为气相。M02 由输入规则指定每一侧的材料。在两个模块中复用同一表达式时，请核对正负侧的材料是否一致。

## 构建与依赖

`M01_embedded_boundary` 是独立的 C++17 静态库（CMake 目标 `AlgoPlasma::M01_EB`），默认依赖 CMake 3.20+、MPI 和 OpenMP。可选高阶 CEB 开关（`M01_EB_ENABLE_CEB_WALL_FLUX`、`M01_EB_ENABLE_CEB_HIGH_ORDER`）默认关闭，开启时依赖 Eigen。

`AlgoPlasma::M02_EB_Geometry` 使用 C++17、CGAL、IBEX 等[构建依赖](M02_multimaterial_eb_geometry/README.zh-CN.md#独立构建与测试)。

## 文档与测试

- 模块文档、教学讲义与程序说明：[docs/source/rst_files/M_Boundary.rst](../docs/source/rst_files/M_Boundary.rst)
- 自动化回归测试与运行命令：[tests/014_boundary](../tests/014_boundary/README.zh-CN.md) 及 [docs/source/tests/014_boundary/index.rst](../docs/source/tests/014_boundary/index.rst)

<!-- 2026-12-20 17:34 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-21 13:33 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

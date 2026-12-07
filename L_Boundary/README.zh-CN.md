# L_Boundary

[English](README.md)

本目录提供笛卡尔网格上的边界几何与局部边界离散算法。嵌入边界（Embedded Boundary，EB）模块描述真实物理壁面切割规则网格后的气相区域，并输出切格几何与局部重构权重；全局编号、矩阵装配、求解以及计算盒外边界条件由宿主求解器负责。

## 目录分工

| 目录 | 算法内容 | 主要输出 |
| --- | --- | --- |
| [`L02_embedded_boundary`](L02_embedded_boundary/README.zh-CN.md) | 三维等距网格 EB 切格几何（解析隐函数 / `EB_SDF_V1`）、压缩拉伸 CEB 数据包（`CARTEB01/02/03`）、壁面法向导数模板、近壁虚拟插值，以及可选高阶 CEB 重构系数 | 切格气相体积、开放面面积与质心、壁面几何，以及局部导数、积分与插值权重 |

## 构建与依赖

`L02_embedded_boundary` 是独立的 C++17 静态库（CMake 目标 `AlgoPlasma::L02_EB`），默认依赖 CMake 3.20+、MPI 和 OpenMP。可选高阶 CEB 开关（`L02_EB_ENABLE_CEB_WALL_FLUX`、`L02_EB_ENABLE_CEB_HIGH_ORDER`）默认关闭，开启时依赖 Eigen。

## 文档与测试

- 模块文档、教学讲义与程序说明：[docs/source/rst_files/L_Boundary.rst](../docs/source/rst_files/L_Boundary.rst)
- 自动化回归测试与运行命令：[tests/013_boundary](../tests/013_boundary/README.zh-CN.md) 及 [docs/source/tests/013_boundary/index.rst](../docs/source/tests/013_boundary/index.rst)

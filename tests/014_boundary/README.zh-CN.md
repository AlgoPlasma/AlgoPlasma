# 014_boundary 测试

[English](README.md)

本目录包含 [M_Boundary](../../M_Boundary/README.zh-CN.md) 边界模块的 CTest 自动化回归测试。

## 测试子目录

| 目录 | 被测模块 | 覆盖内容 |
| --- | --- | --- |
| [`M01_embedded_boundary`](M01_embedded_boundary/README.zh-CN.md) | [`M_Boundary/M01_embedded_boundary`](../../M_Boundary/M01_embedded_boundary/README.zh-CN.md) | 11 项默认 CTest 用例（采样 SDF、解析/SDF 多进程 MPI 几何与 halo、近壁虚拟插值、CEB 数据包）以及 2 项可选 Eigen 高阶用例（CEB 壁面通量、截面三次与轴向四次权重） |
| [`M02_multimaterial_eb_geometry`](M02_multimaterial_eb_geometry/README.zh-CN.md) | [`M_Boundary/M02_multimaterial_eb_geometry`](../../M_Boundary/M02_multimaterial_eb_geometry/README.zh-CN.md) | 材料连通、双端面、柱坐标与 ML/MG，默认 14 项，扩展配置另加 25 项，共 39 项。 |

## 快速运行 · M01

从仓库根目录执行（需要 CMake 3.20+、C++17、MPI、OpenMP 和 Python 3）：

```bash
cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-eb-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-m01-eb-tests -j
ctest --test-dir build-m01-eb-tests --output-on-failure
```

可选高阶 CEB 测试开关、Eigen 配置与逐项用例说明见 [`M01_embedded_boundary/README.zh-CN.md`](M01_embedded_boundary/README.zh-CN.md) 及 Sphinx 测试总览 [docs/source/tests/014_boundary/index.rst](../../docs/source/tests/014_boundary/index.rst)。

## 快速运行 · M02

安装 [M02 依赖](../../M_Boundary/M02_multimaterial_eb_geometry/README.zh-CN.md#独立构建与测试)后，在仓库根目录验证双端面和霍尔算例。

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh
```

<!-- 2026-12-28 12:04 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

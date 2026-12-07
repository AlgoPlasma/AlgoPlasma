# 014_boundary 测试

[English](README.md)

本目录包含 [L_Boundary](../../L_Boundary/README.zh-CN.md) 边界模块的 CTest 自动化回归测试。

## 测试子目录

| 目录 | 被测模块 | 覆盖内容 |
| --- | --- | --- |
| [`L02_embedded_boundary`](L02_embedded_boundary/README.zh-CN.md) | [`L_Boundary/L02_embedded_boundary`](../../L_Boundary/L02_embedded_boundary/README.zh-CN.md) | 11 项默认 CTest 用例（采样 SDF、解析/SDF 多进程 MPI 几何与 halo、近壁虚拟插值、CEB 数据包）以及 2 项可选 Eigen 高阶用例（CEB 壁面通量、截面三次与轴向四次权重） |

## 快速运行

从仓库根目录执行（需要 CMake 3.20+、C++17、MPI、OpenMP 和 Python 3）：

```bash
cmake -S tests/014_boundary/L02_embedded_boundary -B build-l02-eb-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-l02-eb-tests -j
ctest --test-dir build-l02-eb-tests --output-on-failure
```

可选高阶 CEB 测试开关、Eigen 配置与逐项用例说明见 [`L02_embedded_boundary/README.zh-CN.md`](L02_embedded_boundary/README.zh-CN.md) 及 Sphinx 测试总览 [docs/source/tests/014_boundary/index.rst](../../docs/source/tests/014_boundary/index.rst)。

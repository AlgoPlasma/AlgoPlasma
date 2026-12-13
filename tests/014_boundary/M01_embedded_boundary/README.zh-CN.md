# M01_embedded_boundary 测试

[English](README.md)

[`M_Boundary/M01_embedded_boundary`](../../../M_Boundary/M01_embedded_boundary/README.zh-CN.md) 模块的 CMake/CTest 自动化回归测试套件。
模块算法与程序说明见 [docs/source/rst_files/M_Boundary/M01_embedded_boundary.rst](../../../docs/source/rst_files/M_Boundary/M01_embedded_boundary.rst)，Sphinx 测试说明页见 [docs/source/tests/014_boundary/index.rst](../../../docs/source/tests/014_boundary/index.rst)。

## 运行环境

- CMake 3.20+、C++17 编译器、MPI（含启动器）、OpenMP、Python 3（用于生成合成几何测试输入）。
- Eigen3（可选；仅在开启 `M01_EB_ENABLE_CEB_WALL_FLUX` 或 `M01_EB_ENABLE_CEB_HIGH_ORDER` 时需要）。

## 注册的 CTest 用例

| CTest 名称 | 源码 / 脚本 | 核对内容 |
| --- | --- | --- |
| `M01_EB_sampled_sdf` | `test_sampled_sdf.cpp` | `EB_SDF_V1` 文件头解析、三线性插值、覆盖范围与坏文件拦截 |
| `M01_EB_virtual_interpolation` | `test_virtual_interpolation.cpp` | 线性与常斜率退化、变化壁面电势与无效输入检查 |
| `M01_EB_geometry_1`、`_2`、`_4` | `test_eb_geometry.cpp` | 解析等距网格切格几何在 1/2/4 进程下的 MPI 分区与 halo 一致性 |
| `M01_EB_geometry_weighted_4` | `test_eb_geometry.cpp` | 4 进程加权切格负载均衡分区 |
| `M01_EB_make_sphere_sdf` | `make_sphere_sdf.py` | 生成合成球形测试输入 `sphere65.sdf` |
| `M01_EB_sdf_geometry_1`、`_4` | `test_eb_geometry.cpp` | 采样 SDF 切格几何在 1/4 进程下的构建与查询 |
| `M01_EB_make_ceb_fixture` | `make_ceb_fixture.py` | 生成合成 `CARTEB01/02/03` 测试数据包 |
| `M01_EB_ceb` | `test_ceb_geometry.cpp` | 三种包版本、坏包校验与物理坐标单元/面查询 |
| `M01_EB_ceb_wall_flux` *（可选）* | `test_ceb_wall_flux.cpp` | 斜壁与对齐壁面法向导数权重、积分通量与样点拒收 |
| `M01_EB_ceb_high_order` *（可选）* | `test_ceb_high_order.cpp` | 共享面、斜壁、含孔多边形积分、微小平移多边形、不等距轴向与无效输入 |
| `M01_EB_ceb_real_packet` *（可选）* | `test_ceb_geometry.cpp` | 传入 `-DM01_EB_REAL_CEB_PACKET=<路径>` 时，对本地归档参考包的只读回归校验 |

## 编译与运行

在仓库根目录执行。

默认基础测试（11 项）：

```bash
cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-eb-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-m01-eb-tests -j
ctest --test-dir build-m01-eb-tests --output-on-failure
```

开启全部高阶 CEB 测试（13 项）：

```bash
cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-ceb-tests -DCMAKE_BUILD_TYPE=Release \
  -DM01_EB_ENABLE_CEB_WALL_FLUX=ON -DM01_EB_ENABLE_CEB_HIGH_ORDER=ON
cmake --build build-m01-ceb-tests -j
ctest --test-dir build-m01-ceb-tests --output-on-failure
```

若系统未自动找到 `Eigen3::Eigen`，可追加 `-DM01_EB_EIGEN_INCLUDE_DIR=<包含 Eigen/SVD 的目录>`。

## 验收与清理

CTest 报告 `100% tests passed` 且返回码为 `0` 即为通过。所有编译产物和自动生成的测试夹具均留在外部构建目录（`build-m01-eb-tests/` 或 `build-m01-ceb-tests/`）中，删除对应目录即可清理。

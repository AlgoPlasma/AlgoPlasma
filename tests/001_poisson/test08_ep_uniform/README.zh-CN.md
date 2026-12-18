# D08 静电有效势测试

[English](README.md)

[冷电子振荡与旋转氙 ECDI 粒子测试](particle/README.zh-CN.md)

在本目录用 GNU Fortran 运行。MPI 测试需要 MPI Fortran 编译器和双精度 HYPRE，默认使用两个进程。自定义安装位置可用 `HYPRE_INC`、`HYPRE_LIB` 指定。各脚本未通过时返回非零状态。

```bash
bash run.sh
bash run_hypre.sh
bash run_pic_smoke.sh
```

| 脚本 | 检查内容 |
|---|---|
| `run.sh` | 本地介电响应、面系数和电荷项、周期接缝及固定电极边界项。 |
| `run_hypre.sh` | 圆筒电势与 `2/r-1` 对照（观测阶 1.8792 和 1.9396）、两个常系数下的电势、96 步线性冷振荡（频率比 0.982159 和 0.329477），仅改变电荷时的矩阵复用，以及 32×16×16 网格上的未收敛拦截。 |
| `run_pic_smoke.sh` | 两个时间步下分别推进显式和 EP 粒子，检查沉积电荷、场振荡与大步长下的场幅。1、2、4 进程均通过（`NPROC`）。 |

[算例设置、通过标准、实测结果与图](../../../docs/source/tests/001_poisson/D08_ep_3Draz_uniform.rst) · [算法与接口](../../../D_Poisson/D08_ep_3Draz_uniform/README.zh-CN.md)

<!-- 2026-12-06 23:24 +08:00 | Zhijun Zhou | edit -->

<!-- 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit -->

<!-- 2026-12-06 23:52 +08:00 | Zhijun Zhou | edit -->

<!-- 2026-12-07 00:14 +08:00 | Zhijun Zhou | edit -->

<!-- 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit -->

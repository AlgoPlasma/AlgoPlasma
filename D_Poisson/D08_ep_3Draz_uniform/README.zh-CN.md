# D08 · 均匀柱坐标网格上的静电有效势

[English](README.md)

D08 用于三维均匀柱坐标网格上的静电粒子模拟。主程序先统计每个网格单元里的电子、离子和净电荷，D08 据此算出各格的电势。主程序再用相邻单元的电势差计算电场，结合外加静磁场推进粒子。

半隐式求解会估计粒子在这一步内移动后对电场的影响。这个影响用系数 `kappa` 表示，同一单元里电子和离子的电荷可以相互抵消，但两者对 `kappa` 的贡献会相加。具体公式见[WarpX 有效势模型](https://warpx.readthedocs.io/en/26.01/theory/models_algorithms/electrostatic_pic.html#effective-potential)

| 子程序 | 用途 |
|---|---|
| `sub_D08_ep_kappa` | 用数密度、物种电荷、质量和时间步长算出每格的无量纲响应系数。 |
| `sub_D08_ep_assemble` | 装配七点矩阵，把边界项和体电荷计入完整右端。 |
| `sub_D08_ep_solve` | 各进程一起装配并调用 D03/HYPRE 求解。收敛时用 `phi1d` 返回本域各格的电势。 |

```fortran
use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa
use mod_D08_ep_fieldstep, only: sub_D08_ep_solve
call sub_D08_ep_kappa(ne, ni, qe, me, qi, mi, dt, eps0, 4.0, kappa)
! 将 kappa 复制到 kappa_guard 的本域单元，填好相邻分区面及周期面的保护层。
call sub_D08_ep_solve(fcomm, il, iu, rface_lo, dr, da, dz, eps0, periodic, &
    kappa_guard, a_vac, rhs_bc_vac, rho1d, tol, phi1d, do_init, do_finalize, &
    solver, grid, stencil, a, b, x, boundary_rhs=bc_cache, &
    status=solve_status, residual=relative_residual)
```

先用零体电荷调用 D03，保存 `a_vac` 和仅含边界项的 `rhs_bc_vac`。实际净电荷密度由 `rho1d` 传入，单位 C/m³。第一次求解设置 `do_init`，此后同一张网格上求解时两个标志均为假，最后单独设置 `do_finalize` 释放资源。传入可选的 `phi_ext` 可以保留给定的真空电极场。

取场前检查 `solve_status`。状态为零时使用新解。状态非零时，`phi1d` 保留调用前的电势。调用方省略 `status` 时，D08 在求解失败后终止该 MPI 通信子上的计算。

首次调用前分配 `bc_cache(size(rho1d))`。同一张网格上若只有净电荷变化，保存返回的边界项，下一步加上 `reuse_matrix=.true., boundary_rhs=bc_cache` 即可沿用矩阵和求解器。由调用方判断逐格系数（含连接面的保护层值）及边界数据（含可选的 `phi_ext`）是否保持不变，所有进程须选择相同模式。若系数或边界数据改变，省略 `reuse_matrix`，再用 `bc_cache` 接收更新后的边界项。网格或分区改变时先释放，再重新初始化。

三个 ``sub_*.f90`` 文件由模块引入，不单独编译。`sub_D08_ep_solve.f90` 由 `mod_D08_ep_fieldstep.f90` 引入。

编译 `mod_D08_ep_3Draz_uniform.f90` 即可调用前两个子程序。实际求势时还需编译 D03 和 `mod_D08_ep_fieldstep.f90`，链接 MPI 与双精度 HYPRE。各模块的默认实数精度应相同，GNU Fortran 可用 `-cpp -fdefault-real-8`。

[算法与接口说明](../../docs/source/rst_files/D_Poisson/D08_ep_3Draz_uniform.rst) · [测试算例和运行命令](../../tests/001_poisson/test08_ep_uniform/README.zh-CN.md)

<!-- 2026-12-06 23:10 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-06 23:12 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-06 23:22 +08:00 | Zhijun Zhou | edit -->

<!-- 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-17 13:23 +08:00 | Zhijun Zhou -->
<!-- 2026-12-17 14:43 +08:00 | Zhijun Zhou -->

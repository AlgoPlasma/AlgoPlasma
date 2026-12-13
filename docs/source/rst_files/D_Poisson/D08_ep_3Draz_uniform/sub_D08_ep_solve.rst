sub_D08_ep_solve
================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   所有 MPI 进程集体调用 D03/PFMG 求势。 ``N=product(iu-il+1)``，按径向下标最快展平。矩阵槽位及精度约定见 :doc:`sub_D08_ep_assemble`。

   .. code-block:: fortran

      use mod_D08_ep_fieldstep, only: sub_D08_ep_solve
      call sub_D08_ep_solve(fcomm, il, iu, rface_lo, dr, da, dz, eps0, periodic, &
          kappa_guard, a_vac, rhs_bc_vac, rho1d, tolerance, phi1d, do_init, &
          do_finalize, solver, grid, stencil, a, b, x, boundary_rhs=bc_cache, status=solve_status, residual=relative_residual)

   .. csv-table::
      :header: "参数及形状", "方向", "含义"
      :widths: 25 10 65

      "``fcomm, il(3), iu(3), periodic(3)``", "in", "MPI 通信子、本域含两端的单元下标及各方向周期格数（非周期填 0，径向填 0）。"
      "``rface_lo, dr, da, dz, eps0``", "in", "本地最内侧面半径和均匀步长（m, m, rad, m），真空介电常数（F/m）。"
      "``kappa_guard, phi_ext``", "in", "无量纲系数和可选的真空电极势（V），各向范围 ``il(d)-1:iu(d)+1``，连接面和周期面填邻值。"
      "``a_vac(7*N), rhs_bc_vac(N), rho1d(N)``", "in", "零体电荷 D03 矩阵（m）、边界右端（V·m）、本步净电荷密度（C/m³）。"
      "``tolerance, do_init, do_finalize, reuse_matrix``", "in", "正的相对求解容差；后三个为逻辑量，复用标志可选且默认假。"
      "``phi1d(N), boundary_rhs(N)``", "inout", "本步电势初猜（V），收敛时返回新解；可选独立边界缓存（V·m），重建时输出，复用时必需。"
      "``solver, grid, stencil, a, b, x``", "inout", "六个 ``integer(8)`` HYPRE 句柄，在步间保存。"
      "``status, residual``", "out", "可选的整数状态和实数相对残差。0 表示收敛，1 表示未达到容差，2 表示 HYPRE 失败或非有限残差。"
      "``max_iterations``", "in", "可选的正整数迭代上限，默认 200。"

   D08 用最终迭代向量计算全域残差 :math:`\lVert b-A\phi\rVert_2/\lVert b\rVert_2`。当 :math:`b=0` 时用绝对残差。求解失败时保留输入电势。各进程传入 ``status`` 时，由调用方统一处理非零状态。未传入时，D08 调用 ``MPI_Abort``。取场前必须检查状态。

   首次设 ``do_init=.true.`` 并保存边界缓存。后续求解时两个生命周期标志都为假。若只改变电荷，全体进程可设 ``reuse_matrix=.true.`` 并传回缓存。任一进程的系数（含面保护层）、边界或参考势改变时，全体重建并刷新缓存。重建同时更新 PFMG 层次，保留网格、模板和向量。结束时或换网格、分区、周期拓扑前，用原布局取 ``do_finalize=.true.`` 集体释放。

.. container:: ap-lang ap-lang-en

   Call D03/PFMG collectively. ``N=product(iu-il+1)`` with the radial index fastest. See :doc:`sub_D08_ep_assemble` for matrix layout and precision.

   .. code-block:: fortran

      use mod_D08_ep_fieldstep, only: sub_D08_ep_solve
      call sub_D08_ep_solve(fcomm, il, iu, rface_lo, dr, da, dz, eps0, periodic, &
          kappa_guard, a_vac, rhs_bc_vac, rho1d, tolerance, phi1d, do_init, &
          do_finalize, solver, grid, stencil, a, b, x, boundary_rhs=bc_cache, status=solve_status, residual=relative_residual)

   .. csv-table::
      :header: "Argument and shape", "Direction", "Meaning"
      :widths: 25 10 65

      "``fcomm, il(3), iu(3), periodic(3)``", "in", "MPI communicator, inclusive owned bounds and period lengths in cells (zero for nonperiodic directions and for r)."
      "``rface_lo, dr, da, dz, eps0``", "in", "Local inner face radius and uniform widths (m, m, rad, m), vacuum permittivity (F/m)."
      "``kappa_guard, phi_ext``", "in", "Dimensionless coefficient and optional vacuum electrode potential (V), both on ``il(d)-1:iu(d)+1`` in 3D with connected and periodic face halos filled."
      "``a_vac(7*N), rhs_bc_vac(N), rho1d(N)``", "in", "Zero-volume-charge D03 matrix (m), boundary load (V·m) and current net charge density (C/m³)."
      "``tolerance, do_init, do_finalize, reuse_matrix``", "in", "Positive relative tolerance and logical lifecycle flags. The optional reuse flag defaults to false."
      "``phi1d(N), boundary_rhs(N)``", "inout", "Potential guess (V), updated only on convergence; optional separate boundary cache (V·m), written on assembly and required on reuse."
      "``solver, grid, stencil, a, b, x``", "inout", "Six ``integer(8)`` HYPRE handles retained across calls."
      "``status, residual``", "out", "Optional integer status and real relative residual. The status is 0 on convergence, 1 if the tolerance is missed, or 2 on HYPRE failure or a nonfinite residual."
      "``max_iterations``", "in", "Optional positive integer iteration limit (default 200)."

   D08 evaluates the global residual :math:`\lVert b-A\phi\rVert_2/\lVert b\rVert_2` of the returned iterate. For a zero right-hand side it uses the absolute residual. On failure it retains the input potential. Supply ``status`` on every rank to handle failure collectively. D08 calls ``MPI_Abort`` on failure when ``status`` is omitted. Check the result before gathering the electric field.

   Initialize with ``do_init=.true.`` and save the boundary cache. Clear both lifecycle flags on later solves. When only charge changes, all ranks may set ``reuse_matrix=.true.`` and pass back the cache. Changes to coefficients (including face halos), boundary data or reference potential on any rank require a collective rebuild and cache refresh. This rebuild replaces the PFMG hierarchy while retaining the grid, stencil and vectors. Finalize collectively with ``do_finalize=.true.`` on the original layout before exit or a change of mesh, decomposition or periodic topology.

   .. rubric:: Generated API

   .. doxygenfunction:: mod_d08_ep_fieldstep::sub_d08_ep_solve

.. 2026-12-06 23:20 +08:00 | Zhijun Zhou | edit (Codex-assisted)

.. 2026-12-06 23:23 +08:00 | Zhijun Zhou | edit (Codex-assisted)

.. 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit (Codex-assisted)

.. 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit (Codex-assisted)
.. 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit (Codex-assisted)

.. 2026-12-13 19:43 +08:00 | Zhijun Zhou | edit (Codex-assisted)

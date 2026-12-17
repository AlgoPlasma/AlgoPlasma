sub_D08_ep_solve.f90
--------------------

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh ap-d08-doc

   .. rubric:: 直接用途

   各进程分别负责一部分网格，交界处的电势彼此影响，所以所有进程必须一起求解。调用前，``phi1d`` 里放的是电势的初始估计，可以用上一步的结果。求解成功后，同一个数组里就是这一步的电势。

   建议每次都传入 ``status``。只有返回 0 才能用新电势计算电场。如果返回 1 或 2，数组里仍是调用前的值，此时应停止推进并检查求解结果。

   本进程负责的单元数为 ``N=product(iu-il+1)``。一维数组按径向下标变化最快的顺序存储，矩阵排列见 :doc:`sub_D08_ep_assemble`。

   .. rubric:: 调用方式

   .. code-block:: fortran

      use mod_D08_ep_fieldstep, only: sub_D08_ep_solve
      call sub_D08_ep_solve(fcomm, il, iu, rface_lo, dr, da, dz, eps0, periodic, &
          kappa_guard, a_vac, rhs_bc_vac, rho1d, tolerance, phi1d, do_init, &
          do_finalize, solver, grid, stencil, a, b, x, &
          boundary_rhs=bc_cache, status=solve_status, &
          residual=relative_residual)

   .. rubric:: 参数表

   .. list-table::
      :header-rows: 1
      :widths: 21 11 24 44

      * - 参数
        - 方向
        - 类型与形状
        - 含义与单位
      * - ``fcomm``
        - in
        - ``integer``
        - 参与求解的 MPI 通信子
      * - ``il``
        - in
        - ``integer(3)``
        - 本地单元下界，含端点
      * - ``iu``
        - in
        - ``integer(3)``
        - 本地单元上界，含端点
      * - ``rface_lo``
        - in
        - ``real``
        - 本地最内侧面半径 (m)
      * - ``dr``
        - in
        - ``real``
        - 径向步长 (m)
      * - ``da``
        - in
        - ``real``
        - 周向步长 (rad)
      * - ``dz``
        - in
        - ``real``
        - 轴向步长 (m)
      * - ``eps0``
        - in
        - ``real``
        - 真空介电常数 (F/m)，须为正
      * - ``periodic``
        - in
        - ``integer(3)``
        - 全局周期格数，径向及非周期方向填 0
      * - ``kappa_guard``
        - in
        - ``real(nr+2,na+2,nz+2)``
        - 无量纲系数，连接面保护层已填充
      * - ``a_vac``
        - in
        - ``real(7*N)``
        - D03 真空矩阵 (m)，每行七个槽位
      * - ``rhs_bc_vac``
        - in
        - ``real(N)``
        - 零体电荷的边界右端 (V·m)
      * - ``rho1d``
        - in
        - ``real(N)``
        - 带符号的净电荷密度 (C/m³)
      * - ``tolerance``
        - in
        - ``real``
        - 正残差容差，右端为零时为绝对容差
      * - ``phi1d``
        - inout
        - ``real(N)``
        - 电势初猜 (V)，仅收敛时覆盖
      * - ``do_init``
        - in
        - ``logical``
        - 仅首次求解为真
      * - ``do_finalize``
        - in
        - ``logical``
        - 为真时只释放资源
      * - ``solver``
        - inout
        - ``integer(8)``
        - PFMG 求解器句柄
      * - ``grid``
        - inout
        - ``integer(8)``
        - 结构网格句柄
      * - ``stencil``
        - inout
        - ``integer(8)``
        - 七点模板句柄
      * - ``a``
        - inout
        - ``integer(8)``
        - 系统矩阵句柄
      * - ``b``
        - inout
        - ``integer(8)``
        - 右端向量句柄
      * - ``x``
        - inout
        - ``integer(8)``
        - 解向量句柄
      * - ``phi_ext``
        - in
        - ``real(nr+2,na+2,nz+2)``
        - 可选。真空电极势 (V)，保护层与系数一致
      * - ``reuse_matrix``
        - in
        - ``logical``
        - 可选。仅更新电荷时可设真，默认假
      * - ``boundary_rhs``
        - inout
        - ``real(N)``
        - 可选。边界缓存 (V·m)，复用时必须传回
      * - ``status``
        - out
        - ``integer``
        - 可选。0 成功，1 未收敛，2 求解器或数值错误
      * - ``residual``
        - out
        - ``real``
        - 可选。全域残差，释放成功时为 0
      * - ``max_iterations``
        - in
        - ``integer``
        - 可选。正迭代上限，默认 200

   .. rubric:: 局部假设

   ``nr, na, nz`` 分别是本进程在径向、周向和轴向拥有的单元数。默认实数精度与 D03 一致，双精度 HYPRE 使用 8 字节实数。

   保护层数组每维范围为 ``il(d)-1:iu(d)+1``。矩阵每行按中心、径向负正、周向负正、轴向负正排列。使用零体电荷的 D03 矩阵和边界项，输入和输出分开存储。

   .. rubric:: 实现逻辑

   D08 用最终迭代向量计算全域残差 :math:`\lVert b-A\phi\rVert_2/\lVert b\rVert_2`。当 :math:`b=0` 时用绝对残差。求解失败时保留输入电势。各进程传入 ``status`` 时，由调用方统一处理非零状态。未传入时，D08 调用 ``MPI_Abort``。

   .. rubric:: 调用注意

   取场前检查返回状态。

   - **第一次求解** 时将 ``do_init`` 设为真，保存求解器和边界项。
   - **后续求解** 时将 ``do_init`` 和 ``do_finalize`` 都设为假。如果只有电荷密度变化，可将 ``reuse_matrix`` 设为真，并传回上次保存的 ``boundary_rhs``。
   - **系数或边界条件改变** 时，所有进程都要关闭复用。程序会重新建立矩阵，并更新多重网格求解器用来加快收敛的各级粗网格方程。即使只有相邻进程传来的系数或参考电势发生变化，也要更新。
   - **计算结束或网格分区改变** 前，在原网格上将 ``do_finalize`` 设为真，单独调用一次以释放资源。

.. container:: ap-lang ap-lang-en ap-d08-doc

   .. rubric:: Direct Purpose

   Call D03/PFMG collectively. ``N=product(iu-il+1)`` with the radial index fastest. See :doc:`sub_D08_ep_assemble` for matrix layout and precision.

   .. rubric:: Calling Sequence

   .. code-block:: fortran

      use mod_D08_ep_fieldstep, only: sub_D08_ep_solve
      call sub_D08_ep_solve(fcomm, il, iu, rface_lo, dr, da, dz, eps0, periodic, &
          kappa_guard, a_vac, rhs_bc_vac, rho1d, tolerance, phi1d, do_init, &
          do_finalize, solver, grid, stencil, a, b, x, &
          boundary_rhs=bc_cache, status=solve_status, &
          residual=relative_residual)

   .. rubric:: Parameter Table

   .. list-table::
      :header-rows: 1
      :widths: 21 11 24 44

      * - Argument
        - Intent
        - Type and shape
        - Meaning and units
      * - ``fcomm``
        - in
        - ``integer``
        - Fortran MPI communicator for the solve.
      * - ``il``
        - in
        - ``integer(3)``
        - Inclusive lower indices in (r, alpha, z).
      * - ``iu``
        - in
        - ``integer(3)``
        - Inclusive upper indices in (r, alpha, z).
      * - ``rface_lo``
        - in
        - ``real``
        - Inner face radius of the local domain (m).
      * - ``dr``
        - in
        - ``real``
        - Radial spacing (m).
      * - ``da``
        - in
        - ``real``
        - Azimuthal spacing (rad).
      * - ``dz``
        - in
        - ``real``
        - Axial spacing (m).
      * - ``eps0``
        - in
        - ``real``
        - Positive vacuum permittivity (F/m).
      * - ``periodic``
        - in
        - ``integer(3)``
        - Global periods in cells, zero for radial and nonperiodic axes.
      * - ``kappa_guard``
        - in
        - ``real(nr+2,na+2,nz+2)``
        - Dimensionless response with connected face halos filled.
      * - ``a_vac``
        - in
        - ``real(7*N)``
        - D03 vacuum matrix (m), seven entries per row.
      * - ``rhs_bc_vac``
        - in
        - ``real(N)``
        - D03 boundary load at zero volume charge (V·m).
      * - ``rho1d``
        - in
        - ``real(N)``
        - Signed net charge density (C/m³).
      * - ``tolerance``
        - in
        - ``real``
        - Positive residual tolerance, absolute for a zero RHS.
      * - ``phi1d``
        - inout
        - ``real(N)``
        - Potential guess (V), replaced only on convergence.
      * - ``do_init``
        - in
        - ``logical``
        - True only for the initial solve.
      * - ``do_finalize``
        - in
        - ``logical``
        - True for release without solving.
      * - ``solver``
        - inout
        - ``integer(8)``
        - PFMG solver handle.
      * - ``grid``
        - inout
        - ``integer(8)``
        - Structured grid handle.
      * - ``stencil``
        - inout
        - ``integer(8)``
        - Seven-point stencil handle.
      * - ``a``
        - inout
        - ``integer(8)``
        - System matrix handle.
      * - ``b``
        - inout
        - ``integer(8)``
        - Right-hand side handle.
      * - ``x``
        - inout
        - ``integer(8)``
        - Solution vector handle.
      * - ``phi_ext``
        - in
        - ``real(nr+2,na+2,nz+2)``
        - Optional. Vacuum electrode potential (V) with matching halos.
      * - ``reuse_matrix``
        - in
        - ``logical``
        - Optional. Reuse the matrix for charge-only updates, default false.
      * - ``boundary_rhs``
        - inout
        - ``real(N)``
        - Optional. Boundary load (V·m), required for reuse.
      * - ``status``
        - out
        - ``integer``
        - Optional. 0 success, 1 nonconvergence, 2 solver or numerical error.
      * - ``residual``
        - out
        - ``real``
        - Optional. Global residual, zero after successful release.
      * - ``max_iterations``
        - in
        - ``integer``
        - Optional. Positive iteration limit, default 200.

   .. rubric:: Local Assumptions

   ``nr, na, nz`` count the owned radial, azimuthal and axial cells. Match the default real kind to D03 and use eight-byte reals with double-precision HYPRE.

   Guarded arrays span ``il(d)-1:iu(d)+1`` on each axis. Row order is centre, r−, r+, α−, α+, z−, z+. Assemble the D03 inputs at zero volume charge and keep the outputs separate.

   .. rubric:: Implementation Notes

   D08 evaluates the global residual :math:`\lVert b-A\phi\rVert_2/\lVert b\rVert_2` of the returned iterate. For a zero right-hand side it uses the absolute residual. On failure it retains the input potential. Supply ``status`` on every rank to handle failure collectively. D08 calls ``MPI_Abort`` on failure when ``status`` is omitted.

   .. rubric:: Usage Notes

   Check the returned status before gathering the field.

   Initialize with ``do_init=.true.`` and save the boundary cache. Clear both lifecycle flags on later solves. When only charge changes, all ranks may set ``reuse_matrix=.true.`` and pass back the cache. Changes to coefficients (including face halos), boundary data or reference potential on any rank require a collective rebuild and cache refresh. This rebuild replaces the PFMG hierarchy while retaining the grid, stencil and vectors. Finalize collectively with ``do_finalize=.true.`` on the original layout before exit or a change of mesh, decomposition or periodic topology.

   .. rubric:: Generated API

   .. doxygenfile:: sub_D08_ep_solve.f90

.. 2026-12-06 23:20 +08:00 | Zhijun Zhou | edit

.. 2026-12-06 23:23 +08:00 | Zhijun Zhou | edit

.. 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit
.. 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit

.. 2026-12-13 19:43 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 13:22 +08:00 | Zhijun Zhou
.. 2026-12-17 14:44 +08:00 | Zhijun Zhou

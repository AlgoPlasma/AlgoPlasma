sub_D08_ep_assemble.f90
-----------------------

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh ap-d08-doc

   .. rubric:: 直接用途

   这个子程序把每个单元的泊松方程写成求解器能读取的矩阵和数组。一个单元最多与六个相邻单元相连，算上它自己，每行需要保存七个系数。返回的 ``a_ep`` 存这些系数，``rhs_ep`` 存电荷和边界条件对方程右端的贡献。

   如果只需要电势，直接调用 :doc:`sub_D08_ep_solve` 即可。需要单独检查矩阵时，再调用本程序。``N=product(iu-il+1)`` 是本进程负责的单元数，数组按径向下标变化最快的顺序存储。

   .. rubric:: 调用方式

   .. code-block:: fortran

      use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_assemble
      call sub_D08_ep_assemble(il, iu, rface_lo, dr, da, dz, eps0, kappa_guard, &
                               a_vac, rhs_bc_vac, rho1d, a_ep, rhs_ep)

   .. rubric:: 参数表

   .. list-table::
      :header-rows: 1
      :widths: 21 11 24 44

      * - 参数
        - 方向
        - 类型与形状
        - 含义与单位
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
      * - ``a_ep``
        - out
        - ``real(7*N)``
        - 加权后的七点矩阵 (m)
      * - ``rhs_ep``
        - out
        - ``real(N)``
        - 含边界项和体电荷的完整右端 (V·m)
      * - ``phi_ext``
        - in
        - ``real(nr+2,na+2,nz+2)``
        - 可选。真空电极势 (V)，保护层与系数一致
      * - ``boundary_rhs``
        - out
        - ``real(N)``
        - 可选。边界缓存 (V·m)，复用时必须传回

   .. rubric:: 局部假设

   ``nr, na, nz`` 分别是本进程在径向、周向和轴向拥有的单元数。默认实数精度与 D03 一致，双精度 HYPRE 使用 8 字节实数。

   保护层数组每维范围为 ``il(d)-1:iu(d)+1``。矩阵每行按中心、径向负正、周向负正、轴向负正排列。使用零体电荷的 D03 矩阵和边界项，输入和输出分开存储。

   .. rubric:: 实现逻辑

   连接面的真空系数乘两侧 :math:`\kappa` 的算术均值，定势壁面用本单元系数，轴面通量为零。体电荷右端为 :math:`\rho r\,\Delta r\,\Delta\alpha\,\Delta z/\epsilon_0`。默认边界项为 :math:`\kappa b_0`；传入 ``phi_ext`` 则取 :math:`b_0+(A_{\rm EP}-A_0)\phi_{\rm ext}`。

   .. rubric:: 调用注意

   每次更新系数后先交换连接面保护层，再装配矩阵。

.. container:: ap-lang ap-lang-en ap-d08-doc

   .. rubric:: Direct Purpose

   Assemble the EP seven-point Poisson system. ``N=product(iu-il+1)``. Flat arrays use the radial index fastest and the same real kind as D03.

   .. rubric:: Calling Sequence

   .. code-block:: fortran

      use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_assemble
      call sub_D08_ep_assemble(il, iu, rface_lo, dr, da, dz, eps0, kappa_guard, &
                               a_vac, rhs_bc_vac, rho1d, a_ep, rhs_ep)

   .. rubric:: Parameter Table

   .. list-table::
      :header-rows: 1
      :widths: 21 11 24 44

      * - Argument
        - Intent
        - Type and shape
        - Meaning and units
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
      * - ``a_ep``
        - out
        - ``real(7*N)``
        - Weighted seven-point matrix (m).
      * - ``rhs_ep``
        - out
        - ``real(N)``
        - Combined boundary and volume load (V·m).
      * - ``phi_ext``
        - in
        - ``real(nr+2,na+2,nz+2)``
        - Optional. Vacuum electrode potential (V) with matching halos.
      * - ``boundary_rhs``
        - out
        - ``real(N)``
        - Optional. Boundary load (V·m), required for reuse.

   .. rubric:: Local Assumptions

   ``nr, na, nz`` count the owned radial, azimuthal and axial cells. Match the default real kind to D03 and use eight-byte reals with double-precision HYPRE.

   Guarded arrays span ``il(d)-1:iu(d)+1`` on each axis. Row order is centre, r−, r+, α−, α+, z−, z+. Assemble the D03 inputs at zero volume charge and keep the outputs separate.

   .. rubric:: Implementation Notes

   Weight connected faces by the arithmetic mean of adjacent :math:`\kappa` values. Dirichlet walls use the owned coefficient and the axis has zero flux. Volume charge adds :math:`\rho r\,\Delta r\,\Delta\alpha\,\Delta z/\epsilon_0`. The default boundary load is :math:`\kappa b_0`. Passing ``phi_ext`` gives :math:`b_0+(A_{\rm EP}-A_0)\phi_{\rm ext}`.

   .. rubric:: Usage Notes

   Exchange connected face halos after each coefficient update and before assembly.

   .. rubric:: Generated API

   .. doxygenfile:: sub_D08_ep_assemble.f90

.. 2026-12-06 23:20 +08:00 | Zhijun Zhou | edit

.. 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit
.. 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 13:22 +08:00 | Zhijun Zhou
.. 2026-12-17 14:44 +08:00 | Zhijun Zhou

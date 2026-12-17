sub_D08_ep_kappa.f90
--------------------

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh ap-d08-doc

   .. rubric:: 直接用途

   这个子程序逐格计算 :math:`\kappa`。给它每格的电子和离子数密度、两种粒子的电荷和质量，以及这一步的时长，它就返回一个与密度数组同样大小的系数数组。计算公式见 :doc:`D08 总览 <../D08_ep_3Draz_uniform>`。

   即使某个单元里正负电荷恰好抵消，只要还有带电粒子，计算系数时就要把两种粒子都算进去。这里需要分别传入 ``ne`` 和 ``ni``，不能用净电荷密度代替。

   .. rubric:: 调用方式

   .. code-block:: fortran

      use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa
      call sub_D08_ep_kappa(ne, ni, qe, me, qi, mi, dt, eps0, c_ep, kappa)

   .. rubric:: 参数表

   .. list-table::
      :header-rows: 1
      :widths: 21 11 24 44

      * - 参数
        - 方向
        - 类型与形状
        - 含义与单位
      * - ``ne``
        - in
        - ``real(nr,na,nz)``
        - 电子数密度，含宏粒子权重 (m⁻³)
      * - ``ni``
        - in
        - ``real(nr,na,nz)``
        - 离子数密度，含宏粒子权重 (m⁻³)
      * - ``qe``
        - in
        - ``real``
        - 单个电子电荷 (C)
      * - ``me``
        - in
        - ``real``
        - 单个电子质量 (kg)，须为正
      * - ``qi``
        - in
        - ``real``
        - 单个离子电荷 (C)
      * - ``mi``
        - in
        - ``real``
        - 单个离子质量 (kg)，须为正
      * - ``dt``
        - in
        - ``real``
        - 非负场步长 (s)
      * - ``eps0``
        - in
        - ``real``
        - 真空介电常数 (F/m)，须为正
      * - ``c_ep``
        - in
        - ``real``
        - 非负响应因子，标准测试取 4
      * - ``kappa``
        - out
        - ``real(nr,na,nz)``
        - 无量纲单元响应系数
      * - ``previous_kappa``
        - in
        - ``real(nr,na,nz)``
        - 可选。上一步系数，独立存储且不小于 1
      * - ``filter_alpha``
        - in
        - ``real``
        - 可选。新值权重，范围 [0,1]，默认 0.1
      * - ``density_floor``
        - in
        - ``real``
        - 可选。各物种响应的密度下限 (m⁻³)，默认 0

   .. rubric:: 局部假设

   ``nr, na, nz`` 分别是本进程在径向、周向和轴向拥有的单元数。默认实数精度与 D03 一致，双精度 HYPRE 使用 8 字节实数。

   输入数密度必须非负。初次调用省略历史系数，后续可按下式滤波。

   .. math::

      \kappa_{\mathrm{out}} = (1-\alpha)\kappa_{\mathrm{prev}}
                            +\alpha\kappa_{\mathrm{raw}}.

   .. rubric:: 实现逻辑

   如果没有提供上一步的系数，程序直接使用本次计算值。如果提供了上一步的系数，并采用默认权重 0.1，程序就取上一步结果的 90% 加上本次计算值的 10%。求电势前，记得把边界单元的新系数发给相邻进程。

   .. rubric:: 调用注意

   取 ``c_ep=0`` 且省略历史项时，每个单元应返回 1。

.. container:: ap-lang ap-lang-en ap-d08-doc

   .. rubric:: Direct Purpose

   Evaluate the :doc:`effective-potential formula <../D08_ep_3Draz_uniform>` from the local electron and ion densities.

   .. rubric:: Calling Sequence

   .. code-block:: fortran

      use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa
      call sub_D08_ep_kappa(ne, ni, qe, me, qi, mi, dt, eps0, c_ep, kappa)

   .. rubric:: Parameter Table

   .. list-table::
      :header-rows: 1
      :widths: 21 11 24 44

      * - Argument
        - Intent
        - Type and shape
        - Meaning and units
      * - ``ne``
        - in
        - ``real(nr,na,nz)``
        - Weighted electron number density (m⁻³).
      * - ``ni``
        - in
        - ``real(nr,na,nz)``
        - Weighted ion number density (m⁻³).
      * - ``qe``
        - in
        - ``real``
        - Electron charge (C).
      * - ``me``
        - in
        - ``real``
        - Positive electron mass (kg).
      * - ``qi``
        - in
        - ``real``
        - Ion charge (C).
      * - ``mi``
        - in
        - ``real``
        - Positive ion mass (kg).
      * - ``dt``
        - in
        - ``real``
        - Nonnegative field step (s).
      * - ``eps0``
        - in
        - ``real``
        - Positive vacuum permittivity (F/m).
      * - ``c_ep``
        - in
        - ``real``
        - Nonnegative response factor, 4 in the reference tests.
      * - ``kappa``
        - out
        - ``real(nr,na,nz)``
        - Dimensionless cell response.
      * - ``previous_kappa``
        - in
        - ``real(nr,na,nz)``
        - Optional. Previous coefficient, at least 1, stored separately.
      * - ``filter_alpha``
        - in
        - ``real``
        - Optional. New sample weight in [0,1], default 0.1.
      * - ``density_floor``
        - in
        - ``real``
        - Optional. Density floor per species (m⁻³), default 0.

   .. rubric:: Local Assumptions

   ``nr, na, nz`` count the owned radial, azimuthal and axial cells. Match the default real kind to D03 and use eight-byte reals with double-precision HYPRE.

   Use nonnegative number densities. Omit the history on the first call. When history is supplied, the filter uses

   .. math::

      \kappa_{\mathrm{out}} = (1-\alpha)\kappa_{\mathrm{prev}}
                            +\alpha\kappa_{\mathrm{raw}}.

   .. rubric:: Implementation Notes

   The first step uses the raw result. With history, apply the weighted mean of the new and previous coefficients. Copy the result to a guarded array and exchange face halos before assembly.

   .. rubric:: Usage Notes

   With ``c_ep=0`` and no history, every cell returns 1.

   .. rubric:: Generated API

   .. doxygenfile:: sub_D08_ep_kappa.f90

.. 2026-12-06 23:20 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit
.. 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 13:22 +08:00 | Zhijun Zhou
.. 2026-12-17 14:44 +08:00 | Zhijun Zhou

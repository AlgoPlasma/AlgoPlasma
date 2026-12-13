sub_D08_ep_assemble
===================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   装配带系数的七点 Poisson 矩阵和右端。 ``N=product(iu-il+1)``，展平时径向下标变化最快，实数精度须与 D03 一致。

   .. code-block:: fortran

      use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_assemble
      call sub_D08_ep_assemble(il, iu, rface_lo, dr, da, dz, eps0, kappa_guard, &
                               a_vac, rhs_bc_vac, rho1d, a_ep, rhs_ep)

   .. csv-table::
      :header: "参数及形状", "方向", "含义"
      :widths: 25 10 65

      "``il, iu (3)``", "in", "本进程拥有的 (r,α,z) 单元起止下标，含两端。"
      "``rface_lo, dr, da, dz, eps0``", "in", "本地最内侧面半径（m，≥0）、三个正步长（m, rad, m）和真空介电常数（F/m）。"
      "``kappa_guard, phi_ext``", "in", "无量纲系数和可选的真空电极势（V），各向均为 ``il(d)-1:iu(d)+1``，相邻进程和周期面的保护单元填真实邻值。"
      "``a_vac(7*N), rhs_bc_vac(N)``", "in", "D03 在零体电荷下装配的矩阵（m）和边界右端（V·m）。七个槽依次为中心、r−、r+、α−、α+、z−、z+。"
      "``rho1d(N)``", "in", "含背景的带符号净电荷密度（C/m³）。"
      "``a_ep(7*N), rhs_ep(N)``", "out", "同序有效势矩阵（m）和完整右端（V·m）。与输入分开存储。"
      "``boundary_rhs(N)``", "out", "可选独立缓存（V·m），保存完整的零体电荷边界项供后续复用。"

   连接面的真空系数乘两侧 :math:`\kappa` 的算术均值，定势壁面用本单元系数，轴面通量为零。体电荷右端为 :math:`\rho r\,\Delta r\,\Delta\alpha\,\Delta z/\epsilon_0`。默认边界项为 :math:`\kappa b_0`；传入 ``phi_ext`` 则取 :math:`b_0+(A_{\rm EP}-A_0)\phi_{\rm ext}`。

.. container:: ap-lang ap-lang-en

   Assemble the EP seven-point Poisson system. ``N=product(iu-il+1)``. Flat arrays use the radial index fastest and the same real kind as D03.

   .. code-block:: fortran

      use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_assemble
      call sub_D08_ep_assemble(il, iu, rface_lo, dr, da, dz, eps0, kappa_guard, &
                               a_vac, rhs_bc_vac, rho1d, a_ep, rhs_ep)

   .. csv-table::
      :header: "Argument and shape", "Direction", "Meaning"
      :widths: 25 10 65

      "``il, iu (3)``", "in", "Inclusive owned cell bounds in (r,α,z) order."
      "``rface_lo, dr, da, dz, eps0``", "in", "Inner face radius of this box (m, ≥0), positive widths (m, rad, m) and vacuum permittivity (F/m)."
      "``kappa_guard, phi_ext``", "in", "Dimensionless coefficient and optional vacuum electrode potential (V), each on ``il(d)-1:iu(d)+1`` in 3D. Fill neighbouring and periodic face halos."
      "``a_vac(7*N), rhs_bc_vac(N)``", "in", "D03 matrix (m) and boundary load (V·m) assembled at zero volume charge. Row order is centre, r−, r+, α−, α+, z−, z+."
      "``rho1d(N)``", "in", "Signed net charge density, including background charge (C/m³)."
      "``a_ep(7*N), rhs_ep(N)``", "out", "EP matrix (m) and complete RHS (V·m) in the same storage order. Use arrays separate from the inputs."
      "``boundary_rhs(N)``", "out", "Optional separate array (V·m) saving the complete boundary load at zero volume charge for reuse."

   Weight connected faces by the arithmetic mean of adjacent :math:`\kappa` values. Dirichlet walls use the owned coefficient and the axis has zero flux. Volume charge adds :math:`\rho r\,\Delta r\,\Delta\alpha\,\Delta z/\epsilon_0`. The default boundary load is :math:`\kappa b_0`. Passing ``phi_ext`` gives :math:`b_0+(A_{\rm EP}-A_0)\phi_{\rm ext}`.

   .. rubric:: Generated API

   .. doxygenfile:: sub_D08_ep_assemble.f90

.. 2026-12-06 23:20 +08:00 | Zhijun Zhou | edit (Codex-assisted)

.. 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit (Codex-assisted)

.. 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit (Codex-assisted)
.. 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit (Codex-assisted)

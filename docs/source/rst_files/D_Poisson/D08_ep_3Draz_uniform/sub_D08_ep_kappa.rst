sub_D08_ep_kappa
================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   按 :doc:`有效势公式 <../D08_ep_3Draz_uniform>` 从电子、离子数密度计算本域响应系数。

   .. code-block:: fortran

      use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa
      call sub_D08_ep_kappa(ne, ni, qe, me, qi, mi, dt, eps0, c_ep, kappa)

   .. csv-table::
      :header: "参数及形状", "方向", "含义"
      :widths: 25 10 65

      "``ne, ni, kappa``", "in / out", "两个输入是已含宏粒子权重的非负数密度（m⁻³）；输出是无量纲系数。三者为同形的本域三维单元中心数组。"
      "``qe, me, qi, mi``", "in", "物种电荷（C）及正质量（kg），均为单粒子标量。"
      "``dt, eps0, c_ep``", "in", "非负场步长（s）、正介电常数（F/m）、非负响应因子（WarpX 默认 4）。"
      "``density_floor``", "in", "可选，每种密度计算响应时的下限（m⁻³），默认 0。"
      "``previous_kappa, filter_alpha``", "in", "可选。上一步系数数组须与输出同形且独立存储。给出历史时，新值权重在 [0,1] 内，默认 0.1。"

   首步直接取计算值。传入历史系数时，对新旧系数作加权平均。装配前将结果复制到带保护层的数组，并交换面邻值。

.. container:: ap-lang ap-lang-en

   Evaluate the :doc:`effective-potential formula <../D08_ep_3Draz_uniform>` from the local electron and ion densities.

   .. code-block:: fortran

      use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa
      call sub_D08_ep_kappa(ne, ni, qe, me, qi, mi, dt, eps0, c_ep, kappa)

   .. csv-table::
      :header: "Argument and shape", "Direction", "Meaning"
      :widths: 25 10 65

      "``ne, ni, kappa``", "in / out", "The two input number densities (m⁻³) include particle weights and are nonnegative. The dimensionless output has the same owned 3D cell-centre shape."
      "``qe, me, qi, mi``", "in", "Scalar physical charges (C) and positive masses (kg) per particle."
      "``dt, eps0, c_ep``", "in", "Nonnegative field step (s), positive permittivity (F/m) and nonnegative response factor (WarpX default 4)."
      "``density_floor``", "in", "Optional per-species floor (m⁻³) for the response, default 0."
      "``previous_kappa, filter_alpha``", "in", "Optional. Previous coefficient in a separate array of the same shape. With history, the new coefficient receives weight [0,1], default 0.1."

   The first step uses the raw result. With history, apply the weighted mean of the new and previous coefficients. Copy the result to a guarded array and exchange face halos before assembly.

   .. rubric:: Generated API

   .. doxygenfile:: sub_D08_ep_kappa.f90

.. 2026-12-06 23:20 +08:00 | Zhijun Zhou | edit (Codex-assisted)

.. 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit (Codex-assisted)
.. 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit (Codex-assisted)

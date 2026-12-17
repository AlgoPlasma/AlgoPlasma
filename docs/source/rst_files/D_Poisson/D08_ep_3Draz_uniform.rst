D08_ep_3Draz_uniform
====================

.. toctree::
   :maxdepth: 1
   :hidden:

   D08_ep_3Draz_uniform/sub_D08_ep_kappa
   D08_ep_3Draz_uniform/sub_D08_ep_assemble
   D08_ep_3Draz_uniform/sub_D08_ep_solve

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   在均匀柱坐标网格上，静电有效势法（EP）用无量纲系数 :math:`\kappa` 表示一个时间步内电子和离子对电场的响应。输入本步沉积的单元中心数密度 :math:`n_s` 和带符号的净电荷密度 :math:`\rho`，求解一次电势。

   .. math::

      \begin{aligned}
      \omega_{ps}^2 &= \frac{n_s q_s^2}{\epsilon_0 m_s},\\
      \kappa &= 1 + \frac{C_{\mathrm{EP}}}{4}\,\Delta t^2
          \sum_{s=e,i}\omega_{ps}^2,\\
      -\nabla\!\cdot(\kappa\nabla\phi) &= \frac{\rho}{\epsilon_0}.
      \end{aligned}

   1. :doc:`sub_D08_ep_kappa <D08_ep_3Draz_uniform/sub_D08_ep_kappa>` 用各物种的电荷、质量、数密度及步长计算每个单元的系数。
   2. 填充系数的分区面和周期面保护层。:doc:`sub_D08_ep_assemble <D08_ep_3Draz_uniform/sub_D08_ep_assemble>` 用相邻单元的平均系数给 D03 的面通量加权。右端体电荷按单元体积 :math:`r_i\Delta r\Delta\alpha\Delta z` 计算。
   3. :doc:`sub_D08_ep_solve <D08_ep_3Draz_uniform/sub_D08_ep_solve>` 完成装配并调用 HYPRE 求势。只有体电荷变化时可复用矩阵。调用方由 :math:`\mathbf E=-\nabla\phi` 取场，和给定的静磁场一起推进粒子。

   取接地端板、固定电荷，把全域系数从 1 改为 4，电势应降至四分之一。见 :doc:`/tests/001_poisson/D08_ep_3Draz_uniform` 和 `WarpX 有效势模型 <https://warpx.readthedocs.io/en/26.01/theory/models_algorithms/electrostatic_pic.html#effective-potential>`_。

.. container:: ap-lang ap-lang-en

   On a uniform cylindrical mesh the electrostatic effective-potential (EP) model represents charge response over one field step by the dimensionless coefficient :math:`\kappa`. Deposit cell-centred species number densities :math:`n_s` and signed net charge density :math:`\rho`, then solve once for the potential.

   .. math::

      \begin{aligned}
      \omega_{ps}^2 &= \frac{n_s q_s^2}{\epsilon_0 m_s},\\
      \kappa &= 1 + \frac{C_{\mathrm{EP}}}{4}\,\Delta t^2
          \sum_{s=e,i}\omega_{ps}^2,\\
      -\nabla\!\cdot(\kappa\nabla\phi) &= \frac{\rho}{\epsilon_0}.
      \end{aligned}

   1. :doc:`sub_D08_ep_kappa <D08_ep_3Draz_uniform/sub_D08_ep_kappa>` computes each cell coefficient from the species charges, masses, densities and the time step.
   2. Fill the connected and periodic coefficient halos. :doc:`sub_D08_ep_assemble <D08_ep_3Draz_uniform/sub_D08_ep_assemble>` weights D03 face fluxes by the mean of adjacent cell coefficients. The source uses the cell volume :math:`r_i\Delta r\Delta\alpha\Delta z`.
   3. :doc:`sub_D08_ep_solve <D08_ep_3Draz_uniform/sub_D08_ep_solve>` assembles and solves with HYPRE. If only volume charge changes, the matrix can be reused. The caller gathers :math:`\mathbf E=-\nabla\phi` and uses it with the prescribed static magnetic field to advance particles.

   With grounded plates and a fixed charge, raising the uniform coefficient from 1 to 4 divides the potential by four. See the :doc:`D08 tests </tests/001_poisson/D08_ep_3Draz_uniform>` and the `WarpX effective-potential model <https://warpx.readthedocs.io/en/26.01/theory/models_algorithms/electrostatic_pic.html#effective-potential>`_.

.. 2026-12-06 23:20 +08:00 | Zhijun Zhou | edit

.. 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit
.. 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit

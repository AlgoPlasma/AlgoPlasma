D08_ep_3Draz_uniform
====================

.. toctree::
   :maxdepth: 1
   :hidden:

   D08_ep_3Draz_uniform/mod_D08_ep_3Draz_uniform
   D08_ep_3Draz_uniform/mod_D08_ep_fieldstep
   D08_ep_3Draz_uniform/sub_D08_ep_kappa
   D08_ep_3Draz_uniform/sub_D08_ep_assemble
   D08_ep_3Draz_uniform/sub_D08_ep_solve

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: D08 在粒子模拟里做什么？

   每推进一步，电子和离子的位置都会变。把它们的电荷分配到网格上，就知道了每个网格单元里有多少净电荷。接下来要算出各处的电势，才能用相邻单元的电势差求电场，决定粒子下一步怎么运动。**D08 负责其中求电势这一步。**

   .. rubric:: 为什么还要分别统计电子和离子的数量？

   假设两个单元都呈电中性。一个单元几乎没有粒子，另一个单元里有很多电子和等量的单价正离子。两处净电荷都是零，但如果加上同样的电场，第二个单元里有更多带电粒子会移动，正负电荷的分布也会随之改变。

   半隐式有效势法（EP）在求电势时，先估计这一步内粒子运动对电场的影响。程序用每个单元的电子和离子数密度、粒子电荷和质量、时间步长，算出一个系数 :math:`\kappa`。净电荷密度 :math:`\rho` 决定方程右边的电荷项，:math:`\kappa` 决定相邻单元的电势怎样相互影响。

   .. rubric:: 和显式计算相比，结果有什么区别？

   以两端接地、净电荷分布固定的测试为例。当所有单元的 :math:`\kappa=1` 时，求解的就是普通泊松方程。把所有单元的 :math:`\kappa` 改为 4，电势和电场都会降到原来的四分之一。如果各处的系数不同，就需要重新求解整个方程。

   时间步长增大时，半隐式计算可以减弱电场的快速振荡，但算出的振荡频率也可能偏低。比如在 :doc:`冷等离子体振荡测试 </tests/001_poisson/D08_particle>` 中，时间步长从 35.44 ps 增至 708.84 ps，半隐式计算都能跑完，测得的频率却从理论值的 97.59% 降到了 25.12%。因此，选步长时还要看频率误差是否可以接受。

   .. rubric:: 程序求解的方程

   下式中，:math:`s` 代表电子或离子，:math:`n_s`、:math:`q_s` 和 :math:`m_s` 分别是数密度、单粒子电荷和质量。:math:`\omega_{ps}` 是该物种的等离子体角频率，:math:`\Delta t` 是时间步长，:math:`\epsilon_0` 是真空介电常数，:math:`\phi` 是待求的电势。这里的半隐式粒子测试取 :math:`C_{\mathrm{EP}}=4`。

   .. math::

      \begin{aligned}
      \omega_{ps}^2 &= \frac{n_s q_s^2}{\epsilon_0 m_s},\\
      \kappa &= 1 + \frac{C_{\mathrm{EP}}}{4}\,\Delta t^2
          \sum_{s=e,i}\omega_{ps}^2,\\
      -\nabla\!\cdot(\kappa\nabla\phi) &= \frac{\rho}{\epsilon_0}.
      \end{aligned}

   .. rubric:: 每个时间步怎么调用？

   1. 主程序先统计各格的电子数密度、离子数密度和净电荷密度。调用 :doc:`sub_D08_ep_kappa <D08_ep_3Draz_uniform/sub_D08_ep_kappa>` 计算各格的系数。
   2. 分区交界处的单元需要知道相邻分区的系数。各进程先交换边界上的数据，再一起调用 :doc:`sub_D08_ep_solve <D08_ep_3Draz_uniform/sub_D08_ep_solve>` 求电势。它会在需要时调用 :doc:`sub_D08_ep_assemble <D08_ep_3Draz_uniform/sub_D08_ep_assemble>` 建立方程，主程序无需重复调用。
   3. 求解收敛后，主程序由 :math:`\mathbf E=-\nabla\phi` 算出电场，把电场插值到粒子位置，再结合给定的静磁场推进粒子。磁场由外部指定，在整个测试中保持不变。

   如果只有净电荷密度变了，网格、系数和电极条件都没变，就可以沿用上一步的矩阵和求解器。只要有一个单元的系数发生变化，各进程就要一起更新矩阵和求解器。

   .. rubric:: 源码在哪里？

   - :doc:`D08_ep_3Draz_uniform/mod_D08_ep_3Draz_uniform` 负责计算系数和建立方程。
   - :doc:`D08_ep_3Draz_uniform/mod_D08_ep_fieldstep` 负责并行求电势和检查求解误差。

   .. rubric:: 测试与参考资料

   取接地端板、固定电荷，把全域系数从 1 改为 4，电势应降至四分之一。见 :doc:`/tests/001_poisson/D08_ep_3Draz_uniform` 和 `WarpX 有效势模型 <https://warpx.readthedocs.io/en/26.01/theory/models_algorithms/electrostatic_pic.html#effective-potential>`_。

.. container:: ap-lang ap-lang-en

   .. rubric:: Module Role

   On a uniform cylindrical mesh the electrostatic effective-potential (EP) model represents charge response over one field step by the dimensionless coefficient :math:`\kappa`. Deposit cell-centred species number densities :math:`n_s` and signed net charge density :math:`\rho`, then solve once for the potential.

   .. math::

      \begin{aligned}
      \omega_{ps}^2 &= \frac{n_s q_s^2}{\epsilon_0 m_s},\\
      \kappa &= 1 + \frac{C_{\mathrm{EP}}}{4}\,\Delta t^2
          \sum_{s=e,i}\omega_{ps}^2,\\
      -\nabla\!\cdot(\kappa\nabla\phi) &= \frac{\rho}{\epsilon_0}.
      \end{aligned}

   .. rubric:: File Roles

   - :doc:`D08_ep_3Draz_uniform/mod_D08_ep_3Draz_uniform` — Local response and assembly.
   - :doc:`D08_ep_3Draz_uniform/mod_D08_ep_fieldstep` — Collective solve and residual checks.

   .. rubric:: Recommended Call Order

   1. :doc:`sub_D08_ep_kappa <D08_ep_3Draz_uniform/sub_D08_ep_kappa>` computes each cell coefficient from the species charges, masses, densities and the time step.
   2. Fill the connected and periodic coefficient halos. :doc:`sub_D08_ep_assemble <D08_ep_3Draz_uniform/sub_D08_ep_assemble>` weights D03 face fluxes by the mean of adjacent cell coefficients. The source uses the cell volume :math:`r_i\Delta r\Delta\alpha\Delta z`.
   3. :doc:`sub_D08_ep_solve <D08_ep_3Draz_uniform/sub_D08_ep_solve>` assembles and solves with HYPRE. If only volume charge changes, the matrix can be reused. The caller gathers :math:`\mathbf E=-\nabla\phi` and uses it with the prescribed static magnetic field to advance particles.

   .. rubric:: Tests and References

   With grounded plates and a fixed charge, raising the uniform coefficient from 1 to 4 divides the potential by four. See the :doc:`D08 tests </tests/001_poisson/D08_ep_3Draz_uniform>` and the `WarpX effective-potential model <https://warpx.readthedocs.io/en/26.01/theory/models_algorithms/electrostatic_pic.html#effective-potential>`_.

.. 2026-12-06 23:20 +08:00 | Zhijun Zhou | edit

.. 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit
.. 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 13:23 +08:00 | Zhijun Zhou
.. 2026-12-17 14:43 +08:00 | Zhijun Zhou

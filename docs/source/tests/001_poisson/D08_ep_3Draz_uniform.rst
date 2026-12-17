D08 effective-potential tests
=============================

.. toctree::
   :hidden:

   D08_particle

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 求势与线性振荡

   在 ``tests/001_poisson/test08_ep_uniform`` 运行以下算例。均使用 :doc:`D08 静电有效势子程序 </rst_files/D_Poisson/D08_ep_3Draz_uniform>`。

   1. **同轴圆筒。** 半径 1 和 2 处分别给定 1 和 0 V，周向、轴向周期。电子和离子数密度相等，随半径增加使 :math:`\kappa=r`（按内半径归一化）。净电荷为零时解析电势为 :math:`2/r-1`。固定 8×4 个周向及轴向单元，径向取 32、64、128 格。双进程最大误差依次为 :math:`1.94\times10^{-5}`、:math:`5.28\times10^{-6}`、:math:`1.38\times10^{-6}` V；各级限值为 :math:`0.5(\Delta r)^2` V。两次加密观测阶为 1.8792、1.9396，门槛为 1.8。
   2. **固定电荷。** 在 4×8×16 网格上将轴端接地、径向绝缘、周向设为周期，用离散正弦源产生 :math:`\sin(\pi z/L)` V 的电势。固定电荷，将系数从 1 改为 4，峰值电势应降至四分之一。双进程最大误差分别为 :math:`8.02\times10^{-13}`、:math:`1.59\times10^{-13}` V，限值为 :math:`10^{-9}` V。
   3. **线性冷电子振荡。** 同一轴向网格，固定正背景。从静止状态给冷电子一个振幅为轴长 :math:`10^{-5}` 的正弦位移，由轴向电场推进此单一模式。设 :math:`C_{\rm EP}=4`、:math:`h=\omega_{pe}\Delta t`，系数为 :math:`1+h^2`。分别用 :math:`h=0.2,3` 运行 96 步，测得归一化角频率 0.982159、0.329477。与下式的相对偏差限值为 :math:`10^{-6}`，最大位移均为初始振幅的 1.00000 倍，限值为 1.000001 倍。

   .. math::

      \frac{\omega_{\rm EP}}{\omega_{pe}}=\frac{2}{h}
          \arcsin\!\left(\frac{h}{2\sqrt{1+h^2}}\right).

   4. **只改变电荷。** 在 16×16×32 网格上叠加电极势 :math:`1-3z` 和两个幅值随步数变化的正弦模。将系数从 :math:`2+0.25z` 改为 :math:`2+z` 时刷新边界缓存，之后对同一串电荷分别逐步重建和复用矩阵。双进程实测两条路径电势一致，复用解与离散精确解最大相差 :math:`6.94\times10^{-11}` V，两项限值均为 :math:`10^{-8}` V。

   5. **未收敛求解。** 在 32×16×16 网格的一块区域设定 :math:`\kappa=1000`，其余区域设为 1。将 PFMG 限为一次迭代，验证最终残差高于 :math:`10^{-8}` 时返回未收敛状态，并保留调用方原来的电势。随后检查矩阵复用和重新装配仍能成功求解。

   .. figure:: /images/tests/001_poisson/D08_ep_3Draz_uniform/annular_potential.png
      :align: center
      :width: 720px
      :alt: 同轴圆筒的径向电势与三档网格的最大误差

      左图为圆筒单元中心电势，右图虚线给出二阶收敛斜率。

   .. rubric:: 三维粒子回归与运行

   在 4×8×8 个单元内，每种粒子每格放 8 个，依次完成沉积、求势、取场和推进。小步长（:math:`\omega_p\Delta t\approx0.2`）下，显式与 EP 均须跑完 128 步且场模态至少两次变号。大步长（约 4）下，显式须在 24 步内超过初始电场 RMS 的 10 倍，EP 须在此门槛内跑完 48 步。1、2、4 进程均通过；小步长两组峰值约 1.10 倍，大步长显式和 EP 分别为 77.48 和 1.05 倍。每组沉积电荷相对误差限值为 :math:`5\times10^{-12}`。

   另见 :doc:`冷振荡和旋转氙 ECDI 粒子测试 <D08_particle>`。

   .. code-block:: bash

      bash run.sh
      bash run_hypre.sh > ep.log
      bash run_pic_smoke.sh
      python3 plot_annulus.py ep.log annular_potential.png

   ``run.sh`` 用 GNU Fortran 检查单元响应、真空极限、体电荷、连接面与电极项。另两个脚本使用 MPI Fortran、双精度 HYPRE，默认双进程，失败时返回非零状态。可用 ``HYPRE_INC`` 和 ``HYPRE_LIB`` 指定库位置。最后一行用 NumPy 和 Matplotlib 从日志重绘圆筒图。

.. container:: ap-lang ap-lang-en

   .. rubric:: Potential and linear oscillations

   Run these cases in ``tests/001_poisson/test08_ep_uniform`` with the :doc:`D08 effective-potential routines </rst_files/D_Poisson/D08_ep_3Draz_uniform>`.

   1. **Coaxial electrodes.** Set radii 1 and 2 to 1 and 0 V with periodic azimuthal and axial directions. Equal electron and ion densities increase radially to give :math:`\kappa=r` in units of the inner radius. Zero net charge gives the exact potential :math:`2/r-1`. Keep 8 angular and 4 axial cells and use 32, 64 and 128 radial cells. Two-rank maximum errors were :math:`1.94\times10^{-5}`, :math:`5.28\times10^{-6}` and :math:`1.38\times10^{-6}` V, each within :math:`0.5(\Delta r)^2` V. The orders were 1.8792 and 1.9396 against a minimum of 1.8.
   2. **Fixed volume charge.** Ground both axial ends, insulate the radial walls and use a periodic angle on a 4×8×16 mesh. Prescribe the discrete sine source giving :math:`\sin(\pi z/L)` V. Raising the coefficient from 1 to 4 at the same charge must divide the potential by four. Two-rank maximum errors were :math:`8.02\times10^{-13}` and :math:`1.59\times10^{-13}` V against a :math:`10^{-9}` V limit.
   3. **Linear cold-electron oscillation.** Displace cold electrons at rest along the axis of the same mesh by a sine wave of amplitude :math:`10^{-5}` times the axial length. A fixed positive background neutralizes the equilibrium. Advance this single displacement mode from its electric field. With :math:`C_{\rm EP}=4` and :math:`h=\omega_{pe}\Delta t`, the coefficient is :math:`1+h^2`. At :math:`h=0.2,3`, measured frequency ratios over 96 steps were 0.982159 and 0.329477. The relative error against the formula below must stay within :math:`10^{-6}`. Both peak displacement ratios were 1.00000, below the 1.000001 limit.

   .. math::

      \frac{\omega_{\rm EP}}{\omega_{pe}}=\frac{2}{h}
          \arcsin\!\left(\frac{h}{2\sqrt{1+h^2}}\right).

   4. **Charge-only updates.** Superpose electrode potential :math:`1-3z` and two sine modes of varying amplitude on a 16×16×32 mesh. Change the coefficient from :math:`2+0.25z` to :math:`2+z` and refresh the boundary cache. Apply the same subsequent charges with per-step rebuild and with matrix reuse. The two-rank paths gave identical potentials. The reuse solution differed from the discrete exact solution by at most :math:`6.94\times10^{-11}` V. Both limits are :math:`10^{-8}` V.

   5. **Nonconverged solve.** Set :math:`\kappa=1000` in one block of a 32×16×16 grid and 1 elsewhere. Cap PFMG at one iteration. A final residual above :math:`10^{-8}` must return nonconvergence and leave the caller's potential intact. Verify that matrix reuse and a later rebuild still work.

   .. figure:: /images/tests/001_poisson/D08_ep_3Draz_uniform/annular_potential.png
      :align: center
      :width: 720px
      :alt: Annular cell-centre potential and maximum error on three meshes

      The left panel shows the annular potential. The dashed line in the error plot gives a second-order slope.

   .. rubric:: Three-dimensional particle regression and execution

   Use 4×8×8 cells with eight macroparticles per cell per species. Each step deposits, solves, gathers and pushes particles. Both small-step runs (:math:`\omega_p\Delta t\approx0.2`) must complete 128 steps with at least two mode sign changes. At the large step (about 4), explicit must cross ten times the initial RMS field within 24 steps and EP must complete 48 steps below that limit. One, two and four ranks passed. Small-step peaks were about 1.10 times the initial field. The large-step peaks were 77.48 for explicit and 1.05 for EP. The relative deposited charge error limit is :math:`5\times10^{-12}` in each case.

   See the :doc:`cold oscillation and rotating xenon ECDI tests <D08_particle>`.

   .. code-block:: bash

      bash run.sh
      bash run_hypre.sh > ep.log
      bash run_pic_smoke.sh
      python3 plot_annulus.py ep.log annular_potential.png

   ``run.sh`` uses GNU Fortran to check the cell response, vacuum limit, volume charge, connected faces and electrode terms. The two MPI scripts use MPI Fortran and double-precision HYPRE, default to two ranks and return nonzero on failure. Set ``HYPRE_INC`` and ``HYPRE_LIB`` for a custom installation. The last command uses NumPy and Matplotlib to regenerate the annular figure from the log.

.. 2026-12-06 23:23 +08:00 | Zhijun Zhou | edit

.. 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit

.. 2026-12-06 23:52 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 00:14 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit
.. 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit

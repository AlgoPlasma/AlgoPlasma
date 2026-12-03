.. _manuscript-benchmarks-and-consistency-checks:

Model checks against PIC
========================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 模型与 PIC 对照检验

   本页给出 AB 和 TS 的剖面与三维 PIC 基准的比较，并列出模型自身的粒子数收支、高斯定律残差与分辨率检验。模型方程和基准算例见 `arXiv:2612.01003v1 <https://arxiv.org/abs/2612.01003v1>`__。

   .. rubric:: 从物理输入计算，再与 PIC 对照

   在下载包或仓库根目录运行以下命令。前向计算使用 Python 3.10 或以上、NumPy 和 SciPy 1.12 或以上。第一条使用光脉冲、氢气、壁面参数、出生速度分布和网格，得到 100 ns 的 64 个格心剖面。第二条才读取数值归档，逐格核对 AB、TS 的总离子密度和 H₂⁺ 漂移，然后用 PIC 作为独立参照评分。第三条只需 NumPy，可重算本页的表格和守恒残差。完整首周期接口见 :doc:`Python 脚本 <scripts>`。

   .. code-block:: console

      python examples/L01_euv_mask_plasma/paper_forward/run.py --output pulse.csv
      python examples/L01_euv_mask_plasma/paper_forward/score.py pulse.csv --verify-published
      python examples/L01_euv_mask_plasma/paper_checks.py

   .. rubric:: 剖面误差取决于观测窗口

   密度误差取各格点绝对差乘以该格与观测窗的重叠厚度，再除以同一窗口的 PIC 库存。0–3 mm 包含 22 个完整单元和一个部分单元。温度误差以 PIC 电子柱密度加权，单位为 eV；速度和温度比较要求有效粒子数至少为 10。表中每对数依次为 AB / TS，由存档的 AB 和 TS 剖面与一次 PIC 模拟在对应时刻的剖面计算得出。互动页即时评分使用 Python 移植版的重算曲线，特别是温度的能量求积可带来小幅差异。

   .. list-table::
      :header-rows: 1

      * - t (ns)
        - nᵢ, 0–3 mm (%)
        - nᵢ, 0–20 mm (%)
        - Tₑ, 0–20 mm (eV)
      * - 10
        - 4.7 / 3.8
        - 2.3 / 2.2
        - 4.11 / 0.68
      * - 100
        - 25.1 / 5.6
        - 9.9 / 6.7
        - 2.13 / 0.82
      * - 150
        - 16.1 / 6.3
        - 13.1 / 11.5
        - 0.44 / 0.05
      * - 500
        - 24.4 / 4.3
        - 34.4 / 29.2
        - 0.07 / 0.17
      * - 1 000
        - 42.8 / 4.0
        - 48.9 / 40.3
        - 0.08 / 0.13
      * - 5 000
        - 33.8 / 13.0
        - 75.8 / 72.1
        - 0.014 / 0.132
      * - 20 000
        - 15.1 / 39.6
        - 149.1 / 152.0
        - 0.003 / 0.068

   10 ns 时，前 1 mm 含有 72.18% 的电子柱密度。若按格厚加权，开光 10 ns 的电子温度误差改为 15.58 / 2.05 eV。先在每个三维 PIC 单元内扣除漂移，再作横向平均时，两种权重下的误差分别为 2.86 / 1.22 eV（电子柱密度）和 10.79 / 4.70 eV（格厚）。

   .. rubric:: 离子加速的对照

   在基准积分分辨率下，100 ns 时 TS 的总离子密度在 1.335183 mm 达到峰值 1.224844 × 10¹⁵ m⁻³，H₂⁺ 漂移为 +4.279 km/s。相邻的 PIC 峰值格心位于 1.476 mm，两格 PIC 离子密度仅差 0.72%。下表使用相同的加密出生、反应和速度积分，三次只改变离子所受的力。冻结场取每一段飞行的中点时刻，并保留空间梯度。

   .. list-table::
      :header-rows: 1

      * - 驱动场
        - 全柱密度误差 (%)
        - u(H₂⁺), 1.335 mm (km/s)
      * - 零场
        - 9.72
        - −0.003
      * - 分段中点冻结
        - 7.06
        - +4.00
      * - 随时间变化
        - 6.66
        - +4.34

   在前向命令中使用 ``--fine --mode off``、``--fine --mode frozen`` 或 ``--fine --mode pulse`` 可重算三组结果。另两组 ``matched``、``ballistic`` 用同一加密积分比较最初 0.2004 ns 的力场闭合。两组 100 ns 的全柱归一化密度差为 2.92 × 10⁻⁹，H₂⁺ 漂移最大差为 0.0021 m/s。这一终态灵敏度检验只约束离子的累计响应。

   .. rubric:: 到达掩模的单向数通量

   在中央约 4.167 × 20 mm² 的掩模面积上，PIC 用撞壁权重总和除以面积和计数时长。TS 在同一时间窗对正向入壁通量进行分段线性积分，所用时间从开光算起。下表的两个总通量以 10¹⁸ m⁻² s⁻¹ 为单位。首个区间的 H⁺、H₂⁺、H₃⁺ 有效撞壁计数分别为 7938、2301、168。

   .. list-table::
      :header-rows: 1

      * - t (ns)
        - PIC
        - TS
        - TS/PIC (H⁺ / H₂⁺ / H₃⁺)
      * - 100–150
        - 3.18
        - 6.00
        - 0.93 / 4.69 / 13.61
      * - 150–200
        - 8.89
        - 6.76
        - 1.15 / 0.56 / 0.92
      * - 200–250
        - 6.80
        - 5.74
        - 1.30 / 0.73 / 0.74
      * - 250–300
        - 5.09
        - 4.94
        - 1.37 / 0.87 / 0.87

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/mask-flux.svg
      :width: 610px
      :alt: 关光后的四个等时窗，各离子与总离子的 PIC 与 TS 入壁通量

   这些计数量描述金属表面收到的粒子。互动图中的 ``GHp``、``GH2``、``GH3`` 为气体内部沿 +z 的净数通量。100–150 ns 窗口跨越余辉场反馈的起点，H₂⁺ 回流是该窗口总负荷偏高的重要来源。

   .. rubric:: 开光末端的电荷与粒子数

   对同一个物理单元，比较驱动场两端面之差除以格厚和电荷源项。两项单位均为 V m⁻²。TS 在开光时用不同反鞘解计算离子驱动场和电子密度增量。1.624 mm 格内的离子、电子密度分别为 1.0660 和 0.8918 × 10¹⁵ m⁻³。该格驱动场梯度为零，电荷源项为 +3.152 × 10⁶ V m⁻²，因而法向高斯残差为负。此处属于 1.445 mm 驱动鞘缘以外，定量显示了两种闭合的局部不一致。

   .. math::

      R_G=\frac{E_{j+1/2}-E_{j-1/2}}{\Delta z_j}
             -\frac{e}{\epsilon_0}(\bar n_{i,j}-\bar n_{e,j}).

   粒子数收支使用终态存量减累计出生，再加上端面净穿越数、减掩模面的净穿越数。1.006、2.924 和 20.000 mm 三个物理格面的相对残差均小于 3 × 10⁻¹³。此检验针对开光的离子轨迹。

   .. rubric:: 关光后耦合场的反馈与分辨率

   从关光后 26.084 ns 开始，对 TS 存档计算中的 248 次场更新逐次检查，直到从开光计时的 20 µs。高斯残差按瞬时参考密度归一化，掩模电流残差按入壁离子通量归一化，两者最大绝对值分别为 1.30 × 10⁻⁹ 和 5.99 × 10⁻⁸。固定已收敛的离子历史，将电子目标步长减半、能量格由 192 增至 384、势表由 128 增至 256，得到下表。百分数是以格厚加权的绝对变化之和除以原剖面绝对值积分。这些量检验离散方程内部一致性与电子积分精度。

   .. list-table::
      :header-rows: 1

      * - t (ns)
        - 电子密度变化 (%)
        - 电子温度变化 (%)
      * - 150
        - 0.0218
        - 0.2654
      * - 300
        - 0.0080
        - 0.3478
      * - 1 000
        - 0.0098
        - 1.0735
      * - 20 000
        - 0.0438
        - 1.1166

   :doc:`基准数据 </tests/013_l01_euv/index>` · :doc:`三维 PIC 采样 <pic>` · :doc:`公式总览 <formulas>`

.. container:: ap-lang ap-lang-en

   Compare the AB and TS profiles with the three-dimensional PIC benchmark. Separate checks below quantify particle balance, Gauss-law residuals and sensitivity to numerical resolution. The model equations and benchmark setup are described in `arXiv:2612.01003v1 <https://arxiv.org/abs/2612.01003v1>`__.

   .. rubric:: Predict from physical inputs, then compare with PIC

   Run from the repository or extracted bundle root. The forward calculation requires Python 3.10 or later, NumPy and SciPy 1.12 or later. The first uses the pulse, gas and surface parameters, prescribed birth velocities and mesh to predict 64 cell-center samples at 100 ns. The second reads the numerical archive to compare AB and TS totals and H₂⁺ drift point by point, then scores the density against PIC. The last command needs only NumPy and recalculates the tables and balance residuals on this page. The full-period functions are described in the :doc:`Python guide <scripts>`.

   .. code-block:: console

      python examples/L01_euv_mask_plasma/paper_forward/run.py --output pulse.csv
      python examples/L01_euv_mask_plasma/paper_forward/score.py pulse.csv --verify-published
      python examples/L01_euv_mask_plasma/paper_checks.py

   .. rubric:: Profile errors depend on the observation window

   Multiply the cellwise absolute density differences by the thickness intersecting the observation window and divide their sum by the PIC inventory there. The 0–3 mm window contains 22 whole cells and part of the next. Temperature errors are mean absolute differences in eV, weighted by PIC electron column density. Velocity and temperature comparisons require at least ten effective particles. Each pair in the table is AB / TS, scored on one frame of one kinetic realization. These errors use the archived AB and TS profiles. The explorer scores freshly computed Python profiles, whose numerical energy quadrature can shift the temperature errors slightly.

   .. list-table::
      :header-rows: 1

      * - t (ns)
        - nᵢ, 0–3 mm (%)
        - nᵢ, 0–20 mm (%)
        - Tₑ, 0–20 mm (eV)
      * - 10
        - 4.7 / 3.8
        - 2.3 / 2.2
        - 4.11 / 0.68
      * - 100
        - 25.1 / 5.6
        - 9.9 / 6.7
        - 2.13 / 0.82
      * - 150
        - 16.1 / 6.3
        - 13.1 / 11.5
        - 0.44 / 0.05
      * - 500
        - 24.4 / 4.3
        - 34.4 / 29.2
        - 0.07 / 0.17
      * - 1 000
        - 42.8 / 4.0
        - 48.9 / 40.3
        - 0.08 / 0.13
      * - 5 000
        - 33.8 / 13.0
        - 75.8 / 72.1
        - 0.014 / 0.132
      * - 20 000
        - 15.1 / 39.6
        - 149.1 / 152.0
        - 0.003 / 0.068

   At 10 ns the first millimeter carries 72.18% of the electron column density. Using cell thickness alone gives temperature errors of 15.58 / 2.05 eV. Subtracting drift in each three-dimensional PIC cell before averaging across the aperture gives 2.86 / 1.22 eV with electron column density weights and 10.79 / 4.70 eV with thickness weights.

   .. rubric:: Ion acceleration controls

   At the benchmark integration resolution the 100 ns TS ion density peak lies at 1.335183 mm, with 1.224844 × 10¹⁵ positive ions m⁻³ and +4.279 km/s H₂⁺ drift there. The PIC peak is at the adjacent 1.476 mm center. The PIC ion densities in those two cells differ by 0.72%. The controls below use identical refined birth, reaction and velocity integrals. Only the ion force changes. The midpoint control fixes the field in time for each flight segment and retains its spatial gradient.

   .. list-table::
      :header-rows: 1

      * - Force history
        - Full-column error (%)
        - u(H₂⁺), 1.335 mm (km/s)
      * - Zero
        - 9.72
        - −0.003
      * - Segment midpoint
        - 7.06
        - +4.00
      * - Time dependent
        - 6.66
        - +4.34

   Use ``--fine --mode off``, ``--fine --mode frozen`` or ``--fine --mode pulse`` with the forward command. The ``matched`` and ``ballistic`` runs additionally resolve the first 0.2004 ns using the same refined quadrature. The choice of startup force changes the 100 ns normalized column density by 2.92 × 10⁻⁹ and the H₂⁺ drift by at most 0.0021 m/s. This endpoint sensitivity test probes the accumulated ion response.

   .. rubric:: One-way flux onto the mask

   Within the central aperture (about 4.167 × 20 mm²), PIC divides the incident particle weight by area and counting time. TS integrates its inward flux piecewise linearly across the same windows. Times are measured from pulse onset. Total fluxes below are in 10¹⁸ m⁻² s⁻¹. The first window contains effective hit counts of 7938, 2301 and 168 for H⁺, H₂⁺ and H₃⁺.

   .. list-table::
      :header-rows: 1

      * - t (ns)
        - PIC
        - TS
        - TS/PIC (H⁺ / H₂⁺ / H₃⁺)
      * - 100–150
        - 3.18
        - 6.00
        - 0.93 / 4.69 / 13.61
      * - 150–200
        - 8.89
        - 6.76
        - 1.15 / 0.56 / 0.92
      * - 200–250
        - 6.80
        - 5.74
        - 1.30 / 0.73 / 0.74
      * - 250–300
        - 5.09
        - 4.94
        - 1.37 / 0.87 / 0.87

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/mask-flux.svg
      :width: 610px
      :alt: Species-resolved and total PIC and TS incident flux in four afterglow windows

   These fluxes measure incident particles at the metal. The explorer's ``GHp``, ``GH2`` and ``GH3`` are signed +z number fluxes inside the gas. The 100–150 ns window straddles the start of afterglow field feedback. H₂⁺ return contributes substantially to the excess total load in that window.

   .. rubric:: Charge and particle number at the end of illumination

   On each physical cell, compare the driving-field difference across its faces divided by cell thickness with its charge source. Both terms have units V m⁻². TS uses different illuminated sheath branches to drive ions and to estimate the electron density excess. At 1.624 mm the physical-cell ion and electron densities are 1.0660 and 0.8918 × 10¹⁵ m⁻³. Outside the 1.445 mm driving-sheath edge the field gradient has vanished. A charge source of +3.152 × 10⁶ V m⁻² in this cell gives a negative normal Gauss residual, quantifying a local incompatibility between the two closures.

   .. math::

      R_G=\frac{E_{j+1/2}-E_{j-1/2}}{\Delta z_j}
             -\frac{e}{\epsilon_0}(\bar n_{i,j}-\bar n_{e,j}).

   Independently, take surviving ion inventory minus cumulative births plus signed crossings at the upper face minus crossings at the mask. The absolute residual divided by births is below 3 × 10⁻¹³ at the 1.006, 2.924 and 20.000 mm faces. This budget tests the illuminated ion trajectories.

   .. rubric:: Afterglow feedback and resolution

   The archived TS solution contains 248 field updates from 26.084 ns after switch-off through 20 µs after turn-on. The largest absolute Gauss residual normalized to instantaneous reference density is 1.30 × 10⁻⁹. The largest mask-current residual normalized to incident ion flux is 5.99 × 10⁻⁸. At fixed converged ion history, halve the target electron time step and increase the energy and potential tables from 192 and 128 to 384 and 256. The entries below give absolute changes integrated with cell thickness, normalized to the corresponding baseline profile integral. These values test discrete equation balance and electron integration accuracy.

   .. list-table::
      :header-rows: 1

      * - t (ns)
        - Electron density change (%)
        - Electron temperature change (%)
      * - 150
        - 0.0218
        - 0.2654
      * - 300
        - 0.0080
        - 0.3478
      * - 1 000
        - 0.0098
        - 1.0735
      * - 20 000
        - 0.0438
        - 1.1166

   :doc:`Benchmark files </tests/013_l01_euv/index>` · :doc:`3D PIC sampling <pic>` · :doc:`Formula atlas <formulas>`

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:33 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:37 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

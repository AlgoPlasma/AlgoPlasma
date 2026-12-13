.. _l01-first-pulse-reference-data:

013_First-pulse reference data
==============================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   这些参考数据用于核验 Zhao 和 Liu 的 `arXiv:2612.01003v1 <https://arxiv.org/abs/2612.01003v1>`__ 中的首周期结果。

   论文的三维 PIC 基准来自基于 AlgoPlasma 搭建的模拟，取 five-cycle-main 算例的首个周期。模型回归以相同时间、高度和原始单位对齐 AB 和 TS 的存档剖面。将密度从归档单位换成 m⁻³ 时乘以 10¹⁵；分子离子速度从 km/s 换为 m/s 时乘以 1000。列库存用非均匀单元宽度积分。势差采用 9.842 mm 参考位置。

   **从输入复算到的精度。** 在 100 ns 的 64 个格心逐点比较，对 AB、TS 各自的电子密度和总离子密度，最大绝对差除以对应归档剖面的峰值均小于 6 × 10⁻⁷。对归档中 150 ns 至 20 µs 的全部剖面，TS 电子密度、总离子密度和电子温度的相对 L1 差分别为 0.039%、0.033%、0.31%。此处相对 L1 差取所有有效格心及时刻的绝对差之和除以参考绝对值之和。紧邻关光的 40 个额外温度剖面对热矩求积更敏感，其相对 L1 差为 1.68%，最大局部绝对差为 0.272 eV。

   **与三维 PIC 的比较。** 100 ns 时，TS 和 PIC 的正离子峰位于相邻格心（1.335 与 1.476 mm），两格的 PIC 密度仅相差 0.72%。此时 1.335 mm 相对于 9.842 mm 的理论离子驱动势差约为 +0.00012 V，而 PIC 为 −1.00 V。300 ns 时，1.335 mm 相对于 9.842 mm 的势差，脚本给出 −1.972 V，原 TS 约 −1.98 V，PIC 为 −1.949 V。到 20 µs，对中央柱的总正离子密度沿 0–20 mm 积分，AB、TS、PIC 分别为 3.08、3.14、1.24 × 10¹² m⁻²。开放比较段和 PIC 接地上壁、有限光斑内的横向损失、余辉输运近似，都会影响晚期库存。取公开展示的参考高度 9.842 mm 作插值，它与最近 PIC 格心相距约 0.37 µm。

   :doc:`模型与 PIC 对照检验 </rst_files/L_Physics_Models/L01_EUV_mask_plasma_1Dz/diagnostics>`

   :download:`benchmarks.npz </../../tests/013_l01_euv/reference/benchmarks.npz>` · :download:`additional-moments.npz </../../tests/013_l01_euv/reference/additional-moments.npz>` · :download:`pic-slices.npz </../../tests/013_l01_euv/reference/pic-slices.npz>` · :doc:`PIC 设置 </rst_files/L_Physics_Models/L01_EUV_mask_plasma_1Dz/pic>` · :doc:`Python 模型 </rst_files/L_Physics_Models/L01_EUV_mask_plasma_1Dz/scripts>`

.. container:: ap-lang ap-lang-en

   These reference data support the first-period results in Zhao and Liu, `arXiv:2612.01003v1 <https://arxiv.org/abs/2612.01003v1>`__.

   The reference comes from the first period of five-cycle-main, a three-dimensional PIC simulation built on AlgoPlasma. Compare the AB and TS reference profiles at the same coordinates and times, using consistent units. Multiply archived density by 10¹⁵ for m⁻³ and molecular-ion velocity by 1000 for m/s. Integrate column inventory with the nonuniform cell widths. Use a common potential reference at 9.842 mm.

   **Recalculation from physical inputs.** At 100 ns, comparing all 64 cell centers for each of AB and TS gives a maximum absolute error below 6 × 10⁻⁷ of the corresponding archived peak for both electron and total ion density. For the archived 150 ns–20 µs profiles, relative L1 differences for TS electron density, total ion density and electron temperature are 0.039%, 0.033% and 0.31%. The metric sums absolute errors over valid cells and times and divides by the sum of reference magnitudes. A separate set of 40 profiles immediately after switch-off is more sensitive to thermal quadrature. The relative L1 temperature difference there is 1.68% and the largest local difference is 0.272 eV.

   **Comparison with three-dimensional PIC.** At 100 ns the TS and PIC positive-ion density peaks occupy adjacent cell centers at 1.335 and 1.476 mm. Their PIC densities differ by only 0.72%. At this time the model ion-driving potential difference between 1.335 and 9.842 mm is about +0.00012 V, compared with −1.00 V in PIC. At 300 ns the potential at 1.335 mm relative to 9.842 mm is −1.972 V from the solver, about −1.98 V in the archived TS calculation and −1.949 V in PIC. Integrating the total positive-ion density over the central 0–20 mm column at 20 µs gives 3.08, 3.14 and 1.24 × 10¹² m⁻² for AB, TS and PIC. The open theoretical comparison region and the grounded upper PIC wall, transverse losses and approximate afterglow transport all affect late inventories. The common interpolated reference of 9.842 mm lies about 0.37 µm from the nearest PIC center.

   :doc:`Model checks against PIC </rst_files/L_Physics_Models/L01_EUV_mask_plasma_1Dz/diagnostics>`

   :download:`benchmarks.npz </../../tests/013_l01_euv/reference/benchmarks.npz>` · :download:`additional-moments.npz </../../tests/013_l01_euv/reference/additional-moments.npz>` · :download:`pic-slices.npz </../../tests/013_l01_euv/reference/pic-slices.npz>` · :doc:`PIC setup </rst_files/L_Physics_Models/L01_EUV_mask_plasma_1Dz/pic>` · :doc:`Python model </rst_files/L_Physics_Models/L01_EUV_mask_plasma_1Dz/scripts>`

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:39 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:47 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:54 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:37 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

.. 2026-12-07 17:38 +08:00 | Zhongping Zhao | edit (Codex-assisted)

.. 2026-12-07 18:16 +08:00 | Zhongping Zhao | edit (Codex-assisted)

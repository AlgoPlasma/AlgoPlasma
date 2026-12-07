L01_EUV-induced hydrogen plasma near a mask
===========================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: EUV 脉冲下掩模附近的氢等离子体

   本页是 Yinjian Zhao 和 Zhe Liu 的 EUV 掩模等离子体论文补充材料。计算、公式编号与 PIC 对照对应 `arXiv:2612.01003v1 <https://arxiv.org/abs/2612.01003v1>`__ （2026 年 12 月 1 日）。

   .. rubric:: 九讲学习路线

   * **初态与出生** · :doc:`从第一课开始 · 掩模、气体与第一批电子 <L01_EUV_mask_plasma_1Dz/lesson-01-initial-scene>` · :doc:`第二课 · 从脉冲能量到粒子源 <L01_EUV_mask_plasma_1Dz/lesson-02-photon-sources>`

   * **开光期的输运与鞘层** · :doc:`第三讲 · 刚开光的电子自由飞行 <L01_EUV_mask_plasma_1Dz/lesson-03-electron-free-flight>` · :doc:`第四讲 · 开光期间三种离子的积累 <L01_EUV_mask_plasma_1Dz/lesson-04-ion-birth-and-conversion>` · :doc:`第五讲 · 电子折返与反鞘的形成 <L01_EUV_mask_plasma_1Dz/lesson-05-electron-return-and-inverse-sheath>` · :doc:`第六讲 · 关光前的完整剖面 <L01_EUV_mask_plasma_1Dz/lesson-06-pulse-end-profiles>`

   * **关光与余辉** · :doc:`第七讲 · 关光与电荷反转 <L01_EUV_mask_plasma_1Dz/lesson-07-switch-off-and-reversal>` · :doc:`第八讲 · AB 余辉扩散解 <L01_EUV_mask_plasma_1Dz/lesson-08-analytical-afterglow>` · :doc:`第九讲 · TS 负鞘反馈 <L01_EUV_mask_plasma_1Dz/lesson-09-coupled-negative-sheath>`

   在 100 ns 关光前，TS 半解析模型与三维 PIC 均给出近壁正离子密度峰，峰附近的 H₂⁺ 向远离掩模的方向流动。TS 中靠近掩模的离子受到较强的向外加速，逐渐追上前方的离子。对 0–3 mm 内的总离子密度剖面，AB 解析基准和 TS 相对 PIC 的积分绝对误差分别为 25.1% 和 5.6%。可切换到近壁视图查看两条曲线，也可固定高度追踪关光后的演化。

   **L01 补充材料贡献者** · 赵隐剑（Yinjian Zhao）

   :doc:`公式总览 <L01_EUV_mask_plasma_1Dz/formulas>` · :doc:`推导专题 <L01_EUV_mask_plasma_1Dz/topics>` · :doc:`模型与 PIC 对照检验 <L01_EUV_mask_plasma_1Dz/diagnostics>` · :doc:`三维 PIC 算例 <L01_EUV_mask_plasma_1Dz/pic>` · :doc:`Python 脚本与算例 <L01_EUV_mask_plasma_1Dz/scripts>`

.. container:: ap-lang ap-lang-en

   Supplement to Yinjian Zhao and Zhe Liu, *An analytical fluid model and a semi-analytical extension for EUV-induced hydrogen plasma near a photoemitting mask*, `arXiv:2612.01003v1 <https://arxiv.org/abs/2612.01003v1>`__ (1 December 2026).

   .. rubric:: Nine-lesson course

   * **Initial state and sources** · :doc:`Start with Lesson 1 · The mask and the first electrons <L01_EUV_mask_plasma_1Dz/lesson-01-initial-scene>` · :doc:`Lesson 2 · From pulse energy to particle sources <L01_EUV_mask_plasma_1Dz/lesson-02-photon-sources>`

   * **Transport and sheath formation** · :doc:`Lesson 3 · Electron free flight <L01_EUV_mask_plasma_1Dz/lesson-03-electron-free-flight>` · :doc:`Lesson 4 · Ion birth and conversion <L01_EUV_mask_plasma_1Dz/lesson-04-ion-birth-and-conversion>` · :doc:`Lesson 5 · Electron return and the inverse sheath <L01_EUV_mask_plasma_1Dz/lesson-05-electron-return-and-inverse-sheath>` · :doc:`Lesson 6 · Profiles at switch-off <L01_EUV_mask_plasma_1Dz/lesson-06-pulse-end-profiles>`

   * **Switch-off and afterglow** · :doc:`Lesson 7 · Switch-off and charge reversal <L01_EUV_mask_plasma_1Dz/lesson-07-switch-off-and-reversal>` · :doc:`Lesson 8 · The AB afterglow <L01_EUV_mask_plasma_1Dz/lesson-08-analytical-afterglow>` · :doc:`Lesson 9 · TS negative-sheath feedback <L01_EUV_mask_plasma_1Dz/lesson-09-coupled-negative-sheath>`

   At the 100 ns illuminated endpoint, the semi-analytical extension (TS) and the three-dimensional PIC simulation both show a near-mask positive-ion density peak where H₂⁺ flows outward. In TS, ions nearer the mask feel a stronger outward force and gain on ions ahead. Over 0–3 mm, the integrated absolute total-ion density error relative to PIC is 25.1% for the analytical baseline (AB) and 5.6% for TS. Select the near-mask view to inspect the profiles or fix a height to follow the afterglow.

   **L01 supplement contributor** · Yinjian Zhao

   :doc:`Formula atlas <L01_EUV_mask_plasma_1Dz/formulas>` · :doc:`Derivation topics <L01_EUV_mask_plasma_1Dz/topics>` · :doc:`Model checks against PIC <L01_EUV_mask_plasma_1Dz/diagnostics>` · :doc:`3D PIC reference <L01_EUV_mask_plasma_1Dz/pic>` · :doc:`Python and examples <L01_EUV_mask_plasma_1Dz/scripts>`

.. raw:: html

   <link rel="stylesheet" href="../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" aria-label="EUV plasma profile explorer"></div>
   <script defer src="../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. toctree::
   :hidden:
   :maxdepth: 1

   L01_EUV_mask_plasma_1Dz/lesson-01-initial-scene
   L01_EUV_mask_plasma_1Dz/lesson-02-photon-sources
   L01_EUV_mask_plasma_1Dz/lesson-03-electron-free-flight
   L01_EUV_mask_plasma_1Dz/lesson-04-ion-birth-and-conversion
   L01_EUV_mask_plasma_1Dz/lesson-05-electron-return-and-inverse-sheath
   L01_EUV_mask_plasma_1Dz/lesson-06-pulse-end-profiles
   L01_EUV_mask_plasma_1Dz/lesson-07-switch-off-and-reversal
   L01_EUV_mask_plasma_1Dz/lesson-08-analytical-afterglow
   L01_EUV_mask_plasma_1Dz/lesson-09-coupled-negative-sheath
   Formula atlas <L01_EUV_mask_plasma_1Dz/formulas>
   L01_EUV_mask_plasma_1Dz/topics
   L01_EUV_mask_plasma_1Dz/pic
   L01_EUV_mask_plasma_1Dz/diagnostics
   L01_EUV_mask_plasma_1Dz/scripts

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:39 +0800
.. 2026-12-01 11:26 +0800 | 赵隐剑 / Yinjian Zhao (Codex-assisted)
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 08:33 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 08:42 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 09:15 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 09:44 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 10:13 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 09:00 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:37 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:41 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

.. 2026-12-07 17:34 +08:00 | Zhongping Zhao | edit (Codex-assisted)

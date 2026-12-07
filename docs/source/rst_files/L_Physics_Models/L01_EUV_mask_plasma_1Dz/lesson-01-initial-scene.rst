Lesson 1 · The mask and the first electrons
==============================================================

.. container:: l01-lesson

   .. raw:: html

      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/lesson.css?v=223edd3ca2">
      <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 第一课 · 同一束光，电子从哪里进入气体？

      一个 EUV 光子在氢气中电离一个分子，另一个光子在掩模表面打出一个电子。两次事件都让气体中多了电子。在电子连续性方程里，这两笔该记在哪里？先沿掩模法向把它们发生的位置找出来。

   .. container:: ap-lang ap-lang-en

      One EUV photon ionizes a hydrogen molecule in the gas. Another photon ejects an electron from the mask. Both events add electrons to the gas. Where does each enter the electron continuity equation? Follow a column normal to the mask to locate the two events.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 沿掩模法向取一根柱

      把掩模表面定在 :math:`z=0`，朝气体为 :math:`+z`。在三维 PIC 算例中，波长 13.5 nm、能量 1 mJ 的矩形光脉冲从 :math:`z=20` mm 沿 :math:`-z` 照向掩模，持续 100 ns。经掩模反射的光向 :math:`+z` 传播，表面发出的电子也有正的初始法向速度。

   .. container:: ap-lang ap-lang-en

      .. rubric:: Follow the mask normal

      Place the mask at :math:`z=0` and point :math:`+z` into the gas. In the three-dimensional PIC benchmark, a rectangular 13.5 nm, 1 mJ light pulse enters at :math:`z=20` mm, travels toward the mask along :math:`-z`, and lasts 100 ns. Reflected light travels along :math:`+z`. Electrons leaving the mask also start with a positive normal velocity.

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/geometry.svg
      :alt: EUV travels toward the mask. The 20 mm grounded PIC wall is an interior plane of the one-dimensional theory, whose optical source extends to 40 mm.
      :class: l01-scene-figure

   .. container:: ap-lang ap-lang-zh

      **图 1.** 读上排时，20 mm 处是接地实体壁，到壁的离子在那里中和。读下排时，同一高度只是比较剖面的上缘，粒子可穿过它；40 mm 标出理论中气体光电离源的上缘。图中的 :math:`z_r=9.842` mm 是报告电势差 :math:`\phi(z,t)-\phi(z_r,t)` 时选用的气体参考格心。

   .. container:: ap-lang ap-lang-en

      **Figure 1.** In PIC the grounded wall at 20 mm neutralizes arriving ions. In the theory a particle can cross that plane, and the gas photoionization source extends to 40 mm. The gas-cell center at :math:`z_r=9.842` mm sets the reference for the reported potential difference :math:`\phi(z,t)-\phi(z_r,t)`.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 写下开光前一刻的初值

      记 :math:`t=0` 为开光，:math:`0^-` 为开光前一刻。此时柱内只有均匀的中性分子氢。气压 :math:`p_g=5` Pa，气温 :math:`T_g=300` K，:math:`k_B` 是玻尔兹曼常数。分子背景密度 :math:`n_g` 和带电物种密度 :math:`n_s` 的初值为

   .. container:: ap-lang ap-lang-en

      .. rubric:: Set the initial state

      Light turns on at :math:`t=0`. At :math:`0^-` the column contains uniform neutral molecular hydrogen at pressure :math:`p_g=5` Pa and temperature :math:`T_g=300` K. With :math:`k_B` the Boltzmann constant, the neutral density :math:`n_g` and initial charged-species densities :math:`n_s` are

   .. math::

      \begin{aligned}
        n_g &= \frac{p_g}{k_B T_g}=1.207\times10^{21}\ \mathrm{m^{-3}},\\
        n_s(z,0^-) &= 0,\qquad s\in\{e,\mathrm H^+,\mathrm H_2^+,\mathrm H_3^+\}.
      \end{aligned}\tag{L1.1}

   .. container:: ap-lang ap-lang-zh

      掩模是初始净电荷为零的浮置导体。发射电子或收集带电粒子都能改变它的净电荷，因而壁面电位需要随时间求解。

   .. container:: ap-lang ap-lang-en

      The mask is an initially uncharged floating conductor. Emission and collection can change its net charge, so its voltage evolves with time.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 开光后，把两种电子填在不同位置

      直接采用论文 :ref:`式（17）首行 <l01-eq-momentstart>`。对物种 :math:`s`，:math:`n_s` 为数密度（m⁻³），:math:`\Gamma_s` 为沿 :math:`+z` 计正的法向数通量（m⁻² s⁻¹）。:math:`S_s` 是气体内部该物种的净产生率（m⁻³ s⁻¹），即论文中的 :math:`\langle 1\rangle_{\mathcal C_s}`。

   .. container:: ap-lang ap-lang-en

      .. rubric:: Place the two electron sources

      Use the first line of :ref:`manuscript Eq. (17) <l01-eq-momentstart>`. For species :math:`s`, :math:`n_s` is number density (m⁻³), :math:`\Gamma_s` is normal number flux (m⁻² s⁻¹), positive along :math:`+z`, and :math:`S_s` is net volume production (m⁻³ s⁻¹), written :math:`\langle 1\rangle_{\mathcal C_s}` in the manuscript.

   .. math::

      \partial_t n_s(z,t)+\partial_z\Gamma_s(z,t)=S_s(z,t).
      \tag{L1.2}

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/slab.svg
      :alt: A gas layer with fluxes at its two faces and reactions in its interior. The positive direction for both fluxes is away from the mask.
      :class: l01-scene-figure

   .. container:: ap-lang ap-lang-zh

      **图 2.** 两个面使用同一个正方向。左面的正通量给这层气体送入粒子，右面的正通量把粒子带走。这是一维描述；三维 PIC 中有限宽的采样柱还有侧面，粒子也可能从侧面进出。

      **在气体内部。** 例如 :math:`\mathrm H_2+h\nu\rightarrow\mathrm H_2^++e^-`，其中 :math:`h\nu` 表示入射光子。若这一通道每单位体积每秒发生 :math:`R_2` 次，就分别给 :math:`S_e` 和 :math:`S_{\mathrm H_2^+}` 加上 :math:`R_2`。以后若发生 :math:`\mathrm H_2^++\mathrm H_2\rightarrow\mathrm H_3^++\mathrm H`，同一次转化给两种分子离子的体源一减一加。

      **在掩模表面。** 光电子从金属穿过 :math:`z=0` 进入气体，为电子通量贡献一个正的出射项。在紧贴金属的气体一侧 :math:`(0^+)`，电子的净边界数通量可写为

   .. container:: ap-lang ap-lang-en

      **Figure 2.** Both faces use the same positive direction. Positive flux at the left face brings particles into the layer, while positive flux at the right carries them out. A finite-width sampling column in three-dimensional PIC can also exchange particles across its sides.

      **Inside the gas.** Take :math:`\mathrm H_2+h\nu\rightarrow\mathrm H_2^++e^-`, where :math:`h\nu` represents the incident photon. If this channel fires :math:`R_2` times per unit volume per second, it adds :math:`R_2` to both :math:`S_e` and :math:`S_{\mathrm H_2^+}`. A subsequent conversion :math:`\mathrm H_2^++\mathrm H_2\rightarrow\mathrm H_3^++\mathrm H` removes one molecular ion from the first species and adds one to the second.

      **At the mask.** A photoelectron crosses from the metal into the gas and contributes a positive outgoing number flux. At :math:`0^+`, just outside the mask, the net electron boundary flux is

   .. math::

      \Gamma_e(0^+,t)=\Gamma_{\mathrm{ph}}(t)
              +\Gamma_{\mathrm{imp,out}}(t)-G_{\mathrm{in}}(t).
      \tag{L1.3}

   .. container:: ap-lang ap-lang-zh

      右侧三项都是非负的单向数通量，依次表示直接光发射、撞击引起的反射或二次电子发射、电子从气体入壁。基准算例取直接光发射产额 0.02，即平均每 100 个入射到受照金属的光子放出 2 个电子。这些电子已在边界处计入；再加到第一层气体的 :math:`S_e` 中就会重复计数。

   .. container:: ap-lang ap-lang-en

      All three terms on the right are nonnegative one-way number fluxes. They count direct photoemission, outgoing reflected or secondary electrons due to impact, and electrons arriving from the gas, respectively. The benchmark uses a direct yield of 0.02, or two emitted electrons on average per 100 photons incident on illuminated metal. Adding those electrons to :math:`S_e` in the first gas layer as well would count each twice.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 用两个事件核对电荷去了哪里

      设刚开光时，柱内恰发生一次上述单电离，掩模又恰好发出一个光电子。在有粒子返回掩模或穿过柱的其余边界之前，气体中增加了 **2 个电子和 1 个正离子**。气体的电荷改变 :math:`-e`，金属的电荷改变 :math:`+e`，其中 :math:`e` 是元电荷。气相单电离在原地留下一对异号电荷；壁面发射把负电荷从金属搬进气体。随后，电子与离子的运动又会让电荷在空间分开。这就是求 :math:`n_e(z,t)` 时还要跟踪离子与电场的原因。

      :doc:`查看三维 PIC 算例的几何与表面设置 <pic>` · :doc:`继续学习第二课 · 从脉冲能量到粒子源 <lesson-02-photon-sources>`

   .. container:: ap-lang ap-lang-en

      .. rubric:: Follow the charge through two events

      Suppose one molecule undergoes the single ionization above and the mask emits one photoelectron. Before any particle returns to the mask or crosses another face of the column, the gas has gained **two electrons and one positive ion**. Its charge changes by :math:`-e` and the metal charge by :math:`+e`, where :math:`e` is the elementary charge. Gas ionization creates a neutral pair at the same point. Surface emission transfers negative charge from the metal into the gas. Subsequent electron and ion motion can separate charges in space. This is why predicting :math:`n_e(z,t)` also requires following the ions and the electric field.

      :doc:`Geometry and surface settings of the three-dimensional PIC benchmark <pic>` · :doc:`Continue to Lesson 2 · From pulse energy to particle sources <lesson-02-photon-sources>`

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 08:33 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 08:42 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 08:51 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 08:35 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

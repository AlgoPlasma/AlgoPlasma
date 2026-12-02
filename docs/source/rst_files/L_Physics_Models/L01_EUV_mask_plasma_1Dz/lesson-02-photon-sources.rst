Lesson 2 · From pulse energy to gas and surface sources
=======================================================

.. container:: l01-lesson

   .. raw:: html

      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/lesson.css">
      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/source-demo.css">
      <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 第二课 · 一个光脉冲能产生多少粒子？

      :doc:`第一课 <lesson-01-initial-scene>` 把电子的来源放在了两个位置：氢气中的体源和掩模上的出射通量。现在给定一个 1 mJ 的矩形脉冲，算出这两项。下面取论文基准的 5 Pa 氢气、300 K、100 ns 脉宽；AB 与 TS 共用这组光源。

   .. container:: ap-lang ap-lang-en

      :doc:`Lesson 1 <lesson-01-initial-scene>` placed electron production in the gas and at the mask. Given a 1 mJ rectangular pulse, how many electrons are born at each location? Use the paper benchmark throughout: hydrogen at 5 Pa and 300 K, with a 100 ns pulse. AB and TS share these optical inputs.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 1　把整束光的能量换成光子数

      单个光子的能量由波长 :math:`\lambda_\gamma=13.5\,\mathrm{nm}` 决定。用普朗克常数 :math:`h` 和光速 :math:`c` 算出它，再用输入单脉冲能量 :math:`U_\gamma=10^{-3}\,\mathrm J` 相除。得到的 :math:`N_\gamma` 是入口处整束光、整个脉冲的光子数。

   .. container:: ap-lang ap-lang-en

      .. rubric:: 1　Count photons in the incident pulse

      The wavelength :math:`\lambda_\gamma=13.5\,\mathrm{nm}` fixes the photon energy through Planck’s constant :math:`h` and the speed of light :math:`c`. Divide the input pulse energy :math:`U_\gamma=10^{-3}\,\mathrm J` by that energy to obtain :math:`N_\gamma`, the photon count across the **entire beam and pulse** at entry.

   .. math::

      \begin{aligned}
      E_\gamma &= hc/\lambda_\gamma
                =1.4714\times10^{-17}\,\mathrm J=91.84\,\mathrm{eV},\\
      N_\gamma &= U_\gamma/E_\gamma=6.796\times10^{13}.
      \end{aligned}\tag{L2.1}

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 2　取出落在中央条带上的那部分光

      论文沿掩模法向求剖面，需要中央条带的平均照明强度。令光斑短轴中心为 :math:`x=0`。短轴光强按 :math:`\exp(-x^2/b^2)` 分布，半高全宽为 10 mm，因此 :math:`b=(10\,\mathrm{mm})/(2\sqrt{\ln 2})`。图中阴影占整条曲线下方面积的比例，就是落入中央条带的光子份额 :math:`\eta_W`。

   .. container:: ap-lang ap-lang-en

      .. rubric:: 2　Select the central share of the beam

      The mask-normal profile uses the illumination averaged across a central strip. Set :math:`x=0` at the beam center. Along the short axis the intensity varies as :math:`\exp(-x^2/b^2)`. A full width at half maximum of 10 mm gives :math:`b=(10\,\mathrm{mm})/(2\sqrt{\ln 2})`. The shaded fraction of the area beneath the curve is the photon fraction :math:`\eta_W` entering the strip.

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/footprint.svg
      :alt: A Gaussian beam on the 20 mm short axis. Its shaded central 4.167 mm strip supplies the photon count for the strip-averaged flux.
      :width: 29.5em
      :align: center

   .. container:: ap-lang ap-lang-zh

      **图 1.** 式（L2.2）的分子在条带宽度 :math:`W=4.167` mm 内积分，分母在照明计算所用的整个短轴宽度 :math:`L_x=20` mm 内积分。长轴方向均匀受照，长度为 :math:`L_y=110` mm，故条带接收入射光的面积为 :math:`W L_y`。三维 PIC 中提取粒子剖面的局部观察窗另有尺寸。

   .. container:: ap-lang ap-lang-en

      **Figure 1.** Integrate the central width :math:`W=4.167` mm in the numerator and the full short-axis width :math:`L_x=20` mm in the denominator. Illumination is uniform along the long axis over :math:`L_y=110` mm, so the optical strip covers :math:`W L_y`. The local diagnostic window used to extract particle profiles in PIC has its own dimensions.

   .. math::

      \eta_W=
      \frac{\displaystyle\int_{-W/2}^{W/2} e^{-x^2/b^2}\,dx}
           {\displaystyle\int_{-L_x/2}^{L_x/2}e^{-x^2/b^2}\,dx}
      =0.3834.\tag{L2.2}

   .. container:: ap-lang ap-lang-zh

      这给出约 :math:`2.606\times10^{13}` 个条带入口光子。沿光路还有两步：在均匀氢气中走过 :math:`L=20` mm 到掩模，每个光子的透过概率是 :math:`e^{-\kappa L}`；再除以条带面积和脉宽 :math:`t_L=100` ns，便得到开光时掩模处的入射光子数通量 :math:`F_w`。这里 :math:`\kappa=n_g\sigma_{\rm abs}`，中性氢分子密度 :math:`n_g=1.207\times10^{21}\,\mathrm{m^{-3}}`，总吸收截面 :math:`\sigma_{\rm abs}=6.178\times10^{-24}\,\mathrm{m^2}`。

   .. container:: ap-lang ap-lang-en

      About :math:`2.606\times10^{13}` photons enter the strip. Over the :math:`L=20` mm path to the mask the transmission probability is :math:`e^{-\kappa L}`. Divide the transmitted count by the strip area and pulse duration :math:`t_L=100` ns to obtain the **incident photon number flux at the mask**, :math:`F_w`, while the light is on. The absorption coefficient is :math:`\kappa=n_g\sigma_{\rm abs}`, with neutral molecular density :math:`n_g=1.207\times10^{21}\,\mathrm{m^{-3}}` and total absorption cross section :math:`\sigma_{\rm abs}=6.178\times10^{-24}\,\mathrm{m^2}`.

   .. math::

      F_w=\frac{N_\gamma\eta_W e^{-\kappa L}}{t_L W L_y}
         =5.684\times10^{23}\ \mathrm{m^{-2}\,s^{-1}}.\tag{L2.3}

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 3　一个光子被气体吸收后，能产生几个电子？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 3　Count gas-phase reactions

   .. container:: ap-lang ap-lang-zh

      入射光从正 :math:`z` 向掩模传播。以已经到达壁面的 :math:`F_w` 为基准，在高度 :math:`z` 向上回看，入射束比到壁时强一个因子 :math:`e^{\kappa z}`。壁面反射率 :math:`R=0.65`，返程束从 :math:`RF_w` 出发，到 :math:`z` 衰减为 :math:`RF_we^{-\kappa z}`。两束都能使分子电离，因此反应计数要把两束光子通量的大小相加。乘以 :math:`n_g` 就得到论文 :ref:`式（1） <l01-eq-source>` 的公共因子 :math:`Q`。

   .. container:: ap-lang ap-lang-en

      The incident beam travels toward the mask from positive :math:`z`. Looking upstream from the wall, its flux at height :math:`z` exceeds :math:`F_w` by a factor :math:`e^{\kappa z}`. The reflected beam starts at :math:`RF_w`, with wall reflectivity :math:`R=0.65`, and attenuates to :math:`RF_we^{-\kappa z}` at that height. Both beams ionize gas, so **their photon flux magnitudes add**. Multiplication by :math:`n_g` gives the common factor :math:`Q` in :ref:`manuscript Eq. (1) <l01-eq-source>`.

   .. math::

      Q(z)=n_gF_w\bigl(e^{\kappa z}+Re^{-\kappa z}\bigr),
      \qquad 0 \lt z \lt S.\tag{L2.4}

   .. container:: ap-lang ap-lang-zh

      理论取光源上缘 :math:`S=40` mm。相应光学厚度 :math:`\kappa S=2.98\times10^{-4}`，即单束光走完这段气体只损失约 0.030%。下表取近壁气体 :math:`z=0^+`。将 :math:`Q` （m⁻⁵ s⁻¹）乘以每个通道的事件截面 :math:`\sigma_j` （m²），才得到每单位体积每秒的事件数 :math:`r_j=Q\sigma_j`。

   .. container:: ap-lang ap-lang-en

      The theory places the source edge at :math:`S=40` mm. Its optical depth is :math:`\kappa S=2.98\times10^{-4}`, so a single beam loses about 0.030% on one pass of that length. The table evaluates rates just outside the mask at :math:`z=0^+`. Multiply :math:`Q` (m⁻⁵ s⁻¹) by a channel’s event cross section :math:`\sigma_j` (m²) to obtain the **event rate per unit volume**, :math:`r_j=Q\sigma_j`.

   .. container:: ap-lang ap-lang-zh

      .. list-table::
         :header-rows: 1
         :widths: 44 25 31

         * - 吸收一个光子的产物
           - 事件截面 (10⁻²⁴ m²)
           - 近壁事件率 (10²¹ m⁻³ s⁻¹)
         * - :math:`\mathrm H_2^+ + e^-`
           - 4.846
           - :math:`r_2=5.486`
         * - :math:`\mathrm H^+ + \mathrm H + e^-`
           - 1.053
           - :math:`r_p=1.192`
         * - :math:`2\mathrm H^+ + 2e^-`
           - 0.2792
           - :math:`r_{pp}=0.3161`

   .. container:: ap-lang ap-lang-en

      .. list-table::
         :header-rows: 1
         :widths: 44 25 31

         * - Products per absorbed photon
           - Event cross section (10⁻²⁴ m²)
           - Near-wall event rate (10²¹ m⁻³ s⁻¹)
         * - :math:`\mathrm H_2^+ + e^-`
           - 4.846
           - :math:`r_2=5.486`
         * - :math:`\mathrm H^+ + \mathrm H + e^-`
           - 1.053
           - :math:`r_p=1.192`
         * - :math:`2\mathrm H^+ + 2e^-`
           - 0.2792
           - :math:`r_{pp}=0.3161`

   .. container:: ap-lang ap-lang-zh

      每次双电离贡献两个电子、两个质子。用上标 :math:`\gamma` 表示直接光生这一部分，近壁处各粒子源为

   .. container:: ap-lang ap-lang-en

      Each double-ionization event contributes two electrons and two protons. With a superscript :math:`\gamma` for **direct photon production**, the near-wall species sources are

   .. math::

      \begin{aligned}
       S_{\mathrm H_2^+}^{\gamma}&=r_2,\\
       S_{\mathrm H^+}^{\gamma}&=r_p+2r_{pp},\\
       S_{e}^{\gamma}&=r_2+r_p+2r_{pp}
                       =7.310\times10^{21}\ \mathrm{m^{-3}\,s^{-1}}.
      \end{aligned}\tag{L2.5}

   .. container:: ap-lang ap-lang-zh

      近壁处直接产生质子的速率为 1.824 × 10²¹ m⁻³ s⁻¹。它与分子离子的产生率相加，恰好等于直接电子源。中性 H 原子的直接产生率为 :math:`r_p`；:math:`\mathrm H_3^+` 由后续离子–分子反应生成，直接光源为零。

   .. container:: ap-lang ap-lang-en

      At the wall the direct proton birth rate is 1.824 × 10²¹ m⁻³ s⁻¹. Adding the molecular-ion birth rate gives the direct electron birth rate. Neutral H atoms are produced directly at rate :math:`r_p`. The direct photon source for :math:`\mathrm H_3^+` is zero; ion–molecule conversion produces it later.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 4　掩模表面，一秒能发出多少电子？

      表面用的是每个入射到金属的光子平均打出多少电子。基准模型取直接光发射产额 :math:`Y_\gamma=0.02`；它已按入射光子定义。因此由 :math:`F_w` 直接得到朝气体方向的光电子出射通量 :math:`\Gamma_{\rm ph}` （论文记作 :math:`\Gamma_0`）。

   .. container:: ap-lang ap-lang-en

      .. rubric:: 4　Count electrons emitted from the surface

      The direct yield :math:`Y_\gamma=0.02` is defined per photon **incident on the metal**. Multiply it by :math:`F_w` to obtain the outward photoelectron number flux :math:`\Gamma_{\rm ph}`, written :math:`\Gamma_0` in the manuscript.

   .. math::

      \Gamma_{\rm ph}=Y_\gamma F_w
            =1.137\times10^{22}\ \mathrm{m^{-2}\,s^{-1}}.\tag{L2.6}

   .. container:: ap-lang ap-lang-zh

      在下图切换是否计入反射光，保持入射束和产额不变。近壁分子同时看得到入射束和返程束，金属表面的入射光子只计一次。两行的单位分别按体积和面积计算。

   .. container:: ap-lang ap-lang-en

      Toggle the reflected beam below while keeping the incident beam and yield fixed. A molecule next to the wall sees both beams; an incident photon reaching the metal is counted once for emission. The two rates are reported per volume and per area, respectively.

   .. raw:: html

      <div class="l01-source-demo"></div>
      <script defer src="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/source-demo.js"></script>

   .. container:: ap-lang ap-lang-zh

      **读到这里，可以给第一课的方程填数了。** 在 100 ns 矩形脉冲内，近壁气体每立方米累计直接产生 :math:`7.31\times10^{14}` 个电子；掩模每平方米累计发出 :math:`1.14\times10^{15}` 个光电子。关光后这两项直接光源同时归零。这两个累计数记录的是出生；要得到关光时刻仍留在高度 :math:`z` 的电子密度，还需追踪粒子在脉冲期间的运动。

   .. container:: ap-lang ap-lang-en

      **Put the numbers back into the balance from Lesson 1.** During the 100 ns rectangular pulse the near-wall gas produces :math:`7.31\times10^{14}` direct photoelectrons per cubic meter, and the mask emits :math:`1.14\times10^{15}` electrons per square meter. Both direct optical sources switch off at the end of the pulse. These integrals count births. Finding the electron density remaining at a given height at switch-off also requires tracking particle motion.

.. Contributor: OpenAI Codex 2026-12-02 08:42 +0800
.. Contributor: OpenAI Codex 2026-12-02 09:05 +0800

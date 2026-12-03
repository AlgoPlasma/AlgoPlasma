Lesson 8 · Analytical transport in the afterglow
================================================

.. container:: l01-lesson

   .. raw:: html

      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/lesson.css?v=223edd3ca2">
      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/afterglow-ab-kernel.css">
      <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 第八讲 · 关光后，一小团离子怎样扩散到掩模？

      把 :doc:`关光时留下的离子 <lesson-07-switch-off-and-reversal>` 想象成许多小团。先挑出一团，看它如何展宽、碰壁。再把各团沿高度相加，就能得到 AB 解析基准在余辉中的密度和通量。掩模在 :math:`z=0`，正方向指向气体。以 :math:`t_L=100\,\mathrm{ns}` 为关光时刻，:math:`\tau=t-t_L` 为关光后经过的时间。

   .. container:: ap-lang ap-lang-en

      Imagine the :doc:`ions present at switch-off <lesson-07-switch-off-and-reversal>` divided into small packets. Follow one as it spreads and loses particles at the mask. Then add the packets by height to obtain the afterglow density and flux in the analytical baseline (AB). The mask is at :math:`z=0`, and positive velocity points into the gas. The pulse ends at :math:`t_L=100\,\mathrm{ns}`. Elapsed afterglow time is :math:`\tau=t-t_L`.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 1　一团离子能扩散多远？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 1　How far does one packet spread?

   .. container:: ap-lang ap-lang-zh

      先假设气体无限大，一团离子在高度 :math:`\xi` 出发，无初始漂移或化学反应。AB 用仅依赖时间的双极扩散率 :math:`D(\tau)` （m² s⁻¹）描述压力驱动的展宽。定义累计扩散量 :math:`h=H(\tau)=\int_0^\tau D(s)\,ds` （m²）。用 :math:`h` 代替时间，扩散方程变成 :math:`\partial_h n=\partial_z^2n`。单位面数密度的点状初态，解就是下列高斯核；其均方根宽度为 :math:`\sqrt{2h}`。

   .. container:: ap-lang ap-lang-en

      First take an unbounded gas and a packet released at height :math:`\xi`, with no initial drift or reactions. AB represents pressure-driven spreading by a spatially uniform ambipolar diffusivity :math:`D(\tau)` (m² s⁻¹). Define the accumulated diffusivity :math:`h=H(\tau)=\int_0^\tau D(s)\,ds` (m²). Changing from time to :math:`h` gives :math:`\partial_h n=\partial_z^2n`. For a point packet with unit areal inventory the solution is a Gaussian with rms width :math:`\sqrt{2h}`.

   .. math::

      G_h(z-\xi)=\frac{1}{\sqrt{4\pi h}}
                     \exp\!\left[-\frac{(z-\xi)^2}{4h}\right],\qquad h>0 .\tag{L8.1}

   .. container:: ap-lang ap-lang-zh

      怎样从脉冲参数得到 :math:`h`？AB 近似电子温度在空间均匀，沿两端损失能量；离子受双极压力梯度驱动，同时在背景氢气中逐渐损失动量。用伏特表示电子和离子热能 :math:`T_e,T_i` （热能除以元电荷），论文给出

   .. container:: ap-lang ap-lang-en

      To obtain :math:`h` for the pulse, AB assumes a spatially uniform electron temperature and energy losses at two ends. The ambipolar pressure gradient accelerates ions, while neutral drag relaxes their momentum. With electron and ion thermal energies per elementary charge written as voltages :math:`T_e,T_i`, the paper gives

   .. math::

      \begin{aligned}
      T_e(\tau)&=\frac{T_0}{(1+\tau/t_h)^2},\\
      H(\tau)&=\mu\int_0^\tau [T_i+T_e(s)]
                      [1-e^{-\nu_m(\tau-s)}]\,ds .
      \end{aligned}\tag{L8.2}

   .. container:: ap-lang ap-lang-zh

      基准值为 :math:`T_0=3\,\mathrm V`，:math:`T_i=0.02585\,\mathrm V`，冷却时间 :math:`t_h=679.178\,\mathrm{ns}`，混合离子迁移率 :math:`\mu=30.0103\,\mathrm{m^2\,V^{-1}\,s^{-1}}`，动量松弛频率 :math:`\nu_m=1.27584\times10^6\,\mathrm{s^{-1}}`。方括号中的时间因子表示压力驱动的离子运动需要时间建立。例如自开光起 :math:`t=1\,\mu\mathrm{s}` 时，代入 :math:`\tau=0.9\,\mu\mathrm{s}` 得 :math:`T_e=0.555\,\mathrm V`，自由粒子团的均方根宽度已达 5.91 mm。

   .. container:: ap-lang ap-lang-en

      The benchmark has :math:`T_0=3\,\mathrm V`, :math:`T_i=0.02585\,\mathrm V`, cooling time :math:`t_h=679.178\,\mathrm{ns}`, mixture mobility :math:`\mu=30.0103\,\mathrm{m^2\,V^{-1}\,s^{-1}}`, and momentum-relaxation frequency :math:`\nu_m=1.27584\times10^6\,\mathrm{s^{-1}}`. The exponential factor accounts for the time needed to build pressure-driven motion. At absolute time :math:`t=1\,\mu\mathrm{s}`, using :math:`\tau=0.9\,\mu\mathrm{s}` gives :math:`T_e=0.555\,\mathrm V` and a free-packet rms width of 5.91 mm.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 2　为什么壁面密度为零，却仍收到离子？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 2　How can an absorbing wall receive ions at zero density?

   .. container:: ap-lang ap-lang-zh

      现在只留下 :math:`z>0` 的气体。为满足吸收边界 :math:`n(0,\tau)=0`，取位于 :math:`-\xi` 的镜像高斯，从真实粒子团中减去它。在壁面，两条曲线等高、斜率相反。差的高度为零，差的斜率却为正，故扩散通量 :math:`-D\partial_z n` 指向掩模。

   .. container:: ap-lang ap-lang-en

      Now keep only the gas at :math:`z>0`. To impose the absorbing condition :math:`n(0,\tau)=0`, subtract an image Gaussian centered at :math:`-\xi` from the real packet. At the wall they have equal heights and opposite slopes. Their difference vanishes, but has a positive slope, so the diffusive flux :math:`-D\partial_z n` points toward the mask.

   .. math::

      \begin{aligned}
      K_-(h;z,\xi)&=G_h(z-\xi)-G_h(z+\xi),\\
      \partial_z K_-(h;0,\xi)&=\frac{\xi}{h}\,G_h(\xi)>0 .
      \end{aligned}\tag{L8.3}

   .. container:: ap-lang ap-lang-zh

      下图固定出生高度 :math:`\xi`，调节 :math:`\ell=\sqrt{2h}/\xi`。纵轴为核函数乘 :math:`\xi` 后的无量纲值。看虚线自由团（Free）、点线镜像（Image）和实线差值（Gas）：气体剩余份额等于实线在整个正半轴下的面积 :math:`\operatorname{erf}[\xi/(2\sqrt h)]`，其中 :math:`\operatorname{erf}` 是误差函数。当宽度等于出生高度，约 68.3% 仍在气体中，31.7% 已被壁面吸收。

   .. container:: ap-lang ap-lang-en

      Keep the release height :math:`\xi` fixed and vary :math:`\ell=\sqrt{2h}/\xi`. The vertical coordinate is the dimensionless kernel times :math:`\xi`. Compare the dashed free packet, dotted image, and solid gas profile. The area under the solid curve over the entire positive half-line is the surviving fraction :math:`\operatorname{erf}[\xi/(2\sqrt h)]`, where :math:`\operatorname{erf}` is the error function. When the width equals the release height, 68.3% remain in the gas and 31.7% have been absorbed.

   .. raw:: html

      <div class="l01-ab8-kernel"></div>
      <script src="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/afterglow-ab-kernel.js" defer></script>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 3　把所有出生高度、反应和有向通量加回来

   .. container:: ap-lang ap-lang-en

      .. rubric:: 3　Restore the height distribution, reactions, and directed flux

   .. container:: ap-lang ap-lang-zh

      在一个窄层 :math:`d\xi` 中，初始体密度 :math:`f(\xi)` 对应的面数密度是 :math:`f(\xi)d\xi`。逐层相加得到传播算子 :math:`\mathcal A_h`。中央观测条带的光斑也向侧面展宽，用 :math:`X(h,0)` 表示无横向漂移时条带保留的相对份额。在横向均匀的教学算例中取 1。

   .. container:: ap-lang ap-lang-en

      A slice of thickness :math:`d\xi` with initial volume density :math:`f(\xi)` carries areal density :math:`f(\xi)d\xi`. Adding the slices defines the propagation operator :math:`\mathcal A_h`. The illuminated spot also spreads laterally. The factor :math:`X(h,0)` gives the relative share sampled in the central strip for zero lateral drift. It is one in a laterally uniform example.

   .. math::

      (\mathcal A_h f)(z)=X(h,0)\int_0^\infty K_-(h;z,\xi)f(\xi)\,d\xi,
      \qquad \mathcal A_0 f=f .\tag{L8.4}

   .. container:: ap-lang ap-lang-zh

      分别按 :math:`(\mathrm H^+,\mathrm H_2^+,\mathrm H_3^+)` 排列物种。先看来自分子离子光生通道和电子碰撞的部分，用上标 :math:`b` 标记；它在关光时留下密度向量 :math:`\mathbf n_L^b` 和法向通量 :math:`\mathbf J_L^b`。反应算子 :math:`C(s)` 在时长 :math:`s` 内使 :math:`\mathrm H_2^+` 的 :math:`e^{-\nu s}` 份额保留，其余转为 :math:`\mathrm H_3^+`，质子数保持不变；:math:`\nu` 是分子离子转化频率。继承的有向通量因阻力衰减，密度梯度又产生新的扩散通量，两者给出

   .. container:: ap-lang ap-lang-en

      Order species as :math:`(\mathrm H^+,\mathrm H_2^+,\mathrm H_3^+)`. Begin with populations from molecular photoionization and electron impact, marked by superscript :math:`b`. Their switch-off profiles are the density vector :math:`\mathbf n_L^b` and normal flux :math:`\mathbf J_L^b`. Over a time :math:`s` the reaction operator :math:`C(s)` retains an :math:`e^{-\nu s}` share of :math:`\mathrm H_2^+`, converts the rest to :math:`\mathrm H_3^+`, and preserves proton number. Here :math:`\nu` is the conversion frequency. Drag damps the directed flux inherited at switch-off, and the density gradient supplies a new diffusive flux.

   .. math::

      \boldsymbol\Gamma^b=e^{-\nu_m\tau}C(\tau)\mathbf J_L^b
                             -D(\tau)\partial_z\mathbf n^b .\tag{L8.5}

   .. container:: ap-lang ap-lang-zh

      如果关光时一层的流入比流出多，即使直接光电离已经停止，这一层也能暂时继续积累。用 :math:`-\partial_z\mathbf J_L^b` 保留这项通量汇聚，再加仍在飞行的电子所致的残余首碰电离，便可求得式（L8.5）中的 :math:`\mathbf n^b`。

   .. container:: ap-lang ap-lang-en

      If the flux entering a layer at switch-off exceeds the flux leaving it, that layer can still accumulate ions after direct photoionization ends. Retaining the convergence :math:`-\partial_z\mathbf J_L^b` and the residual ionizations from first collisions of electrons already in flight gives :math:`\mathbf n^b` for (L8.5).

   .. raw:: html

      <details><summary><span class="ap-lang ap-lang-zh">展开 · 从一层的收支到三种离子的完整表达式</span><span class="ap-lang ap-lang-en">Details · From the layer balance to all three species</span></summary>

   .. container:: ap-lang ap-lang-zh

      把残余首碰源写作 :math:`\mathbf S_{\rm rem}(z,s)` （m⁻³ s⁻¹），初始通量汇聚写作 :math:`\mathbf d_L=-\partial_z\mathbf J_L^b` （同单位）。初始库存扩散全程 :math:`H(\tau)`；时刻 :math:`s` 加入的项只扩散 :math:`\Delta H=H(\tau)-H(s)`。于是

   .. container:: ap-lang ap-lang-en

      Write the residual first-impact source as :math:`\mathbf S_{\rm rem}(z,s)` (m⁻³ s⁻¹) and the initial flux convergence as :math:`\mathbf d_L=-\partial_z\mathbf J_L^b` in the same units. The initial inventory spreads through :math:`H(\tau)`, while a contribution added at :math:`s` spreads through only :math:`\Delta H=H(\tau)-H(s)`. Integrating gives

   .. math::

      \begin{aligned}
      \mathbf n^b={}&C(\tau)\mathcal A_{H(\tau)}\mathbf n_L^b\\
       &+\int_0^\tau \mathcal A_{\Delta H}
       \big[C(\tau-s)\mathbf S_{\rm rem}(s)
         +e^{-\nu_m s}C(\tau)\mathbf d_L\big]\,ds .
      \end{aligned}\tag{L8.6}

   .. container:: ap-lang ap-lang-zh

      直接光生的反冲质子还会先沿出生方向前进。把阻力率 :math:`\gamma` 固定在出生能量处，初始速度 :math:`\mathbf v` 在时长 :math:`\tau` 内产生位移 :math:`\mathbf v(1-e^{-\gamma\tau})/\gamma`。通过电荷交换再加分子转化，原来的电荷可由三种离子之一携带。记 :math:`F_j` 为按最终物种 :math:`j` 的概率加权并位移后的库存（每单位事件截面的体密度，m⁻⁵），:math:`X_v` 为该批次的横向条带因子。令 :math:`I_\pm[F]=\int_0^\infty K_\pm(H(\tau);z,\xi)F(\xi)\,d\xi`，其中偶核 :math:`K_+=G_h(z-\xi)+G_h(z+\xi)` 用于有向通量。尖括号按出生速度谱、事件截面和粒子数加权。总密度和通量为

   .. container:: ap-lang ap-lang-en

      Direct recoil protons also travel along their birth direction. Holding the drag rate :math:`\gamma` at its birth-energy value displaces a cohort of initial velocity :math:`\mathbf v` by :math:`\mathbf v(1-e^{-\gamma\tau})/\gamma`. Charge exchange and subsequent conversion allow any of the three ions to carry the original charge. Let :math:`F_j` be the displaced inventory weighted by the probability of ending as species :math:`j` (volume density per event cross section, m⁻⁵) and :math:`X_v` its lateral strip factor. Define :math:`I_\pm[F]=\int_0^\infty K_\pm(H(\tau);z,\xi)F(\xi)\,d\xi`, with the even kernel :math:`K_+=G_h(z-\xi)+G_h(z+\xi)` for the directed flux. Angle brackets weight the birth spectrum by cross section and multiplicity. The complete density and flux are

   .. math::

      \begin{aligned}
      n_j&=n_j^b+\langle X_v I_-[F_j]\rangle_\sigma,\\
      \Gamma_j&=\Gamma_j^b-D\partial_z(n_j-n_j^b)
       +\langle v_z e^{-\gamma\tau} X_v I_+[F_j]\rangle_\sigma .
      \end{aligned}\tag{L8.7}

   .. container:: ap-lang ap-lang-zh

      AB 在吸收壁附近先近似作有向位移，再作扩散。式（L8.7）允许密度趋零时仍有入壁通量。因此 :math:`u_j=\Gamma_j/n_j` 只在 :math:`n_j>0` 的气体中取值；靠近壁面的这个比值会很敏感。

   .. container:: ap-lang ap-lang-en

      Near the absorbing surface AB approximates directed displacement first and diffusion second. Equation (L8.7) permits a finite wall flux as density tends to zero. Evaluate :math:`u_j=\Gamma_j/n_j` only in the gas where :math:`n_j>0`. The ratio can be sensitive near the mask.

   .. raw:: html

      <div class="l01-disclosure-end"><hr><span class="ap-lang ap-lang-zh">推导结束</span><span class="ap-lang ap-lang-en">End of derivation</span></div>
      </details>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 4　从离子剖面读出电子密度

   .. container:: ap-lang ap-lang-en

      .. rubric:: 4　Read the electron density from the ion profiles

   .. container:: ap-lang ap-lang-zh

      AB 把准中性延续到近壁第一个格心。三种离子各带一个正电荷，电子密度便直接等于它们之和。电子平均法向速度还用到了关光前的总反冲离子通量 :math:`\Gamma_{i,L}`。

   .. container:: ap-lang ap-lang-en

      AB extends quasineutrality to the first near-wall cell. All three ions carry one positive charge, so their summed density gives the electron density. The electron normal drift also uses the total recoil-ion flux :math:`\Gamma_{i,L}` at switch-off.

   .. math::

      \begin{aligned}
      n_e^{\rm AB}=n_i^{\rm AB}&=n_p+n_2+n_3,\\
      u_e^{\rm AB}&=\frac{-D\partial_z n_i^{\rm AB}
                          +e^{-\nu_m\tau}\Gamma_{i,L}}{n_i^{\rm AB}}
                          \quad(n_i^{\rm AB}>0).
      \end{aligned}\tag{L8.8}

   .. container:: ap-lang ap-lang-zh

      这一闭合消去了形成负鞘所需的局部电荷差，所以 AB 可以预测气体中的电子密度，却无法由此给出独立的近壁负鞘电势。看一个直接可验的量：从开光计时 :math:`t=20\,\mu\mathrm{s}` 时，在 0–20 mm 积分正离子密度，AB 为 :math:`3.08\times10^{12}\,\mathrm{m^{-2}}`，PIC 为 :math:`1.24\times10^{12}\,\mathrm{m^{-2}}`。AB 允许离子穿过 20 mm，光源区曾延伸至 40 mm；PIC 在 20 mm 有实体壁。这个库存差还受到横向损失和输运近似影响。

      查看 `1 μs 总正离子密度 <maps/afterglow-ion-transport.html?quantity=off-i-density&l01-t-ns=1000#comparison>`__ 和 `20 μs 电子密度 <maps/afterglow-electrons.html?quantity=off-ne&l01-t-ns=20000#comparison>`__。论文对应 :ref:`冷却和累计扩散量（10∗） <l01-eq-heatclock>`、:ref:`镜像核（22） <l01-eq-images>`、:ref:`离子密度和通量（11∗） <l01-eq-aball>`、:ref:`电子闭合（12∗） <l01-eq-abdarkne>`。

   .. container:: ap-lang ap-lang-en

      This closure removes the local charge imbalance needed to resolve a negative sheath. AB thus predicts the gas electron density but supplies no independent near-wall negative-sheath potential. Consider a measurable inventory. At :math:`t=20\,\mu\mathrm{s}` from turn-on, the positive-ion density integrated over 0–20 mm is :math:`3.08\times10^{12}\,\mathrm{m^{-2}}` in AB and :math:`1.24\times10^{12}\,\mathrm{m^{-2}}` in PIC. AB allows transport through 20 mm and was illuminated out to 40 mm. PIC has a solid wall at 20 mm. Lateral losses and approximate transport also affect this discrepancy.

      Inspect the `1 μs total ion density <maps/afterglow-ion-transport.html?quantity=off-i-density&l01-t-ns=1000#comparison>`__ and `20 μs electron density <maps/afterglow-electrons.html?quantity=off-ne&l01-t-ns=20000#comparison>`__. The manuscript lists :ref:`cooling and accumulated diffusivity (10∗) <l01-eq-heatclock>`, :ref:`image kernels (22) <l01-eq-images>`, :ref:`ion density and flux (11∗) <l01-eq-aball>`, and the :ref:`electron closure (12∗) <l01-eq-abdarkne>`.

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 08:58 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

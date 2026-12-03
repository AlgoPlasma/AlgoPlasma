Lesson 3 · Free flight of the first photoelectrons
==================================================

.. container:: l01-lesson

   .. raw:: html

      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/lesson.css?v=223edd3ca2">
      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/flight.css">
      <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 第三讲 · 刚开光，哪些电子已经到达这里？

      开光后 0.10 ns，在离掩模约 0.073 mm 的地方观察。掩模刚刚放出的电子中，哪些已经飞到这里？:doc:`第二讲 <lesson-02-photon-sources>` 给出掩模的直接光发射通量 :math:`\Gamma_0=1.137\times10^{22}\,\mathrm{m^{-2}\,s^{-1}}`。这一讲先用它求出壁射电子的密度，再加上气体出生的电子，得到最早阶段的 :math:`n_e(z,t)`。

   .. container:: ap-lang ap-lang-en

      At 0.10 ns after turn-on, look about 0.073 mm above the mask. Which of the emitted electrons could already be there? :doc:`Lesson 2 <lesson-02-photon-sources>` supplied the direct emission flux :math:`\Gamma_0=1.137\times10^{22}\,\mathrm{m^{-2}\,s^{-1}}`. First use it to obtain the density of the wall-born population, then add the gas-born population to find the earliest :math:`n_e(z,t)`.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 1　从观测点沿轨迹倒推

      设开光时刻为零，掩模在 :math:`z=0`，正方向指向气体。先取最早的短时间窗，忽略壁射电子受到的电场冲量和飞行途中的碰撞。这样，每个电子的法向速度 :math:`v_z` 都保持不变。从观测点 :math:`(z,t)` 倒推，它必须在时刻 :math:`t_b` 从掩模出发。

   .. container:: ap-lang ap-lang-en

      .. rubric:: 1　Trace an observed electron back to the mask

      Light turns on at zero, the mask is at :math:`z=0`, and the positive normal points into the gas. Over the initial short interval, neglect the electric impulse and collisions during an emitted electron’s flight. Its normal velocity :math:`v_z` then stays constant. Trace it from the observation point :math:`(z,t)` back to its emission time :math:`t_b`.

   .. math::

      t_b=t-\frac{z}{v_z},\qquad
            t_b\ge 0\ \Longleftrightarrow\ v_z\ge\frac{z}{t}
            \quad(z,t,v_z>0).\tag{L3.1}

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/characteristics.svg
      :alt: Three constant-velocity trajectories reach the same height and time. Only trajectories traced to the wall at or after turn-on are populated.
      :width: 29.5em
      :align: center

   .. container:: ap-lang ap-lang-zh

      **图 1.** 时间向右，高度向上，直线斜率就是法向速度。最快的一条从开光后出发，临界的一条恰好从零时刻出发。最慢的一条向后延长，会在开光前遇到掩模；当时还没有光发射，所以这条轨迹在观测点的贡献为零。这个几何条件给出了速度积分的下限。

   .. container:: ap-lang ap-lang-en

      **Figure 1.** Time runs rightward and height upward, so the slope is normal velocity. The fastest trajectory leaves the mask after turn-on; the threshold trajectory leaves at zero. The slowest would have to leave before the pulse, when the mask emitted no photoelectrons. Its contribution at the observation point vanishes. This construction fixes the lower limit of the velocity integral.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 2　把发射通量换成壁面速度分布

      取出射半麦克斯韦分布。对两个横向速度分量积分后，记 :math:`g_+(v_z)\,dv_z` 为壁外法向速度落入这一小区间的出射电子数密度。它的宽度由发射温度决定：热电压 :math:`V_s=3\,\mathrm V`，单个速度分量的热速为 :math:`v_T=\sqrt{eV_s/m_e}=7.26\times10^5\,\mathrm{m\,s^{-1}}`，其中 :math:`e` 是元电荷，:math:`m_e` 是电子质量。

   .. container:: ap-lang ap-lang-en

      .. rubric:: 2　Normalize the wall distribution by the emitted flux

      Adopt an outgoing half-Maxwellian. After integrating out the two transverse velocity components, :math:`g_+(v_z)\,dv_z` is the outgoing number density just outside the wall in that normal-velocity interval. Its width is set by the emission thermal voltage :math:`V_s=3\,\mathrm V`. The one-component thermal speed is :math:`v_T=\sqrt{eV_s/m_e}=7.26\times10^5\,\mathrm{m\,s^{-1}}`, with elementary charge :math:`e` and electron mass :math:`m_e`.

   .. math::

      \begin{aligned}
      g_+(v_z)&=C\,e^{-v_z^2/(2v_T^2)},\qquad v_z>0,\\
      \Gamma_0&=\int_0^\infty v_z g_+(v_z)\,dv_z=Cv_T^2 .
      \end{aligned}\tag{L3.2}

   .. container:: ap-lang ap-lang-zh

      速度越大的电子，在同一时间内穿过表面的越多，所以用通量确定 :math:`C` 时要乘 :math:`v_z`。得到 :math:`C=\Gamma_0/v_T^2` 后，直接积分 :math:`g_+` 就给出壁外出射半群的密度 :math:`n_w^+`。

   .. container:: ap-lang ap-lang-en

      Faster particles cross the surface more often per unit area, which gives the factor :math:`v_z` in the flux integral. With :math:`C=\Gamma_0/v_T^2` fixed, integrating :math:`g_+` alone gives the density :math:`n_w^+` of the outgoing half-population just outside the wall.

   .. math::

      n_w^+=\int_0^\infty g_+(v_z)\,dv_z
      =\sqrt{\frac{\pi}{2}}\frac{\Gamma_0}{v_T}
      \simeq1.96\times10^{16}\ \mathrm{m^{-3}}.\tag{L3.3}

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 3　只对已经到达的速度积分

      脉冲刚开启，初态没有电子，壁面以恒定通量发射。沿一条可达的自由轨迹，速度分布保留壁面发射时的值。因此，只需把式（L3.2）、（L3.3）中的积分下限从零移到 :math:`z/t`。令 :math:`\xi=z/(\sqrt{2}\,v_Tt)`。密度积分中令 :math:`u=v_z/(\sqrt{2}v_T)`，剩下的高斯尾部正是 :math:`\operatorname{erfc}(\xi)=(2/\sqrt{\pi})\int_\xi^\infty e^{-u^2}\,du`。通量积分多出的 :math:`v_z` 恰好给出指数的导数。

   .. container:: ap-lang ap-lang-en

      .. rubric:: 3　Integrate only the velocities that have arrived

      The initially empty column is supplied by constant wall emission after turn-on. On a reachable free-flight trajectory, the distribution retains its boundary value. In the integrals of (L3.2) and (L3.3), raise the lower limit from zero to :math:`z/t`. With :math:`\xi=z/(\sqrt{2}\,v_Tt)`, substituting :math:`u=v_z/(\sqrt{2}v_T)` in the density integral gives the Gaussian tail :math:`\operatorname{erfc}(\xi)=(2/\sqrt{\pi})\int_\xi^\infty e^{-u^2}\,du`. In the flux integral the additional :math:`v_z` supplies the derivative of the Gaussian exponent.

   .. math::

      \begin{aligned}
      n_{\rm ff}(z,t)&=\int_{z/t}^{\infty}g_+(v_z)\,dv_z
                       = n_w^+\operatorname{erfc}(\xi),\\
      \Gamma_{\rm ff}(z,t)&=\int_{z/t}^{\infty}v_zg_+(v_z)\,dv_z
                           =\Gamma_0 e^{-\xi^2}.
      \end{aligned}\tag{L3.4}

   .. container:: ap-lang ap-lang-zh

      这就是论文 :ref:`式（5∗） <l01-eq-early>` 中两项共同的壁射电子结果，下标 ff 表示自由飞行。回到开头的观测点，:math:`z=v_Tt\simeq0.0726\,\mathrm{mm}`。此时密度剩下壁面出射密度的 **31.7%**，通量仍为发射通量的 **60.7%**：能赶到的快电子在通量积分中权重更大。

      拖动时间，观察同一个密度比例出现在多远的位置。虚线标出 :math:`z=v_Tt`；再远处仍有速度分布尾部的电子。

   .. container:: ap-lang ap-lang-en

      These are the two wall-emission terms shared by both models in :ref:`manuscript Eq. (5∗) <l01-eq-early>`; ff denotes free flight. At the opening observation point, :math:`z=v_Tt\simeq0.0726\,\mathrm{mm}`. The density is **31.7%** of its wall value, while the flux is **60.7%** of the emitted flux. The fast arrivals carry greater weight in the flux integral.

      Change the time to see where the same density fraction occurs. The dashed marker is :math:`z=v_Tt`. Electrons in the high-speed tail also reach heights beyond it.

   .. raw:: html

      <div class="l01-flight-demo"></div>
      <script defer src="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/flight.js"></script>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 4　AB 与 TS 的第一次分叉在气相背景

      上图只画了从金属出来的电子。气体本身也在光电离，把两种出生位置的贡献相加，才得到总电子密度。AB 用当地的气相正离子总密度 :math:`N_0=n_i^{\rm AB}` 估计气相电子背景。TS 则沿气相光电子的出生速度与方向倒推，计入在光源范围内出生、能到达该处且尚未发生首次碰撞的电子，得到 :math:`n_{g,0}`。这里的下标 0 表示零次碰撞。

   .. container:: ap-lang ap-lang-en

      .. rubric:: 4　The first AB–TS split is in the gas-born population

      The plot counts only electrons emitted from the metal. Gas photoionization also supplies electrons. AB estimates the local gas electron background from its positive-ion density :math:`N_0=n_i^{\rm AB}`. TS traces gas photoelectrons backward over their birth speeds and directions, counting those born in the illuminated gas that can reach the observation point before a first collision. Denote that density by :math:`n_{g,0}`; zero denotes the collision count.

   .. math::

      \begin{aligned}
      n_e^{\rm AB}(z,t)&=N_0(z,t)+n_{\rm ff}(z,t),\\
      n_e^{\rm TS}(z,t)&=n_{g,0}(z,t)+n_{\rm ff}(z,t).
      \end{aligned}\tag{L3.5}

   .. container:: ap-lang ap-lang-zh

      举一个有 PIC 采样的位置。在 :math:`t=0.100\,\mathrm{ns}`、:math:`z=0.12362\,\mathrm{mm}` 的格心，两种模型共同的壁射项已达 :math:`1.7414\times10^{15}\,\mathrm{m^{-3}}`。加上各自的气相项后，AB、TS 的总密度分别为 1.7421 和 1.7420，PIC 为 2.2587（同以 10¹⁵ m⁻³ 为单位）。此处壁射项占主导，所以两种理论十分接近，同时都低于 PIC。可在 `该时刻的总电子密度对比图 <maps/early-electrons.html?l01-t-ns=0.1#l01-early-electrons-comparison>`__ 切换高度范围、查看格心数值。

   .. container:: ap-lang ap-lang-en

      At a sampled cell center, :math:`t=0.100\,\mathrm{ns}` and :math:`z=0.12362\,\mathrm{mm}`, the shared wall term already gives :math:`1.7414\times10^{15}\,\mathrm{m^{-3}}`. Adding the respective gas contributions gives 1.7421 for AB and 1.7420 for TS, compared with 2.2587 for PIC (all in 10¹⁵ m⁻³). Wall emission dominates at this point, so the two model predictions nearly coincide and both fall below PIC. Inspect the individual cells in the `total electron density comparison at this time <maps/early-electrons.html?l01-t-ns=0.1#l01-early-electrons-comparison>`__.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 自由飞行能持续多久？

      电子飞离后，掩模留下正电荷，向外的电场会减慢电子。初段按单位面积累计发射电荷估计，壁面场为 :math:`E_w(t)\simeq e\Gamma_0t/\epsilon_0`，其中 :math:`\epsilon_0` 是真空介电常数。令电场施加的冲量大小达到一个典型电子的法向动量 :math:`m_ev_T`，得到自由飞行时间尺度

   .. container:: ap-lang ap-lang-en

      .. rubric:: How long does straight flight last?

      Electrons leaving the mask leave positive charge behind. The resulting outward electric field decelerates emitted electrons. The cumulative emitted charge per unit area gives the early wall-field estimate :math:`E_w(t)\simeq e\Gamma_0 t/\epsilon_0`, with vacuum permittivity :math:`\epsilon_0`. Equating the magnitude of its impulse to a typical normal momentum :math:`m_ev_T` gives the free-flight timescale

   .. math::

      \begin{aligned}
      e\int_0^{t_{\rm ff}} E_w(t')\,dt'&=m_ev_T,\\
      t_{\rm ff}&=\sqrt{\frac{2\epsilon_0m_ev_T}{e^2\Gamma_0}}
      \simeq0.2004\ \mathrm{ns}.
      \end{aligned}\tag{L3.6}

   .. container:: ap-lang ap-lang-zh

      因此在本算例 100 ns 的光脉冲里，式（L3.4）只用于开头约 0.2 ns。再往后，电子会被壁面势减速，部分电子会折返，单靠 :math:`v_z\ge z/t` 已无法判定哪些电子会出现在观测点。

   .. container:: ap-lang ap-lang-en

      In the 100 ns benchmark pulse, (L3.4) therefore applies only to the first roughly 0.2 ns. As the wall potential develops, electrons slow down and some turn back. Reachability must then account for acceleration along their paths.

   .. container:: ap-lang ap-lang-zh

      :doc:`第四讲 · 开光期间，三种离子怎样积累？ <lesson-04-ion-birth-and-conversion>`

   .. container:: ap-lang ap-lang-en

      :doc:`Lesson 4 · Ion birth and conversion during illumination <lesson-04-ion-birth-and-conversion>`

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 09:15 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 09:44 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 08:35 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

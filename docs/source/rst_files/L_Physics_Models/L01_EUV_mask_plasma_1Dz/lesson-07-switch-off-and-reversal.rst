Lesson 7 · Switch-off and reversal of the wall field
====================================================

.. container:: l01-lesson

   .. raw:: html

      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/lesson.css?v=223edd3ca2">
      <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 第七讲 · 关光瞬间，哪些量会留下？

      100 ns 时，最后一批 EUV 光子离开，掩模还带着正电。想象一个刚在气体中折返、正向掩模飞来的电子。光关掉时，它仍在飞；等它到达掩模，金属才收回这一个电子的电荷。本讲从这个时间差出发，求掩模何时放掉正电，以及离子何时来得及反馈到电场。

   .. container:: ap-lang ap-lang-en

      At 100 ns the EUV pulse ends while the mask is still positively charged. Picture an emitted electron that has just turned in the gas and is moving back to the mask. It is still in flight when the light goes out. The metal recovers its charge only when the electron arrives. This delay lets us distinguish the discharge of the mask from the later response of the ions.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 1　关光改变的是粒子出生率

   .. container:: ap-lang ap-lang-en

      .. rubric:: 1　Switch-off changes the birth rates

   .. container:: ap-lang ap-lang-zh

      沿用 :doc:`第六讲 <lesson-06-pulse-end-profiles>` 的关光前剖面。设 :math:`t_L=100\,\mathrm{ns}`，:math:`\tau=t-t_L` 是关光后的延迟。矩形脉冲结束，气相直接光电离率和光致壁面发射通量同时降到零。对任何一个固定气体薄层，把离子数收支在关光两侧的极短时间内积分：出生、反应和穿过两面的通量都有限，时间区间趋于零，离子数的改变量也趋于零。以 :math:`j` 表示三种正离子中的一种，:math:`n_j` 为数密度，:math:`\Gamma_j` 为向气体取正的法向数通量。没有脉冲力时，原有离子的速度也继承下来。

   .. container:: ap-lang ap-lang-en

      Start with the profiles just before switch-off in :doc:`Lesson 6 <lesson-06-pulse-end-profiles>`. Set :math:`t_L=100\,\mathrm{ns}` and let :math:`\tau=t-t_L` be the delay after switch-off. The direct gas photoionization rate and the wall photoemission flux drop to zero at the end of the rectangular pulse. Integrate the ion balance in a fixed gas layer over a shrinking time interval across the light edge. Birth, reaction and boundary flux rates stay finite, so the change in ion number tends to zero. For any of the three positive-ion species :math:`j`, let :math:`n_j` be its number density and :math:`\Gamma_j` its normal number flux, positive into the gas. In the absence of an impulsive force the ions also retain their velocities.

   .. math::

      \begin{aligned}
      n_j(z,t_L^+)&=n_j(z,t_L^-),\\
      \Gamma_j(z,t_L^+)&=\Gamma_j(z,t_L^-),\\
      \sigma_w(t_L^+)&=\sigma_w(t_L^-)\equiv\sigma_L .
      \end{aligned}\tag{L7.1}

   .. container:: ap-lang ap-lang-zh

      上下标 :math:`-`、:math:`+` 标记关光前后的单侧极限。最后一行来自同一个收支道理：只有真的有电荷到达或离开壁面，有限的壁面电流才能逐步改变表面电荷密度 :math:`\sigma_w` （C m⁻²）。TS 用关光时每个物理网格中的离子数、法向动量和二阶矩接续输运，同时保存壁射电子和气生电子的能谱。

   .. container:: ap-lang ap-lang-en

      The superscripts :math:`-` and :math:`+` indicate the two one-sided limits. The last line follows from charge balance: finite electron and ion currents change the surface charge density :math:`\sigma_w` (C m⁻²) over time. TS initializes transport from the ion number, normal momentum and second moment in each physical cell, and carries forward the energy spectra of wall-emitted and gas-born electrons.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 2　为什么关光后仍会产生离子？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 2　How can ions still be born in the dark?

   .. container:: ap-lang ap-lang-zh

      取一个在照光时由气相光电离产生的初级电子。它可能到 :math:`t_L+\tau` 才首次碰撞。若出生在 :math:`t_b\in[0,t_L]`，它的飞行年龄 :math:`s=t_L+\tau-t_b` 就在 :math:`[\tau,t_L+\tau]` 内。把所有这些出生时刻加起来即可得到余留首碰率。设 :math:`Q(z)` 是照光时的光源因子（m⁻⁵ s⁻¹），:math:`\sigma_2` 是产生分子离子与初级电子的光电离事件截面（m²），:math:`K(z,s)` 为计入从光源到达 :math:`z` 的几何概率后的首碰年龄密度（s⁻¹），见 :ref:`论文式（2） <l01-eq-birthkernel>`。

   .. container:: ap-lang ap-lang-en

      Consider a primary electron born by gas photoionization during the pulse. Its first collision can occur at :math:`t_L+\tau`. A birth at :math:`t_b\in[0,t_L]` has a flight age :math:`s=t_L+\tau-t_b` between :math:`\tau` and :math:`t_L+\tau`. Sum over these births to obtain the residual first-collision rate. Here :math:`Q(z)` is the illuminated optical source factor (m⁻⁵ s⁻¹), :math:`\sigma_2` the molecular photoionization event cross section (m²), and :math:`K(z,s)` the first-collision age density including geometrical reachability (s⁻¹), as in :ref:`manuscript Eq. (2) <l01-eq-birthkernel>`.

   .. math::

      R_{\rm first}(z,\tau)
      =Q(z)\sigma_2\int_{\tau}^{t_L+\tau}K(z,s)\,ds .\tag{L7.2}

   .. container:: ap-lang ap-lang-zh

      乘上首碰产生某一离子的分支概率，就是该离子的延迟体源（m⁻³ s⁻¹）。随 :math:`\tau` 增大，积分下限提高，短飞行年龄的贡献逐渐退出。气体中已有的 :math:`\mathrm{H_2^+}` 也继续向 :math:`\mathrm{H_3^+}` 转化。

   .. container:: ap-lang ap-lang-en

      Multiply by the probability that the first collision produces a given ion to obtain its delayed volume source (m⁻³ s⁻¹). As :math:`\tau` increases, younger flight ages drop out of the integral. Molecular ions already present can also continue converting from :math:`\mathrm{H_2^+}` to :math:`\mathrm{H_3^+}`.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 3　第一只钟：掩模何时放掉正电？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 3　First clock: when is the positive surface charge exhausted?

   .. container:: ap-lang ap-lang-zh

      **AB 与 TS 在这里分叉。** AB 把电子回返视作比离子输运快得多的调整，从余辉开始即取 :math:`n_e^{\rm AB}=n_i^{\rm AB}`。例如在首个格心 :math:`z=0.041\,\mathrm{mm}`，照光末端 AB 的电子密度为 19.59，TS 为 19.55，PIC 为 22.76（单位 10¹⁵ m⁻³）。若立刻把 AB 的同一离子状态代入准中性公式，电子密度变为 0.64。这个跳变是更换电子闭合的结果；真实电子飞到壁面需要时间。

   .. container:: ap-lang ap-lang-en

      **AB and TS diverge here.** AB treats electron return as rapid on the ion transport timescale and imposes :math:`n_e^{\rm AB}=n_i^{\rm AB}` upon entering the afterglow. At the first cell center, :math:`z=0.041\,\mathrm{mm}`, the illuminated endpoint electron densities are 19.59 (AB), 19.55 (TS), and 22.76 (PIC), in units of 10¹⁵ m⁻³. Applying the AB quasineutral closure to the same ion state gives 0.64. This jump comes from changing the electron closure. The physical return to the mask takes finite flight time.

   .. container:: ap-lang ap-lang-zh

      TS 从剩余正电荷 :math:`\sigma_L=\epsilon_0E_w(t_L)=5.336\times10^{-7}\,\mathrm{C\,m^{-2}}` 出发。这里 :math:`E_w` 是壁外朝气体为正的电场，:math:`\epsilon_0` 为真空介电常数。设 :math:`G_i^L` 为关光时离子入壁通量，:math:`G_e^0=n_bv_T\sqrt{2/\pi}` 为模型的零势垒电子库入壁通量，两者都按入壁量取正（m⁻² s⁻¹）。:math:`n_b` 是匹配位置的离子密度，:math:`v_T=\sqrt{eV_s/m_e}` 为电子热速，:math:`e` 为元电荷，:math:`m_e` 为电子质量，:math:`V_s=3\,\mathrm V`。电子库之外还有正在折返的壁射电子。

   .. container:: ap-lang ap-lang-en

      TS starts with a positive surface charge :math:`\sigma_L=\epsilon_0E_w(t_L)=5.336\times10^{-7}\,\mathrm{C\,m^{-2}}`. Here :math:`E_w` is the wall field, positive toward the gas, and :math:`\epsilon_0` is the vacuum permittivity. Let :math:`G_i^L` be the ion arrival flux at switch-off and :math:`G_e^0=n_bv_T\sqrt{2/\pi}` the model's zero-barrier reservoir electron flux. Both are positive arrival rates (m⁻² s⁻¹). The matching density is :math:`n_b`, and the electron thermal speed is :math:`v_T=\sqrt{eV_s/m_e}` with elementary charge :math:`e`, electron mass :math:`m_e` and :math:`V_s=3\,\mathrm V`. Electrons previously emitted by the wall can return in addition to the reservoir arrivals.

   .. math::

      \begin{aligned}
      \sigma_w(\tau)&=\sigma_L+e(G_i^L-G_e^0)\tau
                        -e\mathcal F_{\rm ret}(\tau),\\
      \sigma_w(\tau_r)&=0,\qquad \tau_r=0.745\ \mathrm{ns}.
      \end{aligned}\tag{L7.3}

   .. container:: ap-lang ap-lang-zh

      式（L7.3）用于寻找第一次过零。:math:`\mathcal F_{\rm ret}(\tau)` 是关光后截至 :math:`\tau` 回到壁面的壁射电子累积面数（m⁻²），可用关光时的势形估计每条轨道的往返时间再计数。例如一个电子在关光前 0.8 ns 发出，往返需 1.2 ns，就在关光后 0.4 ns 计入。过零时，累计到壁的电子比离子恰好多 :math:`\sigma_L/e=3.33\times10^{12}\,\mathrm{m^{-2}}`。在本算例，这发生在开光后 100.745 ns。过零指表面电荷和壁外法向电场换号；各高度的电势不必同时为零。

   .. container:: ap-lang ap-lang-en

      Use (L7.3) to find the first zero. The return fluence :math:`\mathcal F_{\rm ret}(\tau)` (m⁻²) counts wall-emitted electrons whose round trips, estimated in the switch-off potential, finish within the next :math:`\tau`. For example, a flight beginning 0.8 ns before switch-off and lasting 1.2 ns contributes at a delay of 0.4 ns. At the zero the accumulated electron arrivals exceed the ion arrivals by :math:`\sigma_L/e=3.33\times10^{12}\,\mathrm{m^{-2}}`. This occurs at 100.745 ns after turn-on in this case. It marks reversal of surface charge and normal field at the wall. The potential at each height need not vanish at that instant.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 4　第二只钟：离子何时参与场的反馈？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 4　Second clock: when can ion motion feed back on the field?

   .. container:: ap-lang ap-lang-zh

      把第四讲的 AB 关光前总离子密度代入以下匹配条件。匹配高度 :math:`z_b` 取为用当地密度估计的三个德拜长度；对本算例求根，得 :math:`z_b=1.327\,\mathrm{mm}`、:math:`n_b=8.480\times10^{14}\,\mathrm{m^{-3}}`。TS 用质子等离子体角频率的倒数作反馈时标，:math:`m_p` 为质子质量。

   .. container:: ap-lang ap-lang-en

      Use the AB total ion density from just before switch-off to set a matching height :math:`z_b` at three local Debye lengths. The scalar root gives :math:`z_b=1.327\,\mathrm{mm}` and :math:`n_b=8.480\times10^{14}\,\mathrm{m^{-3}}` in the benchmark. TS chooses the inverse proton plasma angular frequency as the feedback timescale, with proton mass :math:`m_p`.

   .. math::

      \begin{aligned}
      n_b&=n_i^{\rm AB}(z_b,t_L^-),\qquad
      z_b=3\sqrt{\frac{\epsilon_0V_s}{en_b}},\\
      \tau_i&=\sqrt{\frac{\epsilon_0m_p}{e^2n_b}}
             =26.084\ \mathrm{ns}.
      \end{aligned}\tag{L7.4}

   .. container:: ap-lang ap-lang-zh

      因此，从开光后 100.745 ns 到 126.084 ns，壁外的场已指向掩模，TS 仍以冻结的离子背景 :math:`N_{\rm bg}` 估计负鞘。这里冻结的是用于计算场的离子密度。离子轨迹仍在给定场中推进；到 :math:`\tau_i` 才把移动后的离子分布和入壁通量反馈到场与充电方程。两只钟都是模型时标。

   .. container:: ap-lang ap-lang-en

      Between 100.745 and 126.084 ns after turn-on the wall field has reversed, while TS uses a frozen ion background :math:`N_{\rm bg}` to estimate the negative sheath. The field calculation uses the fixed ion density. Ion trajectories continue to advance in the prescribed field. At :math:`\tau_i` their updated spatial distribution and wall flux begin to feed back into Poisson's equation and wall charging. Both delays are model timescales.

   .. container:: ap-lang ap-lang-zh

      为什么负鞘内的电子密度会下降？设电子库、当地和壁面电势分别为 :math:`\phi_b,\phi,\phi_w`，该阶段电子的热电压为 :math:`T` （V）。定义当地势降 :math:`\psi=(\phi_b-\phi)/T` 和总壁面势垒 :math:`B=(\phi_b-\phi_w)/T`。往壁面走时，势降上升，麦克斯韦电子群减至原来的 :math:`e^{-\psi}`；朝外返回的电子只占由剩余势垒 :math:`B-\psi` 许可的一段法向速度区间。对该区间积分，再在库中归一化，得到

   .. container:: ap-lang ap-lang-en

      Why does electron density fall in the negative sheath? Write :math:`\phi_b,\phi,\phi_w` for the reservoir, local, and wall potentials, and :math:`T` (V) for the electron thermal voltage in this stage. Define the local drop :math:`\psi=(\phi_b-\phi)/T` and wall barrier :math:`B=(\phi_b-\phi_w)/T`. Toward the wall the Maxwellian population is reduced by the factor :math:`e^{-\psi}`. Returning electrons occupy only the range of normal velocities allowed by the remaining barrier :math:`B-\psi`. Integrate over that range and normalize at the reservoir to obtain

   .. math::

      \frac{n_e}{N_{\rm bg}}=e^{-\psi}\,
      \frac{1+\operatorname{erf}\!\sqrt{B-\psi}}{1+\operatorname{erf}\!\sqrt B},
      \qquad 0\le\psi\le B .\tag{L7.5}

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/switch-off-frozen.svg
      :alt: Frozen-ion closure for three illustrative barriers. Density falls from the reservoir toward the wall, with stronger depletion for a higher barrier.
      :width: 28.125em
      :align: center

   .. container:: ap-lang ap-lang-zh

      **图 1.** 沿任一条线从左向右读，是从库中 :math:`\psi=0` 读到壁面 :math:`\psi=B`。横轴表示已经历的电势降份额；要换成米，还需由场解得到 :math:`\psi(z)`。例如取教学值 :math:`B=1`，走过一半势降时仍有 :math:`0.554N_{\rm bg}` 的电子，到壁面只剩 :math:`0.200N_{\rm bg}`。式（L7.5）给出冻结离子近似的背景解。论文在关光后约 0.5 和 1 ns 保存的两个近壁样本，另以含钌表面相互作用的局部电子轨道计算密度和通量。

      可在 `100 ns 的电子密度图 <maps/illuminated-electrons.html?quantity=inverse-electrons&l01-t-ns=100#comparison>`__ 检查起始格心，在 :ref:`论文式（26∗） <l01-eq-mat>` 查冻结离子闭合。判读任何余辉样本时，先从绝对时刻减去 100 ns，再与 :math:`\tau_r` 和 :math:`\tau_i` 比较。

   .. container:: ap-lang ap-lang-en

      **Figure 1.** Read each curve from the reservoir (:math:`\psi=0`) toward the wall (:math:`\psi=B`). The horizontal axis measures the fraction of the voltage drop traversed. A field solution supplies :math:`\psi(z)` to convert this coordinate to meters. For the illustrative barrier :math:`B=1`, density is :math:`0.554N_{\rm bg}` halfway through the potential drop and :math:`0.200N_{\rm bg}` at the wall. Equation (L7.5) gives the frozen-ion background closure. At the two saved near-wall samples around 0.5 and 1 ns after switch-off, the paper additionally uses a local electron-orbit calculation with ruthenium surface interactions for density and flux.

      Inspect the initial cell in the `100 ns electron density profiles <maps/illuminated-electrons.html?quantity=inverse-electrons&l01-t-ns=100#comparison>`__. Find the frozen-ion closure in :ref:`manuscript Eq. (26∗) <l01-eq-mat>`. To interpret an afterglow sample, subtract 100 ns from its absolute time before comparing it with :math:`\tau_r` and :math:`\tau_i`.

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 08:59 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

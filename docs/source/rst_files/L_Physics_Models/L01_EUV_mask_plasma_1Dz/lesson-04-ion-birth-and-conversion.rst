Lesson 4 · Ion birth and conversion during illumination
=======================================================

.. container:: l01-lesson

   .. raw:: html

      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/lesson.css">
      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/beams.css">
      <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 第四讲 · 开光期间，三种离子怎样积累？

      在离掩模 0.50 mm 处，假设气体每秒产生同样多向左、向右运动的质子。开光 100 ns 后，这里的净通量会是零吗？答案取决于两群质子各自能从多远的地方飞到这里。先算清这个例子，再加入分子离子的转化，就能从同一批粒子得到三个物种的密度、通量和平均速度。

   .. container:: ap-lang ap-lang-en

      At 0.50 mm above the mask, suppose the gas produces equal numbers of protons moving in each direction every second. Is the net flux there zero after 100 ns of illumination? It depends on how far away a proton in each stream could have been born. Once we can count those births, we can include molecular conversion and calculate the density, flux, and drift of all three ion species.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 1　沿质子轨迹倒推，能回到哪里？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 1　How far back can a proton be traced?

   .. container:: ap-lang ap-lang-zh

      掩模在 :math:`z=0`，正方向指向气体。开光前气体中没有离子，开光后整个光源区 :math:`0\lt z\lt S` 都能产生离子，:math:`S=40\,\mathrm{mm}` 是理论模型的光源上沿。AB 解析基准近似让离子保持出生时的法向速度 :math:`w`。在时刻 :math:`t` 看到一个年龄为 :math:`a` 的质子，它的出生高度必为 :math:`z_b=z-wa`。出生时刻不能早于开光，出生位置也要在气体光源中。因此最大可达年龄 :math:`a_*` 为

   .. container:: ap-lang ap-lang-en

      The mask is at :math:`z=0` and positive velocity points into the gas. The gas initially contains no ions. After turn-on, ions can be born anywhere in :math:`0\lt z\lt S`, where :math:`S=40\,\mathrm{mm}` is the upper edge of the model's optical source. In the analytical baseline (AB) an ion keeps its normal birth velocity :math:`w`. A proton of age :math:`a` at height :math:`z` and time :math:`t` must have been born at :math:`z_b=z-wa`. Its birth must lie inside the source and after turn-on. Its maximum possible age :math:`a_*` is therefore

   .. math::

      a_*(z,w,t)=
      \begin{cases}
      \min(t,z/w), & w>0,\\
      \min(t,(S-z)/|w|), & w\lt0,\\
      t, & w=0 .
      \end{cases}\tag{L4.1}

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/ion-characteristics.svg
      :alt: Birth height against ion age. The outward stream reaches the mask when traced back, while the inward stream reaches turn-on inside the gas.
      :width: 29.5em
      :align: center

   .. container:: ap-lang ap-lang-zh

      **图 1.** 从左端同一观测高度出发，向右读表示向过去追溯。离壁运动的质子越早出生，出生点就越靠近掩模。到达掩模后，再沿虚线回推就进入金属，那里没有气相出生。向壁运动的质子则来自更高处，图中这一束一直能追溯到开光。

   .. container:: ap-lang ap-lang-en

      **Figure 1.** Both lines start at the observation height. Read to the right to look further into the past. For an outward-moving proton, earlier births lie closer to the mask. The dotted extension enters the metal, where gas-phase births are impossible. The inward stream comes from higher in the gas and, in this example, can be traced all the way back to turn-on.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 2　两束出生得一样多，为什么会有净通量？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 2　How can equal birth rates give a net flux?

   .. container:: ap-lang ap-lang-zh

      取均匀、恒定的质子总出生率 :math:`q` （m⁻³ s⁻¹）。两束各占一半，速度为 :math:`+v` 和 :math:`-v`。选在离光源上沿足够远的位置，使 :math:`S-z>vt`，向壁束能积累 :math:`t`，离壁束只能积累 :math:`a_+=\min(t,z/v)`。出生率乘可达时长给出每束密度；再按运动方向加权，就得到带符号的法向通量 :math:`\Gamma_z` 和平均速度 :math:`u_z`。

   .. container:: ap-lang ap-lang-en

      Take a uniform, constant total proton birth rate :math:`q` (m⁻³ s⁻¹). Half the births have velocity :math:`+v` and half have :math:`-v`. Choose a point far enough from the upper source edge that :math:`S-z>vt`. The inward stream accumulates for :math:`t` and the outward stream for :math:`a_+=\min(t,z/v)`. Birth rate times reachable duration gives each density. Weight those densities by their signed velocities to obtain the normal flux :math:`\Gamma_z` and drift :math:`u_z`.

   .. math::

      \begin{aligned}
      n_+&=\tfrac12 q a_+,\qquad n_-=\tfrac12 qt,\\
      n&=n_++n_-,\\
      \Gamma_z&=v(n_+-n_-),\qquad u_z=\Gamma_z/n .
      \end{aligned}\tag{L4.2}

   .. container:: ap-lang ap-lang-zh

      用 :math:`v=10\,\mathrm{km\,s^{-1}}` 做一个算得出的例子。100 ns 内可飞行 1 mm。在 0.50 mm 处，离壁束只能积累 50 ns，向壁束却有 100 ns，故 :math:`n=0.75qt`、:math:`u_z=-v/3`。把滑块拖到 1 mm，留意是哪一束的密度在增长，以及净通量何时消失。

   .. container:: ap-lang ap-lang-en

      For illustration set :math:`v=10\,\mathrm{km\,s^{-1}}`. A proton travels 1 mm in 100 ns. At 0.50 mm the outward stream has 50 ns of births and the inward stream has 100 ns, giving :math:`n=0.75qt` and :math:`u_z=-v/3`. Move the slider to 1 mm. Watch which density grows and where the flux cancels.

   .. raw:: html

      <div class="l01-beams-demo"></div>
      <script src="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/beams.js" defer></script>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 3　给每批分子离子加上转化概率

   .. container:: ap-lang ap-lang-en

      .. rubric:: 3　Weight each molecular-ion cohort by its age

   .. container:: ap-lang ap-lang-zh

      一个光子可以直接产生 :math:`\mathrm{H_2^+}`。这个离子与背景氢分子反应后，正电荷由 :math:`\mathrm{H_3^+}` 携带。本模型中它是 :math:`\mathrm{H_3^+}` 的来源。基准气压 5 Pa 下，转化频率近似为常数 :math:`\nu=2.73\times10^6\,\mathrm{s^{-1}}`。年龄为 :math:`a` 的一批母离子中，仍为母离子的比例为 :math:`e^{-\nu a}`，其余已转化。

   .. container:: ap-lang ap-lang-en

      Direct photoionization can produce :math:`\mathrm{H_2^+}`. After it reacts with background hydrogen, :math:`\mathrm{H_3^+}` carries its charge. This reaction supplies the triatomic ions in the model. At the benchmark pressure of 5 Pa the conversion frequency is approximately constant at :math:`\nu=2.73\times10^6\,\mathrm{s^{-1}}`. A fraction :math:`e^{-\nu a}` of a cohort of age :math:`a` is still molecular hydrogen ions; the remainder has converted.

   .. math::

      \begin{gathered}
      \mathrm{H_2^+ + H_2 \longrightarrow H_3^+ + H},\\
      W_\nu(a_*)=\int_0^{a_*}e^{-\nu a}\,da
      =\frac{1-e^{-\nu a_*}}{\nu},\qquad W_0(a_*)=a_* .
      \end{gathered}\tag{L4.3}

   .. container:: ap-lang ap-lang-zh

      刚开光就产生的那批母离子，到 100 ns 时约有 23.9% 已转化。持续开光时，还有许多较年轻的离子。所以对连续出生的粒子要沿年龄积分。式（L4.3）的 :math:`W_\nu` 是母离子的有效积累时长，单位为秒。AB 让子离子沿原轨迹继续运动，子离子的有效时长就是 :math:`a_*-W_\nu`。两者相加回到 :math:`a_*`，每次转化仍只留下一个正离子。

   .. container:: ap-lang ap-lang-en

      By 100 ns about 23.9% of the cohort born at turn-on has converted. Continuous illumination also supplies younger ions, so we integrate over ages. In (L4.3), :math:`W_\nu` is the effective time in seconds for accumulating parent ions. AB lets the daughter continue on the same path, giving it the complementary time :math:`a_*-W_\nu`. The two weights add to :math:`a_*` because each conversion preserves one positive ion.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 4　把出生通道相加，得到 AB 的三个剖面

   .. container:: ap-lang ap-lang-en

      .. rubric:: 4　Add the birth channels to obtain the three AB profiles

   .. container:: ap-lang ap-lang-zh

      实际出生速度有一个分布。记 :math:`\langle\cdot\rangle_k` 为对通道 :math:`k` 的出生速度分布取平均，:math:`k=p,d,m` 分别表示单质子通道、双质子通道和分子离子通道。用一般频率 :math:`\lambda` 表示零损失或以 :math:`\nu` 转化。对刚才的可达时长取平均得到 :math:`D` （秒）；用速度再加权得到 :math:`M` （米）。

   .. container:: ap-lang ap-lang-en

      The actual birth velocities have a distribution. Write :math:`\langle\cdot\rangle_k` for an average over the birth velocities of channel :math:`k`. The labels :math:`p,d,m` denote single-proton, double-proton, and molecular recoil. Use :math:`\lambda=0` for no loss or :math:`\lambda=\nu` for conversion. Averaging the reachable durations gives :math:`D` in seconds. Weighting the same durations by velocity gives :math:`M` in meters.

   .. math::

      D_k^\lambda=\big\langle W_\lambda(a_*)\big\rangle_k,\qquad
      M_k^\lambda=\big\langle w W_\lambda(a_*)\big\rangle_k .\tag{L4.4}

   .. container:: ap-lang ap-lang-zh

      沿用 :doc:`第二讲 <lesson-02-photon-sources>` 的光源因子 :math:`Q(z)`，即氢分子密度乘入射和反射光子通量之和。乘上事件截面 :math:`\sigma_p,\sigma_{pp},\sigma_2` （m²），分别得到产生一个质子、两个质子和一个分子离子的事件率。光学薄近似允许沿短轨迹使用当地的 :math:`Q`。还有一项延迟出生：分子光电离释放的电子首次碰撞时，以概率 :math:`b_p` 或 :math:`b_2` 产生慢质子或慢分子离子。:math:`J_\lambda` 是这类离子的有效积累时长。

   .. container:: ap-lang ap-lang-en

      Use the optical factor :math:`Q(z)` from :doc:`Lesson 2 <lesson-02-photon-sources>`, the neutral density times the combined incident and reflected photon flux. Multiply by the event cross sections :math:`\sigma_p,\sigma_{pp},\sigma_2` (m²) for the rates of producing one proton, two protons, or one molecular ion per event. The optically thin approximation allows the local value of :math:`Q` along short trajectories. There is also delayed production. An electron released by molecular photoionization can produce a slow proton or molecular ion at its first collision, with probabilities :math:`b_p` and :math:`b_2`, respectively. :math:`J_\lambda` is the effective accumulation time for those slow ions.

   .. raw:: html

      <details class="l01-birth-delay"><summary><span class="ap-lang ap-lang-zh">展开推导 · 首次碰撞为何引入另一个时间积分？</span><span class="ap-lang ap-lang-en">Derivation · Why does the first collision introduce another time integral?</span></summary>

   .. container:: ap-lang ap-lang-zh

      先让初级光电子飞行 :math:`s` 秒。它以恒定频率 :math:`\beta` 发生首次碰撞，概率密度为 :math:`\beta e^{-\beta s}`。电子速率为 :math:`v_g`，速度与正法向夹角为 :math:`\theta`。指示函数 :math:`\mathbf 1_{(0,S)}` 在倒推出生点位于光源内时取 1，其他位置取 0；角括号表示对发射方向平均。于是 :math:`K(z,s)` （s⁻¹）给出可达光电子的首碰时间权重。对恒定光源，延迟 :math:`s` 后还留下 :math:`t-s` 供次生离子积累，再对所有可能延迟求和。

   .. container:: ap-lang ap-lang-en

      First let the primary photoelectron fly for :math:`s` seconds. At a constant first-collision frequency :math:`\beta`, the probability density of this delay is :math:`\beta e^{-\beta s}`. Its speed is :math:`v_g` and its angle to the positive normal is :math:`\theta`. The indicator :math:`\mathbf 1_{(0,S)}` is one if the traced birth lies in the optical source and zero otherwise. Averaging it over emission directions gives the geometrical factor in the first-collision kernel :math:`K(z,s)` (s⁻¹). With a constant light source, a delay :math:`s` leaves :math:`t-s` for the secondary ions to accumulate. Sum over the possible delays.

   .. math::

      \begin{aligned}
      K(z,s)&=\beta e^{-\beta s}\big\langle\mathbf 1_{(0,S)}
         (z-v_gs\cos\theta)\big\rangle_\Omega,\\
      J_\lambda(z,t)&=\int_0^t K(z,s)W_\lambda(t-s)\,ds .
      \end{aligned}\tag{L4.5}

   .. raw:: html

      </details>

   .. container:: ap-lang ap-lang-zh

      下标 :math:`p,2,3` 分别表示 :math:`\mathrm{H^+,H_2^+,H_3^+}`。先数每种离子能留下多少，再用同一批粒子的速度求通量。AB 将首碰产生的慢离子的定向通量近似为零。

   .. container:: ap-lang ap-lang-en

      Subscripts :math:`p,2,3` stand for :math:`\mathrm{H^+,H_2^+,H_3^+}`. Count the survivors of each species and weight those same particles by velocity for the flux. AB assigns zero directed flux to the slow ions born in first collisions.

   .. math::

      \begin{aligned}
      n_p/Q&=\sigma_pD_p^0+2\sigma_{pp}D_d^0+\sigma_2 b_pJ_0,\\
      n_2/(Q\sigma_2)&=D_m^\nu+b_2J_\nu,\\
      n_3/(Q\sigma_2)&=D_m^0-D_m^\nu+b_2(J_0-J_\nu).
      \end{aligned}\tag{L4.6}

   .. math::

      \begin{aligned}
      \Gamma_p/Q&=\sigma_p M_p^0+2\sigma_{pp} M_d^0,\\
      \Gamma_2/(Q\sigma_2)&=M_m^\nu,\\
      \Gamma_3/(Q\sigma_2)&=M_m^0-M_m^\nu,\\
      u_j&=\Gamma_j/n_j\quad(n_j>0).
      \end{aligned}\tag{L4.7}

   .. container:: ap-lang ap-lang-zh

      例如，:math:`2\sigma_{pp}` 中的 2 数的是一次事件出生的两个质子。另一个检查是把后两种密度相加：转化项逐项抵消，AB 给出 :math:`n_2+n_3=Q\sigma_2(D_m^0+b_2J_0)`。再加 :math:`n_p` 就是总正离子密度 :math:`n_i` （m⁻³）。通量的单位是 m⁻² s⁻¹，平均速度的单位是 m s⁻¹。

   .. container:: ap-lang ap-lang-en

      The factor two in :math:`2\sigma_{pp}` counts two protons in one event. As a second check, add the molecular densities. The conversion terms cancel, giving :math:`n_2+n_3=Q\sigma_2(D_m^0+b_2J_0)` in AB. Add :math:`n_p` for the total positive-ion density :math:`n_i` (m⁻³). Flux is in m⁻² s⁻¹ and drift is in m s⁻¹.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 5　AB 与 TS 的分叉：让电场改变离子轨迹

   .. container:: ap-lang ap-lang-en

      .. rubric:: 5　Where AB and TS diverge: ion acceleration

   .. container:: ap-lang ap-lang-zh

      当掩模附近出现向外的电场，正离子会加速。TS 半解析模型保留上述出生通道，用给定的开光期电场 :math:`E_z` 推进每个离子的位置 :math:`Z` 和法向速度 :math:`V`。离子带一个元电荷 :math:`e`，:math:`m_j` 是该物种的质量。转化时子离子在反应处出生并取得新的速度；撞到掩模的轨迹终止。近壁离子若比前方离子加速更快，就能追上前方离子，使局部密度升高，同时净流动仍指向气体。

   .. container:: ap-lang ap-lang-en

      A positive ion accelerates when an outward field develops near the mask. The trajectory-corrected semi-analytical model (TS) keeps the same birth channels and advances ion position :math:`Z` and normal velocity :math:`V` in the prescribed illuminated-phase field :math:`E_z`. Each ion carries one elementary charge :math:`e` and has species mass :math:`m_j`. A daughter starts at the reaction site with a new velocity, and an ion is removed when it hits the mask. If ions nearer the mask accelerate faster than those ahead, they can catch up. This raises the local density even as the ions flow outward.

   .. math::

      \begin{aligned}
      \dot Z&=V,\qquad m_j\dot V=eE_z(Z,t),\\
      (n_{j,i},\Gamma_{j,i})&=\frac{1}{\Delta z_i}
      \int\chi_j W_i(Z)\,(1,V)\,d\mathcal B .
      \end{aligned}\tag{L4.8}

   .. container:: ap-lang ap-lang-zh

      怎样读第二行？把每批出生的离子数按单位面积记为 :math:`d\mathcal B` （m⁻²）。:math:`\chi_j` 选出观测时仍存活且属于物种 :math:`j` 的部分，:math:`W_i(Z)` 给出落入第 :math:`i` 个网格的权重。用该格宽度 :math:`\Delta z_i` 去除，得到格内密度；同一权重再乘当时的 :math:`V`，就得到格内通量。两者之比仍是平均速度。

      **对照一个实际格心。** 在关光前一刻（100 ns）、距掩模 1.335 mm 处，:math:`n_i` 按 AB、TS、PIC 的次序分别为 0.848、1.225、1.232（单位 10¹⁵ m⁻³）。同一点的 :math:`\mathrm{H_2^+}` 法向速度分别为 −0.0025、+4.28、+4.67 km/s。密度只告诉我们这里聚集了多少粒子；速度的符号还表明 TS 在这个格心给出了 PIC 看到的向外流动。

      查看 100 ns 的 `总离子密度剖面 <maps/on-i-density.html?l01-t-ns=100#l01-on-i-density-comparison>`__ 和 `分子离子速度剖面 <maps/on-m-velocity.html?l01-t-ns=100#l01-on-m-velocity-comparison>`__。对照论文可从 :ref:`双束例子（18） <l01-eq-twobeam>`、:ref:`出生积分（2） <l01-eq-birthkernel>`、:ref:`AB 密度（3∗） <l01-eq-onions>` 或 :ref:`TS 轨迹矩（4∗） <l01-eq-raymom>` 进入。

   .. container:: ap-lang ap-lang-en

      To read the second line, take :math:`d\mathcal B` as the number born in a cohort per unit area (m⁻²). The factor :math:`\chi_j` selects survivors belonging to species :math:`j` at observation. The weight :math:`W_i(Z)` assigns their positions to cell :math:`i`. Divide by the cell width :math:`\Delta z_i` for density. Use the same weights multiplied by the current :math:`V` for flux. Their ratio gives the cell's drift.

      **One sampled cell.** Just before switch-off (100 ns), 1.335 mm above the mask, AB, TS, and PIC give total densities of 0.848, 1.225, and 1.232 in units of 10¹⁵ m⁻³. At the same cell the :math:`\mathrm{H_2^+}` normal drifts are −0.0025, +4.28, and +4.67 km/s. Density measures how many ions have collected there. The sign of the drift also shows that TS recovers the outward motion seen in PIC at this cell.

      Inspect the 100 ns `total ion density profiles <maps/on-i-density.html?l01-t-ns=100#l01-on-i-density-comparison>`__ and `molecular-ion drift profiles <maps/on-m-velocity.html?l01-t-ns=100#l01-on-m-velocity-comparison>`__. See the manuscript's :ref:`two-stream example (18) <l01-eq-twobeam>`, :ref:`birth integrals (2) <l01-eq-birthkernel>`, :ref:`AB densities (3∗) <l01-eq-onions>`, and :ref:`TS moments (4∗) <l01-eq-raymom>`.

   .. container:: ap-lang ap-lang-zh

      :doc:`第五讲 · 电子为什么会折返，反鞘怎样形成？ <lesson-05-electron-return-and-inverse-sheath>`

   .. container:: ap-lang ap-lang-en

      :doc:`Lesson 5 · Electron return and inverse-sheath formation <lesson-05-electron-return-and-inverse-sheath>`

.. Contributor: OpenAI Codex 2026-12-02 09:44 +0800

.. Contributor: OpenAI Codex 2026-12-02 10:13 +0800

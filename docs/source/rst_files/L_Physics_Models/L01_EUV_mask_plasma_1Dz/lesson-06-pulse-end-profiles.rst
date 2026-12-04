Lesson 6 · Profiles just before switch-off
==========================================

.. container:: l01-lesson

   .. raw:: html

      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/lesson.css?v=223edd3ca2">
      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
      <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 第六讲 · 拼出关光前一刻的完整剖面

      在同一束光下，电子密度在掩模附近最高，而总离子密度在离壁一段距离处出现峰值。这两种分布怎样同时形成？把时刻固定在 :math:`t_L^-=100\,\mathrm{ns}^-`，也就是开光阶段的最后一刻。在同一条由掩模指向气体的 :math:`z` 轴上，把电子、离子、势差和速度逐个放回来。

   .. container:: ap-lang ap-lang-en

      Under the same illumination the electron density is highest near the mask, while the positive-ion density peaks some distance away. How can both profiles arise? Freeze the pulse at :math:`t_L^-=100\,\mathrm{ns}^-`, just before switch-off. Put the electrons, ions, potential difference and drift on a common height axis :math:`z` pointing from the mask into the gas.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 1　向外运动的一层离子为什么会变密？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 1　How can an outward-moving layer become denser?

   .. container:: ap-lang ap-lang-zh

      跟着一小层同时出生、初始法向速度均为 :math:`w` 的离子。AB 让它们以出生速度飞行。TS 则用 :doc:`第五讲 <lesson-05-electron-return-and-inverse-sheath>` 的离子驱动场 :math:`E_{\rm d}` 推进轨迹。取一小段时间 :math:`\delta t`，在离子的出生高度 :math:`\xi` 和出生时刻 :math:`t_b` 展开其位置 :math:`Z`。设 :math:`m_s` 是该离子质量，:math:`e` 是正的元电荷。

   .. container:: ap-lang ap-lang-en

      Follow a small layer of ions born at the same time with normal velocity :math:`w`. AB keeps their birth velocities. TS advances them in the ion-driving field :math:`E_{\rm d}` from :doc:`Lesson 5 <lesson-05-electron-return-and-inverse-sheath>`. Write the position :math:`Z` a short time :math:`\delta t` after birth as an expansion about birth height :math:`\xi` and time :math:`t_b`. Here :math:`m_s` is the ion mass and :math:`e` the positive elementary charge.

   .. math::

      \begin{aligned}
       Z&\simeq \xi+w\,\delta t+
         \frac{eE_{\rm d}(\xi,t_b)}{2m_s}\,\delta t^2,\\
       \frac{\partial Z}{\partial \xi}&\simeq
       1+\frac{e}{2m_s}\,\partial_\xi E_{\rm d}(\xi,t_b)\,\delta t^2 .
      \end{aligned}\tag{L6.1}

   .. container:: ap-lang ap-lang-zh

      近壁场向外且随高度减弱，后面的离子比前面的离子加速更快。于是层宽从 :math:`d\xi` 缩为 :math:`dZ`。在轨迹相交前，若这小段时间内没有反应或撞壁，单位面积的粒子数守恒，层内密度就按 :math:`d\xi/dZ` 增大。正的平均速度与正在增长的密度峰因此可以共存。式（L6.1）只解释局部压缩。求 100 ns 剖面时，TS 沿时变场推进各批轨迹，再叠加实际出生时间、反冲速度与转化。

   .. container:: ap-lang ap-lang-en

      The outward field weakens with height, so ions at the back accelerate more strongly than those at the front. A layer initially of width :math:`d\xi` shrinks to :math:`dZ`. Before trajectories cross and in the absence of reactions or wall losses over this short interval, particle number per unit area is conserved. The layer density grows by the factor :math:`d\xi/dZ`. An outward drift can therefore coexist with a growing density peak. Equation (L6.1) explains this local compression. To compute the 100 ns profiles, TS propagates trajectories through the time-dependent field and sums over actual birth times, recoil velocities, and conversions.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 2　由同一批离子求密度、通量与漂移

   .. container:: ap-lang ap-lang-en

      .. rubric:: 2　Count density, flux and drift from the same ions

   .. container:: ap-lang ap-lang-zh

      在宽度为 :math:`\Delta z` 的观测格内，用 :math:`b_{s,k}` 表示第 :math:`k` 批离子在该时刻仍属物种 :math:`s` 且分配到该格的粒子数（每平方米），:math:`V_{s,k}` 是其当时的有号法向速度。密度按粒子数求和，通量多乘一次速度。三种离子均带一个正电荷。

   .. container:: ap-lang ap-lang-en

      For a cell of width :math:`\Delta z`, let :math:`b_{s,k}` be the areal number of ions in cohort :math:`k` that still belong to species :math:`s` and are assigned to that cell. Write :math:`V_{s,k}` for their signed normal velocity at observation. Sum the areal numbers for density, and weight each by its velocity for flux. All three ion species are singly charged.

   .. math::

      \begin{aligned}
       n_s&=\frac{\sum_k b_{s,k}}{\Delta z},\quad
       \Gamma_s=\frac{\sum_k b_{s,k}V_{s,k}}{\Delta z},\\
       u_s&=\Gamma_s/n_s\quad(n_s>0),\quad
       n_i=n_{\mathrm{H}^+}+n_{\mathrm{H}_2^+}+n_{\mathrm{H}_3^+}.
      \end{aligned}\tag{L6.2}

   .. container:: ap-lang ap-lang-zh

      例如，在 1.335 mm 的格心，TS 的三个物种密度分别为 0.199、0.885、0.141（单位 :math:`10^{15}\,\mathrm{m^{-3}}`），所以 :math:`n_i=1.225\times10^{15}\,\mathrm{m^{-3}}`。该格的 :math:`\mathrm H_2^+` 漂移为 +4.28 km/s，乘上这种离子自身的密度得到 :math:`\Gamma_{\mathrm{H}_2^+}\simeq+3.79\times10^{18}\,\mathrm{m^{-2}\,s^{-1}}`。它是气体格心的净流出方向通量。撞向金属的单向通量则要在壁面单独数入射粒子。

   .. container:: ap-lang ap-lang-en

      At the 1.335 mm cell center, for example, the three TS densities are 0.199, 0.885 and 0.141 in units of :math:`10^{15}\,\mathrm{m^{-3}}`. Thus :math:`n_i=1.225\times10^{15}\,\mathrm{m^{-3}}`. The :math:`\mathrm H_2^+` drift is +4.28 km/s there. Multiplying by that species' density gives :math:`\Gamma_{\mathrm{H}_2^+}\simeq+3.79\times10^{18}\,\mathrm{m^{-2}\,s^{-1}}`. This signed flux points outward at a gas cell center. The one-way flux incident on the metal requires a separate count at the wall.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 3　看平均速度，还是看温度？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 3　Drift or temperature?

   .. container:: ap-lang ap-lang-zh

      想象每个粒子的速度都增加同一个常量。整群粒子移动得更快，但相互之间的速度差没有改变。对质量为 :math:`m_s` 的粒子，用 :math:`\langle\cdot\rangle` 表示当地按粒子数加权平均，:math:`\mathbf u` 是三维平均速度。用热电压 :math:`T_s` （V）表示每个自由度的热能，对应的热能用 eV 表示时数值相同。

   .. container:: ap-lang ap-lang-en

      Imagine adding the same constant velocity to every particle. Their mean motion changes, but their velocities relative to each other are unchanged. For particles of mass :math:`m_s` write :math:`\langle\cdot\rangle` for a local particle-weighted average and :math:`\mathbf u` for the three-component mean velocity. Express the thermal scale as :math:`T_s` in volts, numerically equal to the corresponding thermal energy in eV.

   .. math::

      \mathbf u=\langle\mathbf v\rangle,\qquad
      T_s=\frac{m_s}{3e}\left(\langle|\mathbf v|^2\rangle-|\mathbf u|^2\right).\tag{L6.3}

   .. container:: ap-lang ap-lang-zh

      标量温度要计入三个方向的速度散布，仅知道法向漂移和法向二阶矩，还不能确定分子离子的三维标量温度。对电子，AB 直接取发射热电压 :math:`V_s=3\,\mathrm V`。TS 则将气生电子与壁射电子的速度分布相加。记相加后的密度为 :math:`N`、三维数通量为 :math:`\mathbf J`、二阶矩为 :math:`Q_v=(m_e/e)N\langle|\mathbf v|^2\rangle`，其中 :math:`m_e` 是电子质量。另以 :math:`K_T` （V m⁻³）计入从鞘层形成阶段留下的热压除以元电荷的贡献。

   .. container:: ap-lang ap-lang-en

      Scalar temperature requires velocity spread in all three directions. A normal drift and a normal second moment alone cannot determine the molecular ions' three-dimensional temperature. For electrons, AB prescribes the emission thermal voltage :math:`V_s=3\,\mathrm V`. TS adds the velocity distributions of gas-born and wall-emitted electrons. Their combined moments are the density :math:`N`, three-component number flux :math:`\mathbf J`, and second moment :math:`Q_v=(m_e/e)N\langle|\mathbf v|^2\rangle`, where :math:`m_e` is the electron mass. A further term :math:`K_T` (V m⁻³) carries the residual thermal pressure from sheath formation divided by elementary charge.

   .. math::

      \begin{aligned}
       T_e^{\rm AB}&=V_s,\\
       T_e^{\rm TS}&=\frac{Q_v}{3N}
       -\frac{m_e}{3e}\left|\frac{\mathbf J}{N}\right|^2+\frac{K_T}{N}.
      \end{aligned}\tag{L6.4}

   .. container:: ap-lang ap-lang-zh

      式（L6.4）的分母必须用构成这些速度矩的两群电子的 :math:`N`。第五讲通过辅助势求得的 :math:`n_e^{\rm TS}` 属于单独的密度闭合。以 1.335 mm 为例，AB、TS、PIC 的电子温度分别为 3.00、3.36、4.12 eV。

   .. container:: ap-lang ap-lang-en

      The denominator in (L6.4) is the density :math:`N` of the populations that supply those moments. The reported :math:`n_e^{\rm TS}` from the auxiliary potential in Lesson 5 is a separate density closure. At 1.335 mm, AB, TS, and PIC give electron temperatures of 3.00, 3.36, and 4.12 eV, respectively.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 4　在同一条高度轴上读四个剖面

   .. container:: ap-lang ap-lang-en

      .. rubric:: 4　Read four profiles on one height axis

   .. container:: ap-lang ap-lang-zh

      先保持 100 ns 和“近壁”视窗。在图中依次选择总离子密度、:math:`\mathrm H_2^+` 法向速度、电子密度和相对电势；高度轴始终从掩模指向气体。下方可展开格心采样表逐点核对。

   .. container:: ap-lang ap-lang-en

      Keep the 100 ns sample and the near-mask window. Switch from total ion density to :math:`\mathrm H_2^+` normal velocity, electron density, then relative potential. The height axis always points from the mask into the gas. Expand the table under the plot to inspect individual cell-center values.

   .. raw:: html

      <div id="l01-explorer" data-fields="ni,uH2,ne,phi,Te,nHp,nH2,nH3" data-stage="on" data-window="mask" data-time-ns="100" data-atlas="formulas.html" data-diagnostics="diagnostics.html"></div>
      <script defer src="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

   .. container:: ap-lang ap-lang-zh

      **总离子密度和漂移。** TS 和 PIC 的离子密度峰分别落在 1.335 和 1.476 mm 的相邻格心，这两格的 PIC 密度仅差 0.72%。在前一格，AB、TS、PIC 依次给出 :math:`n_i=0.848,\ 1.225,\ 1.232` （单位 10¹⁵ m⁻³），:math:`u_{\mathrm{H}_2^+}=-0.0025,\ +4.28,\ +4.67` km/s。峰的位置和漂移方向共同支持离子受到向外加速的图像。在 0–3 mm 上按格厚积分的总离子密度绝对误差，AB 为 25.1%，TS 为 5.6%。

      **电子密度和势差。** 在同一个 1.335 mm 格心，电子密度依次为 0.855、0.926、1.170（同一密度单位）。TS 的电子密度比 PIC 低约 21%。再选相对电势，参考格心为 :math:`z_r=9.842\,\mathrm{mm}`。在 1.335 mm，AB 与 TS 的离子驱动势差 :math:`\phi(z)-\phi(z_r)` 均约为 :math:`+1.2\times10^{-4}\,\mathrm V`，PIC 为 :math:`-1.00\,\mathrm V`。离子密度峰能在时间累积的轨迹中形成；两个气体格心之间的瞬时势差，仍暴露了开光期场近似的局限。

      切换到全柱时还要留意边界。PIC 在 20 mm 处有接地实体壁；理论允许粒子越过此处，并把气相光源延伸到 40 mm。论文依次给出了 :ref:`轨迹矩（4∗） <l01-eq-raymom>`、:ref:`离子驱动场（8∗） <l01-eq-force>`、:ref:`电子热电压（9∗） <l01-eq-temp>` 和 :ref:`格厚加权比较（16） <l01-eq-bench-error>`。

   .. container:: ap-lang ap-lang-en

      **Ion density and drift.** The TS and PIC ion-density maxima occur in adjacent cells at 1.335 and 1.476 mm. The PIC values in these two cells differ by only 0.72%. At the former cell, AB, TS, and PIC give :math:`n_i=0.848,\ 1.225,\ 1.232` in units of 10¹⁵ m⁻³ and :math:`u_{\mathrm{H}_2^+}=-0.0025,\ +4.28,\ +4.67` km/s. Peak location and drift direction together support the picture of outward acceleration. The thickness-weighted absolute total-ion density error over 0–3 mm is 25.1% in AB and 5.6% in TS.

      **Electron density and voltage.** At the same 1.335 mm cell the electron densities are 0.855, 0.926, and 1.170 in the same density units. The TS value is about 21% below PIC. Switch to the potential relative to :math:`z_r=9.842\,\mathrm{mm}`. At 1.335 mm the AB and TS ion-driving potentials both give :math:`\phi(z)-\phi(z_r)\simeq+1.2\times10^{-4}\,\mathrm V`, against :math:`-1.00\,\mathrm V` in PIC. The density peak develops over a history of ion acceleration. The instantaneous voltage between two gas cells exposes a limitation of the illuminated-field approximation.

      When viewing the full column, recall that PIC has a grounded wall at 20 mm. The theory lets particles pass this height and extends its gas photoionization source to 40 mm. See the manuscript's :ref:`trajectory moments (4∗) <l01-eq-raymom>`, :ref:`ion-driving field (8∗) <l01-eq-force>`, :ref:`electron thermal voltage (9∗) <l01-eq-temp>`, and :ref:`thickness-weighted comparison (16) <l01-eq-bench-error>`.

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 08:58 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

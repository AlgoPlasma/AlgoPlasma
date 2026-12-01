Afterglow proton scalar temperature · 关光余辉质子标量温度
================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How are collisional cooling and a finite residence time reflected in the proton temperature diagnostic?**

.. container:: ap-lang ap-lang-zh

   **碰撞冷却与有限驻留时间如何进入余辉质子温度诊断？**

.. container:: ap-lang ap-lang-en

   Thermal voltage is k_B T/e in volts. Here nₛ weights one species, mₛ is its mass, and the brackets are particle-weighted velocity averages. T_g in a thermal-moment expression is converted from kelvin to volts. τ=t−t_L is time since the pulse ends. ν_m is the momentum relaxation frequency, μ the effective mobility, H the integrated diffusivity (m²), D=dH/dτ the diffusivity (m² s⁻¹), and ξ a source height. AB imposes an absorbing plane at z=0 on the half-space transport kernels.

.. container:: ap-lang ap-lang-zh

   热电压为 k_B T/e（V）。nₛ 是该物种密度，mₛ 为其质量，尖括号是按粒子数加权的速度平均。热矩中的气体温度须从开尔文换成热电压。 τ=t−t_L 是关光后时间，ν_m 为动量弛豫频率，μ 为有效迁移率，H 是积累扩散量（m²），D=dH/dτ 为扩散系数（m² s⁻¹），ξ 为源高度。AB 在半空间核的 z=0 处设吸收平板。

**Manuscript equations · 论文式号**　:ref:`Eq. (17) <l01-eq-momentstart>`, :ref:`Eq. (25) <l01-eq-cxtags>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-off-p-temperature-temp">Thermal moment · 热运动矩</a></li><li><a href="#l01-off-p-temperature-ptlight">Birth-energy moment · 出生热矩</a></li><li><a href="#l01-off-p-temperature-ptdark">Thermal relaxation · 热弛豫</a></li></ol></nav>



.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.css">
   <section class="l01-map-frame" data-model="both">
   <div class="l01-map-bar"><strong><span lang="zh-CN">公式推导</span><span lang="en">Formula derivation</span></strong>
   <select aria-label="Show model"><option value="both">AB + TS</option><option>AB</option><option>TS</option></select>
   <button class="l01-center" type="button"><span lang="zh-CN">回到起点</span><span lang="en">Start</span></button>
   <button class="l01-to-result" type="button"><span lang="zh-CN">最终公式 ↓</span><span lang="en">Results ↓</span></button>
   <button type="button" class="l01-zoom-out" aria-label="Zoom out">−</button><output>100%</output><button type="button" class="l01-zoom-in" aria-label="Zoom in">+</button>
   <button class="l01-fullscreen" type="button"><span lang="zh-CN">全屏</span><span lang="en">Fullscreen</span></button></div>
   <p class="l01-map-hint"><span lang="zh-CN">点击步骤展开演算。拖动平移，滚轮缩放。</span><span lang="en">Click a step to open its derivation. Drag to pan or use the wheel to zoom.</span></p>
   <div class="l01-map-viewport" role="region" tabindex="0" aria-label="Scrollable derivation"><div class="l01-map-surface">
   <div class="l01-start-chain">
   <details class="l01-step" open>
   <summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">从三个方向的热运动定义温度</span><span lang="en">Define temperature from three velocity variances</span></span></summary>
   <div class="l01-body"><span class="l01-equation">T_j=\frac{m_j}{3e}\sum_{d=x,y,z}\!\left(\langle v_d^2\rangle_j-\langle v_d\rangle_j^2\right),\quad n_j&gt;0</span><p><span lang="zh-CN">对同种粒子在同一位置的速度分布作数密度加权平均。每个方向分别扣除平均漂移，三个方向的方差相加，再除以三个自由度并换算成伏特。这里使用热电压 kBT/e。</span><span lang="en">Average with number weights for one species at one location. Subtract each directional drift, sum the three variances and divide by three degrees of freedom. The result is a thermal voltage kBT/e in volts.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">衰减反冲动量并补入热浴方差</span><span lang="en">Relax recoil momentum toward the gas bath</span></span></summary>
   <div class="l01-body"><span class="l01-equation">g_k=e^{-\gamma_k\tau},\quad q_k=\tfrac23 E_{0,k}g_k^2+T_g^{(V)}(1-g_k^2)</span><p><span lang="zh-CN">对出生能量 E₀（数值单位 eV）的第 k 组，固定出生阻力 γₖ，定向速度余 gₖ，能量余 gₖ²。用气体热电压 Tg^(V)=kBTg/e 补齐随机部分，qₖ 为该群每粒子未扣漂移的热矩。</span><span lang="en">For a group born with energy E₀ in eV, hold drag γₖ at its birth value. Directed speed retains fraction gₖ and energy fraction gₖ². Supply the missing variance from the neutral thermal voltage Tg^(V)=kBTg/e. qₖ is its uncentered per-particle thermal moment.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">每个速度组的能量弛豫</span><span lang="en">Energy relaxation by velocity group</span></a> <a href="#orig-a3"><span lang="zh-CN">动量转移率</span><span lang="en">Momentum-transfer rate</span></a> <a href="#orig-a6"><span lang="zh-CN">氢气热浴</span><span lang="en">Hydrogen thermal bath</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">用存活与空间输运加权各能群</span><span lang="en">Weight the local surviving energy groups</span></span></summary>
   <div class="l01-body"><span class="l01-equation">K_r=\sum_k w_k q_k,\quad\mathbf J_r=\sum_k w_k g_k\mathbf v_{0,k},\quad n_p=\sum_k w_k+n_s</span><p><span lang="zh-CN">权重 wₖ 是该位置仍为质子的反冲密度，含式（25）的生存概率和空间传播。nₛ 指慢质子密度，来自关光库存与剩余首碰源；赋予其气体热浴和零定向均速。</span><span lang="en">Each wₖ is local surviving recoil-proton density after transport and the charge-exchange survival of Eq. (25). Slow density nₛ comes from switch-off inventory and residual collisions. Assign it the gas thermal variance and zero directed mean for this diagnostic.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-cxtags">(25)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a2"><span lang="zh-CN">空间传播与电荷交换</span><span lang="en">Spatial transport and charge exchange</span></a> <a href="#orig-a4"><span lang="zh-CN">衰减后的一阶矩</span><span lang="en">First moment after relaxation</span></a> <a href="#orig-a5"><span lang="zh-CN">关光初值与剩余电子首碰</span><span lang="en">Initial state and residual first impacts</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">求体区存活能群的中心矩</span><span lang="en">Form the central moment of surviving bulk cohorts</span></span></summary>
   <div class="l01-body"><span class="l01-equation">T_{\rm out}=\frac{m_p}{3e}(\langle |\mathbf v|^2\rangle_{\rm out}-|\langle\mathbf v\rangle_{\rm out}|^2),\qquad G=\int\nu_m\,dt</span><p><span lang="zh-CN">散射使有向速度余 exp(−G)，超出热浴部分的能量余 exp(−2αG)，α=mₚ/(mₚ+mH₂)。传播后去掉已撞壁的群，再合并慢源和存活反冲组的三向矩。</span><span lang="en">Scattering reduces directed speed by exp(−G) and excess energy above the bath by exp(−2αG), with α=mₚ/(mₚ+mH₂). Remove wall hits after transport and combine all three directional moments of slow and surviving recoil groups.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">反冲能群的三向中心矩</span><span lang="en">Central moments of recoil energy groups</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">在可抵达的位置构造入壁束</span><span lang="en">Construct an incoming beam where ions have had time to arrive</span></span></summary>
   <div class="l01-body"><span class="l01-equation">dF=n_b wP(w)\,dw,\quad n_*=\int dF/v,\quad u_*=-\frac{\int dF}{n_*}</span><p><span lang="zh-CN">在鞘入口用均值和法向方差给定正速分布 P(w) 的对数正态近似。按参考势降和碰撞更新到局地速率 v&gt;0；每束驻留时间正比于 1/v。因此通量元素 dF 除以 v 给局地数密度，平均速度指向壁。</span><span lang="en">At the sheath entrance fit a positive lognormal speed distribution P(w) to its mean and normal variance. Propagate the beam through the reference potential drop and collisions to local inward speed magnitude v. Residence time scales as 1/v, so each flux element contributes dF/v to density and negative normal drift.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p2"><span lang="zh-CN">鞘入口的正速束</span><span lang="en">Positive-velocity beam at sheath entry</span></a> <a href="#orig-p3"><span lang="zh-CN">单次飞行的动量与能量变化</span><span lang="en">Momentum and energy per flight</span></a> <a href="#orig-p4"><span lang="zh-CN">慢下来的束在格内权重较大</span><span lang="en">Residence weighting of slower beams</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">用驻留权重求鞘内束的温度</span><span lang="en">Compute the residence-weighted beam temperature</span></span></summary>
   <div class="l01-body"><span class="l01-equation">T_{\rm hit}=\frac1{3n_*}\int\left[h-b+\frac{m_p}{e}(v+u_*)^2\right]\frac{dF}{v},\quad b=m_pv^2/e</span><p><span lang="zh-CN">h 是单束总速率平方的非中心矩乘 mₚ/e；h−b 是束内随机部分。入壁束有法向均速 −v，故与整体均速的偏差平方为 (v+u*)²。用局地驻留密度平均，即保留束内与束间的热运动。</span><span lang="en">Here h is the squared-speed moment times mₚ/e and h−b its within-beam random part. Each beam has directed normal speed −v, so the squared departure from the mixture drift is (v+u*)². Weight by residence density to retain both within- and between-beam variance.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p3"><span lang="zh-CN">单次飞行的动量与能量变化</span><span lang="en">Momentum and energy per flight</span></a> <a href="#orig-p4"><span lang="zh-CN">慢下来的束在格内权重较大</span><span lang="en">Residence weighting of slower beams</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 派生诊断</span><span lang="en">AB · Derived diagnostic</span></span><span class="l01-node-title"><span lang="zh-CN">扣除全体质子的漂移热矩</span><span lang="en">Subtract the drift energy of the combined proton population</span></span><span class="l01-equation">T_p^{\rm AB}=\frac{K_r+n_s T_g^{(V)}}{n_p}-\frac{m_p}{3e}\left|\frac{\mathbf J_r}{n_p}\right|^2,\qquad n_p&gt;0</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">先把群内与群间能量矩相加，再扣去全体共同的三向平均速度平方。该式是按论文式（17）的动能矩和式（25）的存活率构成的补充诊断，论文未将其列为带号温度结果式。</span><span lang="en">Sum all uncentered group energy moments first; subtract the squared vector drift of the combined population. This supplementary diagnostic uses the energy moment in Eq. (17) and survival in Eq. (25). The manuscript does not number a proton-temperature result.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">每个速度组的能量弛豫</span><span lang="en">Energy relaxation by velocity group</span></a> <a href="#orig-a4"><span lang="zh-CN">衰减后的一阶矩</span><span lang="en">First moment after relaxation</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a> <a href="../formulas.html#l01-eq-cxtags">(25)</a><a class="l01-compare-link" href="#l01-off-p-temperature-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 派生诊断</span><span lang="en">TS · Derived diagnostic</span></span><span class="l01-node-title"><span lang="zh-CN">按飞行时间选择质子温度诊断</span><span lang="en">Select the proton temperature diagnostic by transit time</span></span><span class="l01-equation">T_p^{\rm TS}=\begin{cases}T_{\rm hit},&amp;\tau&gt;\tau_i,\ z\le z_b,\ u_b&lt;0,\ t_{\rm flight}&lt;\tau,\\ T_{\rm out},&amp;\text{otherwise}.\end{cases}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">负鞘已发展、处在匹配层内、入口净流朝壁且飞行可及时抵达时，采用入壁束驻留温度。其他位置和时刻用体区中心矩。此为补充诊断，没有论文中的独立带号结果，也未以最终反馈轨道重算三维热矩。</span><span lang="en">Use the residence-weighted branch inside the developed sheath when the entrance flow is inward and its estimated flight time is shorter than the afterglow age. Else use the bulk central moment. This separate diagnostic has no numbered manuscript result; its thermal moment is not recomputed from the final feedback trajectories.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">反冲能群的三向中心矩</span><span lang="en">Central moments of recoil energy groups</span></a> <a href="#orig-p2"><span lang="zh-CN">鞘入口的正速束</span><span lang="en">Positive-velocity beam at sheath entry</span></a> <a href="#orig-p4"><span lang="zh-CN">慢下来的束在格内权重较大</span><span lang="en">Residence weighting of slower beams</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a><a class="l01-compare-link" href="#l01-off-p-temperature-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-off-p-temperature-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="THp" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. _l01-off-p-temperature-temp:

1. Thermal moment · 热运动矩
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Thermal voltage is the kinetic-energy trace about the mean drift, divided by three and expressed per unit charge. Compute the zeroth, vector first and total squared-speed moments from the same distribution. A broad pair of counterpropagating beams can have zero mean drift and finite scalar temperature.

.. container:: ap-lang ap-lang-zh

   热电压由相对于平均漂移的速度方差迹求得，再按三个自由度和元电荷换算。零阶矩、矢量一阶矩和速率平方矩须取自同一分布。两束反向运动的粒子可有零净漂移而标量温度有限。


.. math::

   T_s=\frac{m_s}{3e}\left[\frac{\int|\mathbf v|^2 f_s\,d^3v}{n_s}-\left|\frac{\int\mathbf v f_s\,d^3v}{n_s}\right|^2\right].

.. _l01-off-p-temperature-ptlight:

2. Birth-energy moment · 出生热矩
----------------------------------------------------------

.. container:: ap-lang ap-lang-en

   For a direct proton cohort of weight w and birth energy E in eV, its uncentered thermal numerator is 2wE/3. Add its vector momentum and the thermal contribution of the slow population. Subtract the mean drift only after summing all populations. The proton temperature diagnostic in both models uses these birth moments, while TS density and drift follow separate field-driven trajectories.

.. container:: ap-lang ap-lang-zh

   某直接反冲质子群权重为 w、出生能量为 E（eV），未扣漂移的热矩分子为 2wE/3。累加其矢量动量与慢群热贡献，再统一扣除总漂移。两模型的质子温度诊断均用这组出生矩；TS 的密度和漂移另沿受力轨迹计算。


.. math::

   K_r=\sum_k(2/3)w_kE_k,\quad \mathbf J_r=\sum_k w_k\mathbf v_k,\quad T_p=\frac{K_r+n_sT_g^{(V)}}{n_p}-\frac{m_p}{3e}\left|\mathbf J_r/n_p\right|^2.

.. _l01-off-p-temperature-ptdark:

3. Thermal relaxation · 热弛豫
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   With drag γ held at each birth energy, the directed speed retains fraction g. Drag reduces squared directed speed by g² and replaces the missing variance with the gas thermal bath. Center the sum over proton populations. TS uses scattered recoil moments outside the developed sheath and a finite-residence-time incoming distribution where its transit condition holds; this temperature is a distinct diagnostic of the afterglow.

.. container:: ap-lang ap-lang-zh

   各出生能量的阻力 γ 固定后，定向速度剩余 g 倍，速度平方剩余 g² 倍，以中性热浴补上方差。叠加质子群后扣除平均漂移。TS 在已发展负鞘外求散射反冲群的矩，在满足穿越条件处改取有限驻留的入壁群。这一余辉温度为独立诊断。


.. math::

   g=e^{-\gamma\tau},\qquad K_r=\sum_k w_k[(2/3)E_{0,k}g_k^2+T_g^{(V)}(1-g_k^2)].

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   For long times at fixed positive drag g→0, a thermalized surviving recoil packet approaches the neutral thermal voltage. A continuously supplied sheath beam need not reach this limit.

.. container:: ap-lang ap-lang-zh

   固定正阻力且时间很长时 g→0，已热化的存活反冲群趋近气体热电压；不断得到入射补给的鞘内束流可以有不同温度。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 质子标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>K</mi><mi>r</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mi>s</mi></msub><msub><mi>T</mi><mi>g</mi></msub></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><msup><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007C;</mo><mfrac><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>r</mi></msub></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mn>2</mn></msup></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>K</mi><mi>r</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mi>s</mi></msub><msub><mi>T</mi><mi>g</mi></msub></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><msup><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007C;</mo><mfrac><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>r</mi></msub></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mn>2</mn></msup></mrow></math></div><p>所有量均在同一高度、同一时刻计算。nₚ = nᵣ + nₛ；Kᵣ 是反冲群未扣除平均定向漂移的三向二阶矩乘 mₚ/(3e)，单位 eV·m⁻³。Jᵣ 为该群的三向定向通量，单位 m⁻² s⁻¹。Tg = 0.025852 eV。τ = t − 100 ns。共同扩散漂移不进入此温度诊断。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">传播反冲能量</span> 每个速度组的能量弛豫</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>K</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>v</mi></munder><msub><mi>w</mi><mi>v</mi></msub><mspace width="negativethinmathspace" /><mrow><mo stretchy="true" fence="true" form="prefix">[</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>2</mn><mn>3</mn></mfrac></mstyle><msub><mi>E</mi><mn>0</mn></msub><msubsup><mi>g</mi><mi>v</mi><mn>2</mn></msubsup><mo>&#x0002B;</mo><msub><mi>T</mi><mi>g</mi></msub><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msubsup><mi>g</mi><mi>v</mi><mn>2</mn></msubsup><mo stretchy="false">&#x00029;</mo><mo stretchy="true" fence="true" form="postfix">]</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>K</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>v</mi></munder><msub><mi>w</mi><mi>v</mi></msub><mspace width="negativethinmathspace" /><mrow><mo stretchy="true" fence="true" form="prefix">[</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>2</mn><mn>3</mn></mfrac></mstyle><msub><mi>E</mi><mn>0</mn></msub><msubsup><mi>g</mi><mi>v</mi><mn>2</mn></msubsup><mo>&#x0002B;</mo><msub><mi>T</mi><mi>g</mi></msub><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msubsup><mi>g</mi><mi>v</mi><mn>2</mn></msubsup><mo stretchy="false">&#x00029;</mo><mo stretchy="true" fence="true" form="postfix">]</mo></mrow></mrow></math></div><p>定向速度按 gᵥ 衰减，出生能量按 gᵥ² 衰减。以相补的 1−gᵥ² 向中性气体热浴补入平动能量。E₀ 为这组质子的出生动能，单位 eV。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">筛选存留质子</span> 空间传播与电荷交换</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>w</mi><mi>v</mi></msub><mo>&#x0003D;</mo><msub><mi>P</mi><mi>v</mi></msub><msub><mi>X</mi><mi>v</mi></msub><msub><mi>K</mi><mi>H</mi></msub><mo stretchy="false">[</mo><msub><mi>B</mi><mi>v</mi></msub><mo stretchy="false">&#x00028;</mo><mo>&#x000B7;</mo><mo>&#x02212;</mo><msub><mi>d</mi><mi>z</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>w</mi><mi>v</mi></msub><mo>&#x0003D;</mo><msub><mi>P</mi><mi>v</mi></msub><msub><mi>X</mi><mi>v</mi></msub><msub><mi>K</mi><mi>H</mi></msub><mo stretchy="false">[</mo><msub><mi>B</mi><mi>v</mi></msub><mo stretchy="false">&#x00028;</mo><mo>&#x000B7;</mo><mo>&#x02212;</mo><msub><mi>d</mi><mi>z</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><p>法向位移 d_z=v_z(1−gᵥ)/γᵥ。K_H 为掩膜吸收、上方开放的半空间扩散核。相同局地权重用于零阶、一阶及二阶反冲矩。Pᵥ 是该组尚未与 H₂ 交换电荷的概率。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mi>v</mi></msub><mo>&#x0003D;</mo><mi>exp</mi><mo stretchy="false">[</mo><mo>&#x02212;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x003C4;</mi></msubsup><msub><mi>k</mi><mrow><mi mathvariant="normal">c</mi><mi mathvariant="normal">x</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><msub><mi>E</mi><mn>0</mn></msub><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mn>2</mn><msub><mi>&#x003B3;</mi><mi>v</mi></msub><mi>u</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>u</mi><mo stretchy="false">]</mo></mrow></math></div></div></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">从速度得到衰减</span> 动量转移率</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>g</mi><mi>v</mi></msub><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mi>v</mi></msub><mi>&#x003C4;</mi></mrow></msup></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>g</mi><mi>v</mi></msub><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mi>v</mi></msub><mi>&#x003C4;</mi></mrow></msup></mrow></math></div><p>动量转移率为氢气数密度、动量转移截面、相对速率和质量因子的乘积。γᵥ 的取值与质子余辉密度相同，以便同一批质子在热矩与库存中保留一致的标签。</p></div></details></details><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">扣除平均定向运动</span> 衰减后的一阶矩</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>v</mi></munder><msub><mi>w</mi><mi>v</mi></msub><msub><mi>g</mi><mi>v</mi></msub><msub><mi mathvariant="bold-italic">v</mi><mn>0</mn></msub><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>n</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>v</mi></munder><msub><mi>w</mi><mi>v</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>v</mi></munder><msub><mi>w</mi><mi>v</mi></msub><msub><mi>g</mi><mi>v</mi></msub><msub><mi mathvariant="bold-italic">v</mi><mn>0</mn></msub><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>n</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>v</mi></munder><msub><mi>w</mi><mi>v</mi></msub></mrow></math></div><p>AB 的热矩使用这些包的定向速度。用于质子物质输运的法向通量还含共同扩散项 −D∂znₚ；该项没有逐粒子速度分布，温度计算没有将它再计成热展宽。</p></div></details><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">传播慢质子库存</span> 关光初值与剩余电子首碰</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi mathvariant="script">A</mi><mrow><mi>H</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo></mrow></msub><msub><mi>f</mi><mi>s</mi></msub><mo>&#x0002B;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x003C4;</mi></msubsup><msub><mi mathvariant="script">A</mi><mrow><mi>H</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>H</mi><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo></mrow></msub><msub><mi>s</mi><mi>p</mi></msub><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>u</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi mathvariant="script">A</mi><mrow><mi>H</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo></mrow></msub><msub><mi>f</mi><mi>s</mi></msub><mo>&#x0002B;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x003C4;</mi></msubsup><msub><mi mathvariant="script">A</mi><mrow><mi>H</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>H</mi><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo></mrow></msub><msub><mi>s</mi><mi>p</mi></msub><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>u</mi></mrow></math></div><p>𝒜 是零定向漂移群的横向展宽和法向吸收扩散算子。离开格心及被掩膜吸收的粒子不再为当地热矩作贡献。AB 对存留和新生慢质子均使用气体温度。</p></div><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">确定低能极限</span> 氢气热浴</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>g</mi></msub><mo>&#x0003D;</mo><msub><mi>k</mi><mrow><mi mathvariant="normal">B</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mn>300</mn><mspace width="0.167em" /><mrow><mi mathvariant="normal">K</mi></mrow><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mi>e</mi><mo>&#x0003D;</mo><mn>0.025852</mn><mspace width="0.167em" /><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">V</mi></mrow></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>g</mi></msub><mo>&#x0003D;</mo><msub><mi>k</mi><mrow><mi mathvariant="normal">B</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mn>300</mn><mspace width="0.167em" /><mrow><mi mathvariant="normal">K</mi></mrow><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mi>e</mi><mo>&#x0003D;</mo><mn>0.025852</mn><mspace width="0.167em" /><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">V</mi></mrow></mrow></math></div><p>靠近掩膜时，鞘内电场加速与选择性损失可以改变质子速度分布。AB 沿用原模型的近壁延拓标识；PIC 温度由同一格心、同一截面的三个方向中心速度矩得到。</p></div></details></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 余辉质子标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007B;</mo><mtable><mtr><mtd columnalign="left"><msub><mi>T</mi><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0002C;</mo></mtd><mtd columnalign="left"><mtext>入壁支成立</mtext></mtd></mtr><mtr><mtd columnalign="left"><msub><mi>T</mi><mrow><mi mathvariant="normal">o</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0002C;</mo></mtd><mtd columnalign="left"><mtext>其余位置和时刻</mtext></mtd></mtr></mtable></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007B;</mo><mtable><mtr><mtd columnalign="left"><msub><mi>T</mi><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0002C;</mo></mtd><mtd columnalign="left"><mtext>入壁支成立</mtext></mtd></mtr><mtr><mtd columnalign="left"><msub><mi>T</mi><mrow><mi mathvariant="normal">o</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0002C;</mo></mtd><mtd columnalign="left"><mtext>其余位置和时刻</mtext></mtd></mtr></mtable></mrow></mrow></math></div><p>所用温度支的密度、势差和净漂移有各自的闭合。温度计算并未重新取 TS 反馈轨道的三维二阶矩。关光端点在 100 ns，时间 τ 从该端点算起。</p><p>热矩在粒子数为正时定义。即使流束拥有很大定向速度，只有群内随机运动以及不同束之间的相对漂移会贡献标量温度。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">计算体区温度</span> 反冲能群的三向中心矩</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mi>&#x027E8;</mi><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mi>&#x027E8;</mi><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><p>沿反冲能群令 G=∫ν_m dt，定向速度衰减为 v₀ exp(−G)，平均能量相对热浴的超额按 exp(−2αG) 衰减。α=m_p/(m_p+m_H₂)，因此动量损失同时产生随机速度展宽。</p><p>共同的物质坐标描述等离子体膨胀。设 M_z 对坐标 z 的导数为 K、对时间的偏导为 U，则法向包速度从 w 变换为 (w−U)/K。移除撞壁包后，将所有存活反冲能群与慢源的速度矩相加，再扣去三向平均漂移。</p></div></details><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">确定单向入射谱</span> 鞘入口的正速束</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>w</mi><mo>&#x0003D;</mo><mi>&#x003BC;</mi><mi>exp</mi><mo stretchy="false">&#x00028;</mo><mo>&#x02212;</mo><msup><mi>s</mi><mn>2</mn></msup><mo>&#x0002F;</mo><mn>2</mn><mo>&#x0002B;</mo><mi>s</mi><mi>&#x003B7;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002C;</mo><mspace width="1em" /><mi>&#x003B7;</mi><mi>&#x0007E;</mi><mrow><mi mathvariant="script">N</mi></mrow><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo>&#x0002C;</mo><mn>1</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>w</mi><mo>&#x0003D;</mo><mi>&#x003BC;</mi><mi>exp</mi><mo stretchy="false">&#x00028;</mo><mo>&#x02212;</mo><msup><mi>s</mi><mn>2</mn></msup><mo>&#x0002F;</mo><mn>2</mn><mo>&#x0002B;</mo><mi>s</mi><mi>&#x003B7;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002C;</mo><mspace width="1em" /><mi>&#x003B7;</mi><mi>&#x0007E;</mi><mrow><mi mathvariant="script">N</mi></mrow><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo>&#x0002C;</mo><mn>1</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>入口 z_b 由三个局地德拜长度估计。s²=ln[1+eTzz,b/(m_p μ²)]，Tzz,b 来自体区的法向速度矩；入射微元通量 dF=n_b w P(w)dw。</p><p>只有负鞘已过约 26.08 ns 的离子响应阶段、入口净流朝壁且该处估计飞行时间短于余辉年龄时，才接入这支。其余区域使用体区热矩。对数正态谱是两矩补全的近似假设。</p></div><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">计算每束的场功和散射</span> 单次飞行的动量与能量变化</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>b</mi><mn>1</mn></msub><mo>&#x0003D;</mo><msub><mi>b</mi><mn>0</mn></msub><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mn>2</mn><mi>g</mi></mrow></msup><mo>&#x0002B;</mo><mi>&#x00394;</mi><mi>W</mi><mspace width="0.167em" /><mi>F</mi><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>g</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>b</mi><mn>1</mn></msub><mo>&#x0003D;</mo><msub><mi>b</mi><mn>0</mn></msub><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mn>2</mn><mi>g</mi></mrow></msup><mo>&#x0002B;</mo><mi>&#x00394;</mi><mi>W</mi><mspace width="0.167em" /><mi>F</mi><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>g</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>h</mi><mn>1</mn></msub><mo>&#x0003D;</mo><msub><mi>h</mi><mi>g</mi></msub><mo>&#x0002B;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>h</mi><mn>0</mn></msub><mo>&#x02212;</mo><msub><mi>h</mi><mi>g</mi></msub><mo stretchy="false">&#x00029;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mn>2</mn><mi>&#x003B1;</mi><mi>g</mi></mrow></msup><mo>&#x0002B;</mo><mi>&#x00394;</mi><mi>W</mi><mspace width="0.167em" /><mi>F</mi><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>&#x003B1;</mi><mi>g</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>b=m_p v²/e，h=m_p〈|v|²〉/e 均用 eV 表示；h_g=3T_g，g 是该段动量转移率的时间积分。F(x)=[1−exp(−x)]/x，ΔW 等于本段电位下降（V）数值的两倍。初值 b=m_pw²/e，h=b+2T⊥,b。</p><p>入壁支的参考势降由体区温标与浮置负鞘势形给定。计算使用分段场功与碰撞率，没有把电子—离子反馈产生的电势增量再注入这条温度支。</p></div><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">按驻留时间求热矩</span> 慢下来的束在格内权重较大</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mo>&#x0002A;</mo></msub><mo>&#x0003D;</mo><mo>&#x0222B;</mo><mi>d</mi><mi>F</mi><mo>&#x0002F;</mo><mi>v</mi><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>u</mi><mo>&#x0002A;</mo></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mo>&#x0222B;</mo><mi>d</mi><mi>F</mi><mo>&#x0002F;</mo><msub><mi>n</mi><mo>&#x0002A;</mo></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mo>&#x0002A;</mo></msub><mo>&#x0003D;</mo><mo>&#x0222B;</mo><mi>d</mi><mi>F</mi><mo>&#x0002F;</mo><mi>v</mi><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>u</mi><mo>&#x0002A;</mo></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mo>&#x0222B;</mo><mi>d</mi><mi>F</mi><mo>&#x0002F;</mo><msub><mi>n</mi><mo>&#x0002A;</mo></msub></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><mo stretchy="false">&#x00028;</mo><mi>h</mi><mo>&#x02212;</mo><mi>b</mi><mo>&#x0002B;</mo><msub><mi>m</mi><mi>p</mi></msub><mo stretchy="false">&#x00028;</mo><mi>v</mi><mo>&#x0002B;</mo><msub><mi>u</mi><mo>&#x0002A;</mo></msub><msup><mo stretchy="false">&#x00029;</mo><mn>2</mn></msup><mo>&#x0002F;</mo><mi>e</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>F</mi><mo>&#x0002F;</mo><mi>v</mi></mrow><mrow><mn>3</mn><msub><mi>n</mi><mo>&#x0002A;</mo></msub></mrow></mfrac></mrow></math></div><p>h−b 是束内的随机动能迹，m_p(v+u_*)²/e 是该束与混合均速之差。以 dF/v 加权并除以三，同时计入直接加速、散射及束间漂移。n_*、u_* 是温度支内部的量。</p></div></details></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

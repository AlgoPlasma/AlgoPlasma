Afterglow electron velocity and net flux · 关光余辉电子法向速度
==========================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How does a changing electric field enter the net electron velocity after switch-off?**

.. container:: ap-lang ap-lang-zh

   **关光后，变化的电场如何进入电子的净漂移？**

.. container:: ap-lang ap-lang-en

   τ=t−t_L is time since the pulse ends. ν_m is the momentum relaxation frequency, μ the effective mobility, H the integrated diffusivity (m²), D=dH/dτ the diffusivity (m² s⁻¹), and ξ a source height. AB imposes an absorbing plane at z=0 on the half-space transport kernels. In TS the response delay τ_i is based on the local proton plasma time. A is a spectral energy scale in volts, x is kinetic energy in units of eA, ψ=−φ/A is a reservoir-relative barrier coordinate and B its wall value. A one-dimensional normal-current closure supplies the feedback field.

.. container:: ap-lang ap-lang-zh

   τ=t−t_L 是关光后时间，ν_m 为动量弛豫频率，μ 为有效迁移率，H 是积累扩散量（m²），D=dH/dτ 为扩散系数（m² s⁻¹），ξ 为源高度。AB 在半空间核的 z=0 处设吸收平板。 TS 以局地质子等离子体时标给出响应延时 τ_i。A 是单位为 V 的能量尺度，x 为以 eA 为单位的动能，ψ=−φ/A 为相对热库的势垒坐标，B 为壁面势垒。反馈场采用一维法向电流闭合。

**Manuscript equations · 论文式号**　:ref:`Eq. (12∗) <l01-eq-abdarkne>`, :ref:`Eq. (14∗) <l01-eq-feedback>`, :ref:`Eq. (28∗) <l01-eq-angularT>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-off-e-velocity-mom">Number and flux · 数与流</a></li><li><a href="#l01-off-e-velocity-abquasi">AB quasineutrality · 准中性</a></li><li><a href="#l01-off-e-velocity-reverse">Charge reversal · 电荷翻转</a></li><li><a href="#l01-off-e-velocity-feedback">TS local charging · 局部充电</a></li></ol></nav>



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
   <summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">在同一粒子群上定义数密度和净流</span><span lang="en">Define number and signed flux for one population</span></span></summary>
   <div class="l01-body"><span class="l01-equation">n_j=\int f_j\,d^3v,\quad\Gamma_j=\int v_z f_j\,d^3v,\quad u_j=\Gamma_j/n_j\quad(n_j&gt;0)</span><p><span lang="zh-CN">fⱼ 是速度分布，z 从掩模指向气体。按速度求和给密度，以有号法向速度加权得到净通量，二者之比是法向平均速度。</span><span lang="en">Integrate the species velocity distribution to count particles. Weight by signed normal velocity, positive away from the mask, to count net crossings. Their ratio is the normal mean velocity in populated cells.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">继承离子定向流</span><span lang="en">Retain the initial directed ion flux</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\Gamma_{\rm rem}=e^{-\nu_m\tau}\Gamma_{i,L},\qquad\Gamma_{i,L}=\sum_j\Gamma_{j,\rm recoil}(z,t_L)</span><p><span lang="zh-CN">先按各通道出生速度谱与允许抵达该高度的出生年龄求关光末反冲净通量。在 AB 电子随动近似中，此通量以离子混合物的动量弛豫率衰减。</span><span lang="en">Integrate each recoil birth spectrum over ages that can reach the chosen height by switch-off. In the AB entrainment closure the resulting ion flux decays at the mixture momentum relaxation rate.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-abdarkne">(12∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">余辉起点的定向通量</span><span lang="en">Initial directed afterglow flux</span></a> <a href="#orig-a2"><span lang="zh-CN">哪些出生轨道能够抵达</span><span lang="en">Accessible birth trajectories</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">用冷却史累积扩散宽度</span><span lang="en">Integrate the diffusion width</span></span></summary>
   <div class="l01-body"><span class="l01-equation">H=\mu\!\int_0^\tau\!(T_i+T_e(s))[1-e^{-\nu_m(\tau-s)}]ds,\quad D=H&#x27;,\quad T_e(s)=T_0(1+s/t_h)^{-2}</span><p><span lang="zh-CN">给定冷却温度后，混合离子迁移率 μ 将热电压和转换为扩散率。时刻 s 获得的速度会以动量弛豫率 νₘ 衰减，先积分该脉冲响应再沿热史积分。H 的单位为 m²，自由包的法向方差增加 2H。</span><span lang="en">Use mixture mobility μ and ion and electron thermal voltages. A velocity increment at s damps at the momentum-transfer rate νₘ. Integrating its response and then the temperature history gives H in square metres and an added free-packet variance of 2H.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-heatclock">(10∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a4"><span lang="zh-CN">余辉扩散如何建立</span><span lang="en">Onset of afterglow diffusion</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">加入离子密度梯度驱动的流</span><span lang="en">Add the gradient-driven flux</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\Gamma_{\rm dif}=-H&#x27;(\tau)\partial_z n_i^{\rm AB},\qquad n_i^{\rm AB}=\sum_j n_j^{\rm AB}</span><p><span lang="zh-CN">先从三种离子剖面求和和法向导数。浓度向外升高时，扩散项为负，表示指向掩模。电子随动闭合使用这项与前一步的衰减流。</span><span lang="en">Sum the three profiles and differentiate along the normal. A density rising into the gas gives negative diffusive flux, toward the mask. The AB electron closure uses this term together with the retained directed flux.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a href="../formulas.html#l01-eq-abdarkne">(12∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a3"><span lang="zh-CN">当前总离子库存的空间梯度</span><span lang="en">Total ion density gradient</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">将早期轨道流接到关光端点</span><span lang="en">Match the early trajectory flux at switch-off</span></span></summary>
   <div class="l01-body"><span class="l01-equation">u_{\rm sw}=u_{\rm orb}+\delta\Gamma_L e^{-\nu_{\rm th}\tau}/n_e</span><p><span lang="zh-CN">取断流轨道、近壁局部轨道或冻结负鞘的速度矩作为 uorb。通量差 δΓL 使端点接上照光末，随后以热弛豫率 νth 衰减；这项是脚本的早期接续。</span><span lang="en">Use the interrupted-emission, local near-wall or frozen-sheath velocity moment for uorb. The flux offset restores the illuminated endpoint and then decays at the thermal relaxation rate. This is the implementation’s early matching rule.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p4"><span lang="zh-CN">关光初期保留开光末的电流</span><span lang="en">Current inherited at switch-off</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">联立泊松方程与壁面充电</span><span lang="en">Couple the gas field to the charging wall</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\partial_z E_z=\frac e{\epsilon_0}(n_i-n_e),\quad E_z(L)=0,\quad \phi_w=-AB,\quad \epsilon_0\partial_t E_w=e(G_i-G_e)</span><p><span lang="zh-CN">令 L=20 mm，远端给零场；粒子仍可穿过这个高度。向壁为正的一向通量 Gᵢ、Gₑ 改变浮置壁面电荷。试探壁势垒 B，求得电子谱与泊松场，再用新场推进离子轨道，直到整段场与离子历史自洽。</span><span lang="en">Use zero outer field at L=20 mm while particles can cross that height. Positive one-way hit fluxes Gᵢ and Gₑ charge the floating surface. Vary B, solve Poisson with the spectrum, update ion trajectories in the new field and iterate the field and ion histories.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-spectrum">(13∗)</a> <a href="../formulas.html#l01-eq-feedback">(14∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p2"><span lang="zh-CN">从同一对场剖面求时间项</span><span lang="en">Time derivative from two field profiles</span></a> <a href="#orig-p3"><span lang="zh-CN">反馈中的离子通量</span><span lang="en">Ion flux in field feedback</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">把位移电流计入法向总电流</span><span lang="en">Include displacement in the normal current</span></span></summary>
   <div class="l01-body"><span class="l01-equation">0=e\sum_j\Gamma_j-e n_eu_e+\epsilon_0\partial_t E_z</span><p><span lang="zh-CN">浮置代表柱采用零总法向电流；离子项向外为正，电子因负电荷取负号。位移电流由同一高度连续两时刻的场差给出。它不同于金属面用于充电的单向入壁计数。</span><span lang="en">Impose zero total normal current in the floating column. Outward ion flux is positive; electron charge gives the opposite sign. Estimate displacement current from the field change at the same height. One-way wall hit fluxes instead charge the wall.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-feedback">(14∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">浮置代表柱中的总电流</span><span lang="en">Total current in the floating column</span></a> <a href="#orig-p2"><span lang="zh-CN">从同一对场剖面求时间项</span><span lang="en">Time derivative from two field profiles</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 最终表达式</span><span lang="en">AB · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">除以准中性电子密度</span><span lang="en">Divide by the quasineutral density</span></span><span class="l01-equation">u_e^{\rm AB}=\frac{-H&#x27;\partial_z n_i^{\rm AB}+e^{-\nu_m\tau}\Gamma_{i,L}}{n_i^{\rm AB}},\qquad\Gamma_e^{\rm AB}=n_i^{\rm AB}u_e^{\rm AB}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">该速度直接对应论文式（12）；通量由定义得到。只在非零密度处取比，几倍德拜长度内与刚关光的反流不是此体区近似能分辨的过程。</span><span lang="en">This velocity is the direct result in paper Eq. (12); its flux follows by definition. Divide only at positive density. This bulk closure does not resolve the rapid return current or a sheath only a few Debye lengths thick.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a5"><span lang="zh-CN">准中性与响应时间</span><span lang="en">Quasineutrality and response time</span></a> <a href="#orig-a6"><span lang="zh-CN">体区与首格的偏差</span><span lang="en">Bulk and first-cell deviations</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-abdarkne">(12∗)</a><a class="l01-compare-link" href="#l01-off-e-velocity-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 最终表达式</span><span lang="en">TS · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">求电子有号通量和速度</span><span lang="en">Recover signed electron flux and velocity</span></span><span class="l01-equation">u_e^{\rm TS}=\begin{cases}u_{\rm sw},&amp;0&lt;\tau\le\tau_i,\\ [\sum_j\Gamma_j+(\epsilon_0/e)\partial_t E_z]/n_e^{\rm TS},&amp;\tau&gt;\tau_i,\end{cases}\qquad \Gamma_e^{\rm TS}=n_e^{\rm TS}u_e^{\rm TS}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">反馈段移项并除以正的局地电子密度，就是论文式（14）。早期用前述关光接续。壁面的正向损失率 Gₑ 与气体中的有号净流是两种不同的观测量。</span><span lang="en">Rearrange the current balance and divide by the local positive density to obtain paper Eq. (14) in the feedback stage. Use the early matched speed before ion response. The wall loss rate Gₑ and the signed gas flux are different observables.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">浮置代表柱中的总电流</span><span lang="en">Total current in the floating column</span></a> <a href="#orig-p3"><span lang="zh-CN">反馈中的离子通量</span><span lang="en">Ion flux in field feedback</span></a> <a href="#orig-p4"><span lang="zh-CN">关光初期保留开光末的电流</span><span lang="en">Current inherited at switch-off</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-feedback">(14∗)</a><a class="l01-compare-link" href="#l01-off-e-velocity-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-off-e-velocity-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="ue,Ge" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. _l01-off-e-velocity-mom:

1. Number and flux · 数与流
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Start with the species distribution f. Integrating over velocity counts particles. Multiplying by signed normal velocity before integration counts the net number crossing a plane per area per second. Divide the two moments only in populated cells.

.. container:: ap-lang ap-lang-zh

   从物种分布 f 出发，速度积分计数粒子。先乘带符号的法向速度再积分，得到单位面积、单位时间的净过面数。只在密度非零处用两者相除求平均速度。


.. math::

   n_s=\int f_s\,d^3v,\qquad \Gamma_s=\int v_zf_s\,d^3v,\qquad u_s=\Gamma_s/n_s.

.. _l01-off-e-velocity-abquasi:

2. AB quasineutrality · 准中性
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   In the AB afterglow the electron population neutralizes the three ion species locally. Close its number flux with the decaying switch-off ion flux and the ambipolar density-gradient term. Inverting bulk electron force balance can give a relative isothermal potential where density is positive; this closure does not resolve the near-wall negative sheath.

.. container:: ap-lang ap-lang-zh

   AB 余辉假定电子在局地抵消三种离子的正电荷。通量由关光离子通量的衰减项和双极密度梯度项闭合。在密度为正的体区，等温电子力平衡可给出相对电势；此闭合不能分辨近壁负鞘。


.. math::

   n_e=n_i,\quad u_e=\frac{e^{-\nu_m\tau}\Gamma_{i,L}-H^\prime\partial_zn_i}{n_i},\qquad \phi(z)-\phi(z_r)\simeq T_e\ln[n_i(z)/n_i(z_r)].

.. _l01-off-e-velocity-reverse:

3. Charge reversal · 电荷翻转
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   The returning emitted electrons continue to remove positive surface charge after switch-off. Integrate the one-way particle currents and emitted-electron return fluence to the first zero of surface charge. Until the proton response time the potential changes while ions are treated as frozen for the electron closure. The published short-delay inner solution also uses local electron trajectories.

.. container:: ap-lang ap-lang-zh

   关光后的折返电子仍会消耗表面正电荷。积分单向粒子流和发射电子的累计返回量，以表面电荷的首个零点定义翻转。直至质子响应时刻，电子闭合可冻结离子估计势；论文短延时近壁结果还使用局部电子轨道。


.. math::

   0=\sigma_L+e[(G_i^L-G_e^0)\tau_r-\mathcal F_{\rm ret}(\tau_r)],\qquad \tau_i=\sqrt{\epsilon_0m_p/(e^2 n_b)}.

.. _l01-off-e-velocity-feedback:

4. TS local charging · 局部充电
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   For each trial barrier, use local electron and ion densities in Poisson’s equation, with zero outer normal field, and adjust the barrier to satisfy surface charging. Track the time derivative of the field on the same plane. A local zero-total-current approximation yields the electron flux including the displacement term.

.. container:: ap-lang ap-lang-zh

   对每个试探壁势垒，将局地电子、离子密度代入泊松方程，取外侧法向零场，再调节势垒以满足表面充电。取同一位置的场时间导数，在法向总电流为零的近似下得到含位移项的电子通量。


.. math::

   \partial_zE_z=e(n_i-n_e)/\epsilon_0,\quad \epsilon_0\partial_tE_w=e(G_i-G_e),\quad n_eu_e=\sum_j\Gamma_j+(\epsilon_0/e)\partial_tE_z.

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   When ∂ₜE_z=0 in the zero-total-current closure, the electron number flux equals the sum of positive-ion number fluxes. Displacement current carries A m⁻² before division by e.

.. container:: ap-lang ap-lang-zh

   在总电流为零的闭合下，若 ∂ₜE_z=0，电子数通量等于全部单价离子数通量之和。位移电流在除以 e 前的单位是 A m⁻²。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 余辉中电子的法向速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>e</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><mi>&#x003C4;</mi></mrow></msup><msub><mi>&#x00393;</mi><mrow><mi>b</mi><mo>&#x0002C;</mo><mi>T</mi></mrow></msub><mo>&#x02212;</mo><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub></mrow><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>e</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><mi>&#x003C4;</mi></mrow></msup><msub><mi>&#x00393;</mi><mrow><mi>b</mi><mo>&#x0002C;</mo><mi>T</mi></mrow></msub><mo>&#x02212;</mo><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub></mrow><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub></mrow></mfrac></mrow></math></div><p>τ = t − T，关光时刻 T = 100 ns。Γ_b,T(z) 是开光末的光生背景通量，N_AB(z,t) 为当前总正离子密度。分子是背景随动近似的净粒子通量。AB 用同一余辉公式延拓至近壁和关光瞬间，那里误差可以很大。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">继承开光末态</span> 余辉起点的定向通量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>b</mi><mo>&#x0002C;</mo><mi>T</mi></mrow></msub><mo>&#x0003D;</mo><mi>Q</mi><munder><mo>&#x02211;</mo><mi>j</mi></munder><msub><mi>c</mi><mi>j</mi></msub><msub><mi>&#x003C3;</mi><mi>j</mi></msub><mi>&#x027E8;</mi><msub><mi>v</mi><mi>z</mi></msub><mi>L</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>T</mi><mo>&#x0002C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x00029;</mo><msub><mi>&#x027E9;</mi><mi>j</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>b</mi><mo>&#x0002C;</mo><mi>T</mi></mrow></msub><mo>&#x0003D;</mo><mi>Q</mi><munder><mo>&#x02211;</mo><mi>j</mi></munder><msub><mi>c</mi><mi>j</mi></msub><msub><mi>&#x003C3;</mi><mi>j</mi></msub><mi>&#x027E8;</mi><msub><mi>v</mi><mi>z</mi></msub><mi>L</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>T</mi><mo>&#x0002C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x00029;</mo><msub><mi>&#x027E9;</mi><mi>j</mi></msub></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">m</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><mi>&#x003C4;</mi></mrow></msup><msub><mi>&#x00393;</mi><mrow><mi>b</mi><mo>&#x0002C;</mo><mi>T</mi></mrow></msub></mrow></math></div><p>νₘ = 1.27584 × 10⁶ s⁻¹。该项在同一高度使用开光末的通量值。νₘ 是离子动量弛豫频率，因为此处采用离子通量给出背景电子随动估计。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">回溯允许的出生年龄</span> 哪些出生轨道能够抵达</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>L</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0002C;</mo><mi>d</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>L</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0002C;</mo><mi>d</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>沿当前速度回溯，遇到脉冲开始或离开受照区即结束。L 是该速度组能对当地库存贡献的时间，单位为秒。每个出生通道对自己的输入速度谱求平均。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>L</mi><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>t</mi></msubsup><msub><mrow><mn>1</mn></mrow><mrow><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo>&#x0002C;</mo><mi>S</mi><mo stretchy="false">&#x00029;</mo></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x02212;</mo><msub><mi>v</mi><mi>z</mi></msub><mi>a</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi></mrow></math></div></div></details></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">求新的扩散通量</span> 当前总离子库存的空间梯度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>3</mn><mo>&#x0002B;</mo></msubsup></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>3</mn><mo>&#x0002B;</mo></msubsup></mrow></msub></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi mathvariant="normal">d</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">f</mi></mrow></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub></mrow></math></div><p>归档先由 AB 的三种离子库存得到 N_AB，在 64 个格心上作保形分段三次 Hermite 插值，再在格心取导数。式中出现的空间求导在数据求值时采用这一离散实现。密度分母按至少 1 m⁻³ 取值，以避免数值除零。</p></div><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">求扩散系数</span> 余辉扩散如何建立</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><msub><mi>&#x003BC;</mi><mi>i</mi></msub><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x003C4;</mi></msubsup><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo>&#x02212;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo></mrow></msup><mo stretchy="false">[</mo><msub><mi>&#x00398;</mi><mi>i</mi></msub><mo>&#x0002B;</mo><msub><mi>&#x00398;</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mspace width="0.167em" /><mi>d</mi><mi>u</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><msub><mi>&#x003BC;</mi><mi>i</mi></msub><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x003C4;</mi></msubsup><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo>&#x02212;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo></mrow></msup><mo stretchy="false">[</mo><msub><mi>&#x00398;</mi><mi>i</mi></msub><mo>&#x0002B;</mo><msub><mi>&#x00398;</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mspace width="0.167em" /><mi>d</mi><mi>u</mi></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>H</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x003C4;</mi></msubsup><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>u</mi></mrow></math></div><p>Θ 表示 kBT/e（伏）。AB 采用 Θᵢ = 0.025852 V、Θₑ(u) = 3 V / (1 + u/t_c)²，冷却时间 t_c = 679.18 ns。共同有效迁移率 μᵢ = 30.0103 m²/(V·s)，动量弛豫频率 νₘ = 1.27584 × 10⁶ s⁻¹。D 的单位是 m²/s，H 的单位是 m²。</p></div></details></details><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">检验体区条件</span> 准中性与响应时间</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x02265;</mo><mn>3</mn><msub><mi>&#x003BB;</mi><mi>D</mi></msub><mo>&#x0002C;</mo><mspace width="2em" /><mi>&#x003C4;</mi><msub><mi>&#x003C9;</mi><mrow><mi>p</mi><mi>e</mi></mrow></msub><mo>&#x02265;</mo><mn>1</mn></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x02265;</mo><mn>3</mn><msub><mi>&#x003BB;</mi><mi>D</mi></msub><mo>&#x0002C;</mo><mspace width="2em" /><mi>&#x003C4;</mi><msub><mi>&#x003C9;</mi><mrow><mi>p</mi><mi>e</mi></mrow></msub><mo>&#x02265;</mo><mn>1</mn></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>&#x003BB;</mi><mi>D</mi><mn>2</mn></msubsup><mo>&#x0003D;</mo><msub><mi>&#x003B5;</mi><mn>0</mn></msub><msub><mi>&#x00398;</mi><mi>e</mi></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mi>e</mi><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002C;</mo><mspace width="1em" /><msubsup><mi>&#x003C9;</mi><mrow><mi>p</mi><mi>e</mi></mrow><mn>2</mn></msubsup><mo>&#x0003D;</mo><msup><mi>e</mi><mn>2</mn></msup><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>m</mi><mi>e</mi></msub><msub><mi>&#x003B5;</mi><mn>0</mn></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>Θₑ = kBTₑ/e 取 AB 的余辉冷却式。反鞘消退时的短时返流以及低密度近壁速度分布，都没有在这个背景随动估计中单独计算。</p></div><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">对照速度大小</span> 体区与首格的偏差</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>e</mi></msub><mo>&#x0003C;</mo><mn>0</mn><mspace width="1em" /><mi>&#x027FA;</mi><mspace width="1em" /><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></msub><mo>&#x0003C;</mo><mn>0</mn><mspace width="1em" /><mo stretchy="false">&#x00028;</mo><msub><mi>n</mi><mi>e</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>e</mi></msub><mo>&#x0003C;</mo><mn>0</mn><mspace width="1em" /><mi>&#x027FA;</mi><mspace width="1em" /><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></msub><mo>&#x0003C;</mo><mn>0</mn><mspace width="1em" /><mo stretchy="false">&#x00028;</mo><msub><mi>n</mi><mi>e</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>300 ns、z = 1.936 mm 处，AB 给出 −6.30 km/s，PIC 为 −2.84 km/s。在 1 μs、z = 0.04055 mm 的首格，AB 延拓为 −801.59 km/s，PIC 为 −54.66 km/s。近壁幅值差异保留在图中。</p><p>PIC 的速度是同一取样体内粒子法向速度的一阶矩。完整中央柱和中央窄条分别取样，只比较有效粒子数至少为 10 的格心。图的速度单位为 km/s。</p></div></details></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 由总电流约束求电子流</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>e</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mo>&#x02211;</mo><mi>s</mi></msub><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></msub><mo>&#x0002B;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mo>&#x0002F;</mo><mi>e</mi><mo stretchy="false">&#x00029;</mo><msub><mo>&#x02202;</mo><mi>t</mi></msub><msub><mi>E</mi><mi>z</mi></msub></mrow><mrow><msub><mi>n</mi><mi>e</mi></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>e</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mo>&#x02211;</mo><mi>s</mi></msub><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></msub><mo>&#x0002B;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mo>&#x0002F;</mo><mi>e</mi><mo stretchy="false">&#x00029;</mo><msub><mo>&#x02202;</mo><mi>t</mi></msub><msub><mi>E</mi><mi>z</mi></msub></mrow><mrow><msub><mi>n</mi><mi>e</mi></msub></mrow></mfrac></mrow></math></div><p>各物种均为单价正离子，有符号粒子通量向外为正。余辉早期用冻结离子和电子回返，采用下方的接续支。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">合并有符号电流</span> 浮置代表柱中的总电流</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>e</mi><munder><mo>&#x02211;</mo><mi>s</mi></munder><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></msub><mo>&#x02212;</mo><mi>e</mi><msub><mi>n</mi><mi>e</mi></msub><msub><mi>u</mi><mi>e</mi></msub><mo>&#x0002B;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mo>&#x02202;</mo><mi>t</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>e</mi><munder><mo>&#x02211;</mo><mi>s</mi></munder><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></msub><mo>&#x02212;</mo><mi>e</mi><msub><mi>n</mi><mi>e</mi></msub><msub><mi>u</mi><mi>e</mi></msub><mo>&#x0002B;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mo>&#x02202;</mo><mi>t</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><p>此闭合忽略代表柱净横向电荷电流的散度及背面额外位移电流。近壁电场快速改变时，单用 ΣΓ_s/nₑ 会漏掉位移电流贡献。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">计算位移电流</span> 从同一对场剖面求时间项</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msub><mo>&#x02202;</mo><mi>t</mi></msub><msub><mi>E</mi><mi>z</mi></msub><msub><mo stretchy="false">&#x00029;</mo><mi>f</mi></msub><mo>&#x02243;</mo><mfrac><mrow><msubsup><mi>E</mi><mi>f</mi><mrow><mi>m</mi></mrow></msubsup><mo>&#x02212;</mo><msubsup><mi>E</mi><mi>f</mi><mrow><mi>m</mi><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup></mrow><mrow><mi>&#x00394;</mi><msub><mi>t</mi><mi>m</mi></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msub><mo>&#x02202;</mo><mi>t</mi></msub><msub><mi>E</mi><mi>z</mi></msub><msub><mo stretchy="false">&#x00029;</mo><mi>f</mi></msub><mo>&#x02243;</mo><mfrac><mrow><msubsup><mi>E</mi><mi>f</mi><mrow><mi>m</mi></mrow></msubsup><mo>&#x02212;</mo><msubsup><mi>E</mi><mi>f</mi><mrow><mi>m</mi><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup></mrow><mrow><mi>&#x00394;</mi><msub><mi>t</mi><mi>m</mi></msub></mrow></mfrac></mrow></math></div><p>面场由电子谱、正离子物理格密度、泊松方程与浮置表面充电共同求出。代入密度为 n_ref 乘当地谱密度比。此处未另行推进电子动量方程。</p></div></details></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">给出离子电流</span> 反馈中的离子通量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>&#x00393;</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup><mo>&#x0002C;</mo><mi mathvariant="normal">z</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>&#x00393;</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup><mo>&#x0002C;</mo><mi mathvariant="normal">z</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>&#x00393;</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>3</mn><mo>&#x0002B;</mo></msubsup><mo>&#x0002C;</mo><mi mathvariant="normal">z</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>&#x00393;</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup><mo>&#x0002C;</mo><mi mathvariant="normal">z</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>&#x00393;</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup><mo>&#x0002C;</mo><mi mathvariant="normal">z</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>&#x00393;</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>3</mn><mo>&#x0002B;</mo></msubsup><mo>&#x0002C;</mo><mi mathvariant="normal">z</mi></mrow></msub></mrow></math></div><p>场推动离子，三种离子的密度与通量更新后用于新一轮场求解。这里用物理格的通量；壁面上的单向撞壁计数用于表面充电边界。</p></div></details><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">继承关光条件</span> 关光初期保留开光末的电流</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">w</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>u</mi><mrow><mi mathvariant="normal">o</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">b</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><mfrac><mrow><mi>&#x003B4;</mi><msub><mi>&#x00393;</mi><mi>T</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mrow><mi mathvariant="normal">t</mi><mi mathvariant="normal">h</mi></mrow></msub><mi>&#x003C4;</mi></mrow></msup></mrow><mrow><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">w</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>u</mi><mrow><mi mathvariant="normal">o</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">b</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><mfrac><mrow><mi>&#x003B4;</mi><msub><mi>&#x00393;</mi><mi>T</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mrow><mi mathvariant="normal">t</mi><mi mathvariant="normal">h</mi></mrow></msub><mi>&#x003C4;</mi></mrow></msup></mrow><mrow><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><p>u_orb 取断流轨道、局部近壁动力学计算或冻结负鞘的截断速度矩。δΓ_T 是在关光瞬间将这一速度支接到开光末电子电流所需的差额。ν_th 约 1.65×10⁸ s⁻¹。</p></div></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

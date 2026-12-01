Illuminated potential and normal field · 开光阶段电势与法向电场
========================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **Which potential supplies the force on illuminated ions, and what is its reference?**

.. container:: ap-lang ap-lang-zh

   **开光期间，哪条电势剖面驱动离子？电势零点怎样选择？**

.. container:: ap-lang ap-lang-en

   The mask emits an outgoing half-Maxwellian at thermal voltage V_s with number flux Γ₀. v_T is its one-component velocity scale, m_e the electron mass, and n_w⁺ the surface density of that outgoing population. N₀ is the locally predicted gas-ion background. y=(φ−φ_b)/V_s measures potential relative to the sheath edge in emission-voltage units. N_b is the gas reference density at 10 mm, f the outward fraction at the edge and ε₀ the vacuum permittivity. G_f sets excess density; its integral H_f sets the squared field. The initial inverse sheath has a wall positive relative to the neighboring plasma.

.. container:: ap-lang ap-lang-zh

   掩模出射半麦氏分布，热电压为 V_s，数通量为 Γ₀；v_T 是单个分量的速度尺度，m_e 为电子质量，n_w⁺ 是出射半群的表面密度。N₀ 为局地气相离子背景。 y=(φ−φ_b)/V_s 是相对鞘缘的电势除以发射热电压；N_b 为 10 mm 处的气相参考密度，f 为鞘缘出射比例，ε₀ 为真空介电常数。G_f 决定超额密度，积分 H_f 决定场强平方。开光形成反鞘时，壁面对邻近等离子体呈正势。

**Manuscript equations · 论文式号**　:ref:`Eq. (5∗) <l01-eq-early>`, :ref:`Eq. (6) <l01-eq-inv>`, :ref:`Eq. (8∗) <l01-eq-force>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-on-field-initial">Free-flight clock · 飞行时标</a></li><li><a href="#l01-on-field-inverse">Poisson integral · 泊松一次积分</a></li><li><a href="#l01-on-field-drive">Driving field · 离子驱动场</a></li></ol></nav>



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
   <summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">从平板电荷分离出发</span><span lang="en">Start with planar charge separation</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\partial_zE_z=\frac{e(n_i-n_e)}{\epsilon_0},\quad E_z=-\partial_z\phi,\quad E_z(\infty)=0</span><p><span lang="zh-CN">z 从金属指向气体。初态中性且场为零；给定远处零场后，对净电荷空间积分可定出 E_z，势差还需指定同一参考高度。</span><span lang="en">Take +z from metal into gas. The neutral initial state has zero field. The far-field condition fixes E_z from the integrated net charge. Compare potentials relative to the same reference height.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-inv">(6)</a> <a href="../formulas.html#l01-eq-force">(8∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">泊松方程与远处边界</span><span lang="en">Poisson equation and far boundary</span></a> <a href="#orig-p3"><span lang="zh-CN">泊松第一积分</span><span lang="en">Poisson first integral</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">对自由飞行电子云积分</span><span lang="en">Integrate the free-flight charge cloud</span></span></summary>
   <div class="l01-body"><span class="l01-equation">E_{\rm ff}=\frac{e\Gamma_0t}{\epsilon_0}\!\left[e^{-\eta^2}-\sqrt\pi\,\eta\operatorname{erfc}\eta\right],\quad \eta=\frac z{\sqrt2v_Tt}</span><p><span lang="zh-CN">气相背景准中性，故只需对式 (5) 的壁射超额密度从 z 积至远处。壁面场起初正比于 t，有限飞行限制过渡期的超额密度。</span><span lang="en">The gas background is quasineutral, so integrate only the wall excess of Eq. (5) from z outward. Wall field initially grows linearly with t, and finite transit limits the transitional excess.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-early">(5∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a2"><span lang="zh-CN">开光电荷分离</span><span lang="en">Charge separation after turn-on</span></a> <a href="#orig-a3"><span lang="zh-CN">自由飞行的电子云</span><span lang="en">Freely streaming electron cloud</span></a> <a href="#orig-a4"><span lang="zh-CN">从有限抵达进入准稳反鞘</span><span lang="en">Finite flight to a steady inverse sheath</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">用泊松一次积分求势</span><span lang="en">Invert the Poisson first integral</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{gathered}H_f(y)=\int_0^y G_f(s)ds,\quad B_f=\ln[n_w^+/(fN_b)],\\z=\sqrt{\frac{\epsilon_0V_s}{2eN_b}}\int_{y_f(z)}^{B_f}\frac{ds}{\sqrt{H_f(s)}}.\end{gathered}</span><p><span lang="zh-CN">将泊松方程乘以 y 的空间导数，用鞘缘零电场定积分常数。壁面匹配给出 B_f；反演单调积分得到 y_f，到鞘缘后延拓为零。N_b 取 10 mm 处背景。</span><span lang="en">Multiply Poisson’s equation by the spatial slope and use zero edge field to fix the integration constant. The wall value is B_f. Invert the distance integral for y_f and continue it by zero outside. N_b is the background at 10 mm.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-inv">(6)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a5"><span lang="zh-CN">反鞘第一积分</span><span lang="en">Inverse-sheath first integral</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">以充电时间限制壁势垒</span><span lang="en">Limit the wall barrier by charging time</span></span></summary>
   <div class="l01-body"><span class="l01-equation">B_*=\min\left(B_1,\frac{e\Gamma_0v_T}{\epsilon_0V_s}\sqrt{\frac\pi8}\,t^2\right),\quad N_*=n_w^+e^{-B_*}</span><p><span lang="zh-CN">式 (8) 给正壁势垒设定早期 t² 增长及准稳上限 B₁=ln(n_w⁺/N_b)。调整 N_* 以继续匹配同一壁面出射密度。</span><span lang="en">Eq. (8) grows the positive barrier as t² initially and caps it at B₁=ln(n_w⁺/N_b). Adjust N_* to match the original outgoing wall density.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-force">(8∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">有限充电时间</span><span lang="en">Finite charging time</span></a> <a href="#orig-p2"><span lang="zh-CN">掩膜的发射速率与速度</span><span lang="en">Emission rate and speed</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">反演单库驱动势</span><span lang="en">Invert the single-reservoir driving potential</span></span></summary>
   <div class="l01-body"><span class="l01-equation">z=\sqrt{\frac{\epsilon_0V_s}{2eN_*}}\int_y^{B_*}\frac{ds}{\sqrt{H_1(s)}}</span><p><span lang="zh-CN">将 B_*、N_* 代入式 (6) 的 f=1 一次积分。反演每个高度的 y 并在鞘缘外取零；f_C 仅属于电子密度闭合。</span><span lang="en">Insert B_* and N_* into the f=1 first integral of Eq. (6). Invert for y at each height and continue by zero outside the edge. The f_C branch is used for the electron-density closure.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-inv">(6)</a> <a href="../formulas.html#l01-eq-force">(8∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p3"><span lang="zh-CN">泊松第一积分</span><span lang="en">Poisson first integral</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 最终表达式</span><span lang="en">AB · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">求开光基线场与参考势差</span><span lang="en">Obtain the baseline field and potential difference</span></span><span class="l01-equation">\begin{aligned}E_z^{\rm AB}(z)&amp;=\frac{e}{\epsilon_0}\int_z^\infty (n_e^{\rm AB}-n_i^{\rm AB})\,dz&#x27;,\\\phi(z)-\phi(z_r)&amp;=-\int_{z_r}^zE_z^{\rm AB}\,dz&#x27;.\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">对所处阶段的 AB 超额密度积分。成熟时用式 (6) 的 f=1 分支，式 (8) 等价给出 E_z=√(2eN_bVₛH₁/ε₀) 及 Vₛ[y₁(z)−y₁(zᵣ)]。单位分别是 V/m 与 V。</span><span lang="en">Integrate the AB excess at the chosen stage. For the mature f=1 branch, Eqs. (6) and (8) equivalently give E_z=√(2eN_bVₛH₁/ε₀) and Vₛ[y₁(z)−y₁(zᵣ)]. The units are V/m and V.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a0"><span lang="zh-CN">AB · 掩膜上方的法向场与势差</span><span lang="en">AB · Field and potential above the mask</span></a> <a href="#orig-a6"><span lang="zh-CN">怎样比较法向场</span><span lang="en">Comparing the normal field</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-early">(5∗)</a> <a href="../formulas.html#l01-eq-inv">(6)</a> <a href="../formulas.html#l01-eq-force">(8∗)</a><a class="l01-compare-link" href="#l01-on-field-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 最终表达式</span><span lang="en">TS · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">给出离子实际使用的驱动场</span><span lang="en">Obtain the field that drives the ions</span></span><span class="l01-equation">\begin{aligned}E_z^{\rm TS}&amp;=\sqrt{\frac{2eN_*V_s}{\epsilon_0}H_1(y)},\\\phi(z)-\phi(z_r)&amp;=V_s[y(z)-y(z_r)].\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">取向外的场根，参考势统一取在 zᵣ。开光 TS 的驱动场为给定场，用式 (8) 求值；对另行报告的 TS 离子与电子密度作泊松积分会得到不同结果。</span><span lang="en">Choose the outward field root and a common reference zᵣ. During illumination Eq. (8) supplies the prescribed TS driving field. The separately reported TS particle densities give a different Poisson source.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p0"><span lang="zh-CN">TS · 开光反鞘与离子驱动场</span><span lang="en">TS · Inverse sheath and ion-driving field</span></a> <a href="#orig-p4"><span lang="zh-CN">对比同一区间的势差</span><span lang="en">Voltage over a common interval</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-force">(8∗)</a><a class="l01-compare-link" href="#l01-on-field-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-on-field-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="phi,Ez" data-stage="on" data-window="mask" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. _l01-on-field-initial:

1. Free-flight clock · 飞行时标
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   AB adds the ballistic excess to the gas-ion background N₀. The early TS wall term has the same free-flight construction; its gas term can count the surviving gas-born electron paths. To estimate the end of ballistic motion, integrate the growing surface field until the electron impulse reaches one thermal momentum.

.. container:: ap-lang ap-lang-zh

   AB 将弹道发射电子加到气相离子背景 N₀ 上。早期 TS 的壁射项相同，气相可用仍能抵达的光生电子路径计数。随时间增长的表面场对电子的冲量达到一个热动量时，自由飞行近似开始失效。


.. math::

   n_e^{\rm AB}=N_0+n_{\rm ff},\quad E_w\simeq e\Gamma_0t/\epsilon_0,\quad t_{\rm ff}^2=\frac{2\epsilon_0 m_ev_T}{e^2\Gamma_0}.

.. _l01-on-field-inverse:

2. Poisson integral · 泊松一次积分
--------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Write the local excess in terms of y, the potential above the outer edge in units of emission voltage. Returning orbits occupy a finite normal-velocity interval; its Maxwellian integral supplies the error function. Multiply Poisson’s equation by the slope of y and impose zero slope at the outer edge.

.. container:: ap-lang ap-lang-zh

   用无量纲势 y 表示局地超额电子。折返电子占据一段有限的法向速度，其麦氏积分产生误差函数。将泊松方程乘 y 的空间导数，在鞘缘取电场为零，得到一次积分。


.. math::

   G_f=e^y[1+(2f-1)\operatorname{erf}\sqrt y]-1,\quad H_f(y)=\int_0^yG_f(s)\,ds,\quad\tfrac12(y^\prime)^2=eN_bH_f/(\epsilon_0V_s).

.. figure:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/sheath-branches.svg
   :alt: Returning and passing electrons in the ion-driving field; the density closure can have a different edge.
   :width: 85%

   Returning and passing electrons in the ion-driving field; the density closure can have a different edge. 离子驱动场内的折返与穿越电子，密度闭合可有另一鞘缘。

.. _l01-on-field-drive:

3. Driving field · 离子驱动场
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Take the negative height derivative of the potential; y decreases away from the positive wall, so the field accelerates ions toward positive z. Use f=1 in this force even when TS uses a different f for electron density. TS caps the early wall barrier by a term proportional to t², which grows from an initially uncharged state.

.. container:: ap-lang ap-lang-zh

   电势对高度求负导数。正壁附近的 y 向外降低，电场将离子向正 z 加速。计算驱动力时取 f=1，即使 TS 密度使用另一 f。TS 用正比于 t² 的早期充电上限限制势垒，使其从无初始电荷的状态起步。


.. math::

   E_z=-V_sy^\prime=\sqrt{2eN_*V_sH_1/\epsilon_0},\qquad \phi(z)-\phi(z_r)=V_s[y(z)-y(z_r)].

.. container:: ap-lang ap-lang-en

   **Startup field.** Over a neutral background, integrate the freely streaming electron charge from height z to the field-free exterior. Here η is flight distance in units of the thermal transit distance at time t.

.. container:: ap-lang ap-lang-zh

   **点亮之初的场。** 在中性背景上，从远端零场边界向内积分自由飞行电子的空间电荷，可得下式。η 是高度与时刻 t 的特征热飞行距离之比。

.. math::

   E_{\rm ff}=\frac{e\Gamma_0 t}{\epsilon_0}\left[e^{-\eta^2}-\sqrt{\pi}\,\eta\,{\rm erfc}(\eta)\right],\qquad \eta=\frac{z}{\sqrt{2}\,v_Tt}.

.. container:: ap-lang ap-lang-en

   At the wall, the free-flight field scales as t. In the prescribed ion force, B* scales as t² and H₁ scales as B* to the power 3/2; its wall field therefore scales as t to the power 3/2. In the paired startup calculation, replacing the driving field by the free-flight field for the first 0.2004 ns shifted the 100 ns ion profile by 2.9 × 10⁻⁹ in integrated absolute difference relative to the reference inventory. The peak stayed at 1.335 mm. :doc:`Benchmark diagnostics <../diagnostics>`.

.. container:: ap-lang ap-lang-zh

   壁面处的自由飞行场正比于 t；离子驱动势垒 B* 正比于 t²，H₁ 在小势垒极限正比于 B* 的 3/2 次幂，故其壁面场正比于 t 的 3/2 次幂。在两组同样细化时间步的启动检验中，仅将最初 0.2004 ns 的离子驱动场换成自由飞行场。100 ns 的总离子剖面绝对差积分除以参考柱库存为 2.9 × 10⁻⁹，峰仍位于 1.335 mm。:doc:`论文算例诊断 <../diagnostics>`。

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   Adding any spatially constant voltage to φ leaves its derivative and every ion trajectory unchanged. A positive z-directed field accelerates a singly charged positive ion away from the mask.

.. container:: ap-lang ap-lang-zh

   给 φ 加上空间常数后，场和全部离子轨迹不变。正的法向电场将单价正离子向远离掩模的方向加速。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 掩膜上方的法向场与势差</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mfrac><mrow><mi>e</mi></mrow><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></mfrac><msubsup><mo>&#x0222B;</mo><mi>z</mi><mo>&#x0221E;</mo></msubsup><mi>&#x003B4;</mi><mi>n</mi><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>s</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mfrac><mrow><mi>e</mi></mrow><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></mfrac><msubsup><mo>&#x0222B;</mo><mi>z</mi><mo>&#x0221E;</mo></msubsup><mi>&#x003B4;</mi><mi>n</mi><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>s</mi></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>V</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mo>&#x02212;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>z</mi></msubsup><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>s</mi></mrow></math></div><p>取 z = 0 为金属表面，e 为正的元电荷。中心曲线采用同一开光时刻的 AB 电子密度与总正离子密度，按平板几何和远处场为零重建。电势零点取同一时刻的金属电位。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">确定积分常数</span> 泊松方程与远处边界</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mi>e</mi><mspace width="0.167em" /><mi>&#x003B4;</mi><mi>n</mi><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mi>e</mi><mspace width="0.167em" /><mi>&#x003B4;</mi><mi>n</mi><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></math></div><p>三种正离子均为单电荷，故 ρ=e(N_AB−n_e)。平板的泊松方程和 E_z=−∂zφ 给出左侧积分；Vₘ 的绝对数值还涉及整块导体及接地环境。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>3</mn><mo>&#x0002B;</mo></msubsup></mrow></msub></mrow></math></div></div></details><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">选择脉冲阶段</span> 开光电荷分离</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B4;</mi><mi>n</mi><mo>&#x0003D;</mo><msub><mi>n</mi><mi>e</mi></msub><mo>&#x02212;</mo><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B4;</mi><mi>n</mi><mo>&#x0003D;</mo><msub><mi>n</mi><mi>e</mi></msub><mo>&#x02212;</mo><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub></mrow></math></div><p>脉冲前 nₑ=N_AB=0。自由飞行、有限抵达过渡与准稳反鞘三段用同一空间积分；过渡段取两个候选增量的较小值。</p></div><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">累计初始发射</span> 自由飞行的电子云</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B4;</mi><msub><mi>n</mi><mi>b</mi></msub><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>1</mn><mn>2</mn></mfrac></mstyle><msub><mi>n</mi><mo>&#x0002A;</mo></msub><mo>erfc</mo><mspace width="negativethinmathspace" /><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mfrac><mrow><mi>z</mi></mrow><mrow><msqrt><mn>2</mn></msqrt><msub><mi>v</mi><mi>T</mi></msub><mi>t</mi></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B4;</mi><msub><mi>n</mi><mi>b</mi></msub><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>1</mn><mn>2</mn></mfrac></mstyle><msub><mi>n</mi><mo>&#x0002A;</mo></msub><mo>erfc</mo><mspace width="negativethinmathspace" /><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mfrac><mrow><mi>z</mi></mrow><mrow><msqrt><mn>2</mn></msqrt><msub><mi>v</mi><mi>T</mi></msub><mi>t</mi></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><p>以壁面出射通量 Γ₀ 和热速 v_T 给半麦克斯韦分布归一。自由飞行在累计壁场冲量接近热速时结束。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>v</mi><mi>T</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mi>e</mi><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>n</mi><mo>&#x0002A;</mo></msub><mo>&#x0003D;</mo><msqrt><mrow><mn>2</mn><mi>&#x003C0;</mi></mrow></msqrt><msub><mi>&#x00393;</mi><mn>0</mn></msub><mo>&#x0002F;</mo><msub><mi>v</mi><mi>T</mi></msub></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>t</mi><mi>b</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mn>2</mn><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mi>m</mi><mi>e</mi></msub><msub><mi>v</mi><mi>T</mi></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><msup><mi>e</mi><mn>2</mn></msup><msub><mi>&#x00393;</mi><mn>0</mn></msub><mo stretchy="false">&#x00029;</mo></mrow></msqrt></mrow></math></div></div></details><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">接入反鞘</span> 从有限抵达进入准稳反鞘</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B4;</mi><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>N</mi><mi>b</mi></msub><mo stretchy="false">&#x0007B;</mo><msup><mi>e</mi><mi>y</mi></msup><mo stretchy="false">[</mo><mn>1</mn><mo>&#x0002B;</mo><mo>erf</mo><mo stretchy="false">&#x00028;</mo><msqrt><mi>y</mi></msqrt><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x02212;</mo><mn>1</mn><mo stretchy="false">&#x0007D;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B4;</mi><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>N</mi><mi>b</mi></msub><mo stretchy="false">&#x0007B;</mo><msup><mi>e</mi><mi>y</mi></msup><mo stretchy="false">[</mo><mn>1</mn><mo>&#x0002B;</mo><mo>erf</mo><mo stretchy="false">&#x00028;</mo><msqrt><mi>y</mi></msqrt><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x02212;</mo><mn>1</mn><mo stretchy="false">&#x0007D;</mo></mrow></math></div><p>令 y=(φ−φ_b)/V_s，V_s=3 V。N_b 是开光气相前驱解在 10 mm 处的参考密度。t_b 之后且 tω_pe&lt;1 时，δn=min(δn_b,δn_s) 是 AB 的过渡约定；tω_pe≥1 后取 δn_s。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>&#x003C9;</mi><mrow><mi>p</mi><mi>e</mi></mrow><mn>2</mn></msubsup><mo>&#x0003D;</mo><msup><mi>e</mi><mn>2</mn></msup><msub><mi>N</mi><mi>b</mi></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mi>m</mi><mi>e</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div></div><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">由壁垒求势形</span> 反鞘第一积分</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>E</mi><mi>z</mi><mn>2</mn></msubsup><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>e</mi><msub><mi>N</mi><mi>b</mi></msub><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mo stretchy="false">&#x00029;</mo><mi>F</mi><mo stretchy="false">&#x00028;</mo><mi>y</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>E</mi><mi>z</mi><mn>2</mn></msubsup><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>e</mi><msub><mi>N</mi><mi>b</mi></msub><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mo stretchy="false">&#x00029;</mo><mi>F</mi><mo stretchy="false">&#x00028;</mo><mi>y</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>B=ln[n*/(2N_b)] 给出壁面势垒，以发射分布匹配体区；在鞘缘之外 y=0。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>F</mi><mo stretchy="false">&#x00028;</mo><mi>y</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mi>y</mi></msup><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x0002B;</mo><mo>erf</mo><msqrt><mi>y</mi></msqrt><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mn>1</mn><mo>&#x02212;</mo><mi>y</mi><mo>&#x02212;</mo><mn>2</mn><msqrt><mrow><mi>y</mi><mo>&#x0002F;</mo><mi>&#x003C0;</mi></mrow></msqrt></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x0003D;</mo><msqrt><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>e</mi><msub><mi>N</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></msqrt><msubsup><mo>&#x0222B;</mo><mi>y</mi><mi>B</mi></msubsup><mfrac><mrow><mi>d</mi><mi>u</mi></mrow><mrow><msqrt><mrow><mi>F</mi><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo></mrow></msqrt></mrow></mfrac></mrow></math></div></div></details></details></details><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">与实际格心比较</span> 怎样比较法向场</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>E</mi><mo accent="true">&#x02015;</mo></mover><mrow><mo stretchy="false">[</mo><mi>a</mi><mo>&#x0002C;</mo><mi>b</mi><mo stretchy="false">]</mo></mrow></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mo stretchy="false">[</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><mi>b</mi><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mi>b</mi><mo>&#x02212;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>E</mi><mo accent="true">&#x02015;</mo></mover><mrow><mo stretchy="false">[</mo><mi>a</mi><mo>&#x0002C;</mo><mi>b</mi><mo stretchy="false">]</mo></mrow></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mo stretchy="false">[</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><mi>b</mi><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mi>b</mi><mo>&#x02212;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>图中电场点标在区间中点，单位 kV/m；这和点值、格心两侧面场的算术平均是不同的采样。两套 PIC 诊断分别为全柱或高频窄条，均保留实际输出时间。</p></div></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 开光反鞘与离子驱动场</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mn>2</mn><mi>e</mi><msub><mover><mi>N</mi><mo>&#x0007E;</mo></mover><mi>b</mi></msub><msub><mi>V</mi><mi>s</mi></msub><mi>S</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C8;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></msqrt></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mn>2</mn><mi>e</mi><msub><mover><mi>N</mi><mo>&#x0007E;</mo></mover><mi>b</mi></msub><msub><mi>V</mi><mi>s</mi></msub><mi>S</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C8;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></msqrt></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>V</mi><mi>m</mi></msub><mo>&#x0003D;</mo><msub><mi>V</mi><mi>s</mi></msub><mo stretchy="false">[</mo><mi>&#x003C8;</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>B</mi><mo stretchy="false">]</mo></mrow></math></div><p>Vₛ=3 V 是发射能标对应的热电压。B、ψ 分别为壁面和当地相对鞘缘的正电势除以 Vₛ。金属以外取开放方向，鞘缘外场为零。中心图从 TS 离子轨道实际使用的法向场表积分，早期各时刻在同一张表上插值；这支是开光阶段的单向驱动。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">确定壁面上限</span> 有限充电时间</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>B</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">b</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">l</mi></mrow></msub><mo>&#x0002C;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">q</mi><mi mathvariant="normal">s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002C;</mo><mspace width="1em" /><msub><mover><mi>N</mi><mo>&#x0007E;</mo></mover><mi>b</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mo>&#x0002A;</mo></msub><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>B</mi></mrow></msup><mo>&#x0002F;</mo><mn>2</mn></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>B</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">b</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">l</mi></mrow></msub><mo>&#x0002C;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">q</mi><mi mathvariant="normal">s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002C;</mo><mspace width="1em" /><msub><mover><mi>N</mi><mo>&#x0007E;</mo></mover><mi>b</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mo>&#x0002A;</mo></msub><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>B</mi></mrow></msup><mo>&#x0002F;</mo><mn>2</mn></mrow></math></div><p>t=0 单独取场与势差为零。n* 是表面发射半空间速度分布的密度尺度。N_b(t) 是由气相离子输运计算的 10 mm 参考密度。B_qs 由返回和出射电子在鞘缘的密度匹配给出；B_bal 由自由飞行电子的空间电荷给出。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>B</mi><mrow><mi mathvariant="normal">q</mi><mi mathvariant="normal">s</mi></mrow></msub><mo>&#x0003D;</mo><mi>ln</mi><mo stretchy="false">[</mo><msub><mi>n</mi><mo>&#x0002A;</mo></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><msub><mi>N</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>B</mi><mrow><mi mathvariant="normal">b</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">l</mi></mrow></msub><mo>&#x0003D;</mo><mi>e</mi><msub><mi>&#x00393;</mi><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">m</mi></mrow></msub><msub><mi>v</mi><mi>T</mi></msub><msqrt><mrow><mi>&#x003C0;</mi><mo>&#x0002F;</mo><mn>8</mn></mrow></msqrt><mspace width="0.167em" /><msup><mi>t</mi><mn>2</mn></msup><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mi>V</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">给定发射输入</span> 掩膜的发射速率与速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>v</mi><mi>T</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mi>e</mi><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>n</mi><mo>&#x0002A;</mo></msub><mo>&#x0003D;</mo><msqrt><mrow><mn>2</mn><mi>&#x003C0;</mi></mrow></msqrt><msub><mi>&#x00393;</mi><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">m</mi></mrow></msub><mo>&#x0002F;</mo><msub><mi>v</mi><mi>T</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>v</mi><mi>T</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mi>e</mi><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>n</mi><mo>&#x0002A;</mo></msub><mo>&#x0003D;</mo><msqrt><mrow><mn>2</mn><mi>&#x003C0;</mi></mrow></msqrt><msub><mi>&#x00393;</mi><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">m</mi></mrow></msub><mo>&#x0002F;</mo><msub><mi>v</mi><mi>T</mi></msub></mrow></math></div><p>Γ_em 是单位金属面积每秒的光电子发射数，来自入射光子通量与材料的光电子产额。该归一化针对发射侧的一支半空间速度分布。</p></div></details></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">求解场的空间形状</span> 泊松第一积分</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x0003D;</mo><msqrt><mrow><mfrac><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mi>V</mi><mi>s</mi></msub></mrow><mrow><mn>2</mn><mi>e</mi><msub><mover><mi>N</mi><mo>&#x0007E;</mo></mover><mi>b</mi></msub></mrow></mfrac></mrow></msqrt><msubsup><mo>&#x0222B;</mo><mi>&#x003C8;</mi><mi>B</mi></msubsup><mfrac><mrow><mi>d</mi><mi>y</mi></mrow><mrow><msqrt><mrow><mi>S</mi><mo stretchy="false">&#x00028;</mo><mi>y</mi><mo stretchy="false">&#x00029;</mo></mrow></msqrt></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x0003D;</mo><msqrt><mrow><mfrac><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mi>V</mi><mi>s</mi></msub></mrow><mrow><mn>2</mn><mi>e</mi><msub><mover><mi>N</mi><mo>&#x0007E;</mo></mover><mi>b</mi></msub></mrow></mfrac></mrow></msqrt><msubsup><mo>&#x0222B;</mo><mi>&#x003C8;</mi><mi>B</mi></msubsup><mfrac><mrow><mi>d</mi><mi>y</mi></mrow><mrow><msqrt><mrow><mi>S</mi><mo stretchy="false">&#x00028;</mo><mi>y</mi><mo stretchy="false">&#x00029;</mo></mrow></msqrt></mrow></mfrac></mrow></math></div><p>S 由鞘内的出射电子、折返电子与离子背景的净电荷对 ψ 的一次积分构成。固定时刻的 ψ(z) 可从单调的一元积分反演。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>S</mi><mo stretchy="false">&#x00028;</mo><mi>y</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mi>y</mi></msup><mo>&#x02212;</mo><mn>1</mn><mo>&#x02212;</mo><mi>y</mi><mo>&#x0002B;</mo><msup><mi>e</mi><mi>y</mi></msup><mo>erf</mo><msqrt><mrow><mi>y</mi></mrow></msqrt><mo>&#x02212;</mo><mn>2</mn><msqrt><mrow><mi>y</mi><mo>&#x0002F;</mo><mi>&#x003C0;</mi></mrow></msqrt></mrow></math></div></div><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">对齐实际格心</span> 对比同一区间的势差</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>E</mi><mo accent="true">&#x02015;</mo></mover><mrow><mi>j</mi><mo>&#x0002B;</mo><mn>1</mn><mo>&#x0002F;</mo><mn>2</mn></mrow></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mo stretchy="false">[</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mrow><mi>j</mi><mo>&#x0002B;</mo><mn>1</mn></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>j</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mrow><mi>j</mi><mo>&#x0002B;</mo><mn>1</mn></mrow></msub><mo>&#x02212;</mo><msub><mi>z</mi><mi>j</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>E</mi><mo accent="true">&#x02015;</mo></mover><mrow><mi>j</mi><mo>&#x0002B;</mo><mn>1</mn><mo>&#x0002F;</mo><mn>2</mn></mrow></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mo stretchy="false">[</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mrow><mi>j</mi><mo>&#x0002B;</mo><mn>1</mn></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>j</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mrow><mi>j</mi><mo>&#x0002B;</mo><mn>1</mn></mrow></msub><mo>&#x02212;</mo><msub><mi>z</mi><mi>j</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>图中的电场由区间两端的势差计算，PIC 使用相同端点与距离。光照期间，TS 采用的法向场约束离子轨道；密度输出还有有限格内沉积效应。</p></div></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

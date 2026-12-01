Illuminated electron scalar temperature · 开光阶段电子标量温度
========================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How do the gas-born and emitted electrons, with different drifts, set a single local scalar temperature?**

.. container:: ap-lang ap-lang-zh

   **气生与壁射电子有不同漂移，怎样由两群得到一个局地标量温度？**

.. container:: ap-lang ap-lang-en

   Thermal voltage is k_B T/e in volts. Here nₛ weights one species, mₛ is its mass, and the brackets are particle-weighted velocity averages. T_g in a thermal-moment expression is converted from kelvin to volts. The mask emits an outgoing half-Maxwellian at thermal voltage V_s with number flux Γ₀. v_T is its one-component velocity scale, m_e the electron mass, and n_w⁺ the surface density of that outgoing population. N₀ is the locally predicted gas-ion background.

.. container:: ap-lang ap-lang-zh

   热电压为 k_B T/e（V）。nₛ 是该物种密度，mₛ 为其质量，尖括号是按粒子数加权的速度平均。热矩中的气体温度须从开尔文换成热电压。 掩模出射半麦氏分布，热电压为 V_s，数通量为 Γ₀；v_T 是单个分量的速度尺度，m_e 为电子质量，n_w⁺ 是出射半群的表面密度。N₀ 为局地气相离子背景。

**Manuscript equations · 论文式号**　:ref:`Eq. (9∗) <l01-eq-temp>`, :ref:`Eq. (21) <l01-eq-heatmemory>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-on-e-temperature-temp">Thermal moment · 热运动矩</a></li><li><a href="#l01-on-e-temperature-etemp">Two populations · 两群能量</a></li><li><a href="#l01-on-e-temperature-return">Transported thermal pressure · 热压输运</a></li></ol></nav>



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
   <summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">从三维速度方差定义温度</span><span lang="en">Define temperature by the velocity variance</span></span></summary>
   <div class="l01-body"><span class="l01-equation">T_s=\frac{m_s}{3e}\left[\langle|\mathbf v|^2\rangle-|\langle\mathbf v\rangle|^2\right]</span><p><span lang="zh-CN">对同一群粒子取三向二阶矩并减去整体漂移动能。mₛ 为粒子质量，e 为元电荷，所得热电压单位为 V，数值等于以 eV 表示的热能。空格心的平均值无定义。</span><span lang="en">For one population, subtract the squared mean drift from the three-dimensional speed second moment. With species mass mₛ and elementary charge e this gives thermal voltage in V, numerically the thermal energy in eV. Empty cells have undefined averages.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a4"><span lang="zh-CN">PIC 怎样读取标量温度</span><span lang="en">How PIC measures scalar temperature</span></a> <a href="#orig-p1"><span lang="zh-CN">从速度矩扣除定向漂移</span><span lang="en">Subtracting drift from velocity moments</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">读出壁面发射能标</span><span lang="en">Read the emission energy scale</span></span></summary>
   <div class="l01-body"><span class="l01-equation">v_T^2=eV_s/m_e,\qquad V_s=3\,\mathrm V</span><p><span lang="zh-CN">壁面出射半麦氏分布给出法向速度宽度。将其热电压作为开光电子温度的输入，需要一个额外闭合。</span><span lang="en">The emitted half-Maxwellian sets a normal velocity scale. Using that voltage throughout the illuminated column requires a temperature closure.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-early">(5∗)</a> <a href="../formulas.html#l01-eq-temp">(9∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">掩膜发射的热速度</span><span lang="en">Thermal speed at emission</span></a> <a href="#orig-a2"><span lang="zh-CN">出射方向与谱宽</span><span lang="en">Emission direction and spectral width</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">合并气相与壁射分布的矩</span><span lang="en">Combine the gas and wall moments</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}f&amp;=f_g+f_w,\quad (N,\mathbf J)=\int (1,\mathbf v)f\,d^3v,\\Q_v&amp;=\frac{m_e}{e}\int v^2f\,d^3v.\end{aligned}</span><p><span lang="zh-CN">按气相电子碰撞历史以及出射、折返的壁射轨道求积。先相加零、一、二阶原始矩，再用同一分布的 N 和 J 扣除漂移。</span><span lang="en">Integrate gas collision histories and outgoing and returning wall electrons. Add raw zeroth, first and second moments before removing drift with the same population’s N and J.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-temp">(9∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">从速度矩扣除定向漂移</span><span lang="en">Subtracting drift from velocity moments</span></a> <a href="#orig-p2"><span lang="zh-CN">气相电子的速度矩</span><span lang="en">Moments of gas-born electrons</span></a> <a href="#orig-p3"><span lang="zh-CN">穿过时变反鞘的发射电子</span><span lang="en">Emission through a changing inverse sheath</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">将鞘层建立时的热量差带入</span><span lang="en">Carry the thermal residual across sheath formation</span></span></summary>
   <div class="l01-body"><span class="l01-equation">K_{T0}=N(t_c)[T_e(t_c)-T_{\rm mom}(t_c)],\quad K_T=e^{-\nu_\epsilon(t-t_c)}\mathcal A_{\sigma^2/2}K_{T0}</span><p><span lang="zh-CN">在集体响应时刻 t_c，以此前温度减新矩温度定义热压差。用有限窗口扩散算子和碰撞能量损失率 ν_ε 将其传播到当前时刻。</span><span lang="en">At t_c, subtract the new moment temperature from the preceding value and multiply by density. Propagate this pressure residual with the aperture-aware spreading operator and collisional energy-loss rate ν_ε.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-heatmemory">(21)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p4"><span lang="zh-CN">保留鞘建立时的热矩</span><span lang="en">Thermal moment at sheath onset</span></a> <a href="#orig-p5"><span lang="zh-CN">散射、逃出光斑与热量损失</span><span lang="en">Scattering, transverse escape and heat loss</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 最终表达式</span><span lang="en">AB · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">处处指定发射温度</span><span lang="en">Prescribe the emission temperature throughout</span></span><span class="l01-equation">T_e^{\rm AB}(z,t)=V_s=3\,\mathrm V</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">式 (9) 在有电子的开光阶段直接指定 Vₛ。这里的均匀值来自假设，不是通过局地自由飞行分布的三个速度方差计算出的结果。</span><span lang="en">Eq. (9) prescribes Vₛ throughout the populated illuminated column. This uniform value is an assumption; evaluating three local free-flight variances is a different operation.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a3"><span lang="zh-CN">同一尺度推广到所有高度</span><span lang="en">Extending one temperature to all heights</span></a> <a href="#orig-a0"><span lang="zh-CN">AB · 开光电子温度</span><span lang="en">AB · Illuminated electron temperature</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-temp">(9∗)</a><a class="l01-compare-link" href="#l01-on-e-temperature-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 最终表达式</span><span lang="en">TS · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">得到局地标量温度</span><span lang="en">Recover the local scalar temperature</span></span><span class="l01-equation">T_e^{\rm TS}=\frac{Q_v}{3N}-\frac{m_e}{3e}\left|\frac{\mathbf J}{N}\right|^2+\frac{K_T}{N}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">先将三向动能矩中心化，鞘建立后再加上同密度归一的残差。式 (9) 中的 N 专属此能量分支，不可用独立密度闭合的 nₑ 替换。</span><span lang="en">Center the three-dimensional energy moment and add the normalized residual after sheath formation. The denominator N in Eq. (9) belongs to these energy populations; the separately closed density nₑ is not interchangeable.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p0"><span lang="zh-CN">TS · 两源热矩与建立期的热量差</span><span lang="en">TS · Two sources and thermal memory</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-temp">(9∗)</a> <a href="../formulas.html#l01-eq-heatmemory">(21)</a><a class="l01-compare-link" href="#l01-on-e-temperature-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-on-e-temperature-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="Te" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. _l01-on-e-temperature-temp:

1. Thermal moment · 热运动矩
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Thermal voltage is the kinetic-energy trace about the mean drift, divided by three and expressed per unit charge. Compute the zeroth, vector first and total squared-speed moments from the same distribution. A broad pair of counterpropagating beams can have zero mean drift and finite scalar temperature.

.. container:: ap-lang ap-lang-zh

   热电压由相对于平均漂移的速度方差迹求得，再按三个自由度和元电荷换算。零阶矩、矢量一阶矩和速率平方矩须取自同一分布。两束反向运动的粒子可有零净漂移而标量温度有限。


.. math::

   T_s=\frac{m_s}{3e}\left[\frac{\int|\mathbf v|^2 f_s\,d^3v}{n_s}-\left|\frac{\int\mathbf v f_s\,d^3v}{n_s}\right|^2\right].

.. _l01-on-e-temperature-etemp:

2. Two populations · 两群能量
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   AB assigns the emission voltage across the illuminated column. TS combines gas and wall moments and removes the directed energy. At collective onset carry the old-minus-new thermal pressure as a residual that spreads and relaxes. Dividing this residual by the moment population N preserves the matching temperature at onset.

.. container:: ap-lang ap-lang-zh

   AB 在开光时全柱取发射温度。TS 合并气生和壁射两群的速度矩，再扣除定向能。集体响应建立时，将前后两种闭合的热压差作为余项，按扩散与损失传播。用矩的粒子数 N 作分母，保证衔接时刻的温度连续。


.. math::

   T_e^{\rm AB}=V_s,\quad T_e^{\rm TS}=\frac{Q_v}{3N}-\frac{m_e}{3e}|\mathbf J/N|^2+\frac{K_T}{N},\quad K_{T0}=N(t_c)[T_e(t_c)-T_{\rm mom}(t_c)].

.. _l01-on-e-temperature-return:

3. Transporting the matching pressure · 传递衔接热压
--------------------------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Let f be the sum of gas-born and wall-emitted distributions. Form N, the vector number flux J and the energy moment Q_v by quadrature. Compute the instantaneous central thermal moment T_mom first. It can differ from the previous closure at t_c, before any particles have had time to lose energy.

.. container:: ap-lang ap-lang-zh

   令 f 为气生和壁射两群分布之和。对速度求积得到数密度 N、矢量数通量 J 和能量矩 Q_v。先计算瞬时中心热矩 T_mom。由于闭合方式切换，即使来不及发生能量损失，t_c 处的新旧热矩也可能不等。

.. math::

   N=\int f\,d^3v,\quad \mathbf J=\int\mathbf v f\,d^3v,\quad Q_v=\frac{m_e}{e}\int |\mathbf v|^2 f\,d^3v,\quad T_{\rm mom}=\frac{Q_v}{3N}-\frac{m_e}{3e}\left|\mathbf J/N\right|^2.

.. container:: ap-lang ap-lang-en

   Multiply the mismatch by N to obtain a pressure-like residual K_T (V m⁻³). Over Δt it spreads with the cold-electron displacement variance σ², including finite-aperture loss through the operator 𝒜, and decays with the collisional energy-loss frequency ν_ε. The observable T_e adds the surviving residual per particle to T_mom.

.. container:: ap-lang ap-lang-zh

   将温度差乘 N 得到热压余项 K_T（V m⁻³）。经过 Δt，余项随冷电子位移方差 σ² 展宽，算子 𝒜 还计入有限条带的损失；碰撞能损率 ν_ε 使余项衰减。最后用每个粒子分得的剩余热压修正 T_mom。

.. math::

   K_T(t_c)=N(t_c)[T_e(t_c^-)-T_{\rm mom}(t_c)],\quad K_T(t)=e^{-\nu_\epsilon\Delta t}\mathcal A_{\sigma^2/2}K_T(t_c),\quad T_e=T_{\rm mom}+K_T/N.

.. container:: ap-lang ap-lang-en

   At 10 ns the first millimeter supplies 72% of the PIC electron-column weight. The density-weighted mean absolute temperature errors over 0–20 mm are 4.11 eV for AB and 0.68 eV for TS. Weighting only by sampled thickness gives 15.58 and 2.05 eV. Thus a reader can distinguish agreement in the dense surface layer from agreement across height. :doc:`Benchmark diagnostics <../diagnostics>`.

.. container:: ap-lang ap-lang-zh

   在 10 ns，最靠壁的 1 mm 占 PIC 电子柱库存权重的 72%。0–20 mm 的温度绝对差按电子库存加权，AB 和 TS 分别为 4.11 与 0.68 eV；若仅按交叠厚度加权，则分别为 15.58 与 2.05 eV。两组误差分别侧重电子密集的壁层和全高度。:doc:`论文算例诊断 <../diagnostics>`。

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   At the matching time the residual restores the preceding thermal voltage exactly. The zeroth moment N, drift numerator and energy numerator must all use the same two populations.

.. container:: ap-lang ap-lang-zh

   在衔接时刻，热压余项恰好恢复前一分支的温度。零阶矩 N、漂移分子与能量分子都必须来自同一组粒子。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 开光电子温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mi mathvariant="normal">AB</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>T</mi><mn>0</mn></msub><mo>&#x0003D;</mo><mn>3</mn><mtext>&#x000A0;</mtext><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">V</mi></mrow></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mi mathvariant="normal">AB</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>T</mi><mn>0</mn></msub><mo>&#x0003D;</mo><mn>3</mn><mtext>&#x000A0;</mtext><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">V</mi></mrow></mrow></math></div><p>t 从点亮时算起，Tₚ = 100 ns。温度以 kBT 的电子伏特数表示。3 eV 来自掩膜光电子的给定发射能量尺度，AB 将其作为当地单温电子群的闭合值。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">确定温度尺度</span> 掩膜发射的热速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>v</mi><mi>T</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mi>e</mi><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>v</mi><mi>T</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mi>e</mi><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt></mrow></math></div><p>mₑ 为电子质量，e 为正的元电荷。Vₛ 是能量尺度所对应的电压数值。它与掩膜相对于周围等离子体的浮置电位是两个独立的量。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">识别谱宽</span> 出射方向与谱宽</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mrow><mi mathvariant="normal">o</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0221D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><msubsup><mi>v</mi><mi>T</mi><mn>2</mn></msubsup><mo stretchy="false">&#x00029;</mo></mrow></msup><mtext>&#x000A0;</mtext><mtext>&#x000A0;</mtext><mo stretchy="false">&#x00028;</mo><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mrow><mi mathvariant="normal">o</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0221D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><msubsup><mi>v</mi><mi>T</mi><mn>2</mn></msubsup><mo stretchy="false">&#x00029;</mo></mrow></msup><mtext>&#x000A0;</mtext><mtext>&#x000A0;</mtext><mo stretchy="false">&#x00028;</mo><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>AB 从发射谱参数选取 3 eV。若对只含出射、带有净漂移的半空间分布直接求三向中心方差，所得值还取决于速度截断。因此将 3 eV 用于整个气体区域是额外的物理近似。</p></div></details></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">确定空间形状</span> 同一尺度推广到所有高度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msubsup><mi>T</mi><mi>e</mi><mi mathvariant="normal">AB</mi></msubsup><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msubsup><mi>T</mi><mi>e</mi><mi mathvariant="normal">AB</mi></msubsup><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><p>气相快电子可能占有相当的随机动能。AB 没有单独求各高度快、慢群的数目份额和能量，因此无法给出体区温升的空间梯度。以 10 ns 的完整中央柱剖面即可看出这一点。</p></div></details><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">对应可测量的量</span> PIC 怎样读取标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><msub><mi>m</mi><mi>e</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac></mstyle><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><msub><mi>m</mi><mi>e</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac></mstyle><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>相同高度、相同时刻、相同取样宽度下比较标量温度。第二项包含三个漂移分量；仅扣除法向漂移会将横向有序能量计入温度。</p></div><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">识别无定义点</span> 初始真空与统计阈值</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><p>PIC 点按有效粒子数至少 10 筛选。粒子不足只影响该点的检验。从开光的第一个有电子时刻开始，AB 才有温度值。</p></div></details></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 两源热矩与建立期的热量差</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>e</mi></msub><mo>&#x0003D;</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo>&#x0002B;</mo><mi>K</mi><mo>&#x0002F;</mo><mi>N</mi><mspace width="2em" /><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0003E;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>e</mi></msub><mo>&#x0003D;</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo>&#x0002B;</mo><mi>K</mi><mo>&#x0002F;</mo><mi>N</mi><mspace width="2em" /><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0003E;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>本算例 t_c≈3.415 ns。t≤t_c 用早期气相、壁面与剩余冷电子的速度矩估计，t=0 的真空温度无定义。温度用三向中心矩，体区热电子可使其显著高于 3 eV。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">求混合热矩</span> 从速度矩扣除定向漂移</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>Q</mi><mi>g</mi></msub><mo>&#x0002B;</mo><msub><mi>Q</mi><mi>w</mi></msub></mrow><mrow><mn>3</mn><mi>N</mi></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msub><mi>m</mi><mi>e</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><msup><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007C;</mo><mfrac><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>g</mi></msub><mo>&#x0002B;</mo><msub><mi mathvariant="bold-italic">J</mi><mi>w</mi></msub></mrow><mrow><mi>N</mi></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mn>2</mn></msup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>Q</mi><mi>g</mi></msub><mo>&#x0002B;</mo><msub><mi>Q</mi><mi>w</mi></msub></mrow><mrow><mn>3</mn><mi>N</mi></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msub><mi>m</mi><mi>e</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><msup><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007C;</mo><mfrac><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>g</mi></msub><mo>&#x0002B;</mo><msub><mi mathvariant="bold-italic">J</mi><mi>w</mi></msub></mrow><mrow><mi>N</mi></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mn>2</mn></msup></mrow></math></div><p>N=N_g+N_w，J=∫v f d³v，Q=(mₑ/e)∫|v|² f d³v。该 N、J 用于热矩归一，独立密度与电子净流各自采用相应的闭合。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">累计气体出生与碰撞</span> 气相电子的速度矩</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>M</mi><mi>g</mi></msub><mo stretchy="false">[</mo><mi>P</mi><mo stretchy="false">]</mo><mo>&#x0003D;</mo><munderover><mo>&#x02211;</mo><mrow><mi>k</mi><mo>&#x0003D;</mo><mn>0</mn></mrow><mrow><mn>7</mn></mrow></munderover><mo>&#x0222B;</mo><mi>P</mi><mo stretchy="false">&#x00028;</mo><mi mathvariant="bold-italic">v</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><msubsup><mi>N</mi><mi>g</mi><mrow><mo stretchy="false">&#x00028;</mo><mi>k</mi><mo stretchy="false">&#x00029;</mo></mrow></msubsup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>M</mi><mi>g</mi></msub><mo stretchy="false">[</mo><mi>P</mi><mo stretchy="false">]</mo><mo>&#x0003D;</mo><munderover><mo>&#x02211;</mo><mrow><mi>k</mi><mo>&#x0003D;</mo><mn>0</mn></mrow><mrow><mn>7</mn></mrow></munderover><mo>&#x0222B;</mo><mi>P</mi><mo stretchy="false">&#x00028;</mo><mi mathvariant="bold-italic">v</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><msubsup><mi>N</mi><mi>g</mi><mrow><mo stretchy="false">&#x00028;</mo><mi>k</mi><mo stretchy="false">&#x00029;</mo></mrow></msubsup></mrow></math></div><p>在三条光生通道输出的出生速度谱上，考虑有限源宽、氢气碰撞、横向运动和几何可达性。令 P 取 1、v、(mₑ/e)|v|² 即得到所需的零、一、二阶原始矩。</p></div></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">计算金属发射群</span> 穿过时变反鞘的发射电子</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B4;</mi><mi>w</mi><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>z</mi></msubsup><mo stretchy="false">[</mo><mi>h</mi><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>h</mi><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mspace width="0.167em" /><mi>d</mi><mi>s</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B4;</mi><mi>w</mi><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>z</mi></msubsup><mo stretchy="false">[</mo><mi>h</mi><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>h</mi><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mspace width="0.167em" /><mi>d</mi><mi>s</mi></mrow></math></div><p>h=−∂ψ/∂z，ψ 用壁面温标 V_s=3 V 归一。参考飞行时间由瞬时轨道求得，出生时间须非负。通过群的 Maxwell 权重乘 exp(−δw)，折返群沿用冻结轨道；同时保留方向散射和有限发射面积。</p></div></details></details><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">接续早期温度</span> 保留鞘建立时的热矩</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>K</mi><mn>0</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>N</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">[</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">l</mi><mi mathvariant="normal">y</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>K</mi><mn>0</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>N</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">[</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">l</mi><mi mathvariant="normal">y</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><p>早期按气相未碰撞群、壁射群和剩余冷群的原始矩求 T_early。剩余冷群取可用密度扣去热群和壁群后的非负部分；当这些群的估计超过可用库存时，热矩按实际贡献的总数重新归一并标为条件延拓。</p></div><details id="orig-p5" class="l01-branch"><summary><span class="l01-edge">传播热矩差</span> 散射、逃出光斑与热量损失</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>K</mi><mo>&#x0003D;</mo><msub><mi>A</mi><mi>&#x027C2;</mi></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C3;</mi><mo stretchy="false">&#x00029;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>&#x003B5;</mi></msub><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x02212;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></msup><mspace width="0.167em" /><msub><mi mathvariant="script">K</mi><mrow><mi>&#x003C3;</mi></mrow></msub><msub><mi>K</mi><mn>0</mn></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>K</mi><mo>&#x0003D;</mo><msub><mi>A</mi><mi>&#x027C2;</mi></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C3;</mi><mo stretchy="false">&#x00029;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>&#x003B5;</mi></msub><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x02212;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></msup><mspace width="0.167em" /><msub><mi mathvariant="script">K</mi><mrow><mi>&#x003C3;</mi></mrow></msub><msub><mi>K</mi><mn>0</mn></msub></mrow></math></div><p>A⊥ 为 Gaussian 光斑在横向展宽后的中央窗口留存比例，𝒦 为半空间 Gaussian 差核积分。法向位移方差 σ²=2v_T²[Δt−(1−e^(−ν_mΔt))/ν_m]/ν_m；ν_m≈1.60×10⁸ s⁻¹，能损率 ν_ε≈4.50×10⁶ s⁻¹，均来自 3 eV 低能群的氢气碰撞输入。</p></div></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

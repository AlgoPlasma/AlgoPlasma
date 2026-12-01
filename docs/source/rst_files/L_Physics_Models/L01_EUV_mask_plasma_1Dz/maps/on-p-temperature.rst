Illuminated proton scalar temperature · 开光阶段质子标量温度
====================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How much proton recoil energy remains after the local mean motion is removed?**

.. container:: ap-lang ap-lang-zh

   **扣除局地平均运动后，还有多少质子反冲能算作温度？**

.. container:: ap-lang ap-lang-en

   Thermal voltage is k_B T/e in volts. Here nₛ weights one species, mₛ is its mass, and the brackets are particle-weighted velocity averages. T_g in a thermal-moment expression is converted from kelvin to volts. w is a signed birth speed; a is the subsequent flight time and S is the outer limit of the optical source. D and M average the surviving ages with weights 1 and w. K is a primary electron’s first-collision probability density, b a channel probability and ν the H₂⁺ conversion rate. AB straight-line transport neglects acceleration during illumination.

.. container:: ap-lang ap-lang-zh

   热电压为 k_B T/e（V）。nₛ 是该物种密度，mₛ 为其质量，尖括号是按粒子数加权的速度平均。热矩中的气体温度须从开尔文换成热电压。 w 是有号出生速度，a 是飞行年龄，S 是光源上界；D、M 分别对存活年龄按 1 与 w 加权平均，K 为初级电子首碰概率密度，b 表示首碰通道概率，ν 为 H₂⁺ 的转化率。AB 开光离子输运忽略加速，采用直线回溯。

**Manuscript equations · 论文式号**　:ref:`Eq. (17) <l01-eq-momentstart>`, :ref:`Eq. (2) <l01-eq-birthkernel>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-on-p-temperature-age">Reachable ages · 可达时长</a></li><li><a href="#l01-on-p-temperature-temp">Thermal moment · 热运动矩</a></li><li><a href="#l01-on-p-temperature-ptlight">Birth-energy moment · 出生热矩</a></li></ol></nav>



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
   <div class="l01-body"><span class="l01-equation">T_s=\frac{m_s}{3e}\left[\langle|\mathbf v|^2\rangle-|\langle\mathbf v\rangle|^2\right]</span><p><span lang="zh-CN">对同一群粒子取三向二阶矩并减去整体漂移动能。mₛ 为粒子质量，e 为元电荷，所得热电压单位为 V，数值等于以 eV 表示的热能。空格心的平均值无定义。</span><span lang="en">For one population, subtract the squared mean drift from the three-dimensional speed second moment. With species mass mₛ and elementary charge e this gives thermal voltage in V, numerically the thermal energy in eV. Empty cells have undefined averages.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a5"><span lang="zh-CN">三个方向的平均定向速度</span><span lang="en">Mean drift in three directions</span></a> <a href="#orig-p0"><span lang="zh-CN">TS · 开光质子标量温度</span><span lang="en">TS · Illuminated proton temperature</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">计算反冲群的原始矩</span><span lang="en">Accumulate raw recoil moments</span></span></summary>
   <div class="l01-body"><span class="l01-equation">n_r=\sum_b h_b,\quad \mathbf J_r=\sum_bh_b\mathbf v_b,\quad K_r=\tfrac23\sum_bh_bE_b</span><p><span lang="zh-CN">对可达的出生速度节点 b，以光生率乘可达年龄及谱权重得到 hᵦ。Eᵦ 是以 eV 表示的三维出生动能，Kᵣ 是未扣漂移的能量矩。</span><span lang="en">Weight each accessible birth-velocity node b by its optical birth rate, available age and spectral weight hᵦ. Eᵦ is the full birth kinetic energy in eV. Kᵣ is the uncentered energy moment.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">直接光解离质子</span><span lang="en">Direct photodissociation protons</span></a> <a href="#orig-a2"><span lang="zh-CN">能到达观测点的年龄</span><span lang="en">Ages reaching the observation point</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">加入慢质子的热能</span><span lang="en">Add the thermal contribution of slow births</span></span></summary>
   <div class="l01-body"><span class="l01-equation">n_s=Q\sigma_2b_pJ_0,\quad T_g^{(V)}=k_BT_g/e,\quad n=n_r+n_s</span><p><span lang="zh-CN">首碰源按零平均漂移、300 K 气体温度计入，因此能量矩增量为 nₛTg⁽ⱽ⁾，一阶矩仍为 Jᵣ。这里 nₛ 专指慢质子数密度。</span><span lang="en">Give slow first-impact protons zero mean drift and the gas temperature of 300 K. They add nₛTg⁽ⱽ⁾ to the energy moment and leave the first moment equal to Jᵣ. Here nₛ denotes the slow proton density.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a3"><span lang="zh-CN">气相电子首次碰撞出生</span><span lang="en">Gas-electron first-impact source</span></a> <a href="#orig-a4"><span lang="zh-CN">允许的首碰年龄</span><span lang="en">Allowed first-collision ages</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">计算反冲群的原始矩</span><span lang="en">Accumulate raw recoil moments</span></span></summary>
   <div class="l01-body"><span class="l01-equation">n_r=\sum_b h_b,\quad \mathbf J_r=\sum_bh_b\mathbf v_b,\quad K_r=\tfrac23\sum_bh_bE_b</span><p><span lang="zh-CN">对可达的出生速度节点 b，以光生率乘可达年龄及谱权重得到 hᵦ。Eᵦ 是以 eV 表示的三维出生动能，Kᵣ 是未扣漂移的能量矩。</span><span lang="en">Weight each accessible birth-velocity node b by its optical birth rate, available age and spectral weight hᵦ. Eᵦ is the full birth kinetic energy in eV. Kᵣ is the uncentered energy moment.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p2"><span lang="zh-CN">反冲群的出生权重</span><span lang="en">Birth weights of recoil groups</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">加入慢质子的热能</span><span lang="en">Add the thermal contribution of slow births</span></span></summary>
   <div class="l01-body"><span class="l01-equation">n_s=Q\sigma_2b_pJ_0,\quad T_g^{(V)}=k_BT_g/e,\quad n=n_r+n_s</span><p><span lang="zh-CN">首碰源按零平均漂移、300 K 气体温度计入，因此能量矩增量为 nₛTg⁽ⱽ⁾，一阶矩仍为 Jᵣ。这里 nₛ 专指慢质子数密度。</span><span lang="en">Give slow first-impact protons zero mean drift and the gas temperature of 300 K. They add nₛTg⁽ⱽ⁾ to the energy moment and leave the first moment equal to Jᵣ. Here nₛ denotes the slow proton density.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">出生动能与慢源热能</span><span lang="en">Recoil energy and slow-source heat</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 派生诊断</span><span lang="en">AB · Derived diagnostic</span></span><span class="l01-node-title"><span lang="zh-CN">扣除反冲群的平均漂移</span><span lang="en">Subtract the population drift</span></span><span class="l01-equation">T_p=\frac{K_r+n_sT_g^{(V)}}{n_r+n_s}-\frac{m_p}{3e}\left|\frac{\mathbf J_r}{n_r+n_s}\right|^2</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">分母须包含两群质子。按同一权重扣除三向平均速度平方，得到开光出生矩温度。这是式 (17) 的辅助诊断，无独立论文式号。</span><span lang="en">Normalize by the combined density of both groups, then subtract the squared mean drift with the same weights. This illuminated birth-moment diagnostic follows the moment definition behind Eq. (17) and has no separate numbered formula.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a0"><span lang="zh-CN">AB · 共同的出生速度矩</span><span lang="en">AB · Shared birth velocity moments</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a> <a href="../formulas.html#l01-eq-birthkernel">(2)</a><a class="l01-compare-link" href="#l01-on-p-temperature-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 派生诊断</span><span lang="en">TS · Derived diagnostic</span></span><span class="l01-node-title"><span lang="zh-CN">得到 TS 的出生矩温度</span><span lang="en">Evaluate the TS birth-moment diagnostic</span></span><span class="l01-equation">T_p=\frac{K_r+n_sT_g^{(V)}}{n_r+n_s}-\frac{m_p}{3e}\left|\frac{\mathbf J_r}{n_r+n_s}\right|^2</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">TS 保存的质子温度沿用这些自由出生矩。温度支的 Jᵣ 与 nᵣ+nₛ 必须配套，不能换成加速轨道支的漂移或密度。补充诊断无独立论文式号。</span><span lang="en">The archived TS proton temperature uses these same free-birth moments. Keep Jᵣ and nᵣ+nₛ together in this diagnostic. Substituting the accelerated trajectory drift or density changes the quantity; there is no separate numbered result.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p3"><span lang="zh-CN">共同的出生漂移</span><span lang="en">Shared birth drift</span></a> <a href="#orig-p0"><span lang="zh-CN">TS · 开光质子标量温度</span><span lang="en">TS · Illuminated proton temperature</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a> <a href="../formulas.html#l01-eq-birthkernel">(2)</a><a class="l01-compare-link" href="#l01-on-p-temperature-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-on-p-temperature-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="THp" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. _l01-on-p-temperature-age:

1. Reachable ages · 可达时长
------------------------------------------------

.. container:: ap-lang ap-lang-en

   At height z trace a particle of normal birth speed w backwards to z−wa. Stop at turn-on or at the first boundary of the illuminated region. The time accruing births is therefore shorter for some velocities near a boundary; averaging the signed velocity then gives a nonzero drift even for symmetric emission.

.. container:: ap-lang ap-lang-zh

   在 z 处沿出生法向速度 w 反推至 z−wa；遇到开光时刻或光源边界即停止。边界附近不同速度可积累的时长不等，因此各向对称的出生谱也能给出非零漂移。


.. math::

   a_*=\begin{cases}\min(t,z/w),&w>0,\\t,&w=0,\\\min(t,(S-z)/|w|),&w<0.\end{cases}

.. figure:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/ion-characteristics.svg
   :alt: Backward birth paths in the two-stream limit. The mask cuts off one velocity branch.
   :width: 85%

   Backward birth paths in the two-stream limit. The mask cuts off one velocity branch. 双束极限的反推路径，掩模截断其中一个速度支。

.. _l01-on-p-temperature-temp:

2. Thermal moment · 热运动矩
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Thermal voltage is the kinetic-energy trace about the mean drift, divided by three and expressed per unit charge. Compute the zeroth, vector first and total squared-speed moments from the same distribution. A broad pair of counterpropagating beams can have zero mean drift and finite scalar temperature.

.. container:: ap-lang ap-lang-zh

   热电压由相对于平均漂移的速度方差迹求得，再按三个自由度和元电荷换算。零阶矩、矢量一阶矩和速率平方矩须取自同一分布。两束反向运动的粒子可有零净漂移而标量温度有限。


.. math::

   T_s=\frac{m_s}{3e}\left[\frac{\int|\mathbf v|^2 f_s\,d^3v}{n_s}-\left|\frac{\int\mathbf v f_s\,d^3v}{n_s}\right|^2\right].

.. _l01-on-p-temperature-ptlight:

3. Birth-energy moment · 出生热矩
----------------------------------------------------------

.. container:: ap-lang ap-lang-en

   For a direct proton cohort of weight w and birth energy E in eV, its uncentered thermal numerator is 2wE/3. Add its vector momentum and the thermal contribution of the slow population. Subtract the mean drift only after summing all populations. The proton temperature diagnostic in both models uses these birth moments, while TS density and drift follow separate field-driven trajectories.

.. container:: ap-lang ap-lang-zh

   某直接反冲质子群权重为 w、出生能量为 E（eV），未扣漂移的热矩分子为 2wE/3。累加其矢量动量与慢群热贡献，再统一扣除总漂移。两模型的质子温度诊断均用这组出生矩；TS 的密度和漂移另沿受力轨迹计算。


.. math::

   K_r=\sum_k(2/3)w_kE_k,\quad \mathbf J_r=\sum_k w_k\mathbf v_k,\quad T_p=\frac{K_r+n_sT_g^{(V)}}{n_p}-\frac{m_p}{3e}\left|\mathbf J_r/n_p\right|^2.

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   A single cold stream has zero scalar temperature even if its speed is high. Counterstreams at equal speeds carry finite variance even when the mean flow vanishes.

.. container:: ap-lang ap-lang-zh

   单束冷流即使运动很快，标量温度仍为零。等速对向流的平均速度虽为零，速度方差仍有限。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 共同的出生速度矩</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>K</mi><mi>r</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mi>s</mi></msub><msub><mi>T</mi><mi>g</mi></msub></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><msup><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007C;</mo><mfrac><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>r</mi></msub></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mn>2</mn></msup></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>K</mi><mi>r</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mi>s</mi></msub><msub><mi>T</mi><mi>g</mi></msub></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><msup><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007C;</mo><mfrac><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>r</mi></msub></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mn>2</mn></msup></mrow></math></div><p>所有量均在同一高度、同一时刻计算。nₚ = nᵣ + nₛ；Kᵣ 是反冲群未扣除平均定向漂移的三向二阶矩乘 mₚ/(3e)，单位 eV·m⁻³。Jᵣ 为该群的三向定向通量，单位 m⁻² s⁻¹。Tg = 0.025852 eV。适用于开光后至 100 ns。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">累计反冲动能</span> 直接光解离质子</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>K</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>j</mi></munder><munder><mo>&#x02211;</mo><mi>k</mi></munder><msub><mi>w</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub><mspace width="0.167em" /><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><mn>2</mn></mrow><mrow><mn>3</mn></mrow></mfrac></mstyle><msub><mi>E</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>K</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>j</mi></munder><munder><mo>&#x02211;</mo><mi>k</mi></munder><msub><mi>w</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub><mspace width="0.167em" /><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><mn>2</mn></mrow><mrow><mn>3</mn></mrow></mfrac></mstyle><msub><mi>E</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub></mrow></math></div><p>Eⱼₖ = mₚ|vⱼₖ|²/(2e)，为单个出生质子的总平动能量，单位 eV。单解离与双解离光电离的反冲能谱分别取自输入通道。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">给速度谱加权</span> 能到达观测点的年龄</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>w</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mfrac><mrow><msub><mi>Y</mi><mi>j</mi></msub><msub><mi>&#x003C3;</mi><mi>j</mi></msub></mrow><mrow><msub><mi>M</mi><mi>j</mi></msub></mrow></mfrac><mo>min</mo><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0002C;</mo><mi>d</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mi>j</mi><mi>k</mi></mrow></msub><mo stretchy="false">&#x0007C;</mo><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>w</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mfrac><mrow><msub><mi>Y</mi><mi>j</mi></msub><msub><mi>&#x003C3;</mi><mi>j</mi></msub></mrow><mrow><msub><mi>M</mi><mi>j</mi></msub></mrow></mfrac><mo>min</mo><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0002C;</mo><mi>d</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mi>j</mi><mi>k</mi></mrow></msub><mo stretchy="false">&#x0007C;</mo><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>掩膜为 z = 0，光生区上端 S = 40 mm。v_z &gt; 0 取 d = z，v_z &lt; 0 取 d = S − z，v_z = 0 取时长 t。单质子通道 Y=1、M=4096；双质子通道 Y=2、M=8192。模型保持这些质子在开光期间的初速度。</p></div></details></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">加入慢群的热能</span> 气相电子首次碰撞出生</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mi>Q</mi><msub><mi>&#x003C3;</mi><mn>2</mn></msub><msub><mi>b</mi><mi>p</mi></msub><mi>J</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>K</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mi>s</mi></msub><msub><mi>T</mi><mi>g</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mi>Q</mi><msub><mi>&#x003C3;</mi><mn>2</mn></msub><msub><mi>b</mi><mi>p</mi></msub><mi>J</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>K</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mi>s</mi></msub><msub><mi>T</mi><mi>g</mi></msub></mrow></math></div><p>σ₂ 为生成气相快电子的主光电离截面；bₚ 为首碰生成质子的分支。J 累计首碰年龄和可达的飞行方向。AB 用低能、零定向漂移近似这一部分。</p></div><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">累加首碰积累</span> 允许的首碰年龄</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>J</mi><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>t</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x02212;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mi>&#x003B2;</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003B2;</mi><mi>a</mi></mrow></msup><mi>P</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>J</mi><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>t</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x02212;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mi>&#x003B2;</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003B2;</mi><mi>a</mi></mrow></msup><mi>P</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi></mrow></math></div><p>同一组慢质子既进入密度分母，也以 nₛTg 进入能量分子。它们不进入反冲群的一阶定向矩。</p></div></details></details><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">扣掉有序能量</span> 三个方向的平均定向速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mrow><mi>j</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></munder><msub><mi>w</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub><msub><mi mathvariant="bold-italic">v</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>n</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mrow><mi>j</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></munder><msub><mi>w</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mrow><mi>j</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></munder><msub><mi>w</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub><msub><mi mathvariant="bold-italic">v</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>n</mi><mi>r</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mrow><mi>j</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></munder><msub><mi>w</mi><mrow><mi>j</mi><mi>k</mi></mrow></msub></mrow></math></div><p>温度扣除的是质子混合群的共同平均漂移。若先在每个出生通道内扣除通道漂移，随后只平均通道温度，将丢失通道之间相对漂动产生的展宽。</p></div><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">与粒子矩对齐</span> PIC 标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>p</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>p</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>初始真空的温度无定义。PIC 只在有效粒子数至少 10 时给出对照点。只有三向总二阶矩可作这一直接比较。</p></div></details></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 开光质子标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mi>&#x027E8;</mi><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mi>&#x027E8;</mi><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><p>m_p 为质子质量，e 为元电荷，温度用 eV 表示。此处温度诊断保留直生质子的自由飞行和慢源温度；它与 TS 在反鞘中求离子密度和净通量的轨道是分开计算的。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">累加原始二阶矩</span> 出生动能与慢源热能</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>K</mi><mo>&#x0003D;</mo><msub><mi>K</mi><mi>r</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mi>s</mi></msub><msub><mi>T</mi><mi>g</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>K</mi><mo>&#x0003D;</mo><msub><mi>K</mi><mi>r</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mi>s</mi></msub><msub><mi>T</mi><mi>g</mi></msub></mrow></math></div><p>K_r 是反冲质子局地原始三向动能迹乘以 2/3 后的密度加权量。慢质子以零定向初速、300 K 热浴近似进入温度矩，T_g=0.02585 eV。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">限制可达年龄</span> 反冲群的出生权重</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x02113;</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0002C;</mo><mi>d</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x02113;</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0002C;</mo><mi>d</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>每个单质子或双质子通道节点按光强、截面、通道产额和可达时长加权。当 d 是沿速度反向到最近受光区边缘的法向距离时，上式给出年龄上限。</p></div></details></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">扣去有向动能</span> 共同的出生漂移</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><mi>K</mi></mrow><mrow><mi>n</mi></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><msup><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007C;</mo><mfrac><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>r</mi></msub></mrow><mrow><mi>n</mi></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mn>2</mn></msup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><mi>K</mi></mrow><mrow><mi>n</mi></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msub><mi>m</mi><mi>p</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><msup><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007C;</mo><mfrac><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>r</mi></msub></mrow><mrow><mi>n</mi></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mn>2</mn></msup></mrow></math></div><p>直接光生与首碰慢质子都计入 n。用温度支内的各群一阶矩计算漂移；若换入反鞘输运支输出的 u_p，就会改变归档温度的定义。</p></div></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

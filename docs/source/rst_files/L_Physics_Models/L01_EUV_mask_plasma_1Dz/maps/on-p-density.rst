Proton production and density during illumination · 开光阶段质子密度
========================================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How many direct and impact-born protons survive at height z during illumination?**

.. container:: ap-lang ap-lang-zh

   **在开光阶段，直接光生和首碰产生的质子有多少能到达 z？**

.. container:: ap-lang ap-lang-en

   F_w is wall-incident photon flux, n_g the neutral H₂ number density, R wall reflectivity and κ absorption per meter. The event cross sections σ₂, σ_p and σ_pp are for H₂⁺, H⁺+H, and two H⁺. The neutral background is fixed. w is a signed birth speed; a is the subsequent flight time and S is the outer limit of the optical source. D and M average the surviving ages with weights 1 and w. K is a primary electron’s first-collision probability density, b a channel probability and ν the H₂⁺ conversion rate. AB straight-line transport neglects acceleration during illumination. TS uses the ion mass m_j, positive elementary charge e, orbit position Z and speed V. The element dℬ counts reaction-weighted births per area. χ_j counts survivors of species j, W_i is the dimensionless deposition weight and Δz_i is cell thickness.

.. container:: ap-lang ap-lang-zh

   F_w 为到达壁面的入射光子通量，n_g 为中性 H₂ 数密度，R 为壁反射率，κ 为每米吸收系数。σ₂、σ_p、σ_pp 分别是生成 H₂⁺、H⁺+H、两个 H⁺ 的事件截面；中性背景设为给定。 w 是有号出生速度，a 是飞行年龄，S 是光源上界；D、M 分别对存活年龄按 1 与 w 加权平均，K 为初级电子首碰概率密度，b 表示首碰通道概率，ν 为 H₂⁺ 的转化率。AB 开光离子输运忽略加速，采用直线回溯。 TS 中 m_j 为离子质量，e 为正元电荷，Z、V 为轨迹位置与速度。dℬ 表示每单位面积的反应加权出生数，χ_j 挑选终态 j 的存活者，W_i 是无量纲格心沉积权重，Δz_i 是格厚。

**Manuscript equations · 论文式号**　:ref:`Eq. (1) <l01-eq-source>`, :ref:`Eq. (2) <l01-eq-birthkernel>`, :ref:`Eq. (3∗) <l01-eq-onions>`, :ref:`Eq. (4∗) <l01-eq-raymom>`, :ref:`Eq. (18) <l01-eq-twobeam>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-on-p-density-source">Direct births · 光生源</a></li><li><a href="#l01-on-p-density-age">Reachable ages · 可达时长</a></li><li><a href="#l01-on-p-density-kern">Survival integrals · 存活积分</a></li><li><a href="#l01-on-p-density-protons">AB proton moments · 质子矩</a></li><li><a href="#l01-on-p-density-ray">TS trajectories · 受力轨道</a></li></ol></nav>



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
   <summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">从光通量求出生率</span><span lang="en">Convert photon flux to birth rate</span></span></summary>
   <div class="l01-body"><span class="l01-equation">Q=n_gF_w(e^{\kappa z}+Re^{-\kappa z}),\quad q_k=Y_k\sigma_k Q</span><p><span lang="zh-CN">初始离子数为零。入射与反射光子通量之和乘中性气体密度、事件截面与目标离子产额。双质子通道每次产生两个质子。</span><span lang="en">Start with no ions. Multiply the summed incident and reflected photon flux by neutral density, event cross section and ion yield. Double dissociation produces two protons per event.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-source">(1)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a10"><span lang="zh-CN">质子两群共用的光源</span><span lang="en">Photon source shared by both groups</span></a> <a href="#orig-p4"><span lang="zh-CN">光解离、分子光电离与电子首碰</span><span lang="en">Dissociation, ionization and first impacts</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">确定可达年龄</span><span lang="en">Limit the age by source edges</span></span></summary>
   <div class="l01-body"><span class="l01-equation">a_*=\begin{cases}\min(t,z/w)&amp;w&gt;0\\ \min(t,(S-z)/|w|)&amp;w&lt;0\\t&amp;w=0\end{cases}</span><p><span lang="zh-CN">沿匀速轨道回溯。出生高度 z−wa 须在 (0,S) 内，飞行年龄不能超过开光以来的时间 t。光学薄时沿短轨道取当地 Q。</span><span lang="en">Trace each constant-speed orbit backward. Its origin z−wa must lie in (0,S) and the age cannot exceed the elapsed time. Evaluate the optically thin optical source locally along short orbits.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-twobeam">(18)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a3"><span lang="zh-CN">反冲质子的可达时长</span><span lang="en">Accessible recoil flight times</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">按速度和存活概率加权</span><span lang="en">Weight by birth velocity and survival</span></span></summary>
   <div class="l01-body"><span class="l01-equation">W_\lambda(a)=\int_0^ae^{-\lambda s}ds,\quad (D_k^\lambda,M_k^\lambda)=\langle(1,w)W_\lambda(a_*)\rangle_k</span><p><span lang="zh-CN">对允许年龄积分，再按通道 k 的反冲谱平均。D 累计数目，M 保留速度正负号以计算净通量。无损失时 W₀=a。</span><span lang="en">Integrate over the allowed ages and average over channel k’s recoil spectrum. D counts survivors, and M retains the sign of normal velocity for net flux. For zero loss W₀=a.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a4"><span lang="zh-CN">两个质子出生谱</span><span lang="en">Two proton birth spectra</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">加入首碰慢离子</span><span lang="en">Add slow ions born at first impact</span></span></summary>
   <div class="l01-body"><span class="l01-equation">J_\lambda=\int_0^t K(z,s)W_\lambda(t-s)\,ds</span><p><span lang="zh-CN">K 是保留可达方向后的光电子首碰年龄概率密度。碰撞后只剩 t−s 累计次生离子，乘对应分支比 b。AB 取慢源定向通量为零。</span><span lang="en">K is the first-collision age density restricted to accessible electron directions. The secondary ion has time t−s to accumulate. Multiply by the appropriate branching fraction b. AB gives the slow source zero directed flux.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a6"><span lang="zh-CN">首次碰撞产生的慢质子</span><span lang="en">Slow protons from first collisions</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">在开光场中推进轨道</span><span lang="en">Advance each birth in the driving field</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\dot Z=V,\quad m_j\dot V=eE_z(Z,t),\quad (Z,V)|_{t=s}=(\xi,w)</span><p><span lang="zh-CN">用式 (8) 的驱动场推进在时间 s、高度 ξ 出生的离子；首次接触吸收壁即终止轨道。</span><span lang="en">Advance births at time s and height ξ in the driving field of Eq. (8). End each trajectory at its first contact with the absorbing wall.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a> <a href="../formulas.html#l01-eq-force">(8∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">离子从出生点飞到哪里</span><span lang="en">Birth-to-observation ion trajectories</span></a> <a href="#orig-p2"><span lang="zh-CN">从壁射电子得到开光反鞘场</span><span lang="en">Field of wall-emitted electrons</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">合并直接与碰撞通道</span><span lang="en">Pool the direct and impact channels</span></span></summary>
   <div class="l01-body"><span class="l01-equation">d\mathcal B_p=d\mathcal B_{p,1}+2d\mathcal B_{p,2}+d\mathcal B_{\rm impact}</span><p><span lang="zh-CN">两个直接通道按各自反冲谱抽取初速，每次双解离计入两个质子。另加首碰慢质子，三群均以质子质量沿场推进。</span><span lang="en">Use each direct channel’s recoil spectrum, counting two particles per double dissociation. Add slow impact births. All three populations accelerate with the proton mass.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-source">(1)</a> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-raymom">(4∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p4"><span lang="zh-CN">光解离、分子光电离与电子首碰</span><span lang="en">Dissociation, ionization and first impacts</span></a> <a href="#orig-p5"><span lang="zh-CN">两条直接解离与慢质子源</span><span lang="en">Two dissociation channels and slow protons</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 最终表达式</span><span lang="en">AB · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">得到质子密度</span><span lang="en">Obtain the proton density</span></span><span class="l01-equation">n_p^{\rm AB}=Q[\sigma_pD_p^0+2\sigma_{pp}D_d^0+\sigma_2 b_pJ_0]</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">相加两个反冲通道与首碰慢质子。每项为局地出生率乘有效积累时间，单位 m⁻³。开光基线中质子取无损失权重。</span><span lang="en">Add both recoil channels and the slow first-impact source. Each term is a local birth rate times accumulation time, in m⁻³. The illuminated baseline assumes no proton loss along an accessible orbit.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a0"><span lang="zh-CN">AB · 开光时的质子密度</span><span lang="en">AB · Illuminated proton density</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-onions">(3∗)</a><a class="l01-compare-link" href="#l01-on-p-density-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 最终表达式</span><span lang="en">TS · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">按末态种类求密度</span><span lang="en">Count particles by terminal species</span></span><span class="l01-equation">n_{p,i}^{\rm TS}=\frac1{\Delta z_i}\int\chi_p W_i(Z)\,d\mathcal B_p</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">选出末态为该种类的存活粒子，以 Wᵢ 分配至格心 i，除以格宽得到 m⁻³。此为式 (4) 的数目矩，需对轨道与出生历史求积。</span><span lang="en">Select surviving terminal species. Weight positions by Wᵢ and divide by cell width for m⁻³. This is the number component of Eq. (4), evaluated by quadrature over births and trajectories.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p0"><span lang="zh-CN">TS · 质子密度</span><span lang="en">TS · Proton density</span></a> <a href="#orig-p3"><span lang="zh-CN">同一批存活离子的格心数目和通量</span><span lang="en">Cell density and flux of surviving ions</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a><a class="l01-compare-link" href="#l01-on-p-density-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-on-p-density-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="nHp" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. _l01-on-p-density-source:

1. Direct births · 光生源
--------------------------------------------

.. container:: ap-lang ap-lang-en

   The wall photon flux is measured in photons per area per time. Multiply the incident plus reflected flux by the target density and one event cross section. A double dissociation contributes two protons per event. The source ends at S, beyond the comparison interval.

.. container:: ap-lang ap-lang-zh

   壁面光子通量按单位面积、单位时间计数。入射与反射通量相加，乘靶气密度与各通道截面即得体出生率。双电离每次贡献两个质子。光源上界 S 位于剖面对比区外。


.. math::

   Q=n_gF_w(e^{\kappa z}+Re^{-\kappa z}),\quad S_p^{\rm dir}=Q(\sigma_p+2\sigma_{pp}),\quad S_2^{\rm dir}=Q\sigma_2.

.. _l01-on-p-density-age:

2. Reachable ages · 可达时长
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

.. _l01-on-p-density-kern:

3. Survival integrals · 存活积分
--------------------------------------------------------

.. container:: ap-lang ap-lang-en

   For loss rate λ, weight each age by its survival probability and integrate up to the allowed age. Direct births use the zeroth and first velocity-weighted age integrals. For a slow impact-born ion, integrate over the primary electron’s first collision time s, leaving t−s for ion accumulation.

.. container:: ap-lang ap-lang-zh

   给定损失率 λ，各年龄按存活概率加权，积到可达时长。直接出生用按速度谱平均的零阶、一阶驻留积分。首碰产生的慢离子还需积分电子第一次碰撞时间 s，剩余 t−s 用来积累。


.. math::

   W_\lambda(a)=\int_0^a e^{-\lambda s}ds,\quad D^\lambda_k=\langle W_\lambda(a_*)\rangle_k,\quad M_k^\lambda=\langle wW_\lambda(a_*)\rangle_k,\quad J_\lambda=\int_0^t K(z,s)W_\lambda(t-s)\,ds.

.. _l01-on-p-density-protons:

4. AB proton moments · 质子矩
----------------------------------------------------

.. container:: ap-lang ap-lang-en

   Count direct single dissociation, both products of double ionization, and slow first-impact protons. Multiply each event rate by its accumulation time. Only the direct populations contribute directed birth flux in AB.

.. container:: ap-lang ap-lang-zh

   分别计入单解离、双电离的两个产物和首碰产生的慢质子。事件率乘各自积累时长给出密度。AB 中只有直接出生群贡献有方向的出生通量。


.. math::

   n_p=Q(\sigma_pD_p^0+2\sigma_{pp}D_d^0+\sigma_2b_pJ_0),\qquad\Gamma_p=Q(\sigma_pM_p^0+2\sigma_{pp}M_d^0).

.. _l01-on-p-density-ray:

5. TS trajectories · 受力轨道
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   Release a weighted birth at its actual position and time. TS integrates acceleration in the ion-driving field, removes the ion at first wall contact and follows the new molecular species after conversion. Deposit the surviving particle count and momentum with the same cell weights; compression of trajectories changes density without creating particles.

.. container:: ap-lang ap-lang-zh

   按实际位置和时刻释放出生权重。TS 用离子驱动场积分加速度，首次撞壁即移除，转化后继续跟踪子离子。用相同格心权重沉积存活数与动量，轨道聚拢会提高密度而不产生粒子。


.. math::

   \dot Z=V,\quad \dot V=eE_z/m_j,\qquad (n_{j,i},\Gamma_{j,i})=\frac{1}{\Delta z_i}\int\chi_jW_i(Z)(1,V)\,d\mathcal B.

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   For vanishing loss, W₀(a)=a. Far from a boundary a constant direct source therefore grows linearly at first; the first-impact term starts one collision later.

.. container:: ap-lang ap-lang-zh

   无损失时 W₀(a)=a。远离边界的恒定直接源使早期密度线性增长；首碰项还需等待初级电子碰撞。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 开光时的质子密度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="negativethinmathspace" /><mrow><mo stretchy="true" fence="true" form="prefix">[</mo><msub><mi>&#x003C3;</mi><mi>p</mi></msub><msub><mi>D</mi><mi>p</mi></msub><mo>&#x0002B;</mo><mn>2</mn><msub><mi>&#x003C3;</mi><mrow><mi>p</mi><mi>p</mi></mrow></msub><msub><mi>D</mi><mrow><mi>p</mi><mi>p</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>&#x003C3;</mi><mn>2</mn></msub><msub><mi>b</mi><mi>p</mi></msub><mi>J</mi><mo stretchy="true" fence="true" form="postfix">]</mo></mrow></mrow></math></div><div lang="zh-CN"><p>z 从掩膜向上量，t 从脉冲开始计时。Q 是中性氢分子密度与当地光子通量的乘积。σₚ、σₚₚ 和 σ₂ 是三条吸收通道的截面。Dₚ、Dₚₚ 是两种反冲出生谱在此处的可达时长。bₚ 为气相快电子首次碰撞生成质子的分支概率，J 是该碰撞源的累计时长。D 和 J 均依赖 z 与 t。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup></mrow></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mi>r</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0002C;</mo><mspace width="2em" /><mo stretchy="false">[</mo><msub><mi>n</mi><mi>r</mi></msub><mo stretchy="false">]</mo><mo>&#x0003D;</mo><mo stretchy="false">[</mo><msub><mi>n</mi><mi>s</mi></msub><mo stretchy="false">]</mo><mo>&#x0003D;</mo><mrow><msup><mi mathvariant="normal">m</mi><mrow><mo>&#x02212;</mo><mn>3</mn></mrow></msup></mrow></mrow></math></div><p>下标 r 表示直接光生的反冲质子，s 表示首碰产生的慢质子。两条群曲线由 AB 的出生模型分别计算，PIC 散点给出同一格心内全部质子的密度。</p><details><summary>100 ns 时两群各占多少？</summary><p>完整中央柱的两个格心，表内密度单位为 10¹⁵ m⁻³。</p><table><thead><tr><th>z / mm</th><th>反冲群</th><th>慢质子</th><th>AB 合计</th><th>PIC</th></tr></thead><tbody><tr><td>0.04055</td><td>0.09740</td><td>0.00625</td><td>0.10365</td><td>0.03621</td></tr><tr><td>1.93586</td><td>0.17147</td><td>0.00737</td><td>0.17883</td><td>0.19002</td></tr></tbody></table><p>两个位置的 AB 质子都以反冲群为主。最靠近掩膜的格心已经高估了质子库存，到 1.94 mm 处则略有低估。</p></details></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">加入光解离质子</span> 光解离产生的反冲质子</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>r</mi></msub><mo>&#x0003D;</mo><mi>Q</mi><mspace width="0.167em" /><mo stretchy="false">[</mo><msub><mi>&#x003C3;</mi><mi>p</mi></msub><msub><mi>D</mi><mi>p</mi></msub><mo>&#x0002B;</mo><mn>2</mn><msub><mi>&#x003C3;</mi><mrow><mi>p</mi><mi>p</mi></mrow></msub><msub><mi>D</mi><mrow><mi>p</mi><mi>p</mi></mrow></msub><mo stretchy="false">]</mo></mrow></math></div><div lang="zh-CN"><p>一个光解离事件生成一个质子或一对质子。两种出生速度谱不同，同一位置对应的 Dₚ 与 Dₚₚ 一般也不同。Qσ 是单位体积、单位时间的事件数。</p><p>在 100 ns 的完整中央柱首格，单质子通道贡献 0.06378，双质子通道贡献 0.03362，密度单位均为 10¹⁵ m⁻³。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">计入事件产额</span> 两条光解离通道</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi mathvariant="normal">H</mi><mn>2</mn></msub><mo>&#x0002B;</mo><mi>h</mi><msub><mi>&#x003BD;</mi><mi>&#x003B3;</mi></msub><mo>&#x02192;</mo><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup><mo>&#x0002B;</mo><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo><msup><mi>e</mi><mo>&#x02212;</mo></msup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x003C3;</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mn>1.05280</mn><mo>&#x000D7;</mo><msup><mn>10</mn><mrow><mo>&#x02212;</mo><mn>24</mn></mrow></msup><mtext>&#x000A0;</mtext><mrow><msup><mi mathvariant="normal">m</mi><mn>2</mn></msup></mrow><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>&#x003C3;</mi><mrow><mi>p</mi><mi>p</mi></mrow></msub><mo>&#x0003D;</mo><mn>2.79212</mn><mo>&#x000D7;</mo><msup><mn>10</mn><mrow><mo>&#x02212;</mo><mn>25</mn></mrow></msup><mtext>&#x000A0;</mtext><mrow><msup><mi mathvariant="normal">m</mi><mn>2</mn></msup></mrow></mrow></math></div><p>σₚ 与 σₚₚ 对应 13.5 nm 光子的单质子和双质子解离电离通道。两通道的质子产额分别是 1 和 2。ν<sub>γ</sub> 表示光子频率。</p></div></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">累计可达年龄</span> 反冲质子的可达时长</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>D</mi><mi>j</mi></msub><mo>&#x0003D;</mo><mo minsize="1.2em" maxsize="1.2em">\langle</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0002C;</mo><mi>d</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><mo stretchy="false">&#x00029;</mo><msub><mo minsize="1.2em" maxsize="1.2em">\rangle</mo><mi>j</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>d</mi><mo>&#x0003D;</mo><mi>z</mi><mtext>&#x000A0;</mtext><mo stretchy="false">&#x00028;</mo><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo>&#x0002C;</mo><mspace width="2em" /><mi>d</mi><mo>&#x0003D;</mo><mi>S</mi><mo>&#x02212;</mo><mi>z</mi><mtext>&#x000A0;</mtext><mo stretchy="false">&#x00028;</mo><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003C;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo>&#x0002C;</mo><mspace width="2em" /><mi>j</mi><mo>&#x0003D;</mo><mi>p</mi><mo>&#x0002C;</mo><mi>p</mi><mi>p</mi></mrow></math></div><p>0 < z < S，其中 S = 40 mm 为 AB 的受照深度，v<sub>z</sub> = 0 时取极限 t。反推至光脉冲起点或受照区边缘，先抵达者给出年龄上限。</p></div><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">按出生谱平均</span> 两个质子出生谱</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x027E8;</mi><mi>g</mi><msub><mi>&#x027E9;</mi><mi>j</mi></msub><mo>&#x0003D;</mo><msubsup><mi>M</mi><mi>j</mi><mrow><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup><munderover><mo>&#x02211;</mo><mrow><mi>k</mi><mo>&#x0003D;</mo><mn>1</mn></mrow><mrow><msub><mi>M</mi><mi>j</mi></msub></mrow></munderover><mi>g</mi><mo stretchy="false">&#x00028;</mo><msub><mi>v</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mi>j</mi><mi>k</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><p>两通道分别使用 4096 和 8192 个等权法向速度样本。对应的法向均方根速度约为 19.53 和 22.39 km/s。双质子谱按单个质子归一，所以求密度时仍需乘每次事件的产额 2。</p><p>上述速度尺度来自出生谱。由此估计，100 ns 内的法向均方根飞行距离分别约为 1.95、2.24 mm。这个均方根尺度只描述谱的典型飞行距离。</p></div></details><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">回溯出生位置</span> 沿直线轨道回溯出生点</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msub><mo>&#x02202;</mo><mi>t</mi></msub><mo>&#x0002B;</mo><msub><mi>v</mi><mi>z</mi></msub><msub><mo>&#x02202;</mo><mi>z</mi></msub><mo stretchy="false">&#x00029;</mo><msub><mi>f</mi><mi>j</mi></msub><mo>&#x0003D;</mo><msub><mi mathvariant="script">S</mi><mi>j</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>D</mi><mi>j</mi></msub><mo>&#x0003D;</mo><msub><mrow><mo stretchy="true" fence="true" form="prefix">&#x027E8;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>t</mi></msubsup><msub><mn mathvariant="bold">1</mn><mrow><mo stretchy="false">&#x0007B;</mo><mn>0</mn><mo>&#x0003C;</mo><mi>z</mi><mo>&#x02212;</mo><msub><mi>v</mi><mi>z</mi></msub><mi>a</mi><mo>&#x0003C;</mo><mi>S</mi><mo stretchy="false">&#x0007D;</mo></mrow></msub><mspace width="0.167em" /><mi mathvariant="normal">d</mi><mi>a</mi><mo stretchy="true" fence="true" form="postfix">&#x027E9;</mo></mrow><mi>j</mi></msub></mrow></math></div><p>a 是质子的出生年龄，fⱼ 为按通道区分的速度分布，𝒮ⱼ 为其出生源。掩膜吸收撞入的质子。沿轨道的光源强度近似取观测点的局地值 Q(z)，本例 κS 约为 3.0 × 10⁻⁴。</p></div></details></details></details><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">加入首碰质子</span> 首次碰撞产生的慢质子</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mi>Q</mi><mspace width="0.167em" /><msub><mi>&#x003C3;</mi><mn>2</mn></msub><msub><mi>b</mi><mi>p</mi></msub><mi>J</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi mathvariant="normal">H</mi><mn>2</mn></msub><mo>&#x0002B;</mo><mi>h</mi><msub><mi>&#x003BD;</mi><mi>&#x003B3;</mi></msub><mo>&#x02192;</mo><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup><mo>&#x0002B;</mo><msubsup><mi>e</mi><mi>h</mi><mo>&#x02212;</mo></msubsup><mo>&#x0002C;</mo><mspace width="2em" /><msubsup><mi>e</mi><mi>h</mi><mo>&#x02212;</mo></msubsup><mo>&#x0002B;</mo><msub><mi mathvariant="normal">H</mi><mn>2</mn></msub><mo>&#x02192;</mo><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup><mo>&#x0002B;</mo><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo><mn>2</mn><msup><mi>e</mi><mo>&#x02212;</mo></msup></mrow></math></div><p>主单电离通道产生气相快电子，体积出生率为 Qσ₂。bₚ 决定其中首次碰撞产生 H⁺ 的份额。AB 对这些次生质子采用零初始法向通量，并忽略它们在开光期间的后续位移。</p></div><details id="orig-a7" class="l01-branch"><summary><span class="l01-edge">累计首碰出生</span> 从电子出生到质子产生</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>J</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>t</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x02212;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>&#x003B2;</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003B2;</mi><mi>a</mi></mrow></msup><mi>P</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi mathvariant="normal">d</mi><mi>a</mi></mrow></math></div><div lang="zh-CN"><p>a 为快电子从出生至首碰的飞行年龄。β exp(−βa)da 是首次碰撞落在该年龄区间的概率。矩形光源从 0 至 t 持续开启，把电子出生时间和首碰年龄积分，得到年龄权重 t − a。</p><p>P(z,a) 是在给定年龄下仍能从受照气体到达观测格心的电子方向比例。J 的单位是秒。</p></div><details id="orig-a8" class="l01-branch"><summary><span class="l01-edge">选取可达方向</span> 哪些飞行方向能够抵达</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>P</mi><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>1</mn><mn>2</mn></mfrac></mstyle><mrow><mo stretchy="true" fence="true" form="prefix">[</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x0002C;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mi>z</mi><mrow><msub><mi>v</mi><mi>h</mi></msub><mi>a</mi></mrow></mfrac></mstyle><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x0002C;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><mi>S</mi><mo>&#x02212;</mo><mi>z</mi></mrow><mrow><msub><mi>v</mi><mi>h</mi></msub><mi>a</mi></mrow></mfrac></mstyle><mo stretchy="false">&#x00029;</mo><mo stretchy="true" fence="true" form="postfix">]</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>P</mi><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>1</mn><mn>2</mn></mfrac></mstyle><msubsup><mo>&#x0222B;</mo><mrow><mo>&#x02212;</mo><mn>1</mn></mrow><mn>1</mn></msubsup><msub><mn mathvariant="bold">1</mn><mrow><mo stretchy="false">&#x0007B;</mo><mn>0</mn><mo>&#x0003C;</mo><mi>z</mi><mo>&#x02212;</mo><msub><mi>v</mi><mi>h</mi></msub><mi>&#x003BC;</mi><mi>a</mi><mo>&#x0003C;</mo><mi>S</mi><mo stretchy="false">&#x0007D;</mo></mrow></msub><mspace width="0.167em" /><mi mathvariant="normal">d</mi><mi>&#x003BC;</mi></mrow></math></div><p>μ 是电子的法向方向余弦，z − vₕμa 为电子的出生高度。分式只用于 a > 0；内部格心在 a → 0 时令 P = 1。</p></div></details></details><details id="orig-a9" class="l01-branch"><summary><span class="l01-edge">确定通道概率</span> 首次碰撞进入质子通道的概率</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B2;</mi><mo>&#x0003D;</mo><msub><mi>n</mi><mi>g</mi></msub><msub><mi>&#x003C3;</mi><mrow><mi mathvariant="normal">t</mi><mi mathvariant="normal">o</mi><mi mathvariant="normal">t</mi></mrow></msub><msub><mi>v</mi><mi>h</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x003C3;</mi><mrow><mi mathvariant="normal">t</mi><mi mathvariant="normal">o</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0003D;</mo><mn>1.97837</mn><mo>&#x000D7;</mo><msup><mn>10</mn><mrow><mo>&#x02212;</mo><mn>20</mn></mrow></msup><mtext>&#x000A0;</mtext><mrow><msup><mi mathvariant="normal">m</mi><mn>2</mn></msup></mrow><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>&#x003C3;</mi><mrow><mrow><mi mathvariant="normal">e</mi></mrow><mi>p</mi></mrow></msub><mo>&#x0003D;</mo><mn>5.64645</mn><mo>&#x000D7;</mo><msup><mn>10</mn><mrow><mo>&#x02212;</mo><mn>22</mn></mrow></msup><mtext>&#x000A0;</mtext><mrow><msup><mi mathvariant="normal">m</mi><mn>2</mn></msup></mrow></mrow></math></div><p>AB 在代表性能量 76.3934 eV 处取截面与电子速率 vₕ = 5.18386 × 10⁶ m/s。β = 1.23802 × 10⁸ s⁻¹，bₚ = 0.02854。σ₂ = 4.84591 × 10⁻²⁴ m² 是产生初级电子的光电离截面。</p></div></details></details><details id="orig-a10" class="l01-branch"><summary><span class="l01-edge">确定两群源强</span> 质子两群共用的光源</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>n</mi><mi>g</mi></msub><msub><mi>F</mi><mi>w</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mi>e</mi><mrow><mi>&#x003BA;</mi><mi>z</mi></mrow></msup><mo>&#x0002B;</mo><mi>R</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BA;</mi><mi>z</mi></mrow></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>g</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>p</mi><mi>g</mi></msub></mrow><mrow><msub><mi>k</mi><mi>B</mi></msub><msub><mi>T</mi><mi>g</mi></msub></mrow></mfrac><mo>&#x0002C;</mo><mspace width="2em" /><mi>&#x003BA;</mi><mo>&#x0003D;</mo><msub><mi>n</mi><mi>g</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>&#x003C3;</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi>&#x003C3;</mi><mi>p</mi></msub><mo>&#x0002B;</mo><msub><mi>&#x003C3;</mi><mrow><mi>p</mi><mi>p</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>氢气压强 p<sub>g</sub> = 5 Pa、温度 T<sub>g</sub> = 300 K，n<sub>g</sub> = 1.20716 × 10²¹ m⁻³。R = 0.65 为掩膜反射率。沿正 z 向上回溯入射光得到正指数，离开掩膜的反射光随高度衰减。</p></div><details id="orig-a11" class="l01-branch"><summary><span class="l01-edge">归一入射光束</span> 入射到掩膜的光子通量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>F</mi><mi>w</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>E</mi><mi>p</mi></msub><mi>&#x003BB;</mi></mrow><mrow><mi>h</mi><mi>c</mi></mrow></mfrac><mfrac><mrow><msub><mi>&#x003B7;</mi><mi>C</mi></msub><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BA;</mi><mi>L</mi></mrow></msup></mrow><mrow><msub><mi>T</mi><mi>p</mi></msub><msub><mi>L</mi><mi>y</mi></msub><mi>W</mi></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x003B7;</mi><mi>C</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>erf</mo><mo stretchy="false">[</mo><mi>W</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>b</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow><mrow><mo>erf</mo><mo stretchy="false">&#x00028;</mo><msub><mi>R</mi><mi>x</mi></msub><mo>&#x0002F;</mo><mi>b</mi><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><p>脉冲能量 Eₚ = 1 mJ，波长 λ = 13.5 nm，脉宽 Tₚ = 100 ns。中央柱宽 W = 4.1667 mm，另一个横向归一长度 Lᵧ = 110 mm。高斯束 1/e 半宽 b = 6.006 mm，归一化半宽 Rₓ = 10 mm。入射光程 L = 20 mm，得 F<sub>w</sub> = 5.68392 × 10²³ m⁻² s⁻¹。</p></div></details></details><details id="orig-a12" class="l01-branch"><summary><span class="l01-edge">检查时空条件</span> 脉冲初值与质子损失</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>0</mn><mo>&#x0002C;</mo><mspace width="1em" /><mn>0</mn><mo>&#x02264;</mo><mi>t</mi><mo>&#x02264;</mo><msub><mi>T</mi><mi>p</mi></msub></mrow></math></div><div lang="zh-CN"><p>AB 的开光分支保持质子的出生标签，直接光生质子的电荷交换从关光后开始计入。离子在开光时受的鞘场加速、与中性的减速碰撞及横向迁移，均未进入本分支的轨道。两群数量的误差可以分别影响总密度。</p><p>剖面显示 0–20 mm 内的格心。20 mm 为观察范围的上端，AB 允许受照空间从该面继续延伸至 S。100 ns 属于开光公式，初始真空时两条出生积分均为零。</p></div></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 质子密度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mn>1</mn></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>k</mi></msub></mrow></mfrac><mo>&#x0222B;</mo><msub><mi>S</mi><mi>k</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C7;</mi><mi>p</mi></msub><mspace width="0.167em" /><mi>d</mi><mi>&#x003BC;</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mn>1</mn></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>k</mi></msub></mrow></mfrac><mo>&#x0222B;</mo><msub><mi>S</mi><mi>k</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C7;</mi><mi>p</mi></msub><mspace width="0.167em" /><mi>d</mi><mi>&#x003BC;</mi></mrow></math></div><p>直接光解离和首碰慢质子的出生通道共用，运动决定各处留下的库存。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">追踪出生轨道</span> 离子从出生点飞到哪里</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="2em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="2em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Z</mi><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003BE;</mi><mo>&#x0002C;</mo><mspace width="2em" /><mi>V</mi><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>v</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mn>0</mn></mrow></msub></mrow></math></div><p>t_b、ξ、v_z,0 分别是出生时刻、位置和法向初速，m_s 取当前离子种类的质量。初生源覆盖 0–40 mm，20 mm 为取样面；离子可以穿过此面。</p><p>反鞘的时变非均匀电场使靠壁和较高处出生的离子得到不同的冲量。该分支需要数值求轨道并对连续出生求积。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">确定正离子受力</span> 从壁射电子得到开光反鞘场</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>B</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">b</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">l</mi></mrow></msub><mo>&#x0002C;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">q</mi><mi mathvariant="normal">s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>B</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">b</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">l</mi></mrow></msub><mo>&#x0002C;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">q</mi><mi mathvariant="normal">s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msqrt><mrow><mn>2</mn><mi>e</mi><msub><mover><mi>N</mi><mo>&#x0007E;</mo></mover><mi>b</mi></msub><msub><mi>V</mi><mi>s</mi></msub><mspace width="0.167em" /><mi>G</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C8;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></msqrt></mrow></math></div><p>Vₛ=3 V 是发射温标。B_bal 由自由飞行发射电子的早期充电势给出，B_qs=ln[n*/(2N_b)] 由气相体区数密度给出。取两者的较小值作为当时的无量纲壁势，令 Ñ_b=n*exp(−B)/2。n* 为出射分布的归一密度。</p><p>ψ 是该高度相对鞘外的电位除以 Vₛ。以壁面 ψ=B、鞘缘 ψ=0 对泊松第一积分反演 ψ(z,t)，超过该正鞘取 E_z=0。这个开光驱动场单向作用于离子。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>G</mi><mo stretchy="false">&#x00028;</mo><mi>y</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mi>y</mi></msup><mo>&#x02212;</mo><mn>1</mn><mo>&#x02212;</mo><mi>y</mi><mo>&#x0002B;</mo><msup><mi>e</mi><mi>y</mi></msup><mo>erf</mo><mo stretchy="false">&#x00028;</mo><msqrt><mi>y</mi></msqrt><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mn>2</mn><msqrt><mrow><mi>y</mi><mo>&#x0002F;</mo><mi>&#x003C0;</mi></mrow></msqrt></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x0003D;</mo><msqrt><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>e</mi><msub><mover><mi>N</mi><mo>&#x0007E;</mo></mover><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></msqrt><msubsup><mo>&#x0222B;</mo><mi>&#x003C8;</mi><mi>B</mi></msubsup><mi>G</mi><mo stretchy="false">&#x00028;</mo><mi>y</mi><msup><mo stretchy="false">&#x00029;</mo><mrow><mo>&#x02212;</mo><mn>1</mn><mo>&#x0002F;</mo><mn>2</mn></mrow></msup><mspace width="0.167em" /><mi>d</mi><mi>y</mi></mrow></math></div></div></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">与诊断同口径</span> 同一批存活离子的格心数目和通量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mi>&#x00394;</mi><msubsup><mi>z</mi><mi>i</mi><mrow><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C7;</mi><mi>s</mi></msub><mspace width="0.167em" /><mi>d</mi><mi>&#x003BC;</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mi>&#x00394;</mi><msubsup><mi>z</mi><mi>i</mi><mrow><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C7;</mi><mi>s</mi></msub><mspace width="0.167em" /><mi>d</mi><mi>&#x003BC;</mi></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>J</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mi>&#x00394;</mi><msubsup><mi>z</mi><mi>i</mi><mrow><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C7;</mi><mi>s</mi></msub><mi>V</mi><mspace width="0.167em" /><mi>d</mi><mi>&#x003BC;</mi></mrow></math></div><p>dμ 是从脉冲开始到观测时刻累计的出生面数权重，含出生层宽、速度概率，以及分子转化的年龄与方向。χ_s 同时要求粒子仍存活且此刻属于物种 s。</p><p>S_i 是第 i 格心的线性权重；端点附近把壁与首格心之间的权重归到首格心。Δz_i 为物理格厚。用于求解电场和收支的物理格库存与用于 PIC 对照的格心沉积分别计算。</p></div></details></details><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">给出生源权重</span> 光解离、分子光电离与电子首碰</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Q</mi><mo>&#x0003D;</mo><msub><mi>n</mi><mi>g</mi></msub><msub><mi>F</mi><mi>w</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mi>e</mi><mrow><mi>&#x003BA;</mi><mi>&#x003BE;</mi></mrow></msup><mo>&#x0002B;</mo><mi>R</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BA;</mi><mi>&#x003BE;</mi></mrow></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Q</mi><mo>&#x0003D;</mo><msub><mi>n</mi><mi>g</mi></msub><msub><mi>F</mi><mi>w</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mi>e</mi><mrow><mi>&#x003BA;</mi><mi>&#x003BE;</mi></mrow></msup><mo>&#x0002B;</mo><mi>R</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BA;</mi><mi>&#x003BE;</mi></mrow></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>S</mi><mi>j</mi><mrow><mi mathvariant="normal">p</mi><mi mathvariant="normal">h</mi></mrow></msubsup><mo>&#x0003D;</mo><mi>Q</mi><msub><mi>Y</mi><mi>j</mi></msub><msub><mi>&#x003C3;</mi><mi>j</mi></msub></mrow></math></div><p>n_g 是氢分子密度，F_w 是壁面入射光子通量，R 是掩膜反射率，κ 为吸收系数。直接通道为 H₂⁺ 单电离、单质子解离、双质子解离。相应产额 Y_j 为 1、1、2。</p><p>生成 s 种离子的首碰源为 Qσ₂ b_s P_first(ξ,t_b)。σ₂ 是主单电离截面，b_s 是该首碰通道的分支比，P_first 是此前气相光电子从允许方向到达并首碰的累计概率。分子二次出生取 300 K 热分布，慢质子取零定向初速。</p></div><details id="orig-p5" class="l01-branch"><summary><span class="l01-edge">加入解离与首碰</span> 两条直接解离与慢质子源</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>p</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mn>1</mn></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mn>2</mn></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi mathvariant="normal">e</mi><mi mathvariant="normal">i</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>p</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mn>1</mn></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mn>2</mn></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi mathvariant="normal">e</mi><mi mathvariant="normal">i</mi></mrow></msub></mrow></math></div><p>直接出生的两套速度谱由各自反应通道给出，首碰质子采用零定向初速。三类质子均受到同一给定正鞘场的加速。</p><p>AB 的开光密度支对直接群按直线轨道回溯，对慢源就地累积；TS 要在实际特征线上统计局地数目与通量。</p></div></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

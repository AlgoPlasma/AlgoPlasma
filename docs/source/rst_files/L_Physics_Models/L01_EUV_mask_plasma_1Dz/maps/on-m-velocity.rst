Illuminated molecular-ion velocities and fluxes · 开光阶段分子离子法向速度
============================================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How do two molecular species born from the same source acquire different drifts?**

.. container:: ap-lang ap-lang-zh

   **同源的 H₂⁺ 与 H₃⁺ 为什么能有不同的平均漂移？**

.. container:: ap-lang ap-lang-en

   Here fₛ is a velocity distribution, nₛ number per m³, Γₛ signed number flux (m⁻² s⁻¹), uₛ mean normal speed (m s⁻¹) and v_z the signed normal component of an individual velocity. w is a signed birth speed; a is the subsequent flight time and S is the outer limit of the optical source. D and M average the surviving ages with weights 1 and w. K is a primary electron’s first-collision probability density, b a channel probability and ν the H₂⁺ conversion rate. AB straight-line transport neglects acceleration during illumination. TS uses the ion mass m_j, positive elementary charge e, orbit position Z and speed V. The element dℬ counts reaction-weighted births per area. χ_j counts survivors of species j, W_i is the dimensionless deposition weight and Δz_i is cell thickness.

.. container:: ap-lang ap-lang-zh

   fₛ 是速度分布，nₛ 为数密度（m⁻³），Γₛ 为有号数通量（m⁻² s⁻¹），uₛ 是平均法向速度（m s⁻¹），v_z 是单粒子的有号法向速度。 w 是有号出生速度，a 是飞行年龄，S 是光源上界；D、M 分别对存活年龄按 1 与 w 加权平均，K 为初级电子首碰概率密度，b 表示首碰通道概率，ν 为 H₂⁺ 的转化率。AB 开光离子输运忽略加速，采用直线回溯。 TS 中 m_j 为离子质量，e 为正元电荷，Z、V 为轨迹位置与速度。dℬ 表示每单位面积的反应加权出生数，χ_j 挑选终态 j 的存活者，W_i 是无量纲格心沉积权重，Δz_i 是格厚。

**Manuscript equations · 论文式号**　:ref:`Eq. (2) <l01-eq-birthkernel>`, :ref:`Eq. (3∗) <l01-eq-onions>`, :ref:`Eq. (4∗) <l01-eq-raymom>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-on-m-velocity-mom">Number and flux · 数与流</a></li><li><a href="#l01-on-m-velocity-age">Reachable ages · 可达时长</a></li><li><a href="#l01-on-m-velocity-kern">Survival integrals · 存活积分</a></li><li><a href="#l01-on-m-velocity-molecule">AB conversion · 分子转化</a></li><li><a href="#l01-on-m-velocity-molflux">AB molecular flux · 分子通量</a></li><li><a href="#l01-on-m-velocity-ray">TS trajectories · 受力轨道</a></li></ol></nav>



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
   <div class="l01-body"><span class="l01-equation">Q=n_gF_w(e^{\kappa z}+Re^{-\kappa z}),\quad q_k=Y_k\sigma_k Q</span><p><span lang="zh-CN">初始离子数为零。入射与反射光子通量之和乘中性气体密度、事件截面与目标离子产额。双质子通道每次产生两个质子。</span><span lang="en">Start with no ions. Multiply the summed incident and reflected photon flux by neutral density, event cross section and ion yield. Double dissociation produces two protons per event.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-source">(1)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a3"><span lang="zh-CN">受照氢气中的出生率</span><span lang="en">Birth rate in illuminated hydrogen</span></a> <a href="#orig-p4"><span lang="zh-CN">光解离、分子光电离与电子首碰</span><span lang="en">Dissociation, ionization and first impacts</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">确定可达年龄</span><span lang="en">Limit the age by source edges</span></span></summary>
   <div class="l01-body"><span class="l01-equation">a_*=\begin{cases}\min(t,z/w)&amp;w&gt;0\\ \min(t,(S-z)/|w|)&amp;w&lt;0\\t&amp;w=0\end{cases}</span><p><span lang="zh-CN">沿匀速轨道回溯。出生高度 z−wa 须在 (0,S) 内，飞行年龄不能超过开光以来的时间 t。光学薄时沿短轨道取当地 Q。</span><span lang="en">Trace each constant-speed orbit backward. Its origin z−wa must lie in (0,S) and the age cannot exceed the elapsed time. Evaluate the optically thin optical source locally along short orbits.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-twobeam">(18)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a2"><span lang="zh-CN">哪些出生轨道能够抵达</span><span lang="en">Accessible birth trajectories</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">按速度和存活概率加权</span><span lang="en">Weight by birth velocity and survival</span></span></summary>
   <div class="l01-body"><span class="l01-equation">W_\lambda(a)=\int_0^ae^{-\lambda s}ds,\quad (D_k^\lambda,M_k^\lambda)=\langle(1,w)W_\lambda(a_*)\rangle_k</span><p><span lang="zh-CN">对允许年龄积分，再按通道 k 的反冲谱平均。D 累计数目，M 保留速度正负号以计算净通量。无损失时 W₀=a。</span><span lang="en">Integrate over the allowed ages and average over channel k’s recoil spectrum. D counts survivors, and M retains the sign of normal velocity for net flux. For zero loss W₀=a.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">直接光生群的通量</span><span lang="en">Flux of direct photoions</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">加入首碰慢离子</span><span lang="en">Add slow ions born at first impact</span></span></summary>
   <div class="l01-body"><span class="l01-equation">J_\lambda=\int_0^t K(z,s)W_\lambda(t-s)\,ds</span><p><span lang="zh-CN">K 是保留可达方向后的光电子首碰年龄概率密度。碰撞后只剩 t−s 累计次生离子，乘对应分支比 b。AB 取慢源定向通量为零。</span><span lang="en">K is the first-collision age density restricted to accessible electron directions. The secondary ion has time t−s to accumulate. Multiply by the appropriate branching fraction b. AB gives the slow source zero directed flux.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a5"><span lang="zh-CN">带入直接与首碰分量</span><span lang="en">Combining direct and impact sources</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">按转化概率分配库存</span><span lang="en">Partition the molecular inventory</span></span></summary>
   <div class="l01-body"><span class="l01-equation">P_2=e^{-\nu a},\quad P_3=1-e^{-\nu a},\quad \nu=n_g\langle\sigma_{23}v_{\rm rel}\rangle</span><p><span lang="zh-CN">H₂⁺ + H₂ → H₃⁺ + H 以常频 ν 发生。因此 H₂⁺ 取存活矩，H₃⁺ 取无损总矩减去存活矩。</span><span lang="en">For constant-rate H₂⁺ + H₂ → H₃⁺ + H, use the survival moment for H₂⁺ and subtract it from the lossless total for H₃⁺.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a4"><span lang="zh-CN">由 H₂⁺ 转化成 H₃⁺</span><span lang="en">H₃⁺ from H₂⁺ conversion</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">在开光场中推进轨道</span><span lang="en">Advance each birth in the driving field</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\dot Z=V,\quad m_j\dot V=eE_z(Z,t),\quad (Z,V)|_{t=s}=(\xi,w)</span><p><span lang="zh-CN">用式 (8) 的驱动场推进在时间 s、高度 ξ 出生的离子；首次接触吸收壁即终止轨道。</span><span lang="en">Advance births at time s and height ξ in the driving field of Eq. (8). End each trajectory at its first contact with the absorbing wall.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a> <a href="../formulas.html#l01-eq-force">(8∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">离子从出生点飞到哪里</span><span lang="en">Birth-to-observation ion trajectories</span></a> <a href="#orig-p2"><span lang="zh-CN">从壁射电子得到开光反鞘场</span><span lang="en">Field of wall-emitted electrons</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">分别推进母离子与子离子</span><span lang="en">Propagate the surviving parent and converted child</span></span></summary>
   <div class="l01-body"><span class="l01-equation">P_2(a)=e^{-\nu a},\quad dP_{2\to3}=\nu e^{-\nu r}dr,\quad V_3(r^+)=V_2(r^-)/2+w_{\rm recoil}</span><p><span lang="zh-CN">年龄 a 的母离子按未转化概率计数。对 r&lt;a 的转化年龄积分，子离子继承一半母离子法向速度并附加反冲，随后以新的质量推进。</span><span lang="en">Count the unconverted parent with its survival weight to age a. Integrate conversion over r&lt;a. The child inherits half the parent velocity plus recoil and subsequently moves with its own mass.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p5"><span lang="zh-CN">H₂⁺ 转为 H₃⁺ 时的速度</span><span lang="en">Velocity at H₂⁺ to H₃⁺ conversion</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">在同一格心沉积两个矩</span><span lang="en">Deposit both moments at the same cell</span></span></summary>
   <div class="l01-body"><span class="l01-equation">(n_{j,i},\Gamma_{j,i})=\frac1{\Delta z_i}\int\chi_jW_i(Z)(1,V)\,d\mathcal B</span><p><span lang="zh-CN">dℬ 是每单位面积的加权出生数。χⱼ 筛选未撞壁且末态属于 j 的粒子，Wᵢ 按位置分配至格心。对数目和有号速度分别加权。</span><span lang="en">The measure counts weighted births per area. χⱼ selects surviving terminal species j, and Wᵢ assigns its position to a cell. Accumulate counts and signed speeds using identical weights.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p3"><span lang="zh-CN">同一批存活离子的格心数目和通量</span><span lang="en">Cell density and flux of surviving ions</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 最终表达式</span><span lang="en">AB · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">分别求两种分子离子漂移</span><span lang="en">Form each molecular drift</span></span><span class="l01-equation">\begin{aligned}u_2^{\rm AB}&amp;=\frac{M_m^\nu}{D_m^\nu+b_2J_\nu},\\u_3^{\rm AB}&amp;=\frac{M_m^0-M_m^\nu}{D_m^0-D_m^\nu+b_2(J_0-J_\nu)}.\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">分别将存活群、转化群的净通量除以同群数密度，约去 Qσ₂。慢源参与数目但不携带定向流；仅在该物种密度为正时定义漂移。</span><span lang="en">Divide each population’s signed flux by its own density and cancel Qσ₂. Slow births contribute to the count with zero directed flux. Drift is defined only for positive species density.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a0"><span lang="zh-CN">AB · 开光时两种分子离子的法向速度</span><span lang="en">AB · Illuminated molecular velocities</span></a> <a href="#orig-a6"><span lang="zh-CN">速度的方向和零密度极限</span><span lang="en">Velocity sign and zero-density limit</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a><a class="l01-compare-link" href="#l01-on-m-velocity-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 最终表达式</span><span lang="en">TS · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">由同群轨道求速度</span><span lang="en">Recover drift from the same trajectories</span></span><span class="l01-equation">u_{j,i}^{\rm TS}=\frac{\int\chi_jW_i(Z)V\,d\mathcal B}{\int\chi_jW_i(Z)\,d\mathcal B},\quad j=2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">式 (4) 的一阶矩除以零阶矩后格宽约去。仅当加权粒子数为正时给出 m/s，靠近壁面时两向粒子须用有号速度相加。</span><span lang="en">Divide the first moment of Eq. (4) by the zeroth. Cell width cancels. Report m/s only for positive weighted count and retain both velocity signs near the mask.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p0"><span lang="zh-CN">TS · 分子离子法向速度</span><span lang="en">TS · Normal molecular-ion velocity</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a><a class="l01-compare-link" href="#l01-on-m-velocity-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-on-m-velocity-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="uH2,uH3,GH2,GH3" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. _l01-on-m-velocity-mom:

1. Number and flux · 数与流
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Start with the species distribution f. Integrating over velocity counts particles. Multiplying by signed normal velocity before integration counts the net number crossing a plane per area per second. Divide the two moments only in populated cells.

.. container:: ap-lang ap-lang-zh

   从物种分布 f 出发，速度积分计数粒子。先乘带符号的法向速度再积分，得到单位面积、单位时间的净过面数。只在密度非零处用两者相除求平均速度。


.. math::

   n_s=\int f_s\,d^3v,\qquad \Gamma_s=\int v_zf_s\,d^3v,\qquad u_s=\Gamma_s/n_s.

.. _l01-on-m-velocity-age:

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

.. _l01-on-m-velocity-kern:

3. Survival integrals · 存活积分
--------------------------------------------------------

.. container:: ap-lang ap-lang-en

   For loss rate λ, weight each age by its survival probability and integrate up to the allowed age. Direct births use the zeroth and first velocity-weighted age integrals. For a slow impact-born ion, integrate over the primary electron’s first collision time s, leaving t−s for ion accumulation.

.. container:: ap-lang ap-lang-zh

   给定损失率 λ，各年龄按存活概率加权，积到可达时长。直接出生用按速度谱平均的零阶、一阶驻留积分。首碰产生的慢离子还需积分电子第一次碰撞时间 s，剩余 t−s 用来积累。


.. math::

   W_\lambda(a)=\int_0^a e^{-\lambda s}ds,\quad D^\lambda_k=\langle W_\lambda(a_*)\rangle_k,\quad M_k^\lambda=\langle wW_\lambda(a_*)\rangle_k,\quad J_\lambda=\int_0^t K(z,s)W_\lambda(t-s)\,ds.

.. _l01-on-m-velocity-molecule:

4. AB conversion · 分子转化
----------------------------------------------

.. container:: ap-lang ap-lang-en

   Molecular parents survive to age a with probability exp(−νa). Their complement has converted to a triatomic ion. Apply the same bookkeeping to slow electron-impact births, which have zero mean birth drift in AB. Adding both densities cancels the conversion terms.

.. container:: ap-lang ap-lang-zh

   二氢离子活到年龄 a 的概率为 exp(−νa)，余下部分转化为三氢离子。首碰的慢离子同样按反应历史计数，在 AB 中平均出生漂移为零。两种分子离子密度相加后，转化项相消。


.. math::

   \frac{n_2}{Q\sigma_2}=D_m^\nu+b_2J_\nu,\qquad \frac{n_3}{Q\sigma_2}=D_m^0-D_m^\nu+b_2(J_0-J_\nu).

.. _l01-on-m-velocity-molflux:

5. AB molecular flux · 分子通量
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Taking first rather than zeroth moments weights every direct birth by w. Conversion redistributes this directed moment in AB; the slow impact terms add density without directed flux. The velocity of each species uses its own density.

.. container:: ap-lang ap-lang-zh

   取一阶矩时每个直接出生项多乘 w。AB 按转化概率分配这部分有向矩；慢源只增加密度。每种离子的速度要用本物种的密度作分母。


.. math::

   \Gamma_2=Q\sigma_2M_m^\nu,\qquad\Gamma_3=Q\sigma_2(M_m^0-M_m^\nu),\qquad u_j=\Gamma_j/n_j.

.. _l01-on-m-velocity-ray:

6. TS trajectories · 受力轨道
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   Release a weighted birth at its actual position and time. TS integrates acceleration in the ion-driving field, removes the ion at first wall contact and follows the new molecular species after conversion. Deposit the surviving particle count and momentum with the same cell weights; compression of trajectories changes density without creating particles.

.. container:: ap-lang ap-lang-zh

   按实际位置和时刻释放出生权重。TS 用离子驱动场积分加速度，首次撞壁即移除，转化后继续跟踪子离子。用相同格心权重沉积存活数与动量，轨道聚拢会提高密度而不产生粒子。


.. math::

   \dot Z=V,\quad \dot V=eE_z/m_j,\qquad (n_{j,i},\Gamma_{j,i})=\frac{1}{\Delta z_i}\int\chi_jW_i(Z)(1,V)\,d\mathcal B.

.. container:: ap-lang ap-lang-en

   At 1.335 mm and 100 ns the paired refined trajectories give H₂⁺ drift velocities of −0.003, +4.00 and +4.34 km/s with zero field, a field frozen at each segment midpoint, and a time-resolved field, respectively. For the two accelerated runs, the total ion density peaks are at 1.200 and 1.335 mm. These controls use the same births and reactions. :doc:`Benchmark diagnostics <../diagnostics>`.

.. container:: ap-lang ap-lang-zh

   在 1.335 mm、100 ns 处，用相同出生和反应求积比较三种细化轨道：零场、每段中点冻结势、时间分辨势所得 H₂⁺ 漂移速度分别为 −0.003、+4.00、+4.34 km/s；后两组的总离子峰分别在 1.200 和 1.335 mm。:doc:`论文算例诊断 <../diagnostics>`。

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   For every populated species, multiplying its drift by its density returns its signed number flux in m⁻² s⁻¹. For an empty species the ratio has no value.

.. container:: ap-lang ap-lang-zh

   每种非空物种的漂移乘本物种密度，应恢复单位为 m⁻² s⁻¹ 的有号通量。物种为空时速度比无定义。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 开光时两种分子离子的法向速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>j</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>S</mi><mn>0</mn></msub><mi>&#x027E8;</mi><msub><mi>v</mi><mi>z</mi></msub><msub><mi>F</mi><mi>j</mi></msub><mo stretchy="false">&#x00028;</mo><mi>L</mi><mo stretchy="false">&#x00029;</mo><mi>&#x027E9;</mi></mrow><mrow><msub><mi>n</mi><mi>j</mi></msub></mrow></mfrac><mspace width="1em" /><mo stretchy="false">&#x00028;</mo><mi>j</mi><mo>&#x0003D;</mo><mn>2</mn><mo>&#x0002C;</mo><mn>3</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>j</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>S</mi><mn>0</mn></msub><mi>&#x027E8;</mi><msub><mi>v</mi><mi>z</mi></msub><msub><mi>F</mi><mi>j</mi></msub><mo stretchy="false">&#x00028;</mo><mi>L</mi><mo stretchy="false">&#x00029;</mo><mi>&#x027E9;</mi></mrow><mrow><msub><mi>n</mi><mi>j</mi></msub></mrow></mfrac><mspace width="1em" /><mo stretchy="false">&#x00028;</mo><mi>j</mi><mo>&#x0003D;</mo><mn>2</mn><mo>&#x0002C;</mo><mn>3</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>S</mi><mn>0</mn></msub><mo>&#x0003D;</mo><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C3;</mi><mn>2</mn></msub></mrow></math></div><p>下标 2、3 分别代表 H₂⁺、H₃⁺。分母 nⱼ 包含直接光生产物以及快电子首碰产生的分子离子。AB 的开光速度近似保留母离子的定向运动，首碰生成的慢群取零初始平均通量。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">累计有向运动</span> 直接光生群的通量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mi>j</mi></msub><mo>&#x0003D;</mo><msub><mi>S</mi><mn>0</mn></msub><mo minsize="1.623em" maxsize="1.623em">\langle</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mrow><mi>L</mi></mrow></msubsup><msub><mi>v</mi><mi>z</mi></msub><msub><mi>p</mi><mi>j</mi></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi><mo minsize="1.623em" maxsize="1.623em">\rangle</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mi>j</mi></msub><mo>&#x0003D;</mo><msub><mi>S</mi><mn>0</mn></msub><mo minsize="1.623em" maxsize="1.623em">\langle</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mrow><mi>L</mi></mrow></msubsup><msub><mi>v</mi><mi>z</mi></msub><msub><mi>p</mi><mi>j</mi></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi><mo minsize="1.623em" maxsize="1.623em">\rangle</mo></mrow></math></div><p>v_z 来自直接气相光电离 H₂ 的 H₂⁺ 出生谱，尖括号表示对此谱平均。模型用概率给同一组轨道分配物种标签。反应放热或随机反冲造成的速度涨落并未显式改变这里的母群漂移。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">回溯允许的出生年龄</span> 哪些出生轨道能够抵达</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>L</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0002C;</mo><mi>d</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>L</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0002C;</mo><mi>d</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>沿当前速度回溯，遇到脉冲开始或离开受照区即结束。L 是该速度组能对当地库存贡献的时间，单位为秒。每个出生通道对自己的输入速度谱求平均。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>L</mi><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>t</mi></msubsup><msub><mrow><mn>1</mn></mrow><mrow><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo>&#x0002C;</mo><mi>S</mi><mo stretchy="false">&#x00029;</mo></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x02212;</mo><msub><mi>v</mi><mi>z</mi></msub><mi>a</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi></mrow></math></div></div></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">确定出生率</span> 受照氢气中的出生率</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>n</mi><mi>g</mi></msub><msub><mi>F</mi><mi>w</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mi>e</mi><mrow><mi>&#x003BA;</mi><mi>z</mi></mrow></msup><mo>&#x0002B;</mo><mi>R</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BA;</mi><mi>z</mi></mrow></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>n</mi><mi>g</mi></msub><msub><mi>F</mi><mi>w</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mi>e</mi><mrow><mi>&#x003BA;</mi><mi>z</mi></mrow></msup><mo>&#x0002B;</mo><mi>R</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BA;</mi><mi>z</mi></mrow></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>开光脉宽 T = 100 ns。受照深度 S = 40 mm，比较高度为 0–20 mm。R = 0.65 为掩膜反射率，κ 为气体吸收系数，F_w 为到达掩膜的入射光子通量。光学厚度很小，AB 在离子的短出生轨道上以观测高度的光强近似局地源强。</p></div></details></details><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">确定转化权重</span> 由 H₂⁺ 转化成 H₃⁺</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>p</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>p</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>p</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>p</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup><mo>&#x0002B;</mo><msub><mi mathvariant="normal">H</mi><mn>2</mn></msub><mo>&#x02192;</mo><msubsup><mi mathvariant="normal">H</mi><mn>3</mn><mo>&#x0002B;</mo></msubsup><mo>&#x0002B;</mo><mi mathvariant="normal">H</mi></mrow></math></div><p>ν = n_g k₂₃，在本模型给定的氢气中按常数处理。令 Fⱼ(L) = ∫₀ᴸ pⱼ(a) da，即得该速度组对两种库存和通量的年龄权重。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>F</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>L</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>L</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mi>&#x003BD;</mi><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>F</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>L</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>L</mi><mo>&#x02212;</mo><msub><mi>F</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>L</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div></div><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">把物种库存计入分母</span> 带入直接与首碰分量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>j</mi></msub><mo>&#x0003D;</mo><msub><mi>S</mi><mn>0</mn></msub><mo stretchy="false">[</mo><mi>&#x027E8;</mi><msub><mi>F</mi><mi>j</mi></msub><mo stretchy="false">&#x00028;</mo><mi>L</mi><mo stretchy="false">&#x00029;</mo><mi>&#x027E9;</mi><mo>&#x0002B;</mo><msub><mi>b</mi><mn>2</mn></msub><msub><mi>J</mi><mi>j</mi></msub><mo stretchy="false">]</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>j</mi></msub><mo>&#x0003D;</mo><msub><mi>S</mi><mn>0</mn></msub><mo stretchy="false">[</mo><mi>&#x027E8;</mi><msub><mi>F</mi><mi>j</mi></msub><mo stretchy="false">&#x00028;</mo><mi>L</mi><mo stretchy="false">&#x00029;</mo><mi>&#x027E9;</mi><mo>&#x0002B;</mo><msub><mi>b</mi><mn>2</mn></msub><msub><mi>J</mi><mi>j</mi></msub><mo stretchy="false">]</mo></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>J</mi><mi>j</mi></msub><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>t</mi></msubsup><mi>k</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><msub><mi>F</mi><mi>j</mi></msub><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x02212;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi></mrow></math></div><p>k(z,a) 是快电子首碰的年龄密度，含碰撞概率 β exp(−βa) 和受照区可达方向比例；a 在这一式是电子的首碰年龄。b₂ = 0.532651 为首碰生成 H₂⁺ 的分支概率。</p></div></details></details><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">确定符号和取样</span> 速度的方向和零密度极限</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>v</mi><mi>z</mi></msub><mi>f</mi><mspace width="0.167em" /><msup><mi>d</mi><mn>3</mn></msup><mi>v</mi></mrow><mrow><mo>&#x0222B;</mo><mi>f</mi><mspace width="0.167em" /><msup><mi>d</mi><mn>3</mn></msup><mi>v</mi></mrow></mfrac><mspace width="1em" /><mo stretchy="false">&#x00028;</mo><mi>n</mi><mo>&#x0003E;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>v</mi><mi>z</mi></msub><mi>f</mi><mspace width="0.167em" /><msup><mi>d</mi><mn>3</mn></msup><mi>v</mi></mrow><mrow><mo>&#x0222B;</mo><mi>f</mi><mspace width="0.167em" /><msup><mi>d</mi><mn>3</mn></msup><mi>v</mi></mrow></mfrac><mspace width="1em" /><mo stretchy="false">&#x00028;</mo><mi>n</mi><mo>&#x0003E;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>PIC 的速度是同一取样体内粒子法向速度的一阶矩。完整中央柱和中央窄条分别取样，只比较有效粒子数至少为 10 的格心。图的速度单位为 km/s。</p><p>完整中央柱，100 ns，z = 0.04055 mm。H₂⁺ 的 AB / PIC 速度为 −0.37 / +6.94 km/s，H₃⁺ 为 −0.52 / +5.89 km/s。近壁两种分子离子的漂移方向在此均有偏差。</p><p>初始真空时分母为零，该时刻的平均速度没有定义。</p></div></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 分子离子法向速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>J</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002F;</mo><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002C;</mo><mspace width="2em" /><mi>s</mi><mo>&#x0003D;</mo><mn>2</mn><mo>&#x0002C;</mo><mn>3</mn></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>J</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002F;</mo><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002C;</mo><mspace width="2em" /><mi>s</mi><mo>&#x0003D;</mo><mn>2</mn><mo>&#x0002C;</mo><mn>3</mn></mrow></math></div><p>H₃⁺ 出生继承母群质心运动和反冲；两种物种的净速度不同，粒子数为零时均速没有定义。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">追踪出生轨道</span> 离子从出生点飞到哪里</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="2em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="2em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Z</mi><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003BE;</mi><mo>&#x0002C;</mo><mspace width="2em" /><mi>V</mi><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>v</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mn>0</mn></mrow></msub></mrow></math></div><p>t_b、ξ、v_z,0 分别是出生时刻、位置和法向初速，m_s 取当前离子种类的质量。初生源覆盖 0–40 mm，20 mm 为取样面；离子可以穿过此面。</p><p>反鞘的时变非均匀电场使靠壁和较高处出生的离子得到不同的冲量。该分支需要数值求轨道并对连续出生求积。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">确定正离子受力</span> 从壁射电子得到开光反鞘场</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>B</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">b</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">l</mi></mrow></msub><mo>&#x0002C;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">q</mi><mi mathvariant="normal">s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>B</mi><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">b</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">l</mi></mrow></msub><mo>&#x0002C;</mo><msub><mi>B</mi><mrow><mi mathvariant="normal">q</mi><mi mathvariant="normal">s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msqrt><mrow><mn>2</mn><mi>e</mi><msub><mover><mi>N</mi><mo>&#x0007E;</mo></mover><mi>b</mi></msub><msub><mi>V</mi><mi>s</mi></msub><mspace width="0.167em" /><mi>G</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C8;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></msqrt></mrow></math></div><p>Vₛ=3 V 是发射温标。B_bal 由自由飞行发射电子的早期充电势给出，B_qs=ln[n*/(2N_b)] 由气相体区数密度给出。取两者的较小值作为当时的无量纲壁势，令 Ñ_b=n*exp(−B)/2。n* 为出射分布的归一密度。</p><p>ψ 是该高度相对鞘外的电位除以 Vₛ。以壁面 ψ=B、鞘缘 ψ=0 对泊松第一积分反演 ψ(z,t)，超过该正鞘取 E_z=0。这个开光驱动场单向作用于离子。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>G</mi><mo stretchy="false">&#x00028;</mo><mi>y</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mi>y</mi></msup><mo>&#x02212;</mo><mn>1</mn><mo>&#x02212;</mo><mi>y</mi><mo>&#x0002B;</mo><msup><mi>e</mi><mi>y</mi></msup><mo>erf</mo><mo stretchy="false">&#x00028;</mo><msqrt><mi>y</mi></msqrt><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mn>2</mn><msqrt><mrow><mi>y</mi><mo>&#x0002F;</mo><mi>&#x003C0;</mi></mrow></msqrt></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x0003D;</mo><msqrt><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>e</mi><msub><mover><mi>N</mi><mo>&#x0007E;</mo></mover><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></msqrt><msubsup><mo>&#x0222B;</mo><mi>&#x003C8;</mi><mi>B</mi></msubsup><mi>G</mi><mo stretchy="false">&#x00028;</mo><mi>y</mi><msup><mo stretchy="false">&#x00029;</mo><mrow><mo>&#x02212;</mo><mn>1</mn><mo>&#x0002F;</mo><mn>2</mn></mrow></msup><mspace width="0.167em" /><mi>d</mi><mi>y</mi></mrow></math></div></div></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">与诊断同口径</span> 同一批存活离子的格心数目和通量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mi>&#x00394;</mi><msubsup><mi>z</mi><mi>i</mi><mrow><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C7;</mi><mi>s</mi></msub><mspace width="0.167em" /><mi>d</mi><mi>&#x003BC;</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mi>&#x00394;</mi><msubsup><mi>z</mi><mi>i</mi><mrow><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C7;</mi><mi>s</mi></msub><mspace width="0.167em" /><mi>d</mi><mi>&#x003BC;</mi></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>J</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mi>&#x00394;</mi><msubsup><mi>z</mi><mi>i</mi><mrow><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C7;</mi><mi>s</mi></msub><mi>V</mi><mspace width="0.167em" /><mi>d</mi><mi>&#x003BC;</mi></mrow></math></div><p>dμ 是从脉冲开始到观测时刻累计的出生面数权重，含出生层宽、速度概率，以及分子转化的年龄与方向。χ_s 同时要求粒子仍存活且此刻属于物种 s。</p><p>S_i 是第 i 格心的线性权重；端点附近把壁与首格心之间的权重归到首格心。Δz_i 为物理格厚。用于求解电场和收支的物理格库存与用于 PIC 对照的格心沉积分别计算。</p></div></details></details><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">给出生源权重</span> 光解离、分子光电离与电子首碰</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Q</mi><mo>&#x0003D;</mo><msub><mi>n</mi><mi>g</mi></msub><msub><mi>F</mi><mi>w</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mi>e</mi><mrow><mi>&#x003BA;</mi><mi>&#x003BE;</mi></mrow></msup><mo>&#x0002B;</mo><mi>R</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BA;</mi><mi>&#x003BE;</mi></mrow></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Q</mi><mo>&#x0003D;</mo><msub><mi>n</mi><mi>g</mi></msub><msub><mi>F</mi><mi>w</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mi>e</mi><mrow><mi>&#x003BA;</mi><mi>&#x003BE;</mi></mrow></msup><mo>&#x0002B;</mo><mi>R</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BA;</mi><mi>&#x003BE;</mi></mrow></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>S</mi><mi>j</mi><mrow><mi mathvariant="normal">p</mi><mi mathvariant="normal">h</mi></mrow></msubsup><mo>&#x0003D;</mo><mi>Q</mi><msub><mi>Y</mi><mi>j</mi></msub><msub><mi>&#x003C3;</mi><mi>j</mi></msub></mrow></math></div><p>n_g 是氢分子密度，F_w 是壁面入射光子通量，R 是掩膜反射率，κ 为吸收系数。直接通道为 H₂⁺ 单电离、单质子解离、双质子解离。相应产额 Y_j 为 1、1、2。</p><p>生成 s 种离子的首碰源为 Qσ₂ b_s P_first(ξ,t_b)。σ₂ 是主单电离截面，b_s 是该首碰通道的分支比，P_first 是此前气相光电子从允许方向到达并首碰的累计概率。分子二次出生取 300 K 热分布，慢质子取零定向初速。</p></div><details id="orig-p5" class="l01-branch"><summary><span class="l01-edge">转化时更换物种</span> H₂⁺ 转为 H₃⁺ 时的速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>p</mi><mrow><mn>23</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>r</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003BD;</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>r</mi></mrow></msup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>p</mi><mrow><mn>23</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>r</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003BD;</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>r</mi></mrow></msup></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>V</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mn>0</mn></mrow></msub><mo>&#x0003D;</mo><msub><mi>V</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>r</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mn>2</mn><mo>&#x0002B;</mo><msub><mi>v</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">c</mi></mrow></msub><mi>&#x003BC;</mi></mrow></math></div><p>ν=k₂₃ n_g=2.73×10⁶ s⁻¹。出生年龄为 a 的母离子仍为 H₂⁺ 的概率为 P₂；r 是母离子实际反应的年龄，0&lt;r&lt;a。</p><p>母群与中性分子的质量近似相等。V₂(r)/2 是忽略热中性定向速度后的质心法向速度。μ 是各向同性反冲的法向方向余弦。反应放热 1.73 eV，结合碰撞能与可达内部激发，估计产物平动反冲。转换后轨道使用 H₃⁺ 质量。</p></div></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

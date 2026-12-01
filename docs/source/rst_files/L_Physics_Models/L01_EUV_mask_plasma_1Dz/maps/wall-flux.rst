One-way particle fluxes onto the mask · 首脉冲入壁粒子通量
==================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How can inward particle counts and signed net flux describe the same wall differently?**

.. container:: ap-lang ap-lang-zh

   **同一壁面上的入射计数与有号净通量为何不同？**

.. container:: ap-lang ap-lang-en

   G_i and G_e are positive one-way number fluxes into the wall. σ_L is surface charge per area at switch-off, E_w is the outward normal electric field at the wall, and φ(z_r) is the potential at a specified reference height. Here fₛ is a velocity distribution, nₛ number per m³, Γₛ signed number flux (m⁻² s⁻¹), uₛ mean normal speed (m s⁻¹) and v_z the signed normal component of an individual velocity.

.. container:: ap-lang ap-lang-zh

   G_i、G_e 为朝向金属取正的单向数通量。σ_L 为关光时表面电荷面密度，E_w 为壁端向外为正的法向电场，φ(z_r) 为选定参考高度的电势。 fₛ 是速度分布，nₛ 为数密度（m⁻³），Γₛ 为有号数通量（m⁻² s⁻¹），uₛ 是平均法向速度（m s⁻¹），v_z 是单粒子的有号法向速度。

**Manuscript equations · 论文式号**　:ref:`Eq. (4∗) <l01-eq-raymom>`, :ref:`Eq. (22) <l01-eq-images>`, :ref:`Eq. (14∗) <l01-eq-feedback>`, :ref:`Eq. (28∗) <l01-eq-angularT>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-wall-flux-mom">Number and flux · 数与流</a></li><li><a href="#l01-wall-flux-age">Reachable ages · 可达时长</a></li><li><a href="#l01-wall-flux-ray">TS trajectories · 受力轨道</a></li><li><a href="#l01-wall-flux-darkkernel">Absorbing mask · 吸收镜像</a></li><li><a href="#l01-wall-flux-wall">First wall contact · 单向撞壁</a></li><li><a href="#l01-wall-flux-feedback">TS local charging · 局部充电</a></li></ol></nav>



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
   <summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">只数飞入掩模的粒子</span><span lang="en">Select the incoming half of velocity space</span></span></summary>
   <div class="l01-body"><span class="l01-equation">G_{s,w}=\int_{v_z&lt;0}|v_z|f_s(0^+,\mathbf v,t)\,d^3v</span><p><span lang="zh-CN">壁面在 z=0，朝气体为正。速度为 v_z&lt;0 的粒子在 dt 内从离壁 |v_z|dt 的薄层穿入金属。用薄层厚度乘速度分布，再除以 dt，就得到以入壁为正的单向数通量（m⁻² s⁻¹）。</span><span lang="en">The wall is at z=0 and z points into the gas. In dt, particles with v_z&lt;0 cross the wall from a layer |v_z|dt thick. Multiply the distribution by that thickness and divide by dt to obtain the positive incoming number flux in m⁻² s⁻¹.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a0"><span lang="zh-CN">AB · 真正打到掩膜的粒子</span><span lang="en">AB · Particles reaching the mask</span></a> <a href="#orig-a1"><span lang="zh-CN">有符号粒子流</span><span lang="en">Signed particle flux</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">在壁端截断直线出生轨道</span><span lang="en">Truncate straight birth paths at the optical edge</span></span></summary>
   <div class="l01-body"><span class="l01-equation">K_{k,w}^{\lambda}=\left\langle |w|\,\mathbf1_{w&lt;0}\int_0^{\min(t,S/|w|)}e^{-\lambda a}\,da\right\rangle_k</span><p><span lang="zh-CN">对朝壁出生的离子，倒推年龄 a 得出生高度 |w|a。它既不能越过开光时刻，也不能超出照亮的厚度 S。将可达时间按存活率加权，再乘入壁速率。角括号是对通道 k 的出生速度谱求平均。等式只在 w&lt;0 上累计。</span><span lang="en">For an ion born moving inward, the back-traced height is |w|a. Its age a is limited by turn-on and by the illuminated length S. Weight that interval by survival, multiply by inward speed, and average over the velocity spectrum of channel k. Only inward velocities contribute.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a3"><span lang="zh-CN">开光吸收壁的 AB 派生式</span><span lang="en">AB illuminated absorbing-wall limit</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">按存活和转化得到开光撞壁率</span><span lang="en">Separate the illuminated hits by terminal species</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}G_{p,w}&amp;=Q(0)(\sigma_pK_{p,w}^0+2\sigma_{pp}K_{d,w}^0),\\G_{2,w}&amp;=Q(0)\sigma_2K_{m,w}^\nu,\\G_{3,w}&amp;=Q(0)\sigma_2(K_{m,w}^0-K_{m,w}^\nu).\end{aligned}</span><p><span lang="zh-CN">以局部光源 Q(0) 和事件截面换算出生数。双解离通道每次给两个质子。分子离子母群的存活项归 H₂⁺，其补集归 H₃⁺；AB 的慢首碰出生源没有开光定向流。这三式从论文的速度矩导出。</span><span lang="en">Multiply by the wall source factor Q(0) and event cross sections. Double dissociation contributes two protons. Surviving molecular parents count as H₂⁺, and the complement as H₃⁺. Impact-born slow ions carry no directed flux during AB illumination. These wall expressions are derived from the paper’s velocity moments.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a4"><span lang="zh-CN">解离产生的质子</span><span lang="en">Dissociation protons</span></a> <a href="#orig-a5"><span lang="zh-CN">H₂⁺ 的存留与 H₃⁺ 的生成</span><span lang="en">Surviving H₂⁺ and newly formed H₃⁺</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">余辉取吸收边界上的通量</span><span lang="en">Evaluate the afterglow flux at the absorbing boundary</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\left.\partial_zK_-(z,\xi;H)\right|_{0}=\frac{\xi}{H}G_H(\xi)</span><p><span lang="zh-CN">对位于 ξ 的高斯粒子包减去其镜像得到 K₋，使壁面密度为零。在壁面求导时两项相加；乘以扩散系数得到入壁扩散贡献。再保留式（11）的定向拖曳通量，才能得到总入壁流。</span><span lang="en">Subtract the reflected Gaussian packet to form K₋ and enforce zero wall density. Its two derivatives add at the wall. Multiplying by diffusivity gives the inward diffusive contribution. Include the directed drag term of Eq. (11) for the total ion flux.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a href="../formulas.html#l01-eq-images">(22)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a7"><span lang="zh-CN">余辉离子到壁通量</span><span lang="en">Afterglow ion flux to the wall</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">对首次触壁轨道累计权重</span><span lang="en">Accumulate first-hit weights of ion trajectories</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\mathcal F_{j,\rm ray}(t)=\int\mathbf1_{\{t_{\rm hit}\le t,\,j_{\rm hit}=j\}}\,d\mathcal B</span><p><span lang="zh-CN">沿受力轨道向前走，到首次触壁即停止，以触壁时的物种标签 j 累加。dℬ 是单位面积的出生权重。面数 ℱ 随时间的增量给定向群撞壁率；这与式（4）把存活者沉积到格心是两种互补计数。</span><span lang="en">Advance each trajectory to its first wall contact, stop it there, and accumulate its birth weight per unit area dℬ under the species label at impact. Increments of the areal count ℱ give directed hits. Eq. (4) deposits surviving trajectories in cells; the hit count uses the complementary selection.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">光照期的离子首次撞壁</span><span lang="en">First ion hits during illumination</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">余辉补全离子与电子入壁流</span><span lang="en">Complete the ion and electron wall supply in the afterglow</span></span></summary>
   <div class="l01-body"><span class="l01-equation">G_i=\sum_{j=p,2,3}G_{j,w},\qquad G_e=-n_{\rm ref}\sqrt{2eA/m_e}\,U(0)</span><p><span lang="zh-CN">各离子物种在余辉计入定向首次触壁以及散射后的供给，分子离子另在近壁层匹配有限入流。电子反馈阶段对可越过负鞘的谱取单向矩，U(0) 是在热库计算的有号归一化速度，负号使 Gₑ 为正。它与 Gᵢ 一起进入表面充电。</span><span lang="en">Combine directed first hits with the scattered ion supply and match a finite inward molecular flux near the wall. In the feedback phase take the first moment of the electron spectrum escaping over the barrier. U(0) is its signed normalized velocity at the reservoir, so the minus sign gives positive electron incidence. Both fluxes enter surface charging.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-feedback">(14∗)</a> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a href="../formulas.html#l01-eq-turnover">(27)</a> <a href="../formulas.html#l01-eq-angulart">(28∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p2"><span lang="zh-CN">直接抵壁与近壁层补给</span><span lang="en">Direct hits and near-wall supply</span></a> <a href="#orig-p5"><span lang="zh-CN">逃逸电子的一侧通量</span><span lang="en">One-sided escaping electron flux</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 派生诊断</span><span lang="en">AB · Derived diagnostic</span></span><span class="l01-node-title"><span lang="zh-CN">得到吸收壁的离子入射通量</span><span lang="en">Obtain the absorbing-wall ion incidence</span></span><span class="l01-equation">G_{j,w}^{\rm AB}(t)=-\Gamma_j^{\rm AB}(0^+,t),\qquad j=p,2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">吸收壁不向气体发射离子，有号通量在壁端只剩朝内分量，取负即为正的入射率。开光时代入前面的出生式，余辉时代入式（11）的壁端极限。若粒子还从壁面发出（如电子），有号净流不足以确定单向入射率。</span><span lang="en">An absorbing wall emits no ions, so the signed wall flux contains only the inward component. Reverse its sign to obtain positive incidence. Use the preceding birth expressions during illumination and the wall limit of Eq. (11) in the afterglow. A simultaneous outgoing electron population prevents this construction for electron impacts.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">有符号粒子流</span><span lang="en">Signed particle flux</span></a> <a href="#orig-a7"><span lang="zh-CN">余辉离子到壁通量</span><span lang="en">Afterglow ion flux to the wall</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a href="../formulas.html#l01-eq-images">(22)</a><a class="l01-compare-link" href="#l01-wall-flux-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 派生诊断</span><span lang="en">TS · Derived diagnostic</span></span><span class="l01-node-title"><span lang="zh-CN">对齐论文的同窗入壁诊断</span><span lang="en">Average incidence over the paper’s counting window</span></span><span class="l01-equation">\overline G_{j,w}^{\rm TS}=\frac{1}{t_2-t_1}\int_{t_1}^{t_2}G_{j,w}(t)\,dt,\qquad \overline G_{j,w}^{\rm PIC}=\frac{\Delta W_j}{A_{\rm win}(t_2-t_1)}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">把瞬时通量对同一 50 ns 时间窗积分后除以窗宽。PIC 用同一中央金属面积 A_win 和入射粒子权重 ΔWⱼ。论文入壁离子图按此比较；时间平均是该图的统计定义，没有独立式号。</span><span lang="en">Integrate the instantaneous theory flux over the same 50 ns interval and divide by the duration. PIC counts incident particle weight ΔWⱼ over the central metal area A_win. This is the averaging convention in the paper’s mask ion-flux figure; it has no separate equation number.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p3"><span lang="zh-CN">累计事件的同窗差分</span><span lang="en">Windowed differences of cumulative hits</span></a> <a href="#orig-a6"><span lang="zh-CN">从撞壁事件得到 PIC 通量</span><span lang="en">PIC flux from wall-hit events</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../diagnostics.html"><span lang="zh-CN">图 6 · 入壁数通量</span><span lang="en">Fig. 6 · ion incidence</span></a><a class="l01-compare-link" href="#l01-wall-flux-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-wall-flux-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div class="l01-special-plot" data-topic="wall-flux" data-base="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/special-plots.js"></script>

.. _l01-wall-flux-mom:

1. Number and flux · 数与流
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Start with the species distribution f. Integrating over velocity counts particles. Multiplying by signed normal velocity before integration counts the net number crossing a plane per area per second. Divide the two moments only in populated cells.

.. container:: ap-lang ap-lang-zh

   从物种分布 f 出发，速度积分计数粒子。先乘带符号的法向速度再积分，得到单位面积、单位时间的净过面数。只在密度非零处用两者相除求平均速度。


.. math::

   n_s=\int f_s\,d^3v,\qquad \Gamma_s=\int v_zf_s\,d^3v,\qquad u_s=\Gamma_s/n_s.

.. _l01-wall-flux-age:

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

.. _l01-wall-flux-ray:

3. TS trajectories · 受力轨道
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   Release a weighted birth at its actual position and time. TS integrates acceleration in the ion-driving field, removes the ion at first wall contact and follows the new molecular species after conversion. Deposit the surviving particle count and momentum with the same cell weights; compression of trajectories changes density without creating particles.

.. container:: ap-lang ap-lang-zh

   按实际位置和时刻释放出生权重。TS 用离子驱动场积分加速度，首次撞壁即移除，转化后继续跟踪子离子。用相同格心权重沉积存活数与动量，轨道聚拢会提高密度而不产生粒子。


.. math::

   \dot Z=V,\quad \dot V=eE_z/m_j,\qquad (n_{j,i},\Gamma_{j,i})=\frac{1}{\Delta z_i}\int\chi_jW_i(Z)(1,V)\,d\mathcal B.

.. _l01-wall-flux-darkkernel:

4. Absorbing mask · 吸收镜像
------------------------------------------------

.. container:: ap-lang ap-lang-en

   A pressure impulse at time s relaxes by neutral drag; integrating its remaining velocity over time gives the factor 1−exp[−νm(τ−s)]. Its integral defines H, half the variance of a freely spreading packet. Subtract a mirror source at −ξ to enforce an absorbing mask at zero. No mirror is placed at 20 mm.

.. container:: ap-lang ap-lang-zh

   在 s 时刻受压强冲量后，速度被中性阻力衰减；积分剩余速度得到 1−exp[−νm(τ−s)] 因子。再积温度历史得到 H，即自由扩散包方差的一半。减去 −ξ 的镜像源使吸收壁面密度为零，20 mm 处不设镜像。


.. math::

   H=\mu\int_0^\tau (T_i+T_e(s))[1-e^{-\nu_m(\tau-s)}]\,ds,\quad G_H(r)=\frac{e^{-r^2/(4H)}}{\sqrt{4\pi H}},\quad K_-=G_H(z-\xi)-G_H(z+\xi).

.. figure:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/afterglow-image-kernel.svg
   :alt: The direct packet and its image cancel in density at the wall; their slopes add.
   :width: 85%

   The direct packet and its image cancel in density at the wall; their slopes add. 原粒子包和镜像在壁面密度相消，梯度相加。

.. _l01-wall-flux-wall:

5. First wall contact · 单向撞壁
--------------------------------------------------------

.. container:: ap-lang ap-lang-en

   At the mask distinguish particles actually arriving from particles emitted or reflected. Count only negative normal velocities for the positive inward incidence rate. A signed gas-side net flux also contains the outgoing particles and can even vanish while the mask is struck. For TS count first ion hits on trajectories; for an absorbing AB packet differentiate the odd density kernel at zero to obtain its diffusive inward rate.

.. container:: ap-lang ap-lang-zh

   掩模处须区分真正入射粒子与发出或反射的粒子。对负法向速度积分并取正值得到入射率。气侧净通量还含出射群，即使净流为零也可持续撞壁。TS 计数轨道首次离子撞壁；AB 完全吸收极限可从奇镜像密度核在零点的导数得到扩散入壁率。


.. math::

   G_{s,w}=\int_{v_z<0}|v_z|f_s(0^+,\mathbf v)\,d^3v,\quad \Gamma_s(0^+)=G_{s,\rm out}-G_{s,w},\quad \left.\partial_zK_-\right|_0=\xi G_H(\xi)/H.

.. _l01-wall-flux-feedback:

6. TS local charging · 局部充电
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   For each trial barrier, use local electron and ion densities in Poisson’s equation, with zero outer normal field, and adjust the barrier to satisfy surface charging. Track the time derivative of the field on the same plane. A local zero-total-current approximation yields the electron flux including the displacement term.

.. container:: ap-lang ap-lang-zh

   对每个试探壁势垒，将局地电子、离子密度代入泊松方程，取外侧法向零场，再调节势垒以满足表面充电。取同一位置的场时间导数，在法向总电流为零的近似下得到含位移项的电子通量。


.. math::

   \partial_zE_z=e(n_i-n_e)/\epsilon_0,\quad \epsilon_0\partial_tE_w=e(G_i-G_e),\quad n_eu_e=\sum_j\Gamma_j+(\epsilon_0/e)\partial_tE_z.

.. container:: ap-lang ap-lang-en

   **Counting the flux in the paper.** Count incoming ion particle weights ΔWₛ over a mask aperture of area A and a time window of duration Δt. For the reported TS flux, average the incident flux over the same 50 ns interval. Here positive values denote ions entering the metal.

.. container:: ap-lang ap-lang-zh

   **论文如何计数入壁通量。** 对面积为 :math:`A` 的诊断窗口，在时间宽度 Δt 内累加入射离子的粒子权重 ΔWₛ。TS 的入壁通量在同一个 50 ns 窗口上作时间平均；正值表示进入金属。

.. math::

   \overline G_{s,w}^{\rm PIC}=\frac{\Delta W_s}{A\,\Delta t},\qquad \overline G_{s,w}^{\rm TS}=\frac{1}{\Delta t}\int_{t_1}^{t_2}G_{s,w}(t)\,dt.

.. container:: ap-lang ap-lang-en

   For the 4.167 × 20 mm² central aperture at 100–150 ns, the total inward ion flux is 6.00 × 10¹⁸ m⁻² s⁻¹ in TS and 3.18 × 10¹⁸ m⁻² s⁻¹ in PIC. TS/PIC ratios are 0.93 for H⁺ and 4.69 for H₂⁺. Over 250–300 ns total flux agrees within 3%. These surface measurements and the signed drift at 1.335 mm sample different events. :doc:`Benchmark diagnostics <../diagnostics>`.

.. container:: ap-lang ap-lang-zh

   中央窗口尺寸为 4.167 × 20 mm²。100–150 ns 的总入壁数通量，TS 给出 6.00 × 10¹⁸ m⁻² s⁻¹，PIC 为 3.18 × 10¹⁸ m⁻² s⁻¹；分物种的 TS/PIC 比值为 H⁺ 0.93、H₂⁺ 4.69。250–300 ns 总通量的相对差小于 3%。这里统计撞击金属的事件；1.335 mm 处的有符号漂移统计穿过气相格子的粒子。:doc:`论文算例诊断 <../diagnostics>`。

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   An incoming and an outgoing stream of equal magnitude give zero signed net number flux and a positive hit rate. Counting the particles reaching a wall is a one-sided diagnostic.

.. container:: ap-lang ap-lang-zh

   等强的入射流与出射流可给出零净通量，同时有正的入壁率。撞壁计数属于单向诊断。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 真正打到掩膜的粒子</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0003D;</mo><msub><mo>&#x0222B;</mo><mrow><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003C;</mo><mn>0</mn></mrow></msub><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><mspace width="0.167em" /><msub><mi>f</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mn>0</mn><mo>&#x0002B;</mo></msup><mo>&#x0002C;</mo><mi mathvariant="bold-italic">v</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><msup><mi>d</mi><mn>3</mn></msup><mi>v</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0003D;</mo><msub><mo>&#x0222B;</mo><mrow><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003C;</mo><mn>0</mn></mrow></msub><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><mspace width="0.167em" /><msub><mi>f</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mn>0</mn><mo>&#x0002B;</mo></msup><mo>&#x0002C;</mo><mi mathvariant="bold-italic">v</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><msup><mi>d</mi><mn>3</mn></msup><mi>v</mi></mrow></math></div><p>物种 s 为 e⁻、H⁺、H₂⁺ 或 H₃⁺。在壁面气体侧对速度分布只积分入射半空间。中心图用完整中央柱在金属上的投影，横轴是计数时间窗的中点。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">区分净流与入射</span> 有符号粒子流</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><msub><mi>u</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">o</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><msub><mi>u</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">o</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub></mrow></math></div><p>在完全吸收且不发射该物种的壁面，向外输运为零，−n_su_{s,z} 的壁面极限才等于其撞壁通量。首层格心离壁有一段距离，格心净流既非边界值也非总入射数。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">处理出射与返流</span> 电子入射和再发射</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">g</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">t</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">n</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">g</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">t</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">n</mi></mrow></msub></mrow></math></div><p>这里按当前入射前是否已经由表面出射划分。无标记入射计数只能直接验证总量。关光后已发射的电子仍能返回，Γₑ,ₕᵢₜ 不会随光源立即归零。</p></div></details></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">从出生轨迹数到壁离子</span> 开光吸收壁的 AB 派生式</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>K</mi><mi>j</mi><mi>&#x003BD;</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mrow><mo stretchy="true" fence="true" form="prefix">&#x027E8;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><msub><mrow><mn>1</mn></mrow><mrow><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003C;</mo><mn>0</mn></mrow></msub><msubsup><mo>&#x0222B;</mo><mn>0</mn><mrow><msub><mi>a</mi><mo>&#x0002A;</mo></msub></mrow></msubsup><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mspace width="0.167em" /><mi>d</mi><mi>a</mi><mo stretchy="true" fence="true" form="postfix">&#x027E9;</mo></mrow><mi>j</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>K</mi><mi>j</mi><mi>&#x003BD;</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mrow><mo stretchy="true" fence="true" form="prefix">&#x027E8;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><msub><mrow><mn>1</mn></mrow><mrow><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003C;</mo><mn>0</mn></mrow></msub><msubsup><mo>&#x0222B;</mo><mn>0</mn><mrow><msub><mi>a</mi><mo>&#x0002A;</mo></msub></mrow></msubsup><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mspace width="0.167em" /><mi>d</mi><mi>a</mi><mo stretchy="true" fence="true" form="postfix">&#x027E9;</mo></mrow><mi>j</mi></msub></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>a</mi><mo>&#x0002A;</mo></msub><mo>&#x0003D;</mo><mo>min</mo><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0002C;</mo><mi>S</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x0007C;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x0007C;</mo><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>对任一通道 j，源强取壁面 Q(0)=n_g F_w(1+R)。S=40 mm 为开光出生区深度，K 的量纲为长度。开光 AB 取直线轨迹；气相首碰新增的慢离子在开光支只积累密度，未赋予定向输运。图中 AB 按相同起止时刻积分。</p></div><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">按反应截面计 H⁺</span> 解离产生的质子</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup></mrow></msub><mo>&#x0003D;</mo><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo stretchy="false">[</mo><msub><mi>&#x003C3;</mi><mi>p</mi></msub><msubsup><mi>K</mi><mi>p</mi><mn>0</mn></msubsup><mo>&#x0002B;</mo><mn>2</mn><msub><mi>&#x003C3;</mi><mrow><mi>p</mi><mi>p</mi></mrow></msub><msubsup><mi>K</mi><mrow><mi>p</mi><mi>p</mi></mrow><mn>0</mn></msubsup><mo stretchy="false">]</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup></mrow></msub><mo>&#x0003D;</mo><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo stretchy="false">[</mo><msub><mi>&#x003C3;</mi><mi>p</mi></msub><msubsup><mi>K</mi><mi>p</mi><mn>0</mn></msubsup><mo>&#x0002B;</mo><mn>2</mn><msub><mi>&#x003C3;</mi><mrow><mi>p</mi><mi>p</mi></mrow></msub><msubsup><mi>K</mi><mrow><mi>p</mi><mi>p</mi></mrow><mn>0</mn></msubsup><mo stretchy="false">]</mo></mrow></math></div><p>σₚ、σₚₚ 是吸收截面；每次双质子通道产生两个 H⁺。关光后反冲减速、电荷交换及近壁加速改变到壁速度和物种，开光式不能延用。</p></div></details><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">按存留概率区分两种分子离子</span> H₂⁺ 的存留与 H₃⁺ 的生成</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup></mrow></msub><mo>&#x0003D;</mo><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C3;</mi><mn>2</mn></msub><msubsup><mi>K</mi><mi>m</mi><mi>&#x003BD;</mi></msubsup></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup></mrow></msub><mo>&#x0003D;</mo><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C3;</mi><mn>2</mn></msub><msubsup><mi>K</mi><mi>m</mi><mi>&#x003BD;</mi></msubsup></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>3</mn><mo>&#x0002B;</mo></msubsup></mrow></msub><mo>&#x0003D;</mo><mi>Q</mi><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><msub><mi>&#x003C3;</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><msubsup><mi>K</mi><mi>m</mi><mn>0</mn></msubsup><mo>&#x02212;</mo><msubsup><mi>K</mi><mi>m</mi><mi>&#x003BD;</mi></msubsup><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>采用母群出生速度的传播近似，年龄 a 后仍为 H₂⁺ 的比例是 exp(−νa)，其余带相同正电并记入 H₃⁺。转化反应的动量再分配、早期鞘场加速与首碰慢源的后续运动会改变真实到壁数量。</p></div></details></details><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">在相同时间窗检验</span> 从撞壁事件得到 PIC 通量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>&#x00393;</mi><mo accent="true">&#x02015;</mo></mover><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>a</mi><mi>b</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mo>&#x02211;</mo><mrow><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow><mo>&#x02208;</mo><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo>&#x0002C;</mo><mi>b</mi><mo stretchy="false">]</mo></mrow></msub><msub><mi>w</mi><mi>k</mi></msub></mrow><mrow><msub><mi>A</mi><mi>C</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo>&#x02212;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>&#x00393;</mi><mo accent="true">&#x02015;</mo></mover><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>a</mi><mi>b</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mo>&#x02211;</mo><mrow><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow><mo>&#x02208;</mo><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo>&#x0002C;</mo><mi>b</mi><mo stretchy="false">]</mo></mrow></msub><msub><mi>w</mi><mi>k</mi></msub></mrow><mrow><msub><mi>A</mi><mi>C</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo>&#x02212;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><p>3D PIC 的中央柱投影宽 4.1667 mm、长 20 mm。整块金属净电流还需要全金属的面积积分和带电粒子的出射项。</p></div><details id="orig-a7" class="l01-branch"><summary><span class="l01-edge">接到余辉吸收边界</span> 余辉离子到壁通量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>&#x00393;</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow><mrow><mi mathvariant="normal">AB</mi></mrow></msubsup><mo>&#x0003D;</mo><mo>&#x02212;</mo><msub><mi>J</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mn>0</mn><mo>&#x0002B;</mo></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>&#x00393;</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow><mrow><mi mathvariant="normal">AB</mi></mrow></msubsup><mo>&#x0003D;</mo><mo>&#x02212;</mo><msub><mi>J</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mn>0</mn><mo>&#x0002B;</mo></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>J</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mn>0</mn><mo>&#x0002B;</mo></msup><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>J</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi mathvariant="normal">d</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">r</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><msup><mn>0</mn><mo>&#x0002B;</mo></msup><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>D</mi><mi>a</mi></msub><mspace width="0.167em" /><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>n</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mn>0</mn><mo>&#x0002B;</mo></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>AB 令余辉离子在金属处的密度为零，但密度法向梯度有限，扩散入壁流可以非零。保留带方向的反冲流、慢质子源、分子离子的开光末流和物种转化。对吸收核求壁面导数，单个高斯负镜像给出 ∂zK_H(0,ξ)=ξG_H(ξ)/H；带符号定向输运须使用与密度连续性相配的通量核。这里没有沿真实鞘场积分离子轨迹，因此属于 AB 完全吸收边界的延拓。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mover><mi>&#x00393;</mi><mo accent="true">&#x02015;</mo></mover><mrow><mi>i</mi><mo>&#x0002C;</mo><mi>a</mi><mi>b</mi></mrow><mi mathvariant="normal">AB</mi></msubsup><mo>&#x0003D;</mo><mo>&#x02212;</mo><mfrac><mn>1</mn><mrow><msub><mi>t</mi><mi>b</mi></msub><mo>&#x02212;</mo><msub><mi>t</mi><mi>a</mi></msub></mrow></mfrac><msubsup><mo>&#x0222B;</mo><mrow><msub><mi>t</mi><mi>a</mi></msub></mrow><mrow><msub><mi>t</mi><mi>b</mi></msub></mrow></msubsup><msub><mi>J</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><msup><mn>0</mn><mo>&#x0002B;</mo></msup><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>t</mi></mrow></math></div></div></details></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 按物种计数实际进入金属的粒子</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></mrow></msub><mo>&#x0003D;</mo><msub><mo>&#x0222B;</mo><mrow><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003C;</mo><mn>0</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mo>&#x02212;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x00029;</mo><msub><mi>f</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo>&#x0002C;</mo><mi mathvariant="bold">v</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><msup><mi>d</mi><mn>3</mn></msup><mi>v</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></mrow></msub><mo>&#x0003D;</mo><msub><mo>&#x0222B;</mo><mrow><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003C;</mo><mn>0</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mo>&#x02212;</mo><msub><mi>v</mi><mi>z</mi></msub><mo stretchy="false">&#x00029;</mo><msub><mi>f</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo>&#x0002C;</mo><mi mathvariant="bold">v</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><msup><mi>d</mi><mn>3</mn></msup><mi>v</mi></mrow></math></div><p>离子的入射、光电子发射、电子撞壁、再发射后的重复撞壁分别计数。在给定中央柱面积内，对同一个时间窗使用累计撞壁数的增量，再除以面积和窗长。光电子发射影响净充电流；总入壁电子数只累计指向金属的穿越。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">开光时按轨道计数</span> 光照期的离子首次撞壁</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>&#x00393;</mi><mo accent="true">&#x02015;</mo></mover><mi>s</mi></msub><mo>&#x0003D;</mo><mrow><mfrac><mn>1</mn><mrow><mi>&#x00394;</mi><mi>t</mi></mrow></mfrac></mrow><munder><mo>&#x02211;</mo><mi>a</mi></munder><msub><mi>w</mi><mi>a</mi></msub><mspace width="0.167em" /><msub><mn mathvariant="bold">1</mn><mrow><msubsup><mi>t</mi><mi>a</mi><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msubsup><mo>&#x02208;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>l</mi></msub><mo>&#x0002C;</mo><msub><mi>t</mi><mi>r</mi></msub><mo stretchy="false">]</mo></mrow></msub><msub><mn mathvariant="bold">1</mn><mrow><msub><mi>s</mi><mi>a</mi></msub><mo stretchy="false">&#x00028;</mo><msubsup><mi>t</mi><mi>a</mi><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msubsup><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>s</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>&#x00393;</mi><mo accent="true">&#x02015;</mo></mover><mi>s</mi></msub><mo>&#x0003D;</mo><mrow><mfrac><mn>1</mn><mrow><mi>&#x00394;</mi><mi>t</mi></mrow></mfrac></mrow><munder><mo>&#x02211;</mo><mi>a</mi></munder><msub><mi>w</mi><mi>a</mi></msub><mspace width="0.167em" /><msub><mn mathvariant="bold">1</mn><mrow><msubsup><mi>t</mi><mi>a</mi><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msubsup><mo>&#x02208;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>l</mi></msub><mo>&#x0002C;</mo><msub><mi>t</mi><mi>r</mi></msub><mo stretchy="false">]</mo></mrow></msub><msub><mn mathvariant="bold">1</mn><mrow><msub><mi>s</mi><mi>a</mi></msub><mo stretchy="false">&#x00028;</mo><msubsup><mi>t</mi><mi>a</mi><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msubsup><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>s</mi></mrow></msub></mrow></math></div><p>用反鞘场推动 H⁺、H₂⁺ 和 H₃⁺ 的出生群。当 H₂⁺ 的首次碰壁早于其 H₂⁺→H₃⁺ 转化时刻，将该次事件计入 H₂⁺。开光时反鞘排斥正离子，所以极少数能向壁运动的离子对速度分布的低概率部分十分敏感。</p></div></details><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">关光后处理两群离子</span> 直接抵壁与近壁层补给</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msub><mi>W</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><msub><mi>C</mi><mi>s</mi></msub><mrow><mo stretchy="true" fence="true" form="prefix">[</mo><msub><mi>P</mi><mi>s</mi></msub><mi>X</mi><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">r</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">y</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>r</mi><mi>s</mi></msub><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">s</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">p</mi></mrow></msub><mo stretchy="true" fence="true" form="postfix">]</mo></mrow><mo>&#x0002B;</mo><msub><mi>W</mi><mi>s</mi></msub><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">s</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">p</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msub><mi>W</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><msub><mi>C</mi><mi>s</mi></msub><mrow><mo stretchy="true" fence="true" form="prefix">[</mo><msub><mi>P</mi><mi>s</mi></msub><mi>X</mi><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">r</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">y</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>r</mi><mi>s</mi></msub><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">s</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">p</mi></mrow></msub><mo stretchy="true" fence="true" form="postfix">]</mo></mrow><mo>&#x0002B;</mo><msub><mi>W</mi><mi>s</mi></msub><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">s</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">p</mi></mrow></msub></mrow></math></div><p>Γ_ray 是首次触壁率，Pₛ 是定向群存活概率，X 是横向存留因子，rₛ 给出碰撞后随机化群的权重。Cₛ 按物种库存归一，Γ_sup 由有限鞘入射通量确定。Wₛ 随近壁层的粒子更新和鞘势做功增大，在分子离子的近壁补给区使用。质子采用轨道分支。反馈阶段将三个物种的入壁通量相加，用于壁面充电。</p></div><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">换算至 PIC 统计时间窗</span> 累计事件的同窗差分</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>&#x00393;</mi><mo accent="true">&#x02015;</mo></mover><mi>s</mi></msub><mo>&#x0003D;</mo><mrow><mfrac><mrow><msub><mi>N</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>N</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo></mrow><mrow><msub><mi>A</mi><mrow><mi mathvariant="normal">c</mi><mi mathvariant="normal">o</mi><mi mathvariant="normal">l</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo>&#x02212;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>&#x00393;</mi><mo accent="true">&#x02015;</mo></mover><mi>s</mi></msub><mo>&#x0003D;</mo><mrow><mfrac><mrow><msub><mi>N</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>N</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo></mrow><mrow><msub><mi>A</mi><mrow><mi mathvariant="normal">c</mi><mi mathvariant="normal">o</mi><mi mathvariant="normal">l</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo>&#x02212;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></mrow></math></div><p>A_col 表示实测碰撞统计的中央金属条带面积。理论数据若已按单位面积归一，计算增量时只除以时间。PIC 在对应中央面积和同一组窗口上独立计数。</p></div></details></details><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">追踪关光首纳秒</span> 反射、再发射与重复入射</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></mrow></msub><mo>&#x0003D;</mo><msub><mi>N</mi><mrow><mrow><mi mathvariant="normal">f</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">s</mi><mi mathvariant="normal">t</mi></mrow></mrow></msub><mo>&#x0002B;</mo><msub><mi>N</mi><mrow><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">m</mi><mi mathvariant="normal">p</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">c</mi><mi mathvariant="normal">t</mi></mrow></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></mrow></msub><mo>&#x0003D;</mo><msub><mi>N</mi><mrow><mrow><mi mathvariant="normal">f</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">s</mi><mi mathvariant="normal">t</mi></mrow></mrow></msub><mo>&#x0002B;</mo><msub><mi>N</mi><mrow><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">m</mi><mi mathvariant="normal">p</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">c</mi><mi mathvariant="normal">t</mi></mrow></mrow></msub></mrow></math></div><p>用 0.5 ns 与 1 ns 的局部电子轨道结果作两个子窗的独立对照。AB 的净流矩不足以恢复同时存在入射和发射时的单向计数。跨越阶段边界的大窗中，完整电子总通量的预测尚未存档。</p></div></details><details id="orig-p5" class="l01-branch"><summary><span class="l01-edge">余辉反馈时积分能谱</span> 逃逸电子的一侧通量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></mrow></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">f</mi></mrow></msub><msub><mi>v</mi><mi>A</mi></msub><mo stretchy="false">[</mo><mo>&#x02212;</mo><msub><mi>U</mi><mi>B</mi></msub><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>v</mi><mi>A</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mn>2</mn><mi>e</mi><msub><mi>A</mi><mi>T</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></mrow></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">f</mi></mrow></msub><msub><mi>v</mi><mi>A</mi></msub><mo stretchy="false">[</mo><mo>&#x02212;</mo><msub><mi>U</mi><mi>B</mi></msub><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>v</mi><mi>A</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mn>2</mn><mi>e</mi><msub><mi>A</mi><mi>T</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt></mrow></math></div><p>电子能量与壁端电势给出能够越过负鞘势垒的入射方向。对该部分速度分布取一阶矩，得到局部壁通量。图中的电子长时分窗按场求解每步的右端通量积分，与离散表面充电方程使用的面积、方向和时间步一致。</p></div></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

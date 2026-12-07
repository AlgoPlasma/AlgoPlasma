One-way wall flux and PIC hit counts
====================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 入壁通量与 PIC 撞壁计数

   在掩模面上数穿进金属的粒子，再选与 PIC 相同的时间窗和采样面积。气体格心的漂移乘密度同时计入两个方向，只有在吸收边界且相应物种无壁面发射时，才能由壁端净通量直接读出入射量。

.. container:: ap-lang ap-lang-en

   Count particles crossing into the metal at the surface, then match the PIC time interval and sampling area. Density times drift at a gas cell center includes both directions. At an absorbing boundary with no emission of that species, the signed surface flux determines incidence.

.. container:: ap-lang ap-lang-zh

   :doc:`第 4 讲 <../lesson-04-ion-birth-and-conversion>` · :doc:`第 6 讲 <../lesson-06-pulse-end-profiles>` · :doc:`第 8 讲 <../lesson-08-analytical-afterglow>` · :doc:`第 9 讲 <../lesson-09-coupled-negative-sheath>` · :doc:`公式总览 <../formulas>`

.. container:: ap-lang ap-lang-en

   :doc:`Lesson 4 <../lesson-04-ion-birth-and-conversion>` · :doc:`Lesson 6 <../lesson-06-pulse-end-profiles>` · :doc:`Lesson 8 <../lesson-08-analytical-afterglow>` · :doc:`Lesson 9 <../lesson-09-coupled-negative-sheath>` · :doc:`Formula atlas <../formulas>`

.. include:: _topic-controls.inc

.. raw:: html

   <div class="l01-start-chain">
   <details class="l01-step" open><summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">只数飞入掩模的粒子</span><span lang="en">Select the incoming half of velocity space</span></span></summary>
   <div class="l01-body"><span class="l01-equation">G_{s,w}=\int_{v_z&lt;0}|v_z|f_s(0^+,\mathbf v,t)\,d^3v</span><p><span lang="zh-CN">壁面在 z=0，朝气体为正。速度为 v_z&lt;0 的粒子在 dt 内从离壁 |v_z|dt 的薄层穿入金属。用薄层厚度乘速度分布，再除以 dt，就得到以入壁为正的单向数通量（m⁻² s⁻¹）。</span><span lang="en">The wall is at z=0 and z points into the gas. In dt, particles with v_z&lt;0 cross the wall from a layer |v_z|dt thick. Multiply the distribution by that thickness and divide by dt to obtain the positive incoming number flux in m⁻² s⁻¹.</span></p></div></details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB</span>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">在壁端截断直线出生轨道</span><span lang="en">Truncate straight birth paths at the optical edge</span></span></summary>
   <div class="l01-body"><span class="l01-equation">K_{k,w}^{\lambda}=\left\langle |w|\,\mathbf1_{w&lt;0}\int_0^{\min(t,S/|w|)}e^{-\lambda a}\,da\right\rangle_k</span><p><span lang="zh-CN">对朝壁出生的离子，倒推年龄 a 得出生高度 |w|a。它既不能越过开光时刻，也不能超出照亮的厚度 S。将可达时间按存活率加权，再乘入壁速率。角括号是对通道 k 的出生速度谱求平均。等式只在 w&lt;0 上累计。</span><span lang="en">For an ion born moving inward, the back-traced height is |w|a. Its age a is limited by turn-on and by the illuminated length S. Weight that interval by survival, multiply by inward speed, and average over the velocity spectrum of channel k. Only inward velocities contribute.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">按存活和转化得到开光撞壁率</span><span lang="en">Separate the illuminated hits by terminal species</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}G_{p,w}&amp;=Q(0)(\sigma_pK_{p,w}^0+2\sigma_{pp}K_{d,w}^0),\\G_{2,w}&amp;=Q(0)\sigma_2K_{m,w}^\nu,\\G_{3,w}&amp;=Q(0)\sigma_2(K_{m,w}^0-K_{m,w}^\nu).\end{aligned}</span><p><span lang="zh-CN">以局部光源 Q(0) 和事件截面换算出生数。双解离通道每次给两个质子。分子离子母群的存活项归 H₂⁺，其补集归 H₃⁺；AB 的慢首碰出生源没有开光定向流。这三式从论文的速度矩导出。</span><span lang="en">Multiply by the wall source factor Q(0) and event cross sections. Double dissociation contributes two protons. Surviving molecular parents count as H₂⁺, and the complement as H₃⁺. Impact-born slow ions carry no directed flux during AB illumination. These wall expressions are derived from the paper’s velocity moments.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">余辉取吸收边界上的通量</span><span lang="en">Evaluate the afterglow flux at the absorbing boundary</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\left.\partial_zK_-(z,\xi;H)\right|_{0}=\frac{\xi}{H}G_H(\xi)</span><p><span lang="zh-CN">对位于 ξ 的高斯粒子包减去其镜像得到 K₋，使壁面密度为零。在壁面求导时两项相加；乘以扩散系数得到入壁扩散贡献。再保留式（11）的定向拖曳通量，才能得到总入壁流。</span><span lang="en">Subtract the reflected Gaussian packet to form K₋ and enforce zero wall density. Its two derivatives add at the wall. Multiplying by diffusivity gives the inward diffusive contribution. Include the directed drag term of Eq. (11) for the total ion flux.</span></p></div></details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS</span>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">对首次触壁轨道累计权重</span><span lang="en">Accumulate first-hit weights of ion trajectories</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\mathcal F_{j,\rm ray}(t)=\int\mathbf1_{\{t_{\rm hit}\le t,\,j_{\rm hit}=j\}}\,d\mathcal B</span><p><span lang="zh-CN">沿受力轨道向前走，到首次触壁即停止，以触壁时的物种标签 j 累加。dℬ 是单位面积的出生权重。面数 ℱ 随时间的增量给定向群撞壁率；这与式（4）把存活者沉积到格心是两种互补计数。</span><span lang="en">Advance each trajectory to its first wall contact, stop it there, and accumulate its birth weight per unit area dℬ under the species label at impact. Increments of the areal count ℱ give directed hits. Eq. (4) deposits surviving trajectories in cells; the hit count uses the complementary selection.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">余辉补全离子与电子入壁流</span><span lang="en">Complete the ion and electron wall supply in the afterglow</span></span></summary>
   <div class="l01-body"><span class="l01-equation">G_i=\sum_{j=p,2,3}G_{j,w},\qquad G_e=-n_{\rm ref}\sqrt{2eA/m_e}\,U(0)</span><p><span lang="zh-CN">各离子物种在余辉计入定向首次触壁以及散射后的供给，分子离子另在近壁层匹配有限入流。电子反馈阶段对可越过负鞘的谱取单向矩，U(0) 是在热库计算的有号归一化速度，负号使 Gₑ 为正。它与 Gᵢ 一起进入表面充电。</span><span lang="en">Combine directed first hits with the scattered ion supply and match a finite inward molecular flux near the wall. In the feedback phase take the first moment of the electron spectrum escaping over the barrier. U(0) is its signed normalized velocity at the reservoir, so the minus sign gives positive electron incidence. Both fluxes enter surface charging.</span></p></div></details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文式号</span><span lang="en">Results and manuscript equations</span></strong>
   <div class="l01-end" data-model="AB" id="result-wall-flux">
   <details id="result-wall-flux-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">得到吸收壁的离子入射通量</span><span lang="en">Obtain the absorbing-wall ion incidence</span></span><span class="l01-equation">G_{j,w}^{\rm AB}(t)=-\Gamma_j^{\rm AB}(0^+,t),\qquad j=p,2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">吸收壁不向气体发射离子，有号通量在壁端只剩朝内分量，取负即为正的入射率。开光时代入前面的出生式，余辉时代入式（11）的壁端极限。若粒子还从壁面发出（如电子），有号净流不足以确定单向入射率。</span><span lang="en">An absorbing wall emits no ions, so the signed wall flux contains only the inward component. Reverse its sign to obtain positive incidence. Use the preceding birth expressions during illumination and the wall limit of Eq. (11) in the afterglow. A simultaneous outgoing electron population prevents this construction for electron impacts.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a href="../formulas.html#l01-eq-images">(22)</a> <a class="l01-compare-link" href="?quantity=wall-flux#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-wall-flux-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">用同一时间窗检验粒子损失</span><span lang="en">Compare particle losses over a common interval</span></span><span class="l01-equation">\overline G_{j,w}^{\rm TS}=\frac{1}{t_2-t_1}\int_{t_1}^{t_2}G_{j,w}(t)\,dt,\qquad \overline G_{j,w}^{\rm PIC}=\frac{\Delta W_j}{A_{\rm win}(t_2-t_1)}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">Gⱼ,w 是按首次触壁轨迹与散射补给合成的瞬时入壁数通量。对 t₁ 到 t₂ 积分后取平均，与 PIC 在同一面积 A_win 上累计的实粒子权重 ΔWⱼ 比较。关光后首个 50 ns 窗内，总离子 TS/PIC 为 6.00/6.18 ×10¹⁸ m⁻² s⁻¹，但其中 H₂⁺ 的 TS 值约为 PIC 的 4.69 倍。</span><span lang="en">Gⱼ,w combines the instantaneous first-hit and scattered contributions. Average over t₁ to t₂ and compare with PIC physical-particle weight ΔWⱼ collected over the same area A_win. In the first 50 ns interval after switch-off the total ion rates in TS and PIC are 6.00 and 6.18 ×10¹⁸ m⁻² s⁻¹, while the H₂⁺ rate in TS is 4.69 times the PIC rate.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a href="../formulas.html#l01-eq-feedback">(14∗)</a> <a class="l01-compare-link" href="?quantity=wall-flux#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. raw:: html

   <section id="comparison" class="l01-topic-comparison" data-default="wall-flux">
   <label><span lang="zh-CN">对比量</span><span lang="en">Compare</span> <select></select></label>
   <template data-quantity="wall-flux" data-en="One-way particle fluxes onto the mask" data-zh="首脉冲入壁粒子通量">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div class="l01-special-plot" data-topic="wall-flux" data-base="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/special-plots.js"></script>
   </template>
   </section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/topic-results.js"></script>

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

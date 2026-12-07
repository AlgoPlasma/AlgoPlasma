Floating-mask voltage and charging current
==========================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 浮置掩模的电压与充电电流

   选定参考高度才能给出掩模相对电压。每单位面积的表面充电由正离子与电子的入壁通量差控制，金属整块的净电流还取决于横向分布。保留 PIC 的对地电压和总电流诊断，可检查其参考量及采样范围。

.. container:: ap-lang ap-lang-en

   A mask voltage needs a reference height. The difference between incident ion and electron fluxes sets the local charging rate per unit area. Total current also depends on the transverse distribution. The PIC ground-referenced voltage and integrated-current diagnostics retain their own references and sampling areas.

.. container:: ap-lang ap-lang-zh

   :doc:`第 5 讲 <../lesson-05-electron-return-and-inverse-sheath>` · :doc:`第 7 讲 <../lesson-07-switch-off-and-reversal>` · :doc:`第 9 讲 <../lesson-09-coupled-negative-sheath>` · :doc:`公式总览 <../formulas>`

.. container:: ap-lang ap-lang-en

   :doc:`Lesson 5 <../lesson-05-electron-return-and-inverse-sheath>` · :doc:`Lesson 7 <../lesson-07-switch-off-and-reversal>` · :doc:`Lesson 9 <../lesson-09-coupled-negative-sheath>` · :doc:`Formula atlas <../formulas>`

.. include:: _topic-controls.inc

.. raw:: html

   <div class="l01-start-chain">
   <details class="l01-step" open><summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">选定掩模和参考高度</span><span lang="en">Choose the wall and reference height</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\Delta V_{wr}(t)\equiv\phi(0,t)-\phi(z_r,t)=\int_0^{z_r}E_z(z,t)\,dz</span><p><span lang="zh-CN">把法向坐标从掩模 z=0 指向气体。对 E_z=−∂φ/∂z 积分，参考势的任意常数相消。与 PIC 比较时须取同一个参考高度 zᵣ。</span><span lang="en">Measure z from the mask into the gas. Integrate E_z=−∂φ/∂z from zero to the chosen height. Any additive constant cancels, so use the same reference height in PIC.</span></p></div></details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB</span>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">用成熟反鞘的一阶积分求势</span><span lang="en">Invert the mature inverse-sheath profile</span></span></summary>
   <div class="l01-body"><span class="l01-equation">z=\sqrt{\frac{\epsilon_0 V_s}{2eN_b}}\int_{y_1(z)}^{B_1}\frac{d\eta}{\sqrt{H_1(\eta)}}</span><p><span lang="zh-CN">在开光成熟阶段取向外份额 f=1。N_b 为鞘外背景密度，V_s 为发射温标（伏），B₁=ln(n_w⁺/N_b) 为壁端无量纲势垒。把壁端 y₁(0)=B₁ 代入积分，再反解参考高度处的 y₁；鞘外续为零。</span><span lang="en">Set the outward fraction to one in the mature illuminated sheath. N_b is the edge density and V_s the emission thermal voltage. The integral starts at the wall value B₁=ln(n_w⁺/N_b). Invert it for y₁ at the reference height and continue y₁ as zero outside the sheath.</span></p></div></details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS</span>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">从开光驱动势继承表面电荷</span><span lang="en">Carry the illuminated driving field into switch-off</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\Delta V_{wr}(t)=V_s[y(0,t)-y(z_r,t)],\qquad \sigma_L=\epsilon_0E_w(t_L)</span><p><span lang="zh-CN">开光时用 f=1 的离子驱动势求两点电压。壁端势垒先按 t² 增长，再受成熟势垒限制。关光时刻 t_L 把驱动场的壁端值 E_w 换成单位面积的初始电荷 σ_L。</span><span lang="en">Use the f=1 ion-driving potential during illumination. Its wall barrier grows quadratically until capped by the mature value. At switch-off, convert the wall field E_w into initial surface charge per unit area σ_L.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">由返流找到电荷首个零点</span><span lang="en">Find the first zero of the surface charge</span></span></summary>
   <div class="l01-body"><span class="l01-equation">0=\sigma_L+e[(G_i^L-G_e^0)\tau_r-\mathcal F_{\rm ret}(\tau_r)]</span><p><span lang="zh-CN">把关光时的入壁离子流 Gᵢᴸ 减去零势垒电子流 Gₑ⁰，乘以延时，再减去这段时间内返回的发射电子面数。首个零点 τᵣ 给出翻转时刻；此后到离子响应 τᵢ 之前，用冻结离子密度求电子势。这是论文关光段的未编号电荷平衡，式（26）给出随后冻结离子的电子密度。</span><span lang="en">Integrate the inward ion flux Gᵢᴸ minus the zero-barrier electron flux Gₑ⁰ and subtract the fluence of returning emitted electrons. The first zero τᵣ marks reversal. Up to ion response at τᵢ, compute the electron potential with frozen ion density. The reversal balance is unnumbered in the paper; Eq. (26) gives the subsequent frozen-ion electron density.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">联合壁流与泊松方程确定势垒</span><span lang="en">Determine the barrier from wall current and Poisson’s equation</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\partial_zE_z=\frac{e(n_i-n_e)}{\epsilon_0},\qquad \epsilon_0\partial_tE_w=e(G_i-G_e),\qquad E_z(L)=0</span><p><span lang="zh-CN">离子可响应后，对每个试探势垒 B 用能谱求电子密度和电子入壁流。用离子轨道给出的密度与入壁流解场，调整 B 直至壁端场的变化与净充电一致，并迭代更新轨道。</span><span lang="en">After ions respond, use each trial barrier B and the electron spectrum to compute density and wall loss. Solve the field with the ion densities and hit rates, adjust B to balance surface charging, then update the trajectories until the field history is consistent.</span></p></div></details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文式号</span><span lang="en">Results and manuscript equations</span></strong>
   <div class="l01-end" data-model="AB" id="result-mask-voltage">
   <details id="result-mask-voltage-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">得到开光壁面相对电压</span><span lang="en">Obtain the wall voltage during mature illumination</span></span><span class="l01-equation">\Delta V_{wr}^{\mathrm{AB}}=V_s\,[B_1-y_1(z_r)]</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">用 y₁=(φ−φ_b)/V_s 恢复伏特，再相减。参考点在鞘外时，结果简化为 V_s B₁。AB 在余辉采用准中性电子闭合，不能由此延拓出负鞘壁压。对地绝对电位和全掩模净电流另需整块导体的信息。</span><span lang="en">Recover volts from y₁=(φ−φ_b)/V_s and subtract. If the reference lies beyond the sheath the result is V_s B₁. AB uses quasineutral electrons in the afterglow, so it supplies no negative-sheath wall voltage. Ground-referenced voltage and total current require the full conductor.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-force">(8∗)</a> <a href="../formulas.html#l01-eq-abdarkne">(12∗)</a> <a class="l01-compare-link" href="?quantity=mask-voltage#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-mask-voltage-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">读出负鞘壁压与局地充电电流</span><span lang="en">Read the negative-sheath voltage and local charging current</span></span><span class="l01-equation">\begin{aligned}\Delta V_{wr}^{\rm TS}&amp;=-A[B-\psi(z_r)],\\ j_{\rm ch}^{\rm TS}&amp;=e(G_i-G_e)=\epsilon_0\partial_tE_w.\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">以热库为势零点，局地势为 −Aψ、壁端势为 −AB，二者相减。这里 A 是电子谱的伏特尺度，热库参考取 ψ=0。充电流密度单位为 A/m²；得到全金属电流还需对整个金属积分。此终式用迭代收敛后的场和势垒求值。</span><span lang="en">With the reservoir as voltage reference, subtract the local potential −Aψ from the wall potential −AB. A is the spectral scale in volts and ψ vanishes at the reservoir. Evaluate the formula with the converged field and barrier. The current is per unit area; a whole-conductor current requires integration over the metal.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-feedback">(14∗)</a> <a class="l01-compare-link" href="?quantity=mask-voltage#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. raw:: html

   <section id="comparison" class="l01-topic-comparison" data-default="mask-voltage">
   <label><span lang="zh-CN">对比量</span><span lang="en">Compare</span> <select></select></label>
   <template data-quantity="mask-voltage" data-en="Mask voltage and charging current" data-zh="首脉冲掩膜电位与电流">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div class="l01-special-plot" data-topic="mask-voltage" data-base="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/special-plots.js"></script>
   </template>
   </section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/topic-results.js"></script>

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

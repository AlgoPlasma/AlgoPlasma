Mask voltage and charging current · 首脉冲掩膜电位与电流
============================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **Which voltage and current can a single normal column determine for a floating mask?**

.. container:: ap-lang ap-lang-zh

   **一根法向柱能给出浮置掩模的哪些电压、电流量？**

.. container:: ap-lang ap-lang-en

   G_i and G_e are positive one-way number fluxes into the wall. σ_L is surface charge per area at switch-off, E_w is the outward normal electric field at the wall, and φ(z_r) is the potential at a specified reference height. In TS the response delay τ_i is based on the local proton plasma time. A is a spectral energy scale in volts, x is kinetic energy in units of eA, ψ=−φ/A is a reservoir-relative barrier coordinate and B its wall value. A one-dimensional normal-current closure supplies the feedback field.

.. container:: ap-lang ap-lang-zh

   G_i、G_e 为朝向金属取正的单向数通量。σ_L 为关光时表面电荷面密度，E_w 为壁端向外为正的法向电场，φ(z_r) 为选定参考高度的电势。 TS 以局地质子等离子体时标给出响应延时 τ_i。A 是单位为 V 的能量尺度，x 为以 eA 为单位的动能，ψ=−φ/A 为相对热库的势垒坐标，B 为壁面势垒。反馈场采用一维法向电流闭合。

**Manuscript equations · 论文式号**　:ref:`Eq. (8∗) <l01-eq-force>`, :ref:`Eq. (14∗) <l01-eq-feedback>`, :ref:`Eq. (28∗) <l01-eq-angularT>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-mask-voltage-drive">Driving field · 离子驱动场</a></li><li><a href="#l01-mask-voltage-reverse">Charge reversal · 电荷翻转</a></li><li><a href="#l01-mask-voltage-wall">First wall contact · 单向撞壁</a></li><li><a href="#l01-mask-voltage-feedback">TS local charging · 局部充电</a></li><li><a href="#l01-mask-voltage-metal">Conductor potential · 导体电位</a></li></ol></nav>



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
   <summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">选定掩模和参考高度</span><span lang="en">Choose the wall and reference height</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\Delta V_{wr}(t)\equiv\phi(0,t)-\phi(z_r,t)=\int_0^{z_r}E_z(z,t)\,dz</span><p><span lang="zh-CN">把法向坐标从掩模 z=0 指向气体。对 E_z=−∂φ/∂z 积分，参考势的任意常数相消。与 PIC 比较时须取同一个参考高度 zᵣ。</span><span lang="en">Measure z from the mask into the gas. Integrate E_z=−∂φ/∂z from zero to the chosen height. Any additive constant cancels, so use the same reference height in PIC.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-force">(8∗)</a> <a href="../formulas.html#l01-eq-feedback">(14∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">金属到同一体区格心</span><span lang="en">Mask to a common bulk cell</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">用成熟反鞘的一阶积分求势</span><span lang="en">Invert the mature inverse-sheath profile</span></span></summary>
   <div class="l01-body"><span class="l01-equation">z=\sqrt{\frac{\epsilon_0 V_s}{2eN_b}}\int_{y_1(z)}^{B_1}\frac{d\eta}{\sqrt{H_1(\eta)}}</span><p><span lang="zh-CN">在开光成熟阶段取向外份额 f=1。N_b 为鞘外背景密度，V_s 为发射温标（伏），B₁=ln(n_w⁺/N_b) 为壁端无量纲势垒。把壁端 y₁(0)=B₁ 代入积分，再反解参考高度处的 y₁；鞘外续为零。</span><span lang="en">Set the outward fraction to one in the mature illuminated sheath. N_b is the edge density and V_s the emission thermal voltage. The integral starts at the wall value B₁=ln(n_w⁺/N_b). Invert it for y₁ at the reference height and continue y₁ as zero outside the sheath.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-inv">(6)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">金属到同一体区格心</span><span lang="en">Mask to a common bulk cell</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">从开光驱动势继承表面电荷</span><span lang="en">Carry the illuminated driving field into switch-off</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\Delta V_{wr}(t)=V_s[y(0,t)-y(z_r,t)],\qquad \sigma_L=\epsilon_0E_w(t_L)</span><p><span lang="zh-CN">开光时用 f=1 的离子驱动势求两点电压。壁端势垒先按 t² 增长，再受成熟势垒限制。关光时刻 t_L 把驱动场的壁端值 E_w 换成单位面积的初始电荷 σ_L。</span><span lang="en">Use the f=1 ion-driving potential during illumination. Its wall barrier grows quadratically until capped by the mature value. At switch-off, convert the wall field E_w into initial surface charge per unit area σ_L.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-force">(8∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">金属到同一体区格心</span><span lang="en">Mask to a common bulk cell</span></a> <a href="#orig-p2"><span lang="zh-CN">近壁位移电流密度</span><span lang="en">Near-wall displacement current density</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">由返流找到电荷首个零点</span><span lang="en">Find the first zero of the surface charge</span></span></summary>
   <div class="l01-body"><span class="l01-equation">0=\sigma_L+e[(G_i^L-G_e^0)\tau_r-\mathcal F_{\rm ret}(\tau_r)]</span><p><span lang="zh-CN">把关光时的入壁离子流 Gᵢᴸ 减去零势垒电子流 Gₑ⁰，乘以延时，再减去这段时间内返回的发射电子面数。首个零点 τᵣ 给出翻转时刻；此后到离子响应 τᵢ 之前，用冻结离子密度求电子势。这是论文关光段的未编号电荷平衡，式（26）给出随后冻结离子的电子密度。</span><span lang="en">Integrate the inward ion flux Gᵢᴸ minus the zero-barrier electron flux Gₑ⁰ and subtract the fluence of returning emitted electrons. The first zero τᵣ marks reversal. Up to ion response at τᵢ, compute the electron potential with frozen ion density. The reversal balance is unnumbered in the paper; Eq. (26) gives the subsequent frozen-ion electron density.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-mat">(26∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p0"><span lang="zh-CN">TS · 由局部表面场确定充电响应</span><span lang="en">TS · Charging from the surface field</span></a> <a href="#orig-p1"><span lang="zh-CN">金属到同一体区格心</span><span lang="en">Mask to a common bulk cell</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">联合壁流与泊松方程确定势垒</span><span lang="en">Determine the barrier from wall current and Poisson’s equation</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\partial_zE_z=\frac{e(n_i-n_e)}{\epsilon_0},\qquad \epsilon_0\partial_tE_w=e(G_i-G_e),\qquad E_z(L)=0</span><p><span lang="zh-CN">离子可响应后，对每个试探势垒 B 用能谱求电子密度和电子入壁流。用离子轨道给出的密度与入壁流解场，调整 B 直至壁端场的变化与净充电一致，并迭代更新轨道。</span><span lang="en">After ions respond, use each trial barrier B and the electron spectrum to compute density and wall loss. Solve the field with the ion densities and hit rates, adjust B to balance surface charging, then update the trajectories until the field history is consistent.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-spectrum">(13∗)</a> <a href="../formulas.html#l01-eq-feedback">(14∗)</a> <a href="../formulas.html#l01-eq-angulart">(28∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p0"><span lang="zh-CN">TS · 由局部表面场确定充电响应</span><span lang="en">TS · Charging from the surface field</span></a> <a href="#orig-p2"><span lang="zh-CN">近壁位移电流密度</span><span lang="en">Near-wall displacement current density</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 最终表达式</span><span lang="en">AB · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">得到开光壁面相对电压</span><span lang="en">Obtain the wall voltage during mature illumination</span></span><span class="l01-equation">\Delta V_{wr}^{\mathrm{AB}}=V_s\,[B_1-y_1(z_r)]</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">用 y₁=(φ−φ_b)/V_s 恢复伏特，再相减。参考点在鞘外时，结果简化为 V_s B₁。AB 在余辉采用准中性电子闭合，不能由此延拓出负鞘壁压。对地绝对电位和全掩模净电流另需整块导体的信息。</span><span lang="en">Recover volts from y₁=(φ−φ_b)/V_s and subtract. If the reference lies beyond the sheath the result is V_s B₁. AB uses quasineutral electrons in the afterglow, so it supplies no negative-sheath wall voltage. Ground-referenced voltage and total current require the full conductor.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">金属到同一体区格心</span><span lang="en">Mask to a common bulk cell</span></a> <a href="#orig-a7"><span lang="zh-CN">全金属对地电位</span><span lang="en">Conductor voltage relative to ground</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-force">(8∗)</a> <a href="../formulas.html#l01-eq-abdarkne">(12∗)</a><a class="l01-compare-link" href="#l01-mask-voltage-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 最终表达式</span><span lang="en">TS · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">读出负鞘壁压与局地充电电流</span><span lang="en">Read the negative-sheath voltage and local charging current</span></span><span class="l01-equation">\begin{aligned}\Delta V_{wr}^{\rm TS}&amp;=-A[B-\psi(z_r)],\\ j_{\rm ch}^{\rm TS}&amp;=e(G_i-G_e)=\epsilon_0\partial_tE_w.\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">以热库为势零点，局地势为 −Aψ、壁端势为 −AB，二者相减。这里 A 是电子谱的伏特尺度，热库参考取 ψ=0。充电流密度单位为 A/m²；得到全金属电流还需对整个金属积分。此终式用迭代收敛后的场和势垒求值。</span><span lang="en">With the reservoir as voltage reference, subtract the local potential −Aψ from the wall potential −AB. A is the spectral scale in volts and ψ vanishes at the reservoir. Evaluate the formula with the converged field and barrier. The current is per unit area; a whole-conductor current requires integration over the metal.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p0"><span lang="zh-CN">TS · 由局部表面场确定充电响应</span><span lang="en">TS · Charging from the surface field</span></a> <a href="#orig-p1"><span lang="zh-CN">金属到同一体区格心</span><span lang="en">Mask to a common bulk cell</span></a> <a href="#orig-p4"><span lang="zh-CN">全表面的出入事件</span><span lang="en">Particle crossings over the whole surface</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-feedback">(14∗)</a><a class="l01-compare-link" href="#l01-mask-voltage-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-mask-voltage-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div class="l01-special-plot" data-topic="mask-voltage" data-base="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/special-plots.js"></script>

.. _l01-mask-voltage-drive:

1. Driving field · 离子驱动场
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Take the negative height derivative of the potential; y decreases away from the positive wall, so the field accelerates ions toward positive z. Use f=1 in this force even when TS uses a different f for electron density. TS caps the early wall barrier by a term proportional to t², which grows from an initially uncharged state.

.. container:: ap-lang ap-lang-zh

   电势对高度求负导数。正壁附近的 y 向外降低，电场将离子向正 z 加速。计算驱动力时取 f=1，即使 TS 密度使用另一 f。TS 用正比于 t² 的早期充电上限限制势垒，使其从无初始电荷的状态起步。


.. math::

   E_z=-V_sy^\prime=\sqrt{2eN_*V_sH_1/\epsilon_0},\qquad \phi(z)-\phi(z_r)=V_s[y(z)-y(z_r)].

.. _l01-mask-voltage-reverse:

2. Charge reversal · 电荷翻转
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   The returning emitted electrons continue to remove positive surface charge after switch-off. Integrate the one-way particle currents and emitted-electron return fluence to the first zero of surface charge. Until the proton response time the potential changes while ions are treated as frozen for the electron closure. The published short-delay inner solution also uses local electron trajectories.

.. container:: ap-lang ap-lang-zh

   关光后的折返电子仍会消耗表面正电荷。积分单向粒子流和发射电子的累计返回量，以表面电荷的首个零点定义翻转。直至质子响应时刻，电子闭合可冻结离子估计势；论文短延时近壁结果还使用局部电子轨道。


.. math::

   0=\sigma_L+e[(G_i^L-G_e^0)\tau_r-\mathcal F_{\rm ret}(\tau_r)],\qquad \tau_i=\sqrt{\epsilon_0m_p/(e^2 n_b)}.

.. _l01-mask-voltage-wall:

3. First wall contact · 单向撞壁
--------------------------------------------------------

.. container:: ap-lang ap-lang-en

   At the mask distinguish particles actually arriving from particles emitted or reflected. Count only negative normal velocities for the positive inward incidence rate. A signed gas-side net flux also contains the outgoing particles and can even vanish while the mask is struck. For TS count first ion hits on trajectories; for an absorbing AB packet differentiate the odd density kernel at zero to obtain its diffusive inward rate.

.. container:: ap-lang ap-lang-zh

   掩模处须区分真正入射粒子与发出或反射的粒子。对负法向速度积分并取正值得到入射率。气侧净通量还含出射群，即使净流为零也可持续撞壁。TS 计数轨道首次离子撞壁；AB 完全吸收极限可从奇镜像密度核在零点的导数得到扩散入壁率。


.. math::

   G_{s,w}=\int_{v_z<0}|v_z|f_s(0^+,\mathbf v)\,d^3v,\quad \Gamma_s(0^+)=G_{s,\rm out}-G_{s,w},\quad \left.\partial_zK_-\right|_0=\xi G_H(\xi)/H.

.. _l01-mask-voltage-feedback:

4. TS local charging · 局部充电
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   For each trial barrier, use local electron and ion densities in Poisson’s equation, with zero outer normal field, and adjust the barrier to satisfy surface charging. Track the time derivative of the field on the same plane. A local zero-total-current approximation yields the electron flux including the displacement term.

.. container:: ap-lang ap-lang-zh

   对每个试探壁势垒，将局地电子、离子密度代入泊松方程，取外侧法向零场，再调节势垒以满足表面充电。取同一位置的场时间导数，在法向总电流为零的近似下得到含位移项的电子通量。


.. math::

   \partial_zE_z=e(n_i-n_e)/\epsilon_0,\quad \epsilon_0\partial_tE_w=e(G_i-G_e),\quad n_eu_e=\sum_j\Gamma_j+(\epsilon_0/e)\partial_tE_z.

.. _l01-mask-voltage-metal:

5. Conductor potential · 导体电位
----------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Integrating the local field gives a wall-to-reference potential difference. Absolute mask voltage instead depends on the charge on the entire conductor and the three-dimensional distribution of space charge. One column does not supply this integral. TS local surface charging during the afterglow supplies a current density, expressed per area; a whole-mask current requires integration over the metal.

.. container:: ap-lang ap-lang-zh

   从局部电场积分可得壁面到参考点的势差。对地绝对电位还依赖整块导体的电荷和三维空间电荷分布。单柱无此三维积分。TS 余辉表面充电得到的是单位面积的局地电流，金属总电流须在整块金属上积分。


.. math::

   \phi(0)-\phi(z_r)=\int_0^{z_r}E_z\,dz,\quad j_{\rm ch}=e(G_i-G_e),\qquad I_m=\int_M j_{\rm ch}\,dA.

.. container:: ap-lang ap-lang-en

   The central-aperture incident-ion comparison tests one contribution to the local charging current. A voltage relative to ground for the whole floating conductor also depends on electron incidence and emission and charging over the rest of the metal. :doc:`Window-averaged surface ion flux <wall-flux>` describes the aperture and sign convention.

.. container:: ap-lang ap-lang-zh

   中央窗口的离子入壁统计检验局部充电电流中的离子分量。整块浮置导体的对地电压还取决于电子入射、发射及金属其余区域的充电。:doc:`时间窗平均入壁通量 <wall-flux>` 给出诊断面积及符号约定。

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   Integrating a field in V m⁻¹ over meters gives a voltage difference. Turning a current density into amperes additionally requires the current distribution across the full metal area.

.. container:: ap-lang ap-lang-zh

   以米为单位积分 V m⁻¹ 的电场，得到伏特量级的势差。从电流密度得到安培，则还需金属全表面的电流分布。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 掩膜的电位与充电电流</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>V</mi><mi>m</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>Q</mi><mi>m</mi></msub><mo>&#x0002B;</mo><msub><mo>&#x0222B;</mo><mrow><mi>&#x003A9;</mi></mrow></msub><mi>w</mi><mi>&#x003C1;</mi><mspace width="0.167em" /><mi>d</mi><mi>V</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>C</mi><mi>m</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>V</mi><mi>m</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>Q</mi><mi>m</mi></msub><mo>&#x0002B;</mo><msub><mo>&#x0222B;</mo><mrow><mi>&#x003A9;</mi></mrow></msub><mi>w</mi><mi>&#x003C1;</mi><mspace width="0.167em" /><mi>d</mi><mi>V</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>C</mi><mi>m</mi></msub></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>I</mi><mi>m</mi></msub><mo>&#x0003D;</mo><mi>d</mi><msub><mi>Q</mi><mi>m</mi></msub><mo>&#x0002F;</mo><mi>d</mi><mi>t</mi></mrow></math></div><p>接地壁取 0 V，金属初始电中性。曲线中的 PIC 对地电位与净电流可覆盖整段首脉冲；二维输运可给出独立的电位参考，计算至 250 ns。局部一维 AB 模型仅提供部分空间分布，缺少整块导体上的闭合。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">求几何权重</span> 单位电位的辅助场</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msup><mo>&#x02207;</mo><mn>2</mn></msup><mi>w</mi><mo>&#x0003D;</mo><mn>0</mn><mo>&#x0002C;</mo><mspace width="1em" /><mi>w</mi><msub><mo stretchy="false">&#x0007C;</mo><mi>m</mi></msub><mo>&#x0003D;</mo><mn>1</mn><mo>&#x0002C;</mo><mspace width="1em" /><mi>w</mi><msub><mo stretchy="false">&#x0007C;</mo><mi>g</mi></msub><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msup><mo>&#x02207;</mo><mn>2</mn></msup><mi>w</mi><mo>&#x0003D;</mo><mn>0</mn><mo>&#x0002C;</mo><mspace width="1em" /><mi>w</mi><msub><mo stretchy="false">&#x0007C;</mo><mi>m</mi></msub><mo>&#x0003D;</mo><mn>1</mn><mo>&#x0002C;</mo><mspace width="1em" /><mi>w</mi><msub><mo stretchy="false">&#x0007C;</mo><mi>g</mi></msub><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><p>在同一几何上令目标金属为 1、接地面为 0；模型开口沿用其齐次边界条件。w 无量纲。在均匀介电介质中，对真实电势与辅助解用格林互易，得 Q_m=C_m V_m−∫wρdV。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">归一几何响应</span> 几何电容</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>C</mi><mi>m</mi></msub><mo>&#x0003D;</mo><msub><mo>&#x0222B;</mo><mrow><mi>&#x003A9;</mi></mrow></msub><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mo stretchy="false">&#x0007C;</mo><mo>&#x02207;</mo><mi>w</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mspace width="0.167em" /><mi>d</mi><mi>V</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>C</mi><mi>m</mi></msub><mo>&#x0003D;</mo><msub><mo>&#x0222B;</mo><mrow><mi>&#x003A9;</mi></mrow></msub><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mo stretchy="false">&#x0007C;</mo><mo>&#x02207;</mo><mi>w</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mspace width="0.167em" /><mi>d</mi><mi>V</mi></mrow></math></div><p>PIC 的三维几何电容为 4.2508 pF。二维参考另按 x–z 切片几何计算自己的 w 和单位展长电容，用二维气体电荷与单位展长金属电荷求电位。</p></div></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">计入气体电荷</span> 气体的感应贡献</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003C1;</mi><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><msub><mi>n</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>3</mn><mo>&#x0002B;</mo></msubsup></mrow></msub><mo>&#x02212;</mo><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003C1;</mi><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><msub><mi>n</mi><mrow><msup><mi mathvariant="normal">H</mi><mo>&#x0002B;</mo></msup></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>2</mn><mo>&#x0002B;</mo></msubsup></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><msubsup><mi mathvariant="normal">H</mi><mn>3</mn><mo>&#x0002B;</mo></msubsup></mrow></msub><mo>&#x02212;</mo><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>完整中央柱只覆盖金属的一部分。中央一维 AB 的密度或某一格的 φ−Vₘ，单独都不足以给出全局 ∫wρdV。</p></div></details></details><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">按每个表面事件计电荷</span> 粒子净充电</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>I</mi><mi>m</mi></msub><mo>&#x0003D;</mo><mi>e</mi><msub><mo>&#x0222B;</mo><mrow><msub><mi>A</mi><mi>m</mi></msub></mrow></msub><mspace width="negativethinmathspace" /><mrow><mo stretchy="true" fence="true" form="prefix">[</mo><msub><mo>&#x02211;</mo><mi>i</mi></msub><msub><mi>&#x00393;</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">o</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo stretchy="true" fence="true" form="postfix">]</mo></mrow><mi>d</mi><mi>A</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>I</mi><mi>m</mi></msub><mo>&#x0003D;</mo><mi>e</mi><msub><mo>&#x0222B;</mo><mrow><msub><mi>A</mi><mi>m</mi></msub></mrow></msub><mspace width="negativethinmathspace" /><mrow><mo stretchy="true" fence="true" form="prefix">[</mo><msub><mo>&#x02211;</mo><mi>i</mi></msub><msub><mi>&#x00393;</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">o</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo stretchy="true" fence="true" form="postfix">]</mo></mrow><mi>d</mi><mi>A</mi></mrow></math></div><p>每个 Γ 均为正的单向数通量。流出电子包括一次光电子与材料响应中的再发射电子。若一个电子先击中金属又反射出去，应在入射和出射中各记一次。</p></div><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">统一三类计数</span> 按窗口计算平均净电流</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>I</mi><mo accent="true">&#x02015;</mo></mover><mrow><mi>a</mi><mi>b</mi></mrow></msub><mo>&#x0003D;</mo><mo stretchy="false">[</mo><msub><mi>Q</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>Q</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo>&#x02212;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>I</mi><mo accent="true">&#x02015;</mo></mover><mrow><mi>a</mi><mi>b</mi></mrow></msub><mo>&#x0003D;</mo><mo stretchy="false">[</mo><msub><mi>Q</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>Q</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo>&#x02212;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>使用整块掩膜的电子和三种离子，排除下边界开口及中性粒子；开光 0–250 ns 的事件差分与导体电荷记录相互核验，后续到 20 μs 直接用导体电荷并对照累计收集及发射电荷。</p></div></details><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">辨认电位变化的来源</span> 电流与电位变化率</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>C</mi><mi>m</mi></msub><msub><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mi>m</mi></msub><mo>&#x0003D;</mo><msub><mi>I</mi><mi>m</mi></msub><mo>&#x0002B;</mo><msub><mo>&#x0222B;</mo><mi>&#x003A9;</mi></msub><mi>w</mi><mspace width="0.167em" /><msub><mo>&#x02202;</mo><mi>t</mi></msub><mi>&#x003C1;</mi><mspace width="0.167em" /><mi>d</mi><mi>V</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>C</mi><mi>m</mi></msub><msub><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mi>m</mi></msub><mo>&#x0003D;</mo><msub><mi>I</mi><mi>m</mi></msub><mo>&#x0002B;</mo><msub><mo>&#x0222B;</mo><mi>&#x003A9;</mi></msub><mi>w</mi><mspace width="0.167em" /><msub><mo>&#x02202;</mo><mi>t</mi></msub><mi>&#x003C1;</mi><mspace width="0.167em" /><mi>d</mi><mi>V</mi></mrow></math></div><p>在 100 ns 这一时刻，PIC 给出 Vₘ=37.177 V、Qₘ=0.9071 nC。到 150 ns，Vₘ 仍有 6.603 V，Qₘ 已变为 −0.1473 nC。取这个 50 ns 窗口，平均净充电电流为 −21.09 mA；直接以 CₘΔVₘ/Δt 代替会漏去气体感应项。</p></div></details></details><details id="orig-a7" class="l01-branch"><summary><span class="l01-edge">选择同一电位参考</span> 全金属对地电位</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003D5;</mi><msub><mo stretchy="false">&#x0007C;</mo><mrow><msub><mi>A</mi><mi>m</mi></msub></mrow></msub><mo>&#x0003D;</mo><msub><mi>V</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><p>比较对地电位需要同一接地参考；比较整块金属净电流需要在全部金属表面积分有符号电流。中央柱的局部鞘势和通量不足以单独给出这两个量。</p></div></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 由局部表面场确定充电响应</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>j</mi><mrow><mi mathvariant="normal">c</mi><mi mathvariant="normal">h</mi></mrow></msub><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><msub><mi>&#x00393;</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>j</mi><mrow><mi mathvariant="normal">c</mi><mi mathvariant="normal">h</mi></mrow></msub><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><msub><mi>&#x00393;</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><msub><mo>&#x02202;</mo><mi>t</mi></msub><msub><mi>E</mi><mi>w</mi></msub><mo>&#x0003D;</mo><msub><mi>j</mi><mrow><mi mathvariant="normal">c</mi><mi mathvariant="normal">h</mi></mrow></msub></mrow></math></div><p>这里的 j_ch 是代表柱面元的电流密度，单位 A/m²。这一局部充电条件在离子响应后接入 TS 的电子谱与场求解。与首格上的位移电流诊断比较时，用理论与 PIC 的同一有限区间及同一时间差商。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">比较局部势差</span> 金属到同一体区格心</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x00394;</mi><msub><mi>V</mi><mrow><mi>m</mi><mi>r</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>V</mi><mi>m</mi></msub><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>r</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mrow><msub><mi>z</mi><mi>r</mi></msub></mrow></msubsup><msub><mi>E</mi><mi>z</mi></msub><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x00394;</mi><msub><mi>V</mi><mrow><mi>m</mi><mi>r</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>V</mi><mi>m</mi></msub><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>r</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mrow><msub><mi>z</mi><mi>r</mi></msub></mrow></msubsup><msub><mi>E</mi><mi>z</mi></msub><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow></math></div><p>光照期直接用两种模型的离子驱动场或平板场。余辉的 AB 体区等温式在吸收壁面没有有限的对数密度，不能给出这里的壁面势差。TS 的开光驱动、关光翻转与负鞘反馈均提供局部边界势差。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">按同一差商取样</span> 近壁位移电流密度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>j</mi><mo accent="true">&#x02015;</mo></mover><mi>D</mi></msub><mo>&#x0003D;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mo stretchy="false">[</mo><mover><mi>E</mi><mo accent="true">&#x02015;</mo></mover><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mover><mi>E</mi><mo accent="true">&#x02015;</mo></mover><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo>&#x02212;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>j</mi><mo accent="true">&#x02015;</mo></mover><mi>D</mi></msub><mo>&#x0003D;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mo stretchy="false">[</mo><mover><mi>E</mi><mo accent="true">&#x02015;</mo></mover><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mover><mi>E</mi><mo accent="true">&#x02015;</mo></mover><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo>&#x02212;</mo><msub><mi>t</mi><mi>a</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>第一格心位于 0.04055 mm。模型与 PIC 都先以 −[φ(z₁)−Vₘ]/z₁ 得到近壁区间平均场，再用实测帧间隔求差商。该量反映局部场变化，并不代表全金属粒子净电流。</p></div></details></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">判断绝对电位的输入</span> 全装置的加权感应电荷</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>V</mi><mi>m</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">[</mo><msub><mi>Q</mi><mi>m</mi></msub><mo>&#x0002B;</mo><msub><mo>&#x0222B;</mo><mi>&#x003A9;</mi></msub><mi>w</mi><mi>&#x003C1;</mi><mspace width="0.167em" /><mi>d</mi><mi>V</mi><mo stretchy="false">]</mo><mo>&#x0002F;</mo><msub><mi>C</mi><mi>m</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>V</mi><mi>m</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">[</mo><msub><mi>Q</mi><mi>m</mi></msub><mo>&#x0002B;</mo><msub><mo>&#x0222B;</mo><mi>&#x003A9;</mi></msub><mi>w</mi><mi>&#x003C1;</mi><mspace width="0.167em" /><mi>d</mi><mi>V</mi><mo stretchy="false">]</mo><mo>&#x0002F;</mo><msub><mi>C</mi><mi>m</mi></msub></mrow></math></div><p>w 是金属单位电位、其余导体接地时的无空间电荷辅助势。AB 与 TS 都没有在本次代表柱预测中给出此三维积分。切换到整块掩膜时，所示绝对电位来自 PIC 本身。</p></div><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">计算整块金属净电流</span> 全表面的出入事件</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>I</mi><mi>m</mi></msub><mo>&#x0003D;</mo><mi>d</mi><msub><mi>Q</mi><mi>m</mi></msub><mo>&#x0002F;</mo><mi>d</mi><mi>t</mi><mo>&#x0003D;</mo><msub><mo>&#x0222B;</mo><mrow><mo>&#x02202;</mo><mi>M</mi></mrow></msub><msub><mi>j</mi><mrow><mi mathvariant="normal">c</mi><mi mathvariant="normal">h</mi></mrow></msub><mspace width="0.167em" /><mi>d</mi><mi>A</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>I</mi><mi>m</mi></msub><mo>&#x0003D;</mo><mi>d</mi><msub><mi>Q</mi><mi>m</mi></msub><mo>&#x0002F;</mo><mi>d</mi><mi>t</mi><mo>&#x0003D;</mo><msub><mo>&#x0222B;</mo><mrow><mo>&#x02202;</mo><mi>M</mi></mrow></msub><msub><mi>j</mi><mrow><mi mathvariant="normal">c</mi><mi mathvariant="normal">h</mi></mrow></msub><mspace width="0.167em" /><mi>d</mi><mi>A</mi></mrow></math></div><p>电流按金属得到正电为正。整块金属的 PIC 净充电电流使用累计收集与发射事件，或金属自由电荷在同一时间窗内的变化。中央柱受到的光强与金属边缘不同，仅乘全金属面积无法确定该全局量。</p></div></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

Fraction of positive ions present as H₃⁺ · 首脉冲H₃⁺占比
======================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How much of the total positive charge is carried by H₃⁺?**

.. container:: ap-lang ap-lang-zh

   **总正电荷有多少由 H₃⁺ 携带？**

.. container:: ap-lang ap-lang-en

   w is a signed birth speed; a is the subsequent flight time and S is the outer limit of the optical source. D and M average the surviving ages with weights 1 and w. K is a primary electron’s first-collision probability density, b a channel probability and ν the H₂⁺ conversion rate. AB straight-line transport neglects acceleration during illumination. The components of m_j are density and signed number flux. ω_j is a molecular near-wall mixing weight and α_j a column-inventory normalization. The kinetic and replenishing populations must use the same area and time window.

.. container:: ap-lang ap-lang-zh

   w 是有号出生速度，a 是飞行年龄，S 是光源上界；D、M 分别对存活年龄按 1 与 w 加权平均，K 为初级电子首碰概率密度，b 表示首碰通道概率，ν 为 H₂⁺ 的转化率。AB 开光离子输运忽略加速，采用直线回溯。 m_j 的两个分量为数密度和法向有号数通量；ω_j 为分子离子近壁补给权重，α_j 为保持柱库存的归一化因子。轨道群和补给群须取同一面积和时间窗。

**Manuscript equations · 论文式号**　:ref:`Eq. (3∗) <l01-eq-onions>`, :ref:`Eq. (4∗) <l01-eq-raymom>`, :ref:`Eq. (11∗) <l01-eq-aball>`, :ref:`Eq. (15∗) <l01-eq-ionmix>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-triatomic-fraction-molecule">AB conversion · 分子转化</a></li><li><a href="#l01-triatomic-fraction-ray">TS trajectories · 受力轨道</a></li><li><a href="#l01-triatomic-fraction-history">Reaction histories · 反应标签</a></li><li><a href="#l01-triatomic-fraction-mix">TS ion feedback · 离子反馈</a></li><li><a href="#l01-triatomic-fraction-sum">Charge inventory · 正电库存</a></li><li><a href="#l01-triatomic-fraction-ratio">Composition · 离子占比</a></li></ol></nav>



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
   <summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">从母离子的反应概率出发</span><span lang="en">Start with the conversion of a molecular parent</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\mathrm H_2^++\mathrm H_2\longrightarrow\mathrm H_3^++\mathrm H,\qquad P_2(a)=e^{-\nu a}</span><p><span lang="zh-CN">设 a 是 H₂⁺ 出生后的年龄。以恒定转化频率 ν 反应时，存活概率满足 dP₂/da=−νP₂，P₂(0)=1；因此已转化的概率为 1−P₂。每次反应以一个单价子离子替换一个单价母离子。</span><span lang="en">Let a denote the age since H₂⁺ birth. With constant conversion frequency ν, the survival probability obeys dP₂/da=−νP₂ with P₂(0)=1. The converted probability is its complement. Each reaction replaces one singly charged parent with one singly charged child.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a2"><span lang="zh-CN">母离子的转化概率</span><span lang="en">Parent-ion conversion probability</span></a> <a href="#orig-p1"><span lang="zh-CN">H₂⁺ 转为 H₃⁺ 时的速度</span><span lang="en">Velocity at H₂⁺ to H₃⁺ conversion</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">对每一代出生积分</span><span lang="en">Integrate the converted fraction over births</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\frac{n_3}{Q\sigma_2}=D_m^0-D_m^\nu+b_2(J_0-J_\nu)</span><p><span lang="zh-CN">在每条直线轨道的可达年龄内对 1−exp(−νa) 积分，再对分子反冲谱取平均，得 D 的无损项减去存活项。由电子首碰产生的分子离子还要对首碰时间积分，给出 b₂ 乘以 J 的无损项与存活项之差。以 Qσ₂ 将时间换为密度。</span><span lang="en">Integrate 1−exp(−νa) over the accessible ages of each straight path, then average over molecular recoil velocities to obtain the D difference. The first-impact source needs an additional integral over the electron collision time, giving b₂ times the J difference. Multiply by Qσ₂ to convert the accumulated time to number density.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">开光时生成多少 H₃⁺</span><span lang="en">H₃⁺ produced during illumination</span></a> <a href="#orig-a3"><span lang="zh-CN">从年龄求有效累积时间</span><span lang="en">Effective accumulation time from age</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">关光后传播各物种库存</span><span lang="en">Propagate the species inventories after switch-off</span></span></summary>
   <div class="l01-body"><span class="l01-equation">n_j=n_j^b+\left\langle X_v\int_0^\infty K_-F_j\,d\xi\right\rangle_\sigma</span><p><span lang="zh-CN">余辉分子来源和首碰来源组成 nⱼᵇ。直接产生的质子可经历电荷交换再转化，按终态标签 j 给其库存 Fⱼ 加权，用吸收壁核 K₋ 和横向存留 X_v 传播。对 j=p,2,3 各做一次，取同一时刻和位置。</span><span lang="en">In the dark stage nⱼᵇ includes molecular-origin and impact-born ions. A direct proton can exchange charge and subsequently convert. Tag its inventory Fⱼ by the terminal species, propagate with the absorbing kernel K₋ and apply transverse retention X_v. Evaluate p, 2 and 3 at one position and time.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a href="../formulas.html#l01-eq-abmol">(24)</a> <a href="../formulas.html#l01-eq-cxtags">(25)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a4"><span lang="zh-CN">余辉中的 H₃⁺</span><span lang="en">H₃⁺ in the afterglow</span></a> <a href="#orig-a5"><span lang="zh-CN">总正离子密度</span><span lang="en">Total positive-ion density</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">转换物种并推进子离子</span><span lang="en">Switch species and advance the child trajectory</span></span></summary>
   <div class="l01-body"><span class="l01-equation">dP_{23}=\nu e^{-\nu r}\,dr,\qquad V_{3,0}=\tfrac12 V_2(r)+w_{\rm recoil}</span><p><span lang="zh-CN">对母离子在年龄 r 转化的路径按概率密度加权，在实际反应位置生成 H₃⁺，其法向速度由质心速度和反冲相加。随后用子离子质量在电场中推进，只保留观测时尚未撞壁的轨道。</span><span lang="en">Weight conversions at reaction age r by their probability density. Create H₃⁺ at the reaction point with the center-of-mass velocity plus normal recoil, then accelerate it with the child mass. Retain trajectories that have not reached the wall by the observation time.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">H₂⁺ 转为 H₃⁺ 时的速度</span><span lang="en">Velocity at H₂⁺ to H₃⁺ conversion</span></a> <a href="#orig-p2"><span lang="zh-CN">离子从出生点飞到哪里</span><span lang="en">Birth-to-observation ion trajectories</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">用相同格心权重分别计数</span><span lang="en">Count each terminal species on the same grid</span></span></summary>
   <div class="l01-body"><span class="l01-equation">n_{j,i}=\frac{1}{\Delta z_i}\int\chi_j W_i(Z)\,d\mathcal B</span><p><span lang="zh-CN">开光时按终态物种指示 χⱼ 选轨道。用形函数 Wᵢ 把轨道在 Z 的出生权重分给相邻格心，再除以格厚。用相同网格和权重处理三种离子，避免将物理格库存与 PIC 格心诊断混用。</span><span lang="en">During illumination select each terminal species with χⱼ. Distribute its areal birth weight at Z to neighboring centers with Wᵢ and divide by the cell thickness. Use consistent sampling for all species so physical-cell inventories and center-projected diagnostics are kept distinct.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p2"><span lang="zh-CN">离子从出生点飞到哪里</span><span lang="en">Birth-to-observation ion trajectories</span></a> <a href="#orig-p5"><span lang="zh-CN">从物理库存投影到 PIC 格心</span><span lang="en">Projection onto PIC cell centers</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">在余辉匹配分子离子密度</span><span lang="en">Match molecular-ion density in the afterglow</span></span></summary>
   <div class="l01-body"><span class="l01-equation">n_j^{\rm TS}=\omega_j n_{j,\rm ref}+\alpha_j(1-\omega_j)n_{j,\rm kin},\qquad \omega_p=0</span><p><span lang="zh-CN">从关光物理格库存接续。进入反馈阶段后，对分子离子混合近壁补给参考密度与定向、散射群给出的动理学密度。ωⱼ 由局地库存更替和电场作功决定，αⱼ 保持各物种柱库存，随后投影到比较格心。</span><span lang="en">Restart from physical-cell inventories at switch-off. In the feedback phase match the molecular near-wall reference supply to the kinetic density from directed and scattered populations. Local turnover and field work set ωⱼ; αⱼ preserves each species’ column inventory. Project the resulting profiles onto the comparison centers.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a href="../formulas.html#l01-eq-turnover">(27)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p3"><span lang="zh-CN">早期鞘场与随后的反馈</span><span lang="en">Early sheath and later field feedback</span></a> <a href="#orig-p4"><span lang="zh-CN">负鞘内的分子离子库存更新</span><span lang="en">Molecular-ion update inside the sheath</span></a> <a href="#orig-p5"><span lang="zh-CN">从物理库存投影到 PIC 格心</span><span lang="en">Projection onto PIC cell centers</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 派生诊断</span><span lang="en">AB · Derived diagnostic</span></span><span class="l01-node-title"><span lang="zh-CN">用三种单价离子归一化</span><span lang="en">Normalize by all three singly charged ions</span></span><span class="l01-equation">f_3^{\rm AB}(z,t)=\frac{n_3^{\rm AB}}{n_p^{\rm AB}+n_2^{\rm AB}+n_3^{\rm AB}},\qquad n_i^{\rm AB}&gt;0</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">开光时代入式（3），余辉时代入式（11）。电子和中性氢不进入分母，质子的权重与 H₃⁺ 相同。所得占比在 0 和 1 之间；乘 100 得百分数。无离子时未定义。这是从分物种密度导出的诊断量。</span><span lang="en">Insert Eq. (3) while illuminated or Eq. (11) in the afterglow. Each proton and each H₃⁺ counts once; electrons and neutrals do not enter the denominator. Multiply the fraction by 100 for a percentage. It is undefined when no ions are present. This diagnostic is derived from the species densities.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a5"><span lang="zh-CN">总正离子密度</span><span lang="en">Total positive-ion density</span></a> <a href="#orig-a6"><span lang="zh-CN">从格心库存得到百分数</span><span lang="en">Percentage from cell inventories</span></a> <a href="#orig-a7"><span lang="zh-CN">真空与零占比</span><span lang="en">Vacuum and zero fraction</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-onions">(3∗)</a> <a href="../formulas.html#l01-eq-aball">(11∗)</a><a class="l01-compare-link" href="#l01-triatomic-fraction-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 派生诊断</span><span lang="en">TS · Derived diagnostic</span></span><span class="l01-node-title"><span lang="zh-CN">在同一格心取三氢离子占比</span><span lang="en">Form the H₃⁺ fraction at one cell center</span></span><span class="l01-equation">f_{3,i}^{\rm TS}(t)=\frac{n_{3,i}^{\rm TS}(t)}{\sum_{j=p,2,3} n_{j,i}^{\rm TS}(t)},\qquad \sum_j n_{j,i}^{\rm TS}&gt;0</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">分别取式（4）或（15）的密度分量，再做比值。合并多个体积的诊断应先分别累计各物种的离子数，再相除。即使局部转化守恒电荷，三种离子进出格子的速率不同，局部占比仍可变化。此比值没有独立论文式号。</span><span lang="en">Take the density component of Eq. (4) or (15) and form the ratio. For a window combining multiple volumes, sum the particle numbers of each species before dividing. Conversion conserves charge but the species can move into or out of the cell at different rates. The ratio is a derived diagnostic without a separate equation number.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p0"><span lang="zh-CN">TS · H₃⁺ 占总正离子的比例</span><span lang="en">TS · H₃⁺ fraction</span></a> <a href="#orig-p5"><span lang="zh-CN">从物理库存投影到 PIC 格心</span><span lang="en">Projection onto PIC cell centers</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a><a class="l01-compare-link" href="#l01-triatomic-fraction-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-triatomic-fraction-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div class="l01-special-plot" data-topic="triatomic-fraction" data-base="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/special-plots.js"></script>

.. _l01-triatomic-fraction-molecule:

1. AB conversion · 分子转化
----------------------------------------------

.. container:: ap-lang ap-lang-en

   Molecular parents survive to age a with probability exp(−νa). Their complement has converted to a triatomic ion. Apply the same bookkeeping to slow electron-impact births, which have zero mean birth drift in AB. Adding both densities cancels the conversion terms.

.. container:: ap-lang ap-lang-zh

   二氢离子活到年龄 a 的概率为 exp(−νa)，余下部分转化为三氢离子。首碰的慢离子同样按反应历史计数，在 AB 中平均出生漂移为零。两种分子离子密度相加后，转化项相消。


.. math::

   \frac{n_2}{Q\sigma_2}=D_m^\nu+b_2J_\nu,\qquad \frac{n_3}{Q\sigma_2}=D_m^0-D_m^\nu+b_2(J_0-J_\nu).

.. _l01-triatomic-fraction-ray:

2. TS trajectories · 受力轨道
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   Release a weighted birth at its actual position and time. TS integrates acceleration in the ion-driving field, removes the ion at first wall contact and follows the new molecular species after conversion. Deposit the surviving particle count and momentum with the same cell weights; compression of trajectories changes density without creating particles.

.. container:: ap-lang ap-lang-zh

   按实际位置和时刻释放出生权重。TS 用离子驱动场积分加速度，首次撞壁即移除，转化后继续跟踪子离子。用相同格心权重沉积存活数与动量，轨道聚拢会提高密度而不产生粒子。


.. math::

   \dot Z=V,\quad \dot V=eE_z/m_j,\qquad (n_{j,i},\Gamma_{j,i})=\frac{1}{\Delta z_i}\int\chi_jW_i(Z)(1,V)\,d\mathcal B.

.. _l01-triatomic-fraction-history:

3. Reaction histories · 反应标签
--------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Apply the survival factor to the molecular parent inventory and transfer its complement to H₃⁺. For each new residual birth, use only the transport time left after that birth. Direct recoil protons lose directed speed by drag and may exchange charge; the newly formed H₂⁺ can in turn convert to H₃⁺. The three reaction tags sum to one.

.. container:: ap-lang ap-lang-zh

   给原有母分子离子乘存活因子，其余转入 H₃⁺。每个延迟新生项只传播其出生后剩余的时长。反冲质子受阻减速后可交换电荷，生成的 H₂⁺ 还可转为 H₃⁺。三种终态标签概率之和为一。


.. math::

   p_p=e^{-\int_0^\tau c_x(s)ds},\quad p_2=\int_0^\tau c_x(s)p_p(s)e^{-\nu(\tau-s)}\,ds,\quad p_3=1-p_p-p_2.

.. _l01-triatomic-fraction-mix:

4. TS ion feedback · 离子反馈
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   TS restarts from physical-cell number, momentum and normal second moment, follows directed survivors, and assigns scattered particles to ambipolar transport. After ions respond, update the field from their density and wall loss. Combine molecular near-wall supply and the kinetic moments with one weight per species; normalize to preserve its column inventory. The proton supply weight is zero.

.. container:: ap-lang ap-lang-zh

   TS 从物理网格内的数、动量和法向二阶矩接续，跟踪定向存活群，将散射群纳入双极输运。离子可响应后，用离子密度和入壁流更新场。分子离子的近壁补给和动理学矩按物种加权，归一化保持柱库存；质子的补给权重为零。


.. math::

   \mathbf m_j=(n_j,\Gamma_j),\qquad\mathbf m_j^{\rm TS}=\omega_j\mathbf m_{j,\rm ref}+\alpha_j(1-\omega_j)\mathbf m_{j,\rm kin},\quad\omega_p=0.

.. _l01-triatomic-fraction-sum:

5. Charge inventory · 正电库存
----------------------------------------------------

.. container:: ap-lang ap-lang-en

   Each of the three ions carries one positive elementary charge. Sum their densities at the same location, time and sampling volume. Conversion from H₂⁺ to H₃⁺ removes one parent and adds one child, so conversion alone contributes no net source to this sum.

.. container:: ap-lang ap-lang-zh

   三种正离子均带一个元电荷。应取同一位置、时刻和采样体积的密度求和。H₂⁺ 转为 H₃⁺ 时少一个母离子、多一个子离子，因此转化本身不改变总数。


.. math::

   n_i=n_p+n_2+n_3,\qquad \rho=e(n_i-n_e).

.. _l01-triatomic-fraction-ratio:

6. Composition · 离子占比
------------------------------------------

.. container:: ap-lang ap-lang-en

   Divide the triatomic inventory by the sum of all three ions. In a mixture containing protons this differs from the fraction within molecular ions alone. The ratio is undefined for an empty cell and must lie between zero and one for positive populations.

.. container:: ap-lang ap-lang-zh

   将三氢离子密度除以三种正离子的总密度。有质子时，这与仅在分子离子中求占比不同。空格点无此比值；各密度为正时占比位于零和一之间。


.. math::

   f_3=\frac{n_3}{n_p+n_2+n_3},\qquad 0\le f_3\le1\quad (n_i>0).

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   A pure H₃⁺ population gives one; a nonempty H₂⁺ population with no H₃⁺ gives zero. If densities and charges are given per species, singly charged H₃⁺ counts once, regardless of its mass.

.. container:: ap-lang ap-lang-zh

   纯 H₃⁺ 群占比为一，只有 H₂⁺ 时占比为零。H₃⁺ 虽由三个氢核组成，作为单价离子在电荷占比中只计一次。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · H₃⁺ 占总正离子的比例</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mspace width="0.278em" /><mfrac><mrow><msub><mi>n</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><msub><mi>n</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><msub><mi>n</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mspace width="0.278em" /><mfrac><mrow><msub><mi>n</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><msub><mi>n</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><msub><mi>n</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><p>下标 p、2、3 分别表示 H⁺、H₂⁺、H₃⁺。三者均为单价正离子，占比无量纲；图中以百分数表示。分子转化和三种离子不同的输运都可改变当地占比。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">确定分子离子数</span> 开光时生成多少 H₃⁺</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mn>3</mn></msub><mo>&#x0003D;</mo><msub><mi>S</mi><mn>0</mn></msub><mo stretchy="false">[</mo><msub><mi>D</mi><mn>3</mn></msub><mo>&#x0002B;</mo><msub><mi>b</mi><mn>2</mn></msub><msub><mi>J</mi><mn>3</mn></msub><mo stretchy="false">]</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mn>3</mn></msub><mo>&#x0003D;</mo><msub><mi>S</mi><mn>0</mn></msub><mo stretchy="false">[</mo><msub><mi>D</mi><mn>3</mn></msub><mo>&#x0002B;</mo><msub><mi>b</mi><mn>2</mn></msub><msub><mi>J</mi><mn>3</mn></msub><mo stretchy="false">]</mo></mrow></math></div><p>S₀ 是主光电离通道的体积出生率，b₂ 是快电子首次碰撞生成 H₂⁺ 的概率，D₃ 与 J₃ 分别由直接与间接出生的母离子年龄求得，单位均为秒。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">按反应年龄加权</span> 母离子的转化概率</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mrow><mn>2</mn><mo>&#x02192;</mo><mn>3</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="2em" /><mi>&#x003BD;</mi><mo>&#x0003D;</mo><msub><mi>k</mi><mrow><mn>23</mn></mrow></msub><msub><mi>n</mi><mi>g</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mrow><mn>2</mn><mo>&#x02192;</mo><mn>3</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="2em" /><mi>&#x003BD;</mi><mo>&#x0003D;</mo><msub><mi>k</mi><mrow><mn>23</mn></mrow></msub><msub><mi>n</mi><mi>g</mi></msub></mrow></math></div><p>a 为 H₂⁺ 出生后的时间，k₂₃ 为反应速率系数，n_g 为中性氢分子密度。在反应率恒定的近似下，母离子的存留概率满足 dP₂/da=−νP₂，初值 P₂(0)=1。</p></div><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">累加已转化的粒子</span> 从年龄求有效累积时间</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>F</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>&#x02113;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x02113;</mi></msubsup><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi><mo>&#x0003D;</mo><mi>&#x02113;</mi><mo>&#x02212;</mo><mfrac><mrow><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>&#x02113;</mi></mrow></msup></mrow><mrow><mi>&#x003BD;</mi></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>F</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>&#x02113;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x02113;</mi></msubsup><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi><mo>&#x0003D;</mo><mi>&#x02113;</mi><mo>&#x02212;</mo><mfrac><mrow><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>&#x02113;</mi></mrow></msup></mrow><mrow><mi>&#x003BD;</mi></mrow></mfrac></mrow></math></div><p>对直接光电离产生的 H₂⁺，ℓ 取脉冲持续时间与从出生区边界到达观测点的飞行时间中的较小值。对首碰源，还要对电子完成首碰的年龄分布积分。</p></div></details></details><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">继承关光时的组成</span> 余辉中的 H₃⁺</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mn>3</mn></msub><mo>&#x0003D;</mo><msub><mi>B</mi><mn>3</mn></msub><mo>&#x0002B;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>&#x003C4;</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><msub><mi>B</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi>S</mi><mn>3</mn></msub><mo>&#x0002B;</mo><msub><mi>R</mi><mn>3</mn></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mn>3</mn></msub><mo>&#x0003D;</mo><msub><mi>B</mi><mn>3</mn></msub><mo>&#x0002B;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>&#x003C4;</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><msub><mi>B</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi>S</mi><mn>3</mn></msub><mo>&#x0002B;</mo><msub><mi>R</mi><mn>3</mn></msub></mrow></math></div><p>τ=t−100 ns。B₂、B₃ 由两种分子离子的开光末密度和通量传播而来；S₃ 为关光后由残余首碰出生并转化的分量，R₃ 为直接反冲质子经电荷交换、分子转化后留下的分量。</p></div></details></details><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">确定全部正离子数</span> 总正离子密度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mi>p</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mn>3</mn></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mi>p</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mn>3</mn></msub></mrow></math></div><p>同理，H⁺ 通过电荷交换转为 H₂⁺ 时仍保留一个正电荷。生成、流入和流出可以改变同一格心的总离子密度。</p></div><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">对齐空间取样</span> 从格心库存得到百分数</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mn>3</mn></msub><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mspace width="0.278em" /><mfrac><mrow><msub><mi mathvariant="script">N</mi><mn>3</mn></msub></mrow><mrow><msub><mi mathvariant="script">N</mi><mi>p</mi></msub><mo>&#x0002B;</mo><msub><mi mathvariant="script">N</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi mathvariant="script">N</mi><mn>3</mn></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mn>3</mn></msub><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mspace width="0.278em" /><mfrac><mrow><msub><mi mathvariant="script">N</mi><mn>3</mn></msub></mrow><mrow><msub><mi mathvariant="script">N</mi><mi>p</mi></msub><mo>&#x0002B;</mo><msub><mi mathvariant="script">N</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi mathvariant="script">N</mi><mn>3</mn></msub></mrow></mfrac></mrow></math></div><p>某个横向窗口内，分子和分母同时除以相同体积就得到密度之比。若各子格心的离子总数不同，应按总库存加权，直接平均各子格心的百分数会给出不同结果。</p></div></details><details id="orig-a7" class="l01-branch"><summary><span class="l01-edge">检查分母</span> 真空与零占比</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo>&#x0002C;</mo><mspace width="2em" /><mn>0</mn><mo>&#x02264;</mo><msub><mi>f</mi><mn>3</mn></msub><mo>&#x02264;</mo><mn>100</mn><mi>&#x00025;</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo>&#x0002C;</mo><mspace width="2em" /><mn>0</mn><mo>&#x02264;</mo><msub><mi>f</mi><mn>3</mn></msub><mo>&#x02264;</mo><mn>100</mn><mi>&#x00025;</mi></mrow></math></div><p>点光前各物种密度均为零。图上只比较分母为正的格心。早期 PIC 若记录了正离子但未记录到 H₃⁺，零值仍是有效的取样结果。</p></div></details></details></details><details id="orig-p0" class="l01-branch"><summary>TS · H₃⁺ 占总正离子的比例</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mfrac><mrow><msub><mi>n</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mn>2</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mfrac><mrow><msub><mi>n</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mn>2</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub></mrow></mfrac></mrow></math></div><p>初始真空时分母为零，占比没有定义。三种离子均带单个正电荷，百分比为该处 H₃⁺ 对正离子总数的份额。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">转化时更换物种</span> H₂⁺ 转为 H₃⁺ 时的速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>p</mi><mrow><mn>23</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>r</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003BD;</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>r</mi></mrow></msup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>p</mi><mrow><mn>23</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>r</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003BD;</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>r</mi></mrow></msup></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>V</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mn>0</mn></mrow></msub><mo>&#x0003D;</mo><msub><mi>V</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>r</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mn>2</mn><mo>&#x0002B;</mo><msub><mi>v</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">c</mi></mrow></msub><mi>&#x003BC;</mi></mrow></math></div><p>ν=k₂₃ n_g=2.73×10⁶ s⁻¹。出生年龄为 a 的母离子仍为 H₂⁺ 的概率为 P₂；r 是母离子实际反应的年龄，0&lt;r&lt;a。</p><p>母群与中性分子的质量近似相等。V₂(r)/2 是忽略热中性定向速度后的质心法向速度。μ 是各向同性反冲的法向方向余弦。反应放热 1.73 eV，结合碰撞能与可达内部激发，估计产物平动反冲。转换后轨道使用 H₃⁺ 质量。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">追踪出生轨道</span> 离子从出生点飞到哪里</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="2em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="2em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Z</mi><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003BE;</mi><mo>&#x0002C;</mo><mspace width="2em" /><mi>V</mi><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>v</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mn>0</mn></mrow></msub></mrow></math></div><p>t_b、ξ、v_z,0 分别是出生时刻、位置和法向初速，m_s 取当前离子种类的质量。初生源覆盖 0–40 mm，20 mm 为取样面；离子可以穿过此面。</p><p>反鞘的时变非均匀电场使靠壁和较高处出生的离子得到不同的冲量。该分支需要数值求轨道并对连续出生求积。</p></div></details></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">由电场更新轨道</span> 早期鞘场与随后的反馈</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="1em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mn>0</mn></msub><mi>V</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="1em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mn>0</mn></msub><mi>V</mi></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><munder><mo>&#x02211;</mo><mi>s</mi></munder><msub><mi>n</mi><mi>s</mi></msub><mo>&#x02212;</mo><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></math></div><p>翻转前按剩余正鞘势退去，在离子响应前用冻结离子近似。随后由三种离子的物理格密度与边界入壁通量求出电子响应和电场，将场送回轨道。重复同一段余辉历程至势与离子密度收敛。</p><p>仍记忆初速度的离子沿特征线运动，数值推进保留 γ₀=1 s⁻¹ 的近零阻尼。粒子首先碰到 z=0 便吸收。这里只在一维代表柱内作场反馈。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mspace width="0.167em" /><msub><mo>&#x02202;</mo><mi>t</mi></msub><msub><mi>E</mi><mi>w</mi></msub><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><munder><mo>&#x02211;</mo><mi>s</mi></munder><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div></div><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">匹配近壁补给</span> 负鞘内的分子离子库存更新</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>W</mi><mi>s</mi></msub><msubsup><mi>n</mi><mi>s</mi><mi>w</mi></msubsup><mo>&#x0002B;</mo><msub><mi>&#x003B1;</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msub><mi>W</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><msubsup><mi>n</mi><mi>s</mi><mi>r</mi></msubsup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>W</mi><mi>s</mi></msub><msubsup><mi>n</mi><mi>s</mi><mi>w</mi></msubsup><mo>&#x0002B;</mo><msub><mi>&#x003B1;</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msub><mi>W</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><msubsup><mi>n</mi><mi>s</mi><mi>r</mi></msubsup></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>J</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>W</mi><mi>s</mi></msub><msubsup><mi>J</mi><mi>s</mi><mi>w</mi></msubsup><mo>&#x0002B;</mo><msub><mi>&#x003B1;</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msub><mi>W</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><msubsup><mi>J</mi><mi>s</mi><mi>r</mi></msubsup></mrow></math></div><p>n_s^w、J_s^w 来自独立的有限入壁供给近似。Γ_s^w&gt;0 为该支的入壁供给通量，N_s^w(z) 是壁至 z 的参考面库存。Δφ≥0 表示鞘入口至该位置的有效加速势降，反馈后含电势修正。Θ_b、Θ_i 为以伏特计的体区电子和离子温标。</p><p>W_s 以负鞘翻转后累计的库存更新比例乘场功份额，在固定的局部鞘入口以外设为零。α_s 使同物种匹配前后的全柱库存相等。同一种正权重也用于通量。这是局地闭合选择。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>W</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mo>&#x0222B;</mo><msubsup><mi>&#x00393;</mi><mi>s</mi><mi>w</mi></msubsup><mo>&#x0002F;</mo><msubsup><mi>N</mi><mi>s</mi><mi>w</mi></msubsup><mspace width="0.167em" /><mi>d</mi><mi>t</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mfrac><mrow><mn>2</mn><mi>&#x00394;</mi><mi>&#x003D5;</mi></mrow><mrow><msub><mi>&#x00398;</mi><mi>b</mi></msub><mo>&#x0002B;</mo><msub><mi>&#x00398;</mi><mi>i</mi></msub><mo>&#x0002B;</mo><mn>2</mn><mi>&#x00394;</mi><mi>&#x003D5;</mi></mrow></mfrac></mrow></math></div></div></details><details id="orig-p5" class="l01-branch"><summary><span class="l01-edge">与格心诊断对齐</span> 从物理库存投影到 PIC 格心</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>n</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>n</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>J</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>J</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><p>S_i 是第 i 个格心的线性沉积形函数。边界半格的权重归最近的格心。Δz_i 是对应物理格的厚度。物理格的库存驱动电场，投影后的格心值与 PIC 的格心诊断对照。</p></div></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

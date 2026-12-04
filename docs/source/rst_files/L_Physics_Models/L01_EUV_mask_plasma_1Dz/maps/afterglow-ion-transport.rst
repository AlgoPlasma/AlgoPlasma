Ion spreading and conversion in the afterglow
=============================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 余辉离子的扩散、转化与入壁前输运

   从关光时刻 tL 留下的各物种密度和有号通量出发。随后的时间写作 τ=t−tL。AB 传播开光末态的粒子团；TS 还让幸存轨迹在变化的鞘场中加速。每种离子的密度和通量要用同一来源和权重。

.. container:: ap-lang ap-lang-en

   Start from each species’ density and signed flux at switch-off tL. Write τ=t−tL for the delay. AB propagates the inherited packets; TS also accelerates surviving trajectories in the changing sheath. A species’ density and flux must use the same inventory and weights.

.. container:: ap-lang ap-lang-zh

   :doc:`第 7 讲 <../lesson-07-switch-off-and-reversal>` · :doc:`第 8 讲 <../lesson-08-analytical-afterglow>` · :doc:`第 9 讲 <../lesson-09-coupled-negative-sheath>` · :doc:`公式总览 <../formulas>`

.. container:: ap-lang ap-lang-en

   :doc:`Lesson 7 <../lesson-07-switch-off-and-reversal>` · :doc:`Lesson 8 <../lesson-08-analytical-afterglow>` · :doc:`Lesson 9 <../lesson-09-coupled-negative-sheath>` · :doc:`Formula atlas <../formulas>`

.. include:: _topic-controls.inc

.. raw:: html

   <div class="l01-start-chain">
   <details class="l01-step" open><summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">继承库存和初始流动</span><span lang="en">Inherit the density and directed flux</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\mathbf n_L=(n_p,n_2,n_3)_L,\qquad \mathbf J_L=(\Gamma_p,\Gamma_2,\Gamma_3)_L</span><p><span lang="zh-CN">直接光生源终止。关光前产生的初级电子仍可首次碰撞，留下延迟离子源。开光时离子流的空间梯度也会改变随后局地密度。</span><span lang="en">Direct photon births cease. Primary electrons already in flight can still create ions in their first collision. Spatial convergence of the inherited ion flux also changes the local density.</span></p></div></details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB</span>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">用吸收平面的镜像传播粒子团</span><span lang="en">Spread a packet next to an absorbing plane</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}H(\tau)&amp;=\int_0^\tau D(s)\,ds,\\G_h(r)&amp;=e^{-r^2/(4h)}/\sqrt{4\pi h},\\K_\pm&amp;=G_h(z-\xi)\pm G_h(z+\xi).\end{aligned}</span><p><span lang="zh-CN">h 取传播期间增加的 H，单位 m²；ξ 为初始高度。奇镜像 K₋ 使壁面密度为零，其壁面梯度仍可给出有限入壁通量。偶镜像 K₊ 传播已有定向通量。有限条带中的横向扩散另以采样因子 X 计入。</span><span lang="en">Use the increment of H over the propagation interval for h in m²; ξ is the source height. The odd image enforces zero density at the wall and permits finite gradient flux there. The even image propagates directed flux. Factor X accounts for lateral spreading out of the sampled strip.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">传播分子出生与延迟出生的部分</span><span lang="en">Transport molecular-origin and impact-born ions</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}\mathbf n^b={}&amp;C(\tau)\mathcal A_{H(\tau)}\mathbf n_L^b\\&amp;+\int_0^\tau\!\mathcal A_{\Delta H}\big[C(\tau-s)\mathbf S_{\rm rem}(s)+e^{-\nu_m s}C(\tau)\mathbf d_L\big]ds,\\\boldsymbol\Gamma^b={}&amp;e^{-\nu_m\tau}C(\tau)\mathbf J_L^b-D\partial_z\mathbf n^b.\end{aligned}</span><p><span lang="zh-CN">C 把存活比例 exp(−ντ) 分给 H₂⁺，其余分给 H₃⁺。𝒜 表示 K₋ 卷积乘条带因子，ΔH=H(τ)−H(s)。Srem 是残余首碰源，dL=−∂z JLᵇ 是原有定向通量的汇聚，νm 为动量弛豫率。上标 b 排除了直接光生反冲质子及其后代。</span><span lang="en">C keeps fraction exp(−ντ) as H₂⁺ and converts the rest to H₃⁺. The operator 𝒜 convolves K₋ with the source profile and applies the strip factor, with ΔH=H(τ)−H(s). Srem is the residual impact source, dL=−∂z JLᵇ the initial flux convergence, and νm the momentum relaxation rate. Superscript b excludes direct recoil protons and their descendants.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">跟踪直接反冲质子的电荷标签</span><span lang="en">Track charge exchange of direct recoil protons</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}a_d&amp;=(1-e^{-\gamma\tau})/\gamma,\\p_p&amp;=e^{-\int_0^\tau c_x(s)ds},\\p_2&amp;=\int_0^\tau c_x(s)p_p(s)e^{-\nu(\tau-s)}ds,\quad p_3=1-p_p-p_2.\end{aligned}</span><p><span lang="zh-CN">按出生能量固定拖曳率 γ，位移为 v a_d。电荷交换率 cₓ 在减速后的能量处求值。对每一反冲初态，依次乘上终态概率与位移即可得到 Fⱼ（按事件截面归一的密度）；用其横向位移计算条带因子 Xᵥ。</span><span lang="en">Freeze drag γ at birth energy, giving displacement v a_d. Evaluate the charge-exchange rate cₓ at the slowed energy. Displace the initial recoil distribution and weight by each terminal probability to obtain Fⱼ per unit event cross section. Its transverse displacement also sets strip factor Xᵥ.</span></p></div></details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS</span>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">在变化的场中推进轨迹，补给近壁分子离子</span><span lang="en">Advance trajectories and replenish the near-wall molecular population</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\mathbf m_j=(n_j,\Gamma_j),\qquad\mathbf m_j^{\rm TS}=\omega_j\mathbf m_{j,\rm ref}+\alpha_j(1-\omega_j)\mathbf m_{j,\rm kin}</span><p><span lang="zh-CN">动理部分含定向幸存者与散射后扩展的离子群。参考部分提供有限的向壁流；分子离子的权重 ωⱼ 由近壁库存更新与势降决定，限于三倍局部德拜长度匹配层。αⱼ 保持物种柱积分。质子不使用这一补给。</span><span lang="en">The kinetic contribution combines directed survivors and spreading scattered ions. The reference contribution carries finite inward flow; molecular weight ωⱼ depends on turnover and the potential drop in a matching layer three local Debye lengths thick. αⱼ preserves the species column inventory. Protons have no replenishing branch.</span></p></div></details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文式号</span><span lang="en">Results and manuscript equations</span></strong>
   <div class="l01-end" data-model="AB" id="result-off-p-density">
   <details id="result-off-p-density-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">反冲与慢质子的总密度</span><span lang="en">Recoil and slow proton density</span></span><span class="l01-equation">n_p=n_p^b+\Big\langle X_v\int_0^\infty K_-F_p\,d\xi\Big\rangle_\sigma</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">Fₚ 只保留没有发生电荷交换的反冲质子。按出生能谱、事件截面及反应产额平均，然后加上慢质子密度。</span><span lang="en">Fₚ retains recoil protons that have survived charge exchange. Average over the recoil spectrum with event cross section and yield, then add the impact-born contribution.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a href="../formulas.html#l01-eq-cxtags">(25)</a> <a class="l01-compare-link" href="?quantity=off-p-density#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-off-p-density-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">质子终态密度</span><span lang="en">Surviving proton density</span></span><span class="l01-equation">n_p=n_{p,\mathrm{kin}}\quad(\omega_p=0,\;\alpha_p=1)</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">按终态物种数幸存质子，包括定向和已散射部分。质子没有分子离子匹配层的重加权。</span><span lang="en">Count the directed and scattered populations that end as protons. The molecular matching layer contributes zero weight to this species.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a class="l01-compare-link" href="?quantity=off-p-density#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-off-m-density">
   <details id="result-off-m-density-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">分子密度的两条来源</span><span lang="en">Two sources for each molecular density</span></span><span class="l01-equation">n_j=n_j^b+\Big\langle X_v\int_0^\infty K_-F_j\,d\xi\Big\rangle_\sigma,\qquad j=2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">第二项来自发生电荷交换的直接质子。终态为 H₂⁺ 还是 H₃⁺ 还取决于交换时刻之后有多少时间用于转化。</span><span lang="en">The second term starts as direct protons and enters the molecular family by charge exchange. The available time after exchange decides the split between H₂⁺ and H₃⁺.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-abmol">(24)</a> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a href="../formulas.html#l01-eq-cxtags">(25)</a> <a class="l01-compare-link" href="?quantity=off-m-density#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-off-m-density-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">匹配层内外的分子密度</span><span lang="en">Molecular density through the matching layer</span></span><span class="l01-equation">n_j=\omega_j n_{j,\rm ref}+\alpha_j(1-\omega_j)n_{j,\rm kin},\qquad j=2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">在层外 ωⱼ=0。柱积分归一化给每个物种一个约束，局地库存还随反应和输运变化。</span><span lang="en">Outside the layer ωⱼ vanishes. Column normalization fixes one integral per species; the local population still evolves through transport and reaction.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a href="../formulas.html#l01-eq-turnover">(27)</a> <a class="l01-compare-link" href="?quantity=off-m-density#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" id="result-off-i-density">
   <details id="result-off-i-density-both"><summary><span class="l01-role">AB · TS</span><span class="l01-node-title"><span lang="zh-CN">汇总三种正离子</span><span lang="en">Sum the three positive species</span></span><span class="l01-equation">n_i=n_p+n_2+n_3,\qquad N_i=\int_0^L n_i\,dz</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">第一个量是格心密度，第二个量是每单位面积的柱库存。比较晚期损失时在共同高度范围内按格厚积分。</span><span lang="en">The first quantity is cell density; the second is column inventory per unit area. For a late-time loss comparison integrate with cell widths over the same height range.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a class="l01-compare-link" href="?quantity=off-i-density#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-off-p-velocity">
   <details id="result-off-p-velocity-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">传播后的质子漂移</span><span lang="en">Proton drift after spreading</span></span><span class="l01-equation">\Gamma_p=\Gamma_p^b-D\partial_z(n_p-n_p^b)+\Big\langle v_z e^{-\gamma\tau}X_v\int_0^\infty K_+F_p\,d\xi\Big\rangle_\sigma,\qquad u_p=\Gamma_p/n_p</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">扩散项与衰减的有号定向通量相加，只在正密度处取比。AB 先位移再作吸收扩散，极近壁处密度趋零而通量仍有限，预测漂移可能发散。</span><span lang="en">Add gradient transport and decaying signed flux; divide only at positive density. Displacing recoil packets before absorbing diffusion can yield finite wall flux with vanishing density and a divergent near-wall AB drift.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a href="../formulas.html#l01-eq-images">(22)</a> <a class="l01-compare-link" href="?quantity=off-p-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-off-p-velocity-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">幸存质子群的漂移</span><span lang="en">Drift of surviving protons</span></span><span class="l01-equation">u_p=\Gamma_{p,\rm kin}/n_{p,\rm kin},\qquad n_{p,\rm kin}&gt;0</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">用运动群与散射群合成后的通量和密度计算；负值表示气体中净流向掩模。</span><span lang="en">Use flux and density from the combined kinetic population. A negative value indicates net wallward motion within the gas.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a class="l01-compare-link" href="?quantity=off-p-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-off-m-velocity">
   <details id="result-off-m-velocity-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">分子离子的有号通量与速度</span><span lang="en">Molecular-ion flux and drift</span></span><span class="l01-equation">\Gamma_j=\Gamma_j^b-D\partial_z(n_j-n_j^b)+\Big\langle v_z e^{-\gamma\tau}X_v\int_0^\infty K_+F_j\,d\xi\Big\rangle_\sigma,\quad u_j=\Gamma_j/n_j,\quad j=2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">Fⱼ 选择电荷交换及转化后的终态。基底通量 Γⱼᵇ 含关光时留下的流动。只在同种密度大于零处求平均速度。</span><span lang="en">Fⱼ selects the product of exchange and conversion. The base flux Γⱼᵇ retains the flow at switch-off. Divide only where the density of the same species is positive.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-abmol">(24)</a> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a class="l01-compare-link" href="?quantity=off-m-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-off-m-velocity-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">先匹配通量与密度，再求漂移</span><span lang="en">Match flux and density before dividing</span></span><span class="l01-equation">u_j=\frac{\omega_j\Gamma_{j,\rm ref}+\alpha_j(1-\omega_j)\Gamma_{j,\rm kin}}{\omega_j n_{j,\rm ref}+\alpha_j(1-\omega_j)n_{j,\rm kin}},\quad j=2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">两部分共用 ωⱼ 和 αⱼ。直接对两个平均速度加权会改变粒子数的权重。</span><span lang="en">The same ωⱼ and αⱼ enter both moments. Mixing drifts directly would change the particle-number weighting.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a href="../formulas.html#l01-eq-turnover">(27)</a> <a class="l01-compare-link" href="?quantity=off-m-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-off-p-temperature">
   <details id="result-off-p-temperature-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">冷却后的质子热矩</span><span lang="en">Thermal moment after proton cooling</span></span><span class="l01-equation">T_p=\frac{K_r+n_s T_g^{(V)}}{n_p}-\frac{m_p}{3e}\left|\frac{\mathbf J_r}{n_p}\right|^2,\qquad n_p&gt;0</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">补充诊断。Kᵣ 为反冲质子剩余动能密度乘 2/(3e)，Jᵣ 为对应三维数通量；慢群密度 nₛ 取气体热电压。分组按存活及碰撞减速加权，再扣去总群漂移动能。</span><span lang="en">Supplementary diagnostic. Kᵣ is residual recoil kinetic energy density times 2/(3e) and Jᵣ its vector number flux; the slow fraction nₛ carries the gas thermal voltage. Weight by collisional slowing and survival before subtracting bulk drift energy.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a> <a href="../formulas.html#l01-eq-cxtags">(25)</a> <a class="l01-compare-link" href="?quantity=off-p-temperature#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-off-p-temperature-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">质子在负鞘内的驻留时间</span><span lang="en">Proton residence-time temperature</span></span><span class="l01-equation">T_p=\begin{cases}T_{\rm hit},&amp;\tau&gt;\tau_i,\ z\le z_b,\ u_b&lt;0,\ t_{\rm flight}&lt;\tau,\\T_{\rm out},&amp;\text{otherwise}.\end{cases}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">τᵢ 是质子响应延迟，z_b 是入口高度，u_b 是带符号的入口漂移，t_flight 是到观测点的飞行时间。入壁束按 dF/|v_z| 将通量权重换成数密度权重。存档的补充诊断在鞘内使用按驻留时间加权的入壁束温度，需要入口流向壁且有足够飞行时间；其余取体区中心矩。该三维热矩独立于最终反馈轨迹。</span><span lang="en">Here τᵢ is the proton response delay, z_b the entrance height, u_b the signed entrance drift, and t_flight the transit time to the point. Weight each incident flux element dF by 1/|v_z| to obtain its density contribution. This archived diagnostic uses a residence-weighted incident beam temperature inside the developed sheath when entrance drift is inward and transit fits within the elapsed time. Else it uses the bulk central moment. Its thermal moments are separate from the final feedback trajectories.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a class="l01-compare-link" href="?quantity=off-p-temperature#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. raw:: html

   <section id="comparison" class="l01-topic-comparison" data-default="off-p-density">
   <label><span lang="zh-CN">对比量</span><span lang="en">Compare</span> <select></select></label>
   <template data-quantity="off-p-density" data-en="Proton density after switch-off" data-zh="关光余辉质子密度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="nHp" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="off-m-density" data-en="Molecular-ion densities after switch-off" data-zh="关光余辉分子离子密度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="nH2,nH3" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="off-i-density" data-en="Total positive-ion density after switch-off" data-zh="关光余辉总正离子密度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="ni" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="off-p-velocity" data-en="Afterglow proton velocity and flux" data-zh="关光余辉质子法向速度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="uHp,GHp" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="off-m-velocity" data-en="Afterglow molecular-ion velocities and fluxes" data-zh="关光余辉分子离子法向速度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="uH2,uH3,GH2,GH3" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="off-p-temperature" data-en="Afterglow proton scalar temperature" data-zh="关光余辉质子标量温度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="THp" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   </section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/topic-results.js"></script>

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

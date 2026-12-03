Electron flight and inverse-sheath formation
============================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 电子从自由飞行到反鞘

   在距掩模 z 处，哪些电子已经飞到，哪些已经折返？先用同一套出射条件求壁射增量，再按开光后的时刻选择密度闭合。电势与电场结果注明了推动离子的那一支。

.. container:: ap-lang ap-lang-en

   At height z above the mask, which emitted electrons have arrived and which have turned back? Start from the common emission distribution, select the density closure for the observation time, then identify the potential that accelerates ions.

.. container:: ap-lang ap-lang-zh

   :doc:`第 3 讲 <../lesson-03-electron-free-flight>` · :doc:`第 5 讲 <../lesson-05-electron-return-and-inverse-sheath>` · :doc:`公式总览 <../formulas>`

.. container:: ap-lang ap-lang-en

   :doc:`Lesson 3 <../lesson-03-electron-free-flight>` · :doc:`Lesson 5 <../lesson-05-electron-return-and-inverse-sheath>` · :doc:`Formula atlas <../formulas>`

.. include:: _topic-controls.inc

.. raw:: html

   <div class="l01-start-chain">
   <details class="l01-step" open><summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">归一化壁面出射分布</span><span lang="en">Normalize wall emission</span></span></summary>
   <div class="l01-body"><span class="l01-equation">v_T=\sqrt{eV_s/m_e},\qquad n_w^+=\sqrt{\pi/2}\,\Gamma_0/v_T</span><p><span lang="zh-CN">从初始无带电粒子的半空间开始，掩模向 +z 方向发射热电压为 Vₛ 的半麦氏分布。令其正向速度矩等于发射数通量 Γ₀，得到壁面出射半群密度。</span><span lang="en">Start from an initially empty charged-particle population. The mask emits a half-Maxwellian toward +z with thermal voltage Vₛ. Set its positive velocity moment equal to the emission flux Γ₀ to obtain the outgoing half-density.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role"><span lang="zh-CN">共同推导</span><span lang="en">Shared step</span></span><span class="l01-node-title"><span lang="zh-CN">仅计能够抵达的出射电子</span><span lang="en">Count the reachable emission tail</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\eta=\frac{z}{\sqrt2v_Tt},\qquad n_{\rm ff}=n_w^+\operatorname{erfc}\eta,\quad \Gamma_{\rm ff}=\Gamma_0 e^{-\eta^2}</span><p><span lang="zh-CN">忽略初始电场偏转时，抵达 z 的电子必须有 v_z&gt;z/t。对高斯尾部分别以 1 和 v_z 积分，得到数密度和有号数通量。</span><span lang="en">During field-free transit an emitted electron must have v_z&gt;z/t to reach z. Integrate the Gaussian tail with weights 1 and v_z to obtain density and signed number flux.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role"><span lang="zh-CN">共同推导</span><span lang="en">Shared step</span></span><span class="l01-node-title"><span lang="zh-CN">从飞行时间切到势垒</span><span lang="en">When the field changes reachability</span></span></summary>
   <div class="l01-body"><span class="l01-equation">t_{\rm ff}=\sqrt{\frac{2\epsilon_0 m_ev_T}{e^2\Gamma_0}},\qquad t_c\sqrt{\frac{e^2N_b(t_c)}{m_e\epsilon_0}}=1</span><p><span lang="zh-CN">发射留下的正电荷产生向外场。场冲量达到热动量时自由飞行结束，基准算例 t_ff=0.2004 ns。随后 AB 用 10 mm 处的背景密度 N_b 定集体响应时标 t_c=3.418 ns。两者都从开光计时。</span><span lang="en">Emission leaves a positive surface charge and an outward field. Free flight ends when its impulse becomes comparable to the thermal momentum, at 0.2004 ns in the benchmark. AB uses the background density at 10 mm, N_b, to set the collective-response time t_c=3.418 ns. Both times are measured from turn-on.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role"><span lang="zh-CN">共同推导</span><span lang="en">Shared step</span></span><span class="l01-node-title"><span lang="zh-CN">识别出射与折返速度区间</span><span lang="en">Integrate outgoing and returning velocities</span></span></summary>
   <div class="l01-body"><span class="l01-equation">y=(\phi-\phi_b)/V_s,\quad G_f(y)=e^y[1+(2f-1)\operatorname{erf}\sqrt y]-1</span><p><span lang="zh-CN">准稳轨道守恒法向能量。折返群仅占 |v_z|&lt;v_T√(2y)，其麦氏积分产生 erf√y。以鞘缘向外比例 f 合成两群并减去背景，得到超额密度 N_bG_f。</span><span lang="en">Steady orbits conserve normal energy. The returning interval |v_z|&lt;v_T√(2y) gives erf√y after Maxwellian integration. Combine edge populations with outward fraction f and subtract the background to obtain excess density N_bG_f.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role"><span lang="zh-CN">共同推导</span><span lang="en">Shared step</span></span><span class="l01-node-title"><span lang="zh-CN">用泊松一次积分求势</span><span lang="en">Invert the Poisson first integral</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{gathered}H_f(y)=\int_0^y G_f(s)ds,\quad B_f=\ln[n_w^+/(fN_b)],\\z=\sqrt{\frac{\epsilon_0V_s}{2eN_b}}\int_{y_f(z)}^{B_f}\frac{ds}{\sqrt{H_f(s)}}.\end{gathered}</span><p><span lang="zh-CN">将泊松方程乘以 y 的空间导数，用鞘缘零电场定积分常数。壁面匹配给出 B_f；反演单调积分得到 y_f，到鞘缘后延拓为零。N_b 取 10 mm 处背景。</span><span lang="en">Multiply Poisson’s equation by the spatial slope and use zero edge field to fix the integration constant. The wall value is B_f. Invert the distance integral for y_f and continue it by zero outside. N_b is the background at 10 mm.</span></p></div></details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB</span>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">以离子库存闭合气相背景</span><span lang="en">Use ion inventory for the gas background</span></span></summary>
   <div class="l01-body"><span class="l01-equation">N_0(z,t)=\sum_{j=p,2,3} n_j^{\rm AB}(z,t),\qquad N_b(t)=N_0(10\,{\rm mm},t)</span><p><span lang="zh-CN">p、2、3 表示 H⁺、H₂⁺、H₃⁺。N₀ 随高度变化，N_b 只在一个参考高度取值。壁射电子贡献加到 N₀ 上。</span><span lang="en">The indices p, 2 and 3 denote H⁺, H₂⁺ and H₃⁺. N₀ varies with height, while N_b is evaluated at one reference height. The wall contribution is added to N₀.</span></p></div></details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS</span>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">计算未碰撞气相电子</span><span lang="en">Integrate uncollided gas electrons</span></span></summary>
   <div class="l01-body"><span class="l01-equation">n_{g,0}=\sum_jS_j\left\langle\int_0^{a_*}A_\perp(a,\mathbf v)e^{-\beta_ja}\,da\right\rangle_j</span><p><span lang="zh-CN">光电离通道 j 提供含电子产额的出生率 Sⱼ。按其速度谱平均，在法向可达年龄内乘未碰撞概率和横向光斑与窗口重叠 A⊥。</span><span lang="en">Use electron birth rates Sⱼ including multiplicity. Average over each channel’s velocity spectrum, weighting accessible ages by collision survival and transverse beam–aperture overlap A⊥.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">用整块金属的浮置条件求比例</span><span lang="en">Find the edge fraction from the whole metal</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{gathered}p=\frac{kg}{1+kg},\quad 0=\int_M g(2p-1-\beta_i)dx,\\ f_C=\frac{\int_C gp\,dx}{\int_Cg\,dx}.\end{gathered}</span><p><span lang="zh-CN">用横向高斯照度 g 和归一离子壁通量 βᵢ 在整段金属 M 上求幅值 k，再在中央观察窗 C 上按照度加权，得到其向外比例 f_C。</span><span lang="en">Solve for amplitude k over the entire metal M using Gaussian illumination g and normalized ion wall flux βᵢ. Average p over the central strip C with optical weighting to find its outward fraction f_C.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">以充电时间限制壁势垒</span><span lang="en">Limit the wall barrier by charging time</span></span></summary>
   <div class="l01-body"><span class="l01-equation">B_*=\min\left(B_1,\frac{e\Gamma_0v_T}{\epsilon_0V_s}\sqrt{\frac\pi8}\,t^2\right),\quad N_*=n_w^+e^{-B_*}</span><p><span lang="zh-CN">式 (8) 给正壁势垒设定早期 t² 增长及准稳上限 B₁=ln(n_w⁺/N_b)。调整 N_* 以继续匹配同一壁面出射密度。</span><span lang="en">Eq. (8) grows the positive barrier as t² initially and caps it at B₁=ln(n_w⁺/N_b). Adjust N_* to match the original outgoing wall density.</span></p></div></details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文式号</span><span lang="en">Results and manuscript equations</span></strong>
   <div class="l01-end" data-model="AB" id="result-early-electrons">
   <details id="result-early-electrons-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">相加得到最初的电子密度</span><span lang="en">Add the two populations at turn-on</span></span><span class="l01-equation">n_e^{\rm AB}(z,t)=N_0(z,t)+n_w^+\operatorname{erfc}\!\left(\frac{z}{\sqrt2v_Tt}\right)</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">叠加壁射半群和气相背景，得到式 (5)。以壁面场冲量达到 mₑv_T 界定自由飞行终点 t_ff；t=0 取初始零密度。</span><span lang="en">Sum the emitted tail and background to obtain Eq. (5). End free flight at t_ff when the wall-field impulse reaches mₑv_T. Set the t=0 state directly to zero.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-early">(5∗)</a> <a class="l01-compare-link" href="?quantity=early-electrons#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-early-electrons-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">合成零碰撞密度</span><span lang="en">Combine the collisionless densities</span></span><span class="l01-equation">n_e^{\rm TS}(z,t)=n_{g,0}(z,t)+n_w^+\operatorname{erfc}\!\left(\frac{z}{\sqrt2v_Tt}\right)</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">在自由飞行期将未碰撞气相电子与同一壁射尾部相加。式 (5) 直接给出壁射项；用 n_g,0 替换背景是补充实现中的 TS 初始分支。</span><span lang="en">In the free-flight interval add the uncollided gas density to the same wall tail. Eq. (5) gives the wall term. Using n_g,0 for the background is the supplementary TS early branch.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-early">(5∗)</a> <a class="l01-compare-link" href="?quantity=early-electrons#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" id="result-transition-electrons">
   <details id="result-transition-electrons-both"><summary><span class="l01-role">AB · TS</span><span class="l01-node-title"><span lang="zh-CN">成鞘期间的电子密度</span><span lang="en">Density during sheath formation</span></span><span class="l01-equation">n_e^{\rm AB}=n_e^{\rm TS}=N_0+\min[n_{\rm ff},N_bG_1(y_1)]</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">在 t_ff &lt; t &lt; t_c，抵达观测点的粒子数和准稳反鞘的容量同时限制壁射增量。TS 在这个区间使用 AB 形成期闭合。这是连接式（5）和（7）的过渡近似。</span><span lang="en">For t_ff &lt; t &lt; t_c, the arriving population and the quasi-steady excess both limit the wall contribution. TS uses the AB formation closure during this interval. This approximation connects Eqs. (5) and (7).</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-early">(5∗)</a> <a href="../formulas.html#l01-eq-inv">(6)</a> <a href="../formulas.html#l01-eq-ondensity">(7∗)</a> <a class="l01-compare-link" href="?quantity=transition-electrons#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-inverse-electrons">
   <details id="result-inverse-electrons-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">取单一出射库的电子密度</span><span lang="en">Evaluate the single-reservoir density</span></span><span class="l01-equation">n_e^{\rm AB}=N_0+N_bG_1(y_1),\qquad N_0=n_i^{\rm AB}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">令 f=1，先反演式 (6) 得到 y₁，再将超额密度加到局地气相背景。鞘缘外 y₁=0，式 (7) 连续返回 N₀。</span><span lang="en">Set f=1, invert Eq. (6) for y₁ and add its excess to the local gas background. Beyond the edge y₁=0 and Eq. (7) returns continuously to N₀.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-inv">(6)</a> <a href="../formulas.html#l01-eq-ondensity">(7∗)</a> <a class="l01-compare-link" href="?quantity=inverse-electrons#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-inverse-electrons-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">以中央窗的双库比例求密度</span><span lang="en">Use the central-strip two-reservoir fraction</span></span><span class="l01-equation">n_e^{\rm TS}=N_0+N_bG_{f_C}(y_{f_C})</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">用 f_C 再反演式 (6)，代入式 (7)。要求经过两次热速横穿金属、位移与粒子电流比小于 0.1，且 B_f&gt;0、f_C&gt;1/2。未满足局地条件时沿用 AB；这里 N₀ 取 AB 离子背景。</span><span lang="en">Reinvert Eq. (6) with f_C and substitute into Eq. (7). Require two thermal metal crossings, displacement-to-particle current ratio below 0.1, B_f&gt;0 and f_C&gt;1/2. Use AB where the local criterion fails. N₀ is the AB ion background.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-inv">(6)</a> <a href="../formulas.html#l01-eq-ondensity">(7∗)</a> <a href="../formulas.html#l01-eq-floatwindow">(19)</a> <a class="l01-compare-link" href="?quantity=inverse-electrons#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-on-field">
   <details id="result-on-field-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">求开光基线场与参考势差</span><span lang="en">Obtain the baseline field and potential difference</span></span><span class="l01-equation">\begin{aligned}E_z^{\rm AB}(z)&amp;=\frac{e}{\epsilon_0}\int_z^\infty (n_e^{\rm AB}-n_i^{\rm AB})\,dz&#x27;,\\\phi(z)-\phi(z_r)&amp;=-\int_{z_r}^zE_z^{\rm AB}\,dz&#x27;.\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">对所处阶段的 AB 超额密度积分。成熟时用式 (6) 的 f=1 分支，式 (8) 等价给出 E_z=√(2eN_bVₛH₁/ε₀) 及 Vₛ[y₁(z)−y₁(zᵣ)]。单位分别是 V/m 与 V。</span><span lang="en">Integrate the AB excess at the chosen stage. For the mature f=1 branch, Eqs. (6) and (8) equivalently give E_z=√(2eN_bVₛH₁/ε₀) and Vₛ[y₁(z)−y₁(zᵣ)]. The units are V/m and V.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-early">(5∗)</a> <a href="../formulas.html#l01-eq-inv">(6)</a> <a href="../formulas.html#l01-eq-force">(8∗)</a> <a class="l01-compare-link" href="?quantity=on-field#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-on-field-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">离子轨迹实际使用的场和相对势</span><span lang="en">Driving field and relative potential</span></span><span class="l01-equation">\begin{aligned}E_z^{\rm drive}&amp;=\sqrt{2eN_*V_s H_1(y_{\rm d})/\epsilon_0},\\ \phi(z)-\phi(z_r)&amp;=V_s[y_{\rm d}(z)-y_{\rm d}(z_r)].\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">在 f=1 的反鞘积分中用 B_*、N_* 取代 B₁、N_b 得到 y_d，z_r 为电势参考点。100 ns 时驱动场外缘为 1.445 mm，密度辅助势 f_C=0.58403 的外缘为 2.723 mm。在 2 mm 处电子密度仍能有近壁修正，但离子感受到的驱动场已经为零。</span><span lang="en">Evaluate the f=1 sheath integral with B_* and N_* in place of B₁ and N_b to obtain y_d. The reference is z_r. At 100 ns the driving field ends at 1.445 mm and the auxiliary f_C=0.58403 density profile ends at 2.723 mm. At 2 mm the density can still carry a sheath correction while the ion-driving field is zero.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-inv">(6)</a> <a href="../formulas.html#l01-eq-ondensity">(7∗)</a> <a href="../formulas.html#l01-eq-force">(8∗)</a> <a class="l01-compare-link" href="?quantity=on-field#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. raw:: html

   <section id="comparison" class="l01-topic-comparison" data-default="early-electrons">
   <label><span lang="zh-CN">对比量</span><span lang="en">Compare</span> <select></select></label>
   <template data-quantity="early-electrons" data-en="Free-flight electron density" data-zh="开光初段电子密度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="ne" data-stage="early" data-window="mask" data-time-ns="0.2" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="transition-electrons" data-en="Electron density as the sheath forms" data-zh="开光过渡电子密度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/topic-pic.js"></script>
   <div id="l01-explorer" data-fields="ne" data-stage="transition" data-window="mask" data-time-ns="1" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="inverse-electrons" data-en="Electron density in the mature inverse sheath" data-zh="准稳反鞘电子密度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="ne" data-stage="mature" data-window="mask" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="on-field" data-en="Illuminated potential and normal field" data-zh="开光阶段电势与法向电场">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="phi,Ez" data-stage="on" data-window="mask" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   </section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/topic-results.js"></script>

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

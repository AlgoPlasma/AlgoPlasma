Afterglow electrons and negative-sheath feedback
================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 余辉电子与负鞘的电场反馈

   关光后，壁面先被返回电子放电，随后离子也能响应。电子密度、热电压、净流与掩模势差分别检验能谱、壁面电流和离子输运的不同环节。τ=t−tL 是关光后的时间，L=20 mm 是诊断柱上端。

.. container:: ap-lang ap-lang-en

   Returning electrons first discharge the wall; the ions respond later. Density, thermal voltage, net flow and the near-wall potential drop probe different parts of the spectrum, current balance and ion transport. The delay is τ=t−tL and the diagnostic column ends at L=20 mm.

.. container:: ap-lang ap-lang-zh

   :doc:`第 7 讲 <../lesson-07-switch-off-and-reversal>` · :doc:`第 8 讲 <../lesson-08-analytical-afterglow>` · :doc:`第 9 讲 <../lesson-09-coupled-negative-sheath>` · :doc:`公式总览 <../formulas>`

.. container:: ap-lang ap-lang-en

   :doc:`Lesson 7 <../lesson-07-switch-off-and-reversal>` · :doc:`Lesson 8 <../lesson-08-analytical-afterglow>` · :doc:`Lesson 9 <../lesson-09-coupled-negative-sheath>` · :doc:`Formula atlas <../formulas>`

.. include:: _topic-controls.inc

.. raw:: html

   <div class="l01-start-chain">
   <details class="l01-step" open><summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">继承关光前的粒子和通量</span><span lang="en">Carry the switch-off population and flux into the afterglow</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\tau=t-t_L,\qquad (n_{j,L},\Gamma_{j,L})=(n_j,\Gamma_j)|_{t_L^-}</span><p><span lang="zh-CN">令关光时刻为 tₗ，各模型承接自身在关光前得到的离子密度与定向通量。AB 由离子状态闭合准中性电子密度；TS 还保留气生、壁射电子的能谱和掩模表面电荷，由此求回流与负鞘。</span><span lang="en">At switch-off each model inherits its own pulse-end ion densities and directed fluxes. AB closes electron density with the quasineutral ion background. TS also carries the gas and wall electron spectra and mask charge to calculate electron return and the negative sheath.</span></p></div></details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB</span>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">把离子输运接到准中性电子体区</span><span lang="en">Close the quasineutral bulk with the transported ions</span></span></summary>
   <div class="l01-body"><span class="l01-equation">T_e=T_0(1+\tau/t_h)^{-2},\quad D=H&#x27;(\tau),\qquad n_i=n_p+n_2+n_3</span><p><span lang="zh-CN">以冷却律计算双极扩散钟 H，再传播离子密度及关光时已有的通量。AB 令电子数目跟随正离子，并把这一闭合延拓至首个格心。</span><span lang="en">Use the cooling law in the ambipolar diffusion clock H, then transport the ion densities and inherited flux. AB takes electrons to follow the ion density and continues this closure to the first cell.</span></p></div></details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS</span>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">由壁面放电区分两个物理时刻</span><span lang="en">Separate charge reversal from ion feedback</span></span></summary>
   <div class="l01-body"><span class="l01-equation">0=\sigma_L+e[(G_i^L-G_e^0)\tau_r-\mathcal F_{\rm ret}(\tau_r)],\quad \tau_i=\sqrt{\frac{\epsilon_0m_p}{e^2n_b}}</span><p><span lang="zh-CN">σL 为关光表面电荷；Gᵢᴸ、Gₑ⁰ 为初始入壁粒子通量，ℱret 是关光前发射后返回的电子面数。首个正根 τᵣ=0.745 ns 为表面电荷反转；以匹配处密度 nᵦ 估得质子响应 τᵢ=26.084 ns。两者之间采用冻结离子背景的势。</span><span lang="en">σL is switch-off surface charge; Gᵢᴸ and Gₑ⁰ are incident flux scales and ℱret the returning electron fluence. The first positive root τᵣ=0.745 ns marks reversal. Matching density nᵦ gives proton response delay τᵢ=26.084 ns. The intermediate potential uses a frozen ion background.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">沿能量和允许方向数电子</span><span lang="en">Count energy and occupied directions</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}\psi&amp;=-\phi/A,\quad B=-\phi_w/A,\\ \mu_c&amp;=\min(1,\sqrt{(B-\psi)/x}),\\R_x&amp;=\sqrt{x}\exp[-x-\psi-\ell(x+\psi)],\\ \mathcal N(\psi)&amp;=\int_0^\infty R_x(1+\mu_c)/2\,dx.\end{aligned}</span><p><span lang="zh-CN">相对热库取零势。A 为电压能标，x 为当地动能除以 eA。对于 0≤ψ≤B，势垒截去可以到壁却无法返回的方向，(1+μc)/2 是该能量层的已占方向份额。ℓ 描述气生和壁射能谱因逃逸和碰撞产生的耗减。</span><span lang="en">Set reservoir potential to zero. A is the energy scale in volts and x is local kinetic energy divided by eA. For 0≤ψ≤B the barrier removes return directions whose partners hit the wall; (1+μc)/2 is the occupied angular fraction. Depletion ℓ retains the gas and emitted electron histories including escape and collisions.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">用入壁电流与泊松方程更新场</span><span lang="en">Update the field with wall current and Poisson charge</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}\epsilon_0\dot E_w&amp;=e(G_i-G_e),\\ \partial_zE_z&amp;=e(n_i-n_e)/\epsilon_0,\quad E_z(L)=0.\end{aligned}</span><p><span lang="zh-CN">Gᵢ、Gₑ 均以正数计入壁通量。试探壁面势垒 B，用谱求电子密度和入壁流，解泊松方程并调整 B 满足壁面充电。把所得场反馈给离子轨迹，更新离子密度和壁流，再迭代整段余辉。</span><span lang="en">Gᵢ and Gₑ are positive incident flux magnitudes. For a trial B evaluate spectral electron density and wall loss, solve Poisson’s equation, and adjust B to satisfy wall charging. The new field changes ion trajectories, densities and wall fluxes. Repeat over the afterglow history.</span></p></div></details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文式号</span><span lang="en">Results and manuscript equations</span></strong>
   <div class="l01-end" data-model="AB" id="result-off-ne">
   <details id="result-off-ne-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">余辉体区电子密度</span><span lang="en">Quasineutral afterglow density</span></span><span class="l01-equation">n_e^{\rm AB}(z,t)=n_i^{\rm AB}(z,t)</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">从关光后的离子库存相加得到。关光前的过剩电子层被准中性假设舍去，首格的理论电子密度可因切换闭合而跳变。</span><span lang="en">Sum the propagated ion populations. Switching to quasineutrality removes the illuminated electron excess and can introduce a model jump at the first cell.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-abdarkne">(12∗)</a> <a class="l01-compare-link" href="?quantity=off-ne#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-off-ne-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">分阶段的电子密度</span><span lang="en">Electron density across reversal and feedback</span></span><span class="l01-equation">n_e^{\rm TS}=\begin{cases}n_{\rm sw},&amp;0&lt;\tau\le\tau_i,\\n_{\rm ref}\mathcal N(\psi)/\mathcal N(0),&amp;\tau&gt;\tau_i,\ 0\le\psi\le B,\\n_{\rm ref}e^{\phi/T},&amp;\tau&gt;\tau_i,\ \phi&gt;0.\end{cases}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">早期 nsw 由缺失的去、返轨道及反转后的冻结离子鞘给出；约 0.5 和 1 ns 的近壁采样使用局部轨道计算。反馈时 nref 为 10 mm 处离子格心密度，T 为储库热电压。</span><span lang="en">Early nsw uses the missing outgoing and returning orbits during discharge and the frozen-ion profile after reversal. The near-wall samples near 0.5 and 1 ns use local trajectories. After feedback nref is the ion density at 10 mm and T the reservoir thermal voltage.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-mat">(26∗)</a> <a href="../formulas.html#l01-eq-spectrum">(13∗)</a> <a class="l01-compare-link" href="?quantity=off-ne#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-off-field">
   <details id="result-off-field-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">可用的体区压强估计</span><span lang="en">Bulk pressure estimate and its range</span></span><span class="l01-equation">\Delta\phi_{\rm bulk}=T_e\ln[n_i(z)/n_i(z_r)],\quad E_{z,\rm bulk}=-T_e\partial_z\ln n_i</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">等温电子压强平衡给出正密度、准中性体区内的可选估计。AB 不独立解析负鞘，近壁电势和电场未闭合；PIC 对照图中不应以该估计补一条 AB 负鞘曲线。</span><span lang="en">Isothermal electron pressure balance permits a bulk estimate at positive density. The AB closure does not resolve the negative sheath; the near-wall field and potential are undefined. The bulk estimate cannot supply an AB sheath curve in the comparison.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-abdarkne">(12∗)</a> <a href="../formulas.html#l01-eq-momentstart">(17)</a> <a class="l01-compare-link" href="?quantity=off-field#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-off-field-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">反馈场与同一参考高度的势差</span><span lang="en">Feedback field and reference-height voltage</span></span><span class="l01-equation">\begin{aligned}E_z(z)&amp;=-\frac e{\epsilon_0}\int_z^L(n_i-n_e)\,d\xi,\\\phi(z)-\phi(z_r)&amp;=-\int_{z_r}^{z}E_z(\xi)\,d\xi.\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">第一式由反馈区泊松方程和上端零场导出。早期用规定场积分。与 PIC 作差时保持参考高度相同；20 mm 处 PIC 有接地实体壁，模型允许粒子穿越。</span><span lang="en">Integrate the feedback Poisson equation inward from the zero-field outer edge. Before feedback integrate the prescribed field. Compare voltage differences using the same reference height; PIC has a grounded wall at 20 mm and the theory allows particle transit there.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-feedback">(14∗)</a> <a class="l01-compare-link" href="?quantity=off-field#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-off-e-temperature">
   <details id="result-off-e-temperature-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">均匀冷却的电子热电压</span><span lang="en">Uniform electron cooling</span></span><span class="l01-equation">T_e^{\rm AB}=\frac{3\,\mathrm V}{(1+\tau/t_h)^2},\qquad t_h=679.178\,\mathrm{ns}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">用基准冷却时间直接求值。热电压单位 V，数值等于用 eV 表示的热能；假定体区在每一时刻等温。</span><span lang="en">Evaluate the law with the benchmark cooling time. Thermal voltage is in V and equals the numerical thermal energy in eV; the bulk is spatially isothermal at each time.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-heatclock">(10∗)</a> <a class="l01-compare-link" href="?quantity=off-e-temperature#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-off-e-temperature-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">谱的中心二阶矩</span><span lang="en">Central second moment of the energy spectrum</span></span><span class="l01-equation">T_e^{\rm TS}=\begin{cases}T_{\rm sw},&amp;0&lt;\tau\le\tau_i,\\T\,\mathcal G(\psi)/\mathcal G(0),&amp;\tau&gt;\tau_i,\ 0\le\psi\le B,\\T,&amp;\tau&gt;\tau_i,\ \phi&gt;0.\end{cases}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">初期采用放电和冻结离子阶段的局部热矩。反馈时 𝒢 是速度二阶矩扣除漂移能后的量，A=T/𝒢(0)。T 按碰撞、逃逸及膨胀损失演化。正势口袋用储库温度。</span><span lang="en">During discharge and the frozen-ion interval use the local thermal closure. In feedback 𝒢 is the second moment with drift energy removed, and A=T/𝒢(0). T evolves by collisional, escape and expansion losses. Positive-potential pockets use the reservoir temperature.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-spectrum">(13∗)</a> <a href="../formulas.html#l01-eq-angulart">(28∗)</a> <a href="../formulas.html#l01-eq-energy">(29)</a> <a class="l01-compare-link" href="?quantity=off-e-temperature#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-off-e-velocity">
   <details id="result-off-e-velocity-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">由密度梯度及继承通量求漂移</span><span lang="en">Drift from the density gradient and inherited flux</span></span><span class="l01-equation">u_e^{\rm AB}=\frac{-D\partial_z n_i^{\rm AB}+e^{-\nu_m\tau}\Gamma_{i,L}}{n_i^{\rm AB}},\qquad\Gamma_e^{\rm AB}=n_i^{\rm AB}u_e^{\rm AB}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">Γᵢ,ᴸ 是关光时总的出生反冲通量，νm 是动量弛豫率。保留它的衰减记忆，再除以当地正密度；通量单位 m⁻² s⁻¹，速度单位 m s⁻¹。</span><span lang="en">Γᵢ,ᴸ is the net birth-recoil flux at switch-off and νm the momentum relaxation rate. Retain its memory before dividing by positive local density. Number flux is in m⁻² s⁻¹ and drift in m s⁻¹.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-abdarkne">(12∗)</a> <a class="l01-compare-link" href="?quantity=off-e-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-off-e-velocity-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">由总电流确定有号电子流</span><span lang="en">Recover the signed electron flux from total current</span></span><span class="l01-equation">u_e^{\rm TS}=\begin{cases}u_{\rm sw},&amp;0&lt;\tau\le\tau_i,\\\dfrac{\sum_j\Gamma_j+(\epsilon_0/e)\partial_tE_z}{n_e^{\rm TS}},&amp;\tau&gt;\tau_i.\end{cases}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">初期用短时闭合 uₛw。反馈期取法向总电流为零，电子数通量等于有号离子数通量加位移项。Γₑ=nₑuₑ 是气体中的净流；对壁面负方向速度单独取矩才得到入射通量。</span><span lang="en">Use the switch-off construction usw at early times. In feedback zero normal total current gives the signed electron flux as the ion number flux plus the displacement term. Γₑ=nₑuₑ measures gas drift; wall incidence uses a separate incoming moment.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-feedback">(14∗)</a> <a href="../formulas.html#l01-eq-angulart">(28∗)</a> <a class="l01-compare-link" href="?quantity=off-e-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. raw:: html

   <section id="comparison" class="l01-topic-comparison" data-default="off-ne">
   <label><span lang="zh-CN">对比量</span><span lang="en">Compare</span> <select></select></label>
   <template data-quantity="off-ne" data-en="Electron density after switch-off" data-zh="关光余辉电子密度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="ne" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="off-field" data-en="Afterglow potential and normal field" data-zh="关光余辉电势与法向电场">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="phi,Ez" data-stage="off" data-window="mask" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="off-e-temperature" data-en="Afterglow electron scalar temperature" data-zh="关光余辉电子标量温度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="Te" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="off-e-velocity" data-en="Afterglow electron velocity and net flux" data-zh="关光余辉电子法向速度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="ue,Ge" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   </section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/topic-results.js"></script>

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 15:02 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

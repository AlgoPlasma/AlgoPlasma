Ion transport during illumination
=================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 开光期的离子输运

   在高度 z 数同一批离子，按粒子数加权得到密度，按有号速度加权得到通量。上方是气体，掩模在 z=0；正通量指向气体。下标 p、2、3 分别指 H⁺、H₂⁺、H₃⁺。

.. container:: ap-lang ap-lang-en

   At height z, count the same ions with weight one for density and with signed velocity for flux. The mask is at z=0 and positive flux points into the gas. Subscripts p, 2 and 3 denote H⁺, H₂⁺ and H₃⁺.

.. container:: ap-lang ap-lang-zh

   :doc:`第 2 讲 <../lesson-02-photon-sources>` · :doc:`第 4 讲 <../lesson-04-ion-birth-and-conversion>` · :doc:`第 5 讲 <../lesson-05-electron-return-and-inverse-sheath>` · :doc:`第 6 讲 <../lesson-06-pulse-end-profiles>` · :doc:`公式总览 <../formulas>`

.. container:: ap-lang ap-lang-en

   :doc:`Lesson 2 <../lesson-02-photon-sources>` · :doc:`Lesson 4 <../lesson-04-ion-birth-and-conversion>` · :doc:`Lesson 5 <../lesson-05-electron-return-and-inverse-sheath>` · :doc:`Lesson 6 <../lesson-06-pulse-end-profiles>` · :doc:`Formula atlas <../formulas>`

.. include:: _topic-controls.inc

.. raw:: html

   <div class="l01-start-chain">
   <details class="l01-step" open><summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">从光通量得到出生率</span><span lang="en">Convert photon flux into birth rate</span></span></summary>
   <div class="l01-body"><span class="l01-equation">Q(z)=n_g F_w(e^{\kappa z}+R e^{-\kappa z}),\qquad q_k=Q\sigma_k</span><p><span lang="zh-CN">Q 是中性氢分子密度乘入射和反射光子数通量之和。事件截面 σₖ 乘 Q 得单位体积每秒的事件数。单解离通道每次产生一个质子，双电离每次产生两个。光源上沿 S=40 mm。</span><span lang="en">Q is the neutral density times the sum of incident and reflected photon fluxes. Multiplying by event cross section σₖ gives events per unit volume per second. The single-dissociation channel produces one proton per event, the double-ionization channel two. The source ends at S=40 mm.</span></p></div></details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB</span>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">倒推气相出生点</span><span lang="en">Trace a birth back through the gas</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}z_b&amp;=z-wa,\\ a_*&amp;=\begin{cases}\min(t,z/w),&amp;w&gt;0,\\\min(t,(S-z)/|w|),&amp;w&lt;0,\\t,&amp;w=0.\end{cases}\end{aligned}</span><p><span lang="zh-CN">光学薄，沿短轨迹取当地 Q。保持出生法向速度 w，随年龄 a 向过去追溯，到开光或源区边界为止，得到最长积累时间 a*。靠近吸收掩模时，两个方向通常可追溯的时长不同。</span><span lang="en">Use local Q along short paths in the optically thin gas. Hold normal birth velocity w fixed and trace backward in age a until turn-on or a source boundary. The reachable duration a* generally differs between directions near the absorbing mask.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">对可达年龄和出生速度取矩</span><span lang="en">Weight reachable ages by survival and velocity</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}W_\lambda(a)&amp;=\int_0^a e^{-\lambda s}\,ds,\\ D_k^\lambda&amp;=\langle W_\lambda(a_*)\rangle_k,\\M_k^\lambda&amp;=\langle wW_\lambda(a_*)\rangle_k.\end{aligned}</span><p><span lang="zh-CN">对各通道的反冲速度分布平均。D 的单位为秒，M 的单位为米。λ=0 计全部出生；λ=ν 计仍为 H₂⁺ 的母离子。其余转化成 H₃⁺，AB 假设子离子沿母离子的轨迹运动。</span><span lang="en">Average over the recoil distribution of each birth channel. D is in seconds and M in meters. λ=0 counts all births; λ=ν counts surviving H₂⁺. The rest becomes H₃⁺, continuing on the parent trajectory in AB.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">加入初级电子首次碰撞的延迟</span><span lang="en">Include the primary electron&#x27;s first-collision delay</span></span></summary>
   <div class="l01-body"><span class="l01-equation">J_\lambda=\int_0^t K(z,s)W_\lambda(t-s)\,ds</span><p><span lang="zh-CN">在时刻 t 观察，延迟 s 的首次碰撞给慢离子留下 t−s 的积累时间。K 是从光源可达的初级电子首次碰撞的时间概率密度。bₚ、b₂ 分别为首次碰撞产生质子、分子离子的通道概率；这些慢离子贡献密度，AB 取它们的定向通量为零。</span><span lang="en">At observation time t, a first collision delayed by s leaves t−s for slow ions to accumulate. K is the first-collision time density for primary electrons reachable from the source. Channel probabilities bₚ and b₂ select slow protons and molecular ions. They add density and have zero directed flux in AB.</span></p></div></details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS</span>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">用电场推进并按末态物种沉积</span><span lang="en">Accelerate ions and deposit by final species</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}\dot Z&amp;=V,\quad m_j\dot V=eE_z(Z,t),\\(n_{j,i},\Gamma_{j,i})&amp;=\frac1{\Delta z_i}\int\chi_j W_i(Z)(1,V)\,d\mathcal B.\end{aligned}</span><p><span lang="zh-CN">沿出生位置、时刻和速度对单位面积出生数 dℬ 积分。离子在驱动场中加速，转化时子离子从反应位置以新的速度出发，碰壁者终止。χⱼ 选择存活的末态物种；Wᵢ 是格点权重，Δzᵢ 是格宽。</span><span lang="en">Integrate births per unit area dℬ over position, time and velocity. Propagate in the driving field; a daughter starts at conversion with its product velocity. Stop trajectories at wall impact. χⱼ selects the surviving final species, Wᵢ is the deposition weight, and Δzᵢ is the cell width.</span></p></div></details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文式号</span><span lang="en">Results and manuscript equations</span></strong>
   <div class="l01-end" data-model="AB" id="result-on-p-density">
   <details id="result-on-p-density-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">质子密度</span><span lang="en">Proton density</span></span><span class="l01-equation">n_p=Q(\sigma_pD_p^0+2\sigma_{pp}D_d^0+\sigma_2 b_pJ_0)</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">依次加单质子、双质子和电子碰撞通道。σ₂ 对应非解离分子光电离，其电子可再产生慢质子。</span><span lang="en">Add the single-proton, double-proton and impact births. σ₂ is the molecular photoionization cross section supplying the primary electron for the last term.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-onions">(3∗)</a> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a class="l01-compare-link" href="?quantity=on-p-density#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-on-p-density-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">格心质子密度</span><span lang="en">Proton density in a cell</span></span><span class="l01-equation">n_{p,i}=(\Delta z_i)^{-1}\int\chi_p W_i(Z)\,d\mathcal B</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">只数到达这一格且仍为质子的离子。掩模附近的场能使后方离子追上前方离子，在壁外形成密度峰。</span><span lang="en">Count survivors reaching this cell as protons. A stronger near-wall field can accelerate trailing ions into those ahead, forming a peak away from the wall.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a> <a href="../formulas.html#l01-eq-force">(8∗)</a> <a class="l01-compare-link" href="?quantity=on-p-density#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-on-m-density">
   <details id="result-on-m-density-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">母离子与子离子密度</span><span lang="en">Parent and daughter densities</span></span><span class="l01-equation">\begin{aligned}n_2/(Q\sigma_2)&amp;=D_m^\nu+b_2J_\nu,\\n_3/(Q\sigma_2)&amp;=D_m^0-D_m^\nu+b_2(J_0-J_\nu).\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">两式相加时转化项逐项抵消。每次 H₂⁺ 转化只留一个 H₃⁺，在 AB 同轨迹假设下局地总数不变。</span><span lang="en">Conversion terms cancel in the sum. Each converted parent leaves one H₃⁺; the local molecular total is preserved under the AB shared-path assumption.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-onions">(3∗)</a> <a class="l01-compare-link" href="?quantity=on-m-density#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-on-m-density-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">分别数母离子和子离子</span><span lang="en">Count parent and daughter separately</span></span><span class="l01-equation">n_{j,i}=(\Delta z_i)^{-1}\int\chi_j W_i(Z)\,d\mathcal B,\quad j=2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">先确定转化时刻，再把末态位置沉积到格心。分子质量和反应后速度都会改变子离子可到达的高度。</span><span lang="en">Determine conversion time before depositing the final position. Product mass and reaction velocity affect which heights a daughter can reach.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a> <a class="l01-compare-link" href="?quantity=on-m-density#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" id="result-on-i-density">
   <details id="result-on-i-density-both"><summary><span class="l01-role">AB · TS</span><span class="l01-node-title"><span lang="zh-CN">总正离子密度</span><span lang="en">Total positive-ion density</span></span><span class="l01-equation">n_i=n_p+n_2+n_3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">三种离子均带一个正元电荷。把同一模型、时刻和格心的三个密度相加；正电荷密度为 e nᵢ。</span><span lang="en">All three species carry one elementary charge. Sum their densities for the same model, time and cell; the positive charge density is e nᵢ.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-onions">(3∗)</a> <a href="../formulas.html#l01-eq-raymom">(4∗)</a> <a class="l01-compare-link" href="?quantity=on-i-density#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-on-p-velocity">
   <details id="result-on-p-velocity-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">质子通量与漂移</span><span lang="en">Proton flux and drift</span></span><span class="l01-equation">\Gamma_p=Q(\sigma_pM_p^0+2\sigma_{pp}M_d^0),\qquad u_p=\Gamma_p/n_p</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">慢质子贡献分母但没有定向通量。只在 nₚ&gt;0 取比值，负速度指向掩模。</span><span lang="en">Slow protons contribute to the denominator with zero directed flux. Take the ratio only for nₚ&gt;0; negative velocity points toward the mask.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a> <a class="l01-compare-link" href="?quantity=on-p-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-on-p-velocity-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">加速后的质子平均速度</span><span lang="en">Mean accelerated proton velocity</span></span><span class="l01-equation">u_{p,i}=\frac{\int\chi_pW_i V\,d\mathcal B}{\int\chi_pW_i\,d\mathcal B}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">同一终态质子群的一阶矩与零阶矩相除，格宽约去。该量是气体格心内的有号平均值。</span><span lang="en">Dividing the signed first moment by the count of the same final proton population cancels the cell width. This is a mean in the gas cell.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a> <a class="l01-compare-link" href="?quantity=on-p-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-on-m-velocity">
   <details id="result-on-m-velocity-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">两种分子离子的通量与漂移</span><span lang="en">Molecular-ion fluxes and drifts</span></span><span class="l01-equation">\begin{aligned}\Gamma_2/(Q\sigma_2)&amp;=M_m^\nu,\\\Gamma_3/(Q\sigma_2)&amp;=M_m^0-M_m^\nu,\\u_j&amp;=\Gamma_j/n_j\quad(j=2,3;\ n_j&gt;0).\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">用 M 数带方向的母离子和子离子，分别除以各自含慢源的密度。两个速度一般不同。</span><span lang="en">Use M to count signed parent and daughter fluxes. Each divides by its own density including slow births; their drifts can differ.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a href="../formulas.html#l01-eq-onions">(3∗)</a> <a class="l01-compare-link" href="?quantity=on-m-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-on-m-velocity-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">母离子和子离子的末态漂移</span><span lang="en">Terminal molecular-ion drifts</span></span><span class="l01-equation">u_{j,i}=\frac{\int\chi_jW_i V\,d\mathcal B}{\int\chi_jW_i\,d\mathcal B},\qquad j=2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">在分母大于零的格心，对每种离子分别取比。向外速度与壁外密度峰可同时出现，流速大小和流速随高度的变化作用不同。</span><span lang="en">Take a separate ratio for each species where its count is positive. Outward drift and an off-wall density peak can coexist when adjacent layers converge.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-raymom">(4∗)</a> <a href="../formulas.html#l01-eq-force">(8∗)</a> <a class="l01-compare-link" href="?quantity=on-m-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" id="result-on-p-temperature">
   <details id="result-on-p-temperature-both"><summary><span class="l01-role">AB · TS</span><span class="l01-node-title"><span lang="zh-CN">质子的出生速度矩温度</span><span lang="en">Proton birth-moment temperature</span></span><span class="l01-equation">T_p=\frac{K_r+n_sT_g^{(V)}}{n_r+n_s}-\frac{m_p}{3e}\left|\frac{\mathbf J_r}{n_r+n_s}\right|^2</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">补充诊断。nᵣ、nₛ 为反冲和慢质子密度，Jᵣ 为反冲群三维数通量，Kᵣ 为其动能密度乘 2/(3e)，Tg⁽ⱽ⁾ 为气体热电压。AB 和存档 TS 均采用自由出生矩，扣漂移时也须使用这组矩。</span><span lang="en">Supplementary diagnostic. nᵣ and nₛ are recoil and slow proton densities, Jᵣ is the recoil vector number flux, Kᵣ is recoil kinetic energy density times 2/(3e), and the slow population has the gas thermal voltage. AB and the archived TS diagnostic both subtract drift using these same free-birth moments.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a> <a href="../formulas.html#l01-eq-birthkernel">(2)</a> <a class="l01-compare-link" href="?quantity=on-p-temperature#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. raw:: html

   <section id="comparison" class="l01-topic-comparison" data-default="on-p-density">
   <label><span lang="zh-CN">对比量</span><span lang="en">Compare</span> <select></select></label>
   <template data-quantity="on-p-density" data-en="Proton production and density during illumination" data-zh="开光阶段质子密度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="nHp" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="on-m-density" data-en="Molecular-ion densities during illumination" data-zh="开光阶段分子离子密度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="nH2,nH3" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="on-i-density" data-en="Total positive-ion density during illumination" data-zh="开光阶段总正离子密度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="ni" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="on-p-velocity" data-en="Illuminated proton velocity and flux" data-zh="开光阶段质子法向速度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="uHp,GHp" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="on-m-velocity" data-en="Illuminated molecular-ion velocities and fluxes" data-zh="开光阶段分子离子法向速度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="uH2,uH3,GH2,GH3" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="on-p-temperature" data-en="Illuminated proton scalar temperature" data-zh="开光阶段质子标量温度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="THp" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   </section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/topic-results.js"></script>

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

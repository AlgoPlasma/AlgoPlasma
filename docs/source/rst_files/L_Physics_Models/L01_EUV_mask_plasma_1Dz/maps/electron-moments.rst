Electron drift, thermal motion and lateral return
=================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 电子漂移、热运动与横向回流

   同一格心的电子可以有很小的平均漂移和很大的热速度。漂移需要有号通量，标量温度需要去除漂移后的三维速度方差。开光阶段 TS 为这两种观测量分别闭合数通量和能量矩。

.. container:: ap-lang ap-lang-en

   Electrons in one cell can have a small drift and a large thermal speed. Drift requires a signed flux. Scalar temperature requires the three-dimensional variance about the mean. During illumination TS closes the number flux and energy moments for these observables separately.

.. container:: ap-lang ap-lang-zh

   :doc:`第 3 讲 <../lesson-03-electron-free-flight>` · :doc:`第 5 讲 <../lesson-05-electron-return-and-inverse-sheath>` · :doc:`第 6 讲 <../lesson-06-pulse-end-profiles>` · :doc:`公式总览 <../formulas>`

.. container:: ap-lang ap-lang-en

   :doc:`Lesson 3 <../lesson-03-electron-free-flight>` · :doc:`Lesson 5 <../lesson-05-electron-return-and-inverse-sheath>` · :doc:`Lesson 6 <../lesson-06-pulse-end-profiles>` · :doc:`Formula atlas <../formulas>`

.. include:: _topic-controls.inc

.. raw:: html

   <div class="l01-start-chain">
   <details class="l01-step" open><summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">由粒子矩定义通量和速度</span><span lang="en">Define signed flux and drift from particle moments</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\Gamma_e=\int v_zf_e\,d^3v,\quad n_e=\int f_e\,d^3v,\quad u_e=\Gamma_e/n_e</span><p><span lang="zh-CN">+z 指向气体。速度为有号数通量除以同一点电子密度，仅在 nₑ&gt;0 定义；电子电流密度为 −eΓₑ。</span><span lang="en">The positive direction points into the gas. Divide local signed number flux by local electron density only for nₑ&gt;0. Electron current density equals −eΓₑ.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role"><span lang="zh-CN">共同推导</span><span lang="en">Shared step</span></span><span class="l01-node-title"><span lang="zh-CN">从三维速度方差定义温度</span><span lang="en">Define temperature by the velocity variance</span></span></summary>
   <div class="l01-body"><span class="l01-equation">T_s=\frac{m_s}{3e}\left[\langle|\mathbf v|^2\rangle-|\langle\mathbf v\rangle|^2\right]</span><p><span lang="zh-CN">对同一群粒子取三向二阶矩并减去整体漂移动能。mₛ 为粒子质量，e 为元电荷，所得热电压单位为 V，数值等于以 eV 表示的热能。空格心的平均值无定义。</span><span lang="en">For one population, subtract the squared mean drift from the three-dimensional speed second moment. With species mass mₛ and elementary charge e this gives thermal voltage in V, numerically the thermal energy in eV. Empty cells have undefined averages.</span></p></div></details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB</span>
   <details class="l01-step"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">随气相离子取背景流</span><span lang="en">Use the ion-background flux</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\Gamma_{i,\rm bg}=\Gamma_p^{\rm AB}+\Gamma_2^{\rm AB}+\Gamma_3^{\rm AB}</span><p><span lang="zh-CN">对三类离子求直生净通量并相加。在形成期以弹道密度和准稳增量的大小判定壁射净流；成熟后将壁射净流近似为零。</span><span lang="en">Sum the signed birth-recoil fluxes of all three ions. During formation use the ballistic and stationary density candidates to choose the wall flux. The mature branch takes the net wall contribution to vanish.</span></p></div></details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS</span>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">分别累加出射与入射通量</span><span lang="en">Count both directions of electron flight</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\Gamma_{\rm ff}^{\rm TS}=\Gamma_{g,0}+\Gamma_{\rm ff},\qquad \Gamma_m=\Gamma_g+F_+K_2-F_-K_1</span><p><span lang="zh-CN">初期将未碰撞气相通量与壁射尾部相加。成鞘后，轨道核 K₁、K₂ 计入飞行时间、碰撞和光斑重叠；两个热库幅度由全金属电流和参考高度密度确定。</span><span lang="en">Initially add uncollided gas flux and the emitted tail. After formation the orbit kernels K₁ and K₂ include flight time, collisions and aperture overlap. Whole-metal current and reference density determine the two amplitudes.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">让外区电流在横向闭合</span><span lang="en">Close outer-region current across the metal</span></span></summary>
   <div class="l01-body"><span class="l01-equation">P_h(x)=\frac{h}{\pi(h^2+x^2)},\quad h=(z-z_e)_+,\quad\int_Mg_J(x)\,dx=0</span><p><span lang="zh-CN">两次热速横穿金属后，将鞘缘的电子超额数通量 g_J 向外延拓。全金属净超额为零，中央窗 C 的平均仍可非零。h=0 取边界极限。</span><span lang="en">After two thermal metal crossings, continue the edge excess flux g_J outward. Its whole-metal integral vanishes while its central-strip average can remain finite. Take the boundary limit at h=0.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">合并气相与壁射分布的矩</span><span lang="en">Combine the gas and wall moments</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\begin{aligned}f&amp;=f_g+f_w,\quad (N,\mathbf J)=\int (1,\mathbf v)f\,d^3v,\\Q_v&amp;=\frac{m_e}{e}\int v^2f\,d^3v.\end{aligned}</span><p><span lang="zh-CN">按气相电子碰撞历史以及出射、折返的壁射轨道求积。先相加零、一、二阶原始矩，再用同一分布的 N 和 J 扣除漂移。</span><span lang="en">Integrate gas collision histories and outgoing and returning wall electrons. Add raw zeroth, first and second moments before removing drift with the same population’s N and J.</span></p></div></details>
   <details class="l01-step"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">将鞘层建立时的热量差带入</span><span lang="en">Carry the thermal residual across sheath formation</span></span></summary>
   <div class="l01-body"><span class="l01-equation">K_{T0}=N(t_c)[T_e(t_c)-T_{\rm mom}(t_c)],\quad K_T=e^{-\nu_\epsilon(t-t_c)}\mathcal A_{\sigma^2/2}K_{T0}</span><p><span lang="zh-CN">在集体响应时刻 t_c，以此前温度减新矩温度定义热压差。用有限窗口扩散算子和碰撞能量损失率 ν_ε 将其传播到当前时刻。</span><span lang="en">At t_c, subtract the new moment temperature from the preceding value and multiply by density. Propagate this pressure residual with the aperture-aware spreading operator and collisional energy-loss rate ν_ε.</span></p></div></details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文式号</span><span lang="en">Results and manuscript equations</span></strong>
   <div class="l01-end" data-model="AB" id="result-on-e-velocity">
   <details id="result-on-e-velocity-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">分阶段求电子漂移</span><span lang="en">Evaluate the stage-dependent electron drift</span></span><span class="l01-equation">\begin{gathered}u_e^{\rm AB}=(\Gamma_{i,\rm bg}+\Gamma_w)/n_e^{\rm AB},\\\Gamma_w=\begin{cases}\Gamma_{\rm ff}&amp;t\le t_{\rm ff},\\ \Gamma_{\rm ff}\mathbf1_{n_{\rm ff}&lt;N_bG_1}&amp;t_{\rm ff}&lt;t&lt;t_c,\\0&amp;t\ge t_c.\end{cases}\end{gathered}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">取对应阶段的电子密度作分母。式 (5) 给出早期通量，式 (7) 及邻文给出成熟段密度与背景流；中间的指示函数是形成期的补充闭合。</span><span lang="en">Divide by the density for the same stage. Eq. (5) gives the early flux and Eq. (7) with its accompanying text supplies the mature density and background flux. The middle switch is the supplementary formation closure.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-early">(5∗)</a> <a href="../formulas.html#l01-eq-ondensity">(7∗)</a> <a class="l01-compare-link" href="?quantity=on-e-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-on-e-velocity-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">得到成熟段通量与漂移</span><span lang="en">Obtain the mature flux and drift</span></span><span class="l01-equation">\begin{aligned}\Gamma_e^{\rm TS}&amp;=\Gamma_{i,\rm bg}+\langle P_h*g_J\rangle_C+\delta\Gamma_q,\\u_e^{\rm TS}&amp;=\Gamma_e^{\rm TS}/n_e^{\rm TS}.\end{aligned}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">卷积沿金属宽度进行。式 (20) 的 δΓ_q 将切换前的通量差连续带入并按方向松弛率衰减；成熟段用独立密度闭合作分母。自由飞行用上一步给出的早期通量；过渡期归档速度沿用 AB，成鞘后先用 Γ_m。</span><span lang="en">Convolve along the metal width. In Eq. (20) δΓ_q carries the flux mismatch across the switch and relaxes at the directional relaxation rate. Divide the mature flux by the independently closed density. Use the free-flight flux initially, the archived AB velocity during transition, and Γ_m after formation until lateral closure activates.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-ondensity">(7∗)</a> <a href="../formulas.html#l01-eq-return">(20∗)</a> <a class="l01-compare-link" href="?quantity=on-e-velocity#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="AB" id="result-on-e-temperature">
   <details id="result-on-e-temperature-ab"><summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">处处指定发射温度</span><span lang="en">Prescribe the emission temperature throughout</span></span><span class="l01-equation">T_e^{\rm AB}(z,t)=V_s=3\,\mathrm V</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">式 (9) 在有电子的开光阶段直接指定 Vₛ。这里的均匀值来自假设，不是通过局地自由飞行分布的三个速度方差计算出的结果。</span><span lang="en">Eq. (9) prescribes Vₛ throughout the populated illuminated column. This uniform value is an assumption; evaluating three local free-flight variances is a different operation.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-temp">(9∗)</a> <a class="l01-compare-link" href="?quantity=on-e-temperature#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   <div class="l01-end" data-model="TS">
   <details id="result-on-e-temperature-ts"><summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">得到局地标量温度</span><span lang="en">Recover the local scalar temperature</span></span><span class="l01-equation">T_e^{\rm TS}=\frac{Q_v}{3N}-\frac{m_e}{3e}\left|\frac{\mathbf J}{N}\right|^2+\frac{K_T}{N}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">先将三向动能矩中心化，鞘建立后再加上同密度归一的残差。式 (9) 中的 N 专属此能量分支，不可用独立密度闭合的 nₑ 替换。</span><span lang="en">Center the three-dimensional energy moment and add the normalized residual after sheath formation. The denominator N in Eq. (9) belongs to these energy populations; the separately closed density nₑ is not interchangeable.</span></p></div></details>
   <div class="l01-paper"><span lang="zh-CN">论文</span><span lang="en">Paper</span> <a href="../formulas.html#l01-eq-temp">(9∗)</a> <a href="../formulas.html#l01-eq-heatmemory">(21)</a> <a class="l01-compare-link" href="?quantity=on-e-temperature#comparison"><span lang="zh-CN">查看此量的 PIC 对比</span><span lang="en">Compare this result with PIC</span></a></div></div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. raw:: html

   <section id="comparison" class="l01-topic-comparison" data-default="on-e-velocity">
   <label><span lang="zh-CN">对比量</span><span lang="en">Compare</span> <select></select></label>
   <template data-quantity="on-e-velocity" data-en="Illuminated electron velocity and net flux" data-zh="开光阶段电子法向速度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="ue,Ge" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   <template data-quantity="on-e-temperature" data-en="Illuminated electron scalar temperature" data-zh="开光阶段电子标量温度">
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="Te" data-stage="on" data-window="full" data-time-ns="100" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>
   </template>
   </section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/topic-results.js"></script>

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

Afterglow potential and normal field · 关光余辉电势与法向电场
====================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How can switch-off reverse the field while ions have scarcely moved?**

.. container:: ap-lang ap-lang-zh

   **离子尚未来得及移动，关光为何已可导致鞘场反向？**

.. container:: ap-lang ap-lang-en

   In TS the response delay τ_i is based on the local proton plasma time. A is a spectral energy scale in volts, x is kinetic energy in units of eA, ψ=−φ/A is a reservoir-relative barrier coordinate and B its wall value. A one-dimensional normal-current closure supplies the feedback field. G_i and G_e are positive one-way number fluxes into the wall. σ_L is surface charge per area at switch-off, E_w is the outward normal electric field at the wall, and φ(z_r) is the potential at a specified reference height.

.. container:: ap-lang ap-lang-zh

   TS 以局地质子等离子体时标给出响应延时 τ_i。A 是单位为 V 的能量尺度，x 为以 eA 为单位的动能，ψ=−φ/A 为相对热库的势垒坐标，B 为壁面势垒。反馈场采用一维法向电流闭合。 G_i、G_e 为朝向金属取正的单向数通量。σ_L 为关光时表面电荷面密度，E_w 为壁端向外为正的法向电场，φ(z_r) 为选定参考高度的电势。

**Manuscript equations · 论文式号**　:ref:`Eq. (12∗) <l01-eq-abdarkne>`, :ref:`Eq. (26∗) <l01-eq-mat>`, :ref:`Eq. (13∗) <l01-eq-spectrum>`, :ref:`Eq. (14∗) <l01-eq-feedback>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-off-field-abquasi">AB quasineutrality · 准中性</a></li><li><a href="#l01-off-field-reverse">Charge reversal · 电荷翻转</a></li><li><a href="#l01-off-field-spectral">TS energy spectrum · 逃逸能谱</a></li><li><a href="#l01-off-field-feedback">TS local charging · 局部充电</a></li></ol></nav>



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
   <summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">选定电场方向与电势零点</span><span lang="en">Choose the field sign and potential reference</span></span></summary>
   <div class="l01-body"><span class="l01-equation">E_z=-\partial_z\phi,\qquad \Delta\phi(z;z_r)=\phi(z)-\phi(z_r)</span><p><span lang="zh-CN">z 从金属向气体增加。相同高度、相同参考点才能比较势差；基准 PIC 剖面的参考格心约在 9.8416 mm，谱的密度归一位置为 10 mm。</span><span lang="en">Positive z points from the mask into the gas. Compare potential differences at a common reference cell, about 9.8416 mm for the benchmark. The spectral density normalization uses 10 mm.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-feedback">(14∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a5"><span lang="zh-CN">两个格心的势差</span><span lang="en">Potential between two cell centers</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">以等温电子压强平衡电场力</span><span lang="en">Balance electric force with isothermal electron pressure</span></span></summary>
   <div class="l01-body"><span class="l01-equation">0\simeq-e n_eE_z-\partial_zp_e,\qquad p_e=e n_e T_e(\tau)</span><p><span lang="zh-CN">电子快速响应、压强各向同性且每一时刻空间等温时，忽略惯性与碰撞动量项。这里 Tₑ 用伏特表示，因此压强中乘元电荷 e。</span><span lang="en">Assume rapid electron momentum response, isotropic pressure and a spatially uniform temperature at each instant. Neglect inertia and collisional momentum terms; multiply the thermal voltage by e to form pressure.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">电子法向动量</span><span lang="en">Normal electron momentum</span></a> <a href="#orig-a2"><span lang="zh-CN">鞘内与关光最初阶段</span><span lang="en">Inside the sheath and just after switch-off</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">以 AB 的离子和冷却律替换电子量</span><span lang="en">Insert the AB density and thermal voltage</span></span></summary>
   <div class="l01-body"><span class="l01-equation">n_e\simeq n_i^{\rm AB},\quad T_e=\frac{T_0}{(1+\tau/t_h)^2},\quad \partial_z\phi=T_e\partial_z\ln n_i^{\rm AB}</span><p><span lang="zh-CN">从上一式消去压强，取 AB 三个单价离子的密度和。Tₑ 与 z 无关，可在空间积分时提出。适用条件包括体区密度为正，电子有足够时间达到压强平衡。</span><span lang="en">Eliminate pressure and insert the sum of the three singly charged ion densities. Since Tₑ is uniform across z it factors out of a spatial integral. The bulk density must be positive and electron momentum must have equilibrated.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-heatclock">(10∗)</a> <a href="../formulas.html#l01-eq-abdarkne">(12∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a3"><span lang="zh-CN">关光后的电子与三种正离子</span><span lang="en">Afterglow electrons and positive ions</span></a> <a href="#orig-a4"><span lang="zh-CN">AB 的余辉冷却</span><span lang="en">AB afterglow cooling</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">承接关光壁电荷并找到翻转时间</span><span lang="en">Inherit wall charge and locate reversal</span></span></summary>
   <div class="l01-body"><span class="l01-equation">0=\sigma_L+e[(G_i^L-G_e^0)\tau_r-\mathcal F_{\rm ret}(\tau_r)],\quad \tau_i=\sqrt{\frac{\epsilon_0m_p}{e^2n_b}}</span><p><span lang="zh-CN">σL 是关光末的正面电荷。入壁离子增加面电荷，无势垒热库电子流和先前发射电子的返回通量使它下降。取电荷首个零点定义 τr。随后在质子响应时间 τi 前冻结离子背景。基准值分别为关光后 0.745 ns 和 26.084 ns；此匹配式见论文关光小节正文。</span><span lang="en">Balance the positive switch-off charge with ion hits, unimpeded reservoir-electron hits and the cumulative return of previously emitted electrons. Its first zero gives τr. Freeze the ion background until the proton response delay τi. The benchmark values are 0.745 and 26.084 ns after extinction; the matching condition is unnumbered in the switch-off section.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">正反鞘消退与负鞘形成</span><span lang="en">Inverse-sheath decay and negative sheath</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">按充电阶段给早期离子驱动场</span><span lang="en">Build the early ion-driving field by charging stage</span></span></summary>
   <div class="l01-body"><span class="l01-equation">E_z^+(z,\tau)=(1-\tau/\tau_r)E_z(z,0^+),\quad \phi-\phi_b=-V_s\psi_{\rm fr}\quad(\tau_r&lt;\tau\le\tau_i)</span><p><span lang="zh-CN">翻转前线性退去照光末的驱动场。翻转后，冻结离子背景与式（26）的截断电子给泊松源；由累计充电定壁势垒，再沿高度积分求无量纲势降 ψfr，Vs 是冻结阶段热电压。这是短时匹配，首纳秒电子另有局部轨道计算。</span><span lang="en">Before reversal, linearly withdraw the switch-off driving field. Then use frozen ions and the truncated electrons of Eq. (26) as the Poisson source. Charging sets the wall barrier and integration yields the dimensionless drop ψfr in units of the frozen thermal voltage Vs. Early near-wall electrons also have a local trajectory calculation.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-mat">(26∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">正反鞘消退与负鞘形成</span><span lang="en">Inverse-sheath decay and negative sheath</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">联立泊松方程与壁面充电</span><span lang="en">Couple the gas field to the charging wall</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\partial_z E_z=\frac e{\epsilon_0}(n_i-n_e),\quad E_z(L)=0,\quad \phi_w=-AB,\quad \epsilon_0\partial_t E_w=e(G_i-G_e)</span><p><span lang="zh-CN">令 L=20 mm，远端给零场；粒子仍可穿过这个高度。向壁为正的一向通量 Gᵢ、Gₑ 改变浮置壁面电荷。试探壁势垒 B，求得电子谱与泊松场，再用新场推进离子轨道，直到整段场与离子历史自洽。</span><span lang="en">Use zero outer field at L=20 mm while particles can cross that height. Positive one-way hit fluxes Gᵢ and Gₑ charge the floating surface. Vary B, solve Poisson with the spectrum, update ion trajectories in the new field and iterate the field and ion histories.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-spectrum">(13∗)</a> <a href="../formulas.html#l01-eq-feedback">(14∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p2"><span lang="zh-CN">物理格上的泊松方程</span><span lang="en">Poisson equation on the physical grid</span></a> <a href="#orig-p3"><span lang="zh-CN">局部浮置面充电</span><span lang="en">Local floating-surface charging</span></a> <a href="#orig-p4"><span lang="zh-CN">迭代整段余辉历程</span><span lang="en">Iterating the afterglow waveform</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 准中性体区估计</span><span lang="en">AB · Quasineutral bulk estimate</span></span><span class="l01-node-title"><span lang="zh-CN">由体区密度求相对势和场</span><span lang="en">Recover the bulk potential difference and field</span></span><span class="l01-equation">\Delta\phi_{\rm bulk}^{\rm AB}=T_e\ln\frac{n_i^{\rm AB}(z)}{n_i^{\rm AB}(z_r)},\quad E_{z,\rm bulk}^{\rm AB}=-T_e\partial_z\ln n_i^{\rm AB}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">从参考点 zᵣ 积分到 z 得到附加的体区估算。论文式（12）给准中性密度，未给独立的负鞘壁势。吸收边界处密度趋零，对数表达式不提供有限金属电位。</span><span lang="en">Integrate from the reference zᵣ to z. This is an auxiliary bulk estimate based on Eq. (12) and the added isothermal momentum closure. AB supplies no resolved negative-sheath wall potential. The logarithm has no finite metal value when the absorbing-wall density vanishes.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a2"><span lang="zh-CN">鞘内与关光最初阶段</span><span lang="en">Inside the sheath and just after switch-off</span></a> <a href="#orig-a5"><span lang="zh-CN">两个格心的势差</span><span lang="en">Potential between two cell centers</span></a> <a href="#orig-a6"><span lang="zh-CN">相邻格心平均电场</span><span lang="en">Mean field between adjacent centers</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-heatclock">(10∗)</a> <a href="../formulas.html#l01-eq-abdarkne">(12∗)</a> <a href="../formulas.html#l01-eq-momentstart">(17)</a><a class="l01-compare-link" href="#l01-off-field-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 最终表达式</span><span lang="en">TS · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">从收敛电荷求法向场与参考势差</span><span lang="en">Integrate the converged charge to field and relative potential</span></span><span class="l01-equation">E_z(z)=-\frac e{\epsilon_0}\int_z^L(n_i^{\rm TS}-n_e^{\rm TS})\,d\xi,\quad \Delta\phi^{\rm TS}(z;z_r)=-\int_{z_r}^z E_z(\xi)\,d\xi</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">第一式将论文式（14）的高斯定律与 E(L)=0 从远端积分到 z，适用于 τ&gt;τᵢ。第二式对每个时刻均成立，早期代入上一阶段的规定场。电子与离子密度依赖电势，故反馈场需联立求解。</span><span lang="en">Integrate Gauss’s law in Eq. (14) inward from the boundary E(L)=0 after ion feedback begins. The second identity holds at every time using the prescribed field in the early stages. Both densities depend on potential, so the feedback field is implicit.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p2"><span lang="zh-CN">物理格上的泊松方程</span><span lang="en">Poisson equation on the physical grid</span></a> <a href="#orig-p4"><span lang="zh-CN">迭代整段余辉历程</span><span lang="en">Iterating the afterglow waveform</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-feedback">(14∗)</a><a class="l01-compare-link" href="#l01-off-field-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-off-field-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="phi,Ez" data-stage="off" data-window="mask" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. _l01-off-field-abquasi:

1. AB quasineutrality · 准中性
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   In the AB afterglow the electron population neutralizes the three ion species locally. Close its number flux with the decaying switch-off ion flux and the ambipolar density-gradient term. Inverting bulk electron force balance can give a relative isothermal potential where density is positive; this closure does not resolve the near-wall negative sheath.

.. container:: ap-lang ap-lang-zh

   AB 余辉假定电子在局地抵消三种离子的正电荷。通量由关光离子通量的衰减项和双极密度梯度项闭合。在密度为正的体区，等温电子力平衡可给出相对电势；此闭合不能分辨近壁负鞘。


.. math::

   n_e=n_i,\quad u_e=\frac{e^{-\nu_m\tau}\Gamma_{i,L}-H^\prime\partial_zn_i}{n_i},\qquad \phi(z)-\phi(z_r)\simeq T_e\ln[n_i(z)/n_i(z_r)].


.. container:: ap-lang ap-lang-en

   For this optional bulk diagnostic, the normal momentum balance is :math:`0=-e n_e E_z-\partial_z p_e`. Writing :math:`p_e=e n_e T_e` with spatially uniform :math:`T_e` in eV and integrating :math:`E_z=-\partial_z\phi` gives the logarithm above. Apply it only well outside the Debye layer and after an electron response time. Here :math:`\lambda_D=\sqrt{\epsilon_0 T_e/(e n_e)}` and :math:`\omega_{pe}=\sqrt{e^2n_e/(\epsilon_0 m_e)}`. Both :math:`z/\lambda_D` and :math:`\omega_{pe}\tau` must be large. The scale separation has no universal numerical cutoff.

.. container:: ap-lang ap-lang-zh

   单独作体区诊断时，电子的法向动量平衡为 :math:`0=-e n_e E_z-\partial_z p_e`。温度 :math:`T_e` 以 eV 为单位且在空间均匀，于是 :math:`p_e=e n_e T_e`。代入 :math:`E_z=-\partial_z\phi` 并对高度积分，就得到上式的对数项。应用时，测点必须远离德拜层，且电子已有时间响应。定义 :math:`\lambda_D=\sqrt{\epsilon_0 T_e/(e n_e)}`、:math:`\omega_{pe}=\sqrt{e^2n_e/(\epsilon_0 m_e)}`，则 :math:`z/\lambda_D`、:math:`\omega_{pe}\tau` 两项都要远大于一。尺度分离没有通用的数值阈值。

.. container:: ap-lang ap-lang-en

   In this example the reader sets both minimum ratios to 5. The function returns the ratios at each sample and gives a relative potential only where both that sample and the reference satisfy them. The field belongs to the interval between adjacent accepted samples. The AB paper-comparison field after switch-off stays undefined.

.. container:: ap-lang ap-lang-zh

   下例把两个比值的筛选下限均设为 5。函数返回各采样点的两个比值；只有测点和参考点均通过筛选才给出相对电势，电场对应于两个相邻合格采样点之间的区间。论文对比图里的 AB 关光后电场留空。

.. code-block:: python

   from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab import bulk_pressure_diagnostic
   bulk = bulk_pressure_diagnostic(None, [0.002, 0.006, 0.010], [500e-9],
                                   minimum_scale_ratio=5.0)
   potential, field = bulk['phi_bulk_v'], bulk['Ez_interval_v_m']

.. _l01-off-field-reverse:

2. Charge reversal · 电荷翻转
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   The returning emitted electrons continue to remove positive surface charge after switch-off. Integrate the one-way particle currents and emitted-electron return fluence to the first zero of surface charge. Until the proton response time the potential changes while ions are treated as frozen for the electron closure. The published short-delay inner solution also uses local electron trajectories.

.. container:: ap-lang ap-lang-zh

   关光后的折返电子仍会消耗表面正电荷。积分单向粒子流和发射电子的累计返回量，以表面电荷的首个零点定义翻转。直至质子响应时刻，电子闭合可冻结离子估计势；论文短延时近壁结果还使用局部电子轨道。


.. math::

   0=\sigma_L+e[(G_i^L-G_e^0)\tau_r-\mathcal F_{\rm ret}(\tau_r)],\qquad \tau_i=\sqrt{\epsilon_0m_p/(e^2 n_b)}.

.. container:: ap-lang ap-lang-en

   While the ion density is frozen, write ψ and B as the local and wall drops in thermal units. The energy barrier leaves one incoming branch and a partially returning branch; integrating the Maxwellian over that allowed normal-velocity interval produces the error function. Normalize to the reservoir at ψ=0.

.. container:: ap-lang ap-lang-zh

   离子冻结时，用热电压将局地势降与壁势垒归一化为 ψ、B。势垒留下一个入射支与部分折返支；对允许的法向速度范围积分麦氏分布，得到误差函数。再以 ψ=0 的热库密度归一化。

.. math::

   n_e/N_{\rm bg}=e^{-\psi}\frac{1+\operatorname{erf}\sqrt{B-\psi}}{1+\operatorname{erf}\sqrt B},\qquad 0\leq\psi\leq B.

.. _l01-off-field-spectral:

3. TS energy spectrum · 逃逸能谱
--------------------------------------------------------

.. container:: ap-lang ap-lang-en

   After the ions respond, TS excludes velocity directions lost over the wall barrier. An integral over the occupied direction cosines gives (1+μc)/2. Weight the energy spectrum by this factor, integrate and normalize at the reference reservoir. A separate trapped-electron continuation handles positive potential pockets.

.. container:: ap-lang ap-lang-zh

   离子开始响应后，TS 排除能越过壁势垒而损失的速度方向。占据方向余弦的积分给出 (1+μc)/2。用其加权能谱、积分，再以内区参考热库归一化。局部正电势区域另用俘获电子延拓。


.. math::

   \mu_c=\min(1,\sqrt{(B-\psi)/x}),\quad R_x=\sqrt{x}e^{-x-\psi-\ell(x+\psi)},\quad \mathcal N=\int R_x(1+\mu_c)dx/2,\quad n_e=n_{\rm ref}\mathcal N(\psi)/\mathcal N(0).

.. _l01-off-field-feedback:

4. TS local charging · 局部充电
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   For each trial barrier, use local electron and ion densities in Poisson’s equation, with zero outer normal field, and adjust the barrier to satisfy surface charging. Track the time derivative of the field on the same plane. A local zero-total-current approximation yields the electron flux including the displacement term.

.. container:: ap-lang ap-lang-zh

   对每个试探壁势垒，将局地电子、离子密度代入泊松方程，取外侧法向零场，再调节势垒以满足表面充电。取同一位置的场时间导数，在法向总电流为零的近似下得到含位移项的电子通量。


.. math::

   \partial_zE_z=e(n_i-n_e)/\epsilon_0,\quad \epsilon_0\partial_tE_w=e(G_i-G_e),\quad n_eu_e=\sum_j\Gamma_j+(\epsilon_0/e)\partial_tE_z.

.. container:: ap-lang ap-lang-en

   Both delays start at switch-off. The surface charge crosses zero at τᵣ = 0.745 ns; ions begin feeding back on the field at τᵢ = 26.084 ns in the paper case. The physical-cell Poisson residual and wall-current residual test the coupled stage on its own grid. :doc:`Benchmark diagnostics <../diagnostics>`.

.. container:: ap-lang ap-lang-zh

   两个延时都以关光为零点。基准算例在 τᵣ = 0.745 ns 表面电荷变号，在 τᵢ = 26.084 ns 转入可动离子参与的场反馈。联立阶段可在物理网格上分别检验泊松残差与表面电流残差。:doc:`论文算例诊断 <../diagnostics>`。

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   At the first zero of surface charge the local normal field at the mask vanishes under the model’s electrostatic boundary condition. A grounded wall fixes potential in PIC; the outer theory fixes normal field instead.

.. container:: ap-lang ap-lang-zh

   在模型的静电边界条件下，表面电荷首次变零时掩模处法向场也为零。PIC 的接地壁固定电势，理论外端采用法向零场。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 等温体区的电势和场</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>r</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>&#x00398;</mi><mi>e</mi></msub><mi>ln</mi><mfrac><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo></mrow><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>r</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>r</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>&#x00398;</mi><mi>e</mi></msub><mi>ln</mi><mfrac><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo></mrow><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>r</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><msub><mi>&#x00398;</mi><mi>e</mi></msub><mspace width="0.167em" /><msub><mo>&#x02202;</mo><mi>z</mi></msub><mi>ln</mi><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub></mrow></math></div><p>以 AB 的余辉密度和一温度为输入，再假设电子法向动量达到等温压强平衡。zᵣ＝9.8416 mm 为同一 PIC 格心；每一帧独立扣除该处电势。这个附加闭合不确定金属相对体区的壁垒或对地电位。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">平衡电场力与压强梯度</span> 电子法向动量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mn>0</mn><mo>&#x02243;</mo><mo>&#x02212;</mo><mi>e</mi><msub><mi>n</mi><mi>e</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x02212;</mo><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>p</mi><mi>e</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mn>0</mn><mo>&#x02243;</mo><mo>&#x02212;</mo><mi>e</mi><msub><mi>n</mi><mi>e</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x02212;</mo><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>p</mi><mi>e</mi></msub></mrow></math></div><p>均匀软温标、标量压强、准中性以及快速动量响应是附加假设。余辉早期的非热光电子与返回电子可破坏单温平衡；横向通量与压强各向异性也可能改变场。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>p</mi><mi>e</mi></msub><mo>&#x0003D;</mo><mi>e</mi><mspace width="0.167em" /><msub><mi>n</mi><mi>e</mi></msub><msub><mi>&#x00398;</mi><mi>e</mi></msub></mrow></math></div></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">识别近壁失效</span> 鞘内与关光最初阶段</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x0226B;</mo><msub><mi>&#x003BB;</mi><mi>D</mi></msub><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>&#x003C9;</mi><mrow><mi>p</mi><mi>e</mi></mrow></msub><mi>&#x003C4;</mi><mo>&#x0226B;</mo><mn>1</mn></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x0226B;</mo><msub><mi>&#x003BB;</mi><mi>D</mi></msub><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>&#x003C9;</mi><mrow><mi>p</mi><mi>e</mi></mrow></msub><mi>&#x003C4;</mi><mo>&#x0226B;</mo><mn>1</mn></mrow></math></div><p>AB 给定的吸收热核在壁面令密度趋零，ln N_AB 无有限壁面值。图覆盖所有正高度格心，最靠壁的曲线是把体区式延伸到鞘内，不能用来计算壁面电势或近壁过零时刻。</p></div></details></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">取 AB 的体区状态</span> 关光后的电子与三种正离子</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>e</mi></msub><mo>&#x02243;</mo><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>i</mi></munder><msub><mi>n</mi><mi>i</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>e</mi></msub><mo>&#x02243;</mo><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>i</mi></munder><msub><mi>n</mi><mi>i</mi></msub></mrow></math></div><p>把这个准中性等式直接代回泊松方程只得到 ∂zE_z≈0 的主阶陈述，不能由此重建有限的双极电场、近壁鞘场或金属绝对电位。压强式是额外的电子动量近似。</p></div><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">给定温标</span> AB 的余辉冷却</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00398;</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>3</mn><mspace width="0.167em" /><mi mathvariant="normal">V</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x0002B;</mo><mi>&#x003C4;</mi><mo>&#x0002F;</mo><msub><mi>t</mi><mi>c</mi></msub><msup><mo stretchy="false">&#x00029;</mo><mn>2</mn></msup></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x00398;</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>3</mn><mspace width="0.167em" /><mi mathvariant="normal">V</mi><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x0002B;</mo><mi>&#x003C4;</mi><mo>&#x0002F;</mo><msub><mi>t</mi><mi>c</mi></msub><msup><mo stretchy="false">&#x00029;</mo><mn>2</mn></msup></mrow></math></div><p>温标是原 AB 软群能量闭合；这里用它乘以密度对数梯度。若温度随 z 改变，还会出现 −∂zΘₑ 这一项。</p></div></details></details><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">匹配同一参考点</span> 两个格心的势差</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x00394;</mi><msub><mi>&#x003D5;</mi><mrow><mi>i</mi><mi>r</mi></mrow></msub><mo>&#x0003D;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>i</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>r</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x00394;</mi><msub><mi>&#x003D5;</mi><mrow><mi>i</mi><mi>r</mi></mrow></msub><mo>&#x0003D;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>i</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>r</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>两种采样各用本帧本区域的 PIC 电势作差，AB 的参考点用同一高度的模型密度。锚点上的两条曲线按定义重合。</p></div><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">比较可观测量</span> 相邻格心平均电场</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>E</mi><mo accent="true">&#x02015;</mo></mover><mrow><mi>i</mi><mo>&#x0002B;</mo><mn>1</mn><mo>&#x0002F;</mo><mn>2</mn></mrow></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mfrac><mrow><msub><mi>&#x003D5;</mi><mrow><mi>i</mi><mo>&#x0002B;</mo><mn>1</mn></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x003D5;</mi><mi>i</mi></msub></mrow><mrow><msub><mi>z</mi><mrow><mi>i</mi><mo>&#x0002B;</mo><mn>1</mn></mrow></msub><mo>&#x02212;</mo><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>E</mi><mo accent="true">&#x02015;</mo></mover><mrow><mi>i</mi><mo>&#x0002B;</mo><mn>1</mn><mo>&#x0002F;</mo><mn>2</mn></mrow></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mfrac><mrow><msub><mi>&#x003D5;</mi><mrow><mi>i</mi><mo>&#x0002B;</mo><mn>1</mn></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x003D5;</mi><mi>i</mi></msub></mrow><mrow><msub><mi>z</mi><mrow><mi>i</mi><mo>&#x0002B;</mo><mn>1</mn></mrow></msub><mo>&#x02212;</mo><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><p>理论同样先求格点势差再作差商。最靠壁的两个格心之间是首个电场比较区间。</p></div></details></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 余辉电场与相对电势</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><msub><mi>N</mi><mi>i</mi></msub><mo>&#x02212;</mo><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><msub><mo>&#x02202;</mo><mi>z</mi></msub><mi>&#x003D5;</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><msub><mi>N</mi><mi>i</mi></msub><mo>&#x02212;</mo><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><msub><mo>&#x02202;</mo><mi>z</mi></msub><mi>&#x003D5;</mi></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x003D5;</mi><mi>r</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>&#x003D5;</mi><mo stretchy="false">&#x00028;</mo><msub><mi>z</mi><mi>r</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>Nᵢ 是三个单价正离子的物理格密度之和。早期图中给出推动离子的法向场；电子在首纳秒的特征线使用短时局部场。反馈从离子响应时刻开始，延伸至首脉冲 20 μs。图中体区参考格心在 9.8416 mm。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">承接关光初态</span> 正反鞘消退与负鞘形成</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>E</mi><mi>z</mi><mrow><mo>&#x0002B;</mo></mrow></msubsup><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><mi>&#x003C4;</mi><mo>&#x0002F;</mo><msub><mi>&#x003C4;</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">v</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msup><mn>0</mn><mo>&#x0002B;</mo></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>E</mi><mi>z</mi><mrow><mo>&#x0002B;</mo></mrow></msubsup><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><mi>&#x003C4;</mi><mo>&#x0002F;</mo><msub><mi>&#x003C4;</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">v</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msup><mn>0</mn><mo>&#x0002B;</mo></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003D5;</mi><mo>&#x02212;</mo><msub><mi>&#x003D5;</mi><mi>b</mi></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><msub><mi>V</mi><mi>s</mi></msub><msub><mi>&#x003A8;</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mi>;</mi><mi>B</mi><mo>&#x0002C;</mo><msub><mi>&#x003BB;</mi><mi>D</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>第一式用于 0≤τ&lt;τ_rev。随后的一维冻结离子鞘按累计表面充电确定 B，沿负鞘第一积分恢复 Ψ_m(z)。Ψ_m 为当地势垒相对鞘缘的正值。电子首纳秒轨道支单独计算电子对局部场的响应。</p></div></details><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">联立电荷与电子谱</span> 物理格上的泊松方程</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>E</mi><mrow><mi>j</mi><mo>&#x0002B;</mo><mn>1</mn><mo>&#x0002F;</mo><mn>2</mn></mrow></msub><mo>&#x02212;</mo><msub><mi>E</mi><mrow><mi>j</mi><mo>&#x02212;</mo><mn>1</mn><mo>&#x0002F;</mo><mn>2</mn></mrow></msub><mo>&#x0003D;</mo><mi>e</mi><mi>&#x00394;</mi><msub><mi>z</mi><mi>j</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>N</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi>j</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>n</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi>j</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>E</mi><mrow><mi>j</mi><mo>&#x0002B;</mo><mn>1</mn><mo>&#x0002F;</mo><mn>2</mn></mrow></msub><mo>&#x02212;</mo><msub><mi>E</mi><mrow><mi>j</mi><mo>&#x02212;</mo><mn>1</mn><mo>&#x0002F;</mo><mn>2</mn></mrow></msub><mo>&#x0003D;</mo><mi>e</mi><mi>&#x00394;</mi><msub><mi>z</mi><mi>j</mi></msub><mo stretchy="false">&#x00028;</mo><msub><mi>N</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi>j</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>n</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi>j</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></math></div><p>n_e 由带损失锥的电子谱在当地电势下积分而得，并用 10 mm 处的离子密度作体区热库归一。L=20 mm 处取开放场条件 E_z(L)=0。离子轨道受所得电场加速或减速，继而改变库存和入壁通量。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi>j</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">f</mi></mrow></msub><mi mathvariant="script">N</mi><mo stretchy="false">&#x00028;</mo><msub><mi>&#x003C8;</mi><mi>j</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mi mathvariant="script">N</mi><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div></div><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">确定壁势</span> 局部浮置面充电</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mfrac><mrow><msubsup><mi>E</mi><mi>w</mi><mrow><mi>k</mi></mrow></msubsup><mo>&#x02212;</mo><msubsup><mi>E</mi><mi>w</mi><mrow><mi>k</mi><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup></mrow><mrow><mi>&#x00394;</mi><mi>t</mi></mrow></mfrac><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><msubsup><mi>&#x00393;</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow><mrow><mi>k</mi></mrow></msubsup><mo>&#x02212;</mo><msubsup><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow><mrow><mi>k</mi></mrow></msubsup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mfrac><mrow><msubsup><mi>E</mi><mi>w</mi><mrow><mi>k</mi></mrow></msubsup><mo>&#x02212;</mo><msubsup><mi>E</mi><mi>w</mi><mrow><mi>k</mi><mo>&#x02212;</mo><mn>1</mn></mrow></msubsup></mrow><mrow><mi>&#x00394;</mi><mi>t</mi></mrow></mfrac><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><msubsup><mi>&#x00393;</mi><mrow><mi>i</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow><mrow><mi>k</mi></mrow></msubsup><mo>&#x02212;</mo><msubsup><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow><mrow><mi>k</mi></mrow></msubsup><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>Γ_i,hit 是三种正离子按面积求和的一侧入壁数通量。电子的入壁矩来自能谱。根求解同时满足表面电荷变化和格内泊松方程。模型沿代表柱近似忽略背面位移场的额外变化。</p></div><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">反馈到离子轨道</span> 迭代整段余辉历程</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>m</mi><mi>s</mi></msub><msub><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mi>z</mi></msub><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0002C;</mo><mspace width="2em" /><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><msub><mi>V</mi><mi>z</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>m</mi><mi>s</mi></msub><msub><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mi>z</mi></msub><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0002C;</mo><mspace width="2em" /><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><msub><mi>V</mi><mi>z</mi></msub></mrow></math></div><p>采用 64 个实际高度格。该工况进行六次电子场评价，末轮电势最大残差约 0.00140 V。收敛检验使用理论场与离子库存的变化，PIC 仅用于对照。</p></div></details></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:13 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

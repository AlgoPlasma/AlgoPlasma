Afterglow electron scalar temperature · 关光余辉电子标量温度
====================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **Why does a single AB cooling law allow a spatially varying TS temperature?**

.. container:: ap-lang ap-lang-zh

   **AB 只有一条冷却曲线，TS 为何在不同高度得到不同温度？**

.. container:: ap-lang ap-lang-en

   Thermal voltage is k_B T/e in volts. Here nₛ weights one species, mₛ is its mass, and the brackets are particle-weighted velocity averages. T_g in a thermal-moment expression is converted from kelvin to volts. In TS the response delay τ_i is based on the local proton plasma time. A is a spectral energy scale in volts, x is kinetic energy in units of eA, ψ=−φ/A is a reservoir-relative barrier coordinate and B its wall value. A one-dimensional normal-current closure supplies the feedback field.

.. container:: ap-lang ap-lang-zh

   热电压为 k_B T/e（V）。nₛ 是该物种密度，mₛ 为其质量，尖括号是按粒子数加权的速度平均。热矩中的气体温度须从开尔文换成热电压。 TS 以局地质子等离子体时标给出响应延时 τ_i。A 是单位为 V 的能量尺度，x 为以 eA 为单位的动能，ψ=−φ/A 为相对热库的势垒坐标，B 为壁面势垒。反馈场采用一维法向电流闭合。

**Manuscript equations · 论文式号**　:ref:`Eq. (10∗) <l01-eq-heatclock>`, :ref:`Eq. (13∗) <l01-eq-spectrum>`, :ref:`Eq. (28∗) <l01-eq-angularT>`, :ref:`Eq. (29) <l01-eq-energy>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-off-e-temperature-temp">Thermal moment · 热运动矩</a></li><li><a href="#l01-off-e-temperature-cool">AB energy balance · 整体冷却</a></li><li><a href="#l01-off-e-temperature-reverse">Charge reversal · 电荷翻转</a></li><li><a href="#l01-off-e-temperature-spectral">TS energy spectrum · 逃逸能谱</a></li><li><a href="#l01-off-e-temperature-energy">TS energy balance · 热库能量</a></li></ol></nav>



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
   <summary><span class="l01-role"><span lang="zh-CN">起点</span><span lang="en">Starting equation</span></span><span class="l01-node-title"><span lang="zh-CN">从三个方向的热运动定义温度</span><span lang="en">Define temperature from three velocity variances</span></span></summary>
   <div class="l01-body"><span class="l01-equation">T_j=\frac{m_j}{3e}\sum_{d=x,y,z}\!\left(\langle v_d^2\rangle_j-\langle v_d\rangle_j^2\right),\quad n_j&gt;0</span><p><span lang="zh-CN">对同种粒子在同一位置的速度分布作数密度加权平均。每个方向分别扣除平均漂移，三个方向的方差相加，再除以三个自由度并换算成伏特。这里使用热电压 kBT/e。</span><span lang="en">Average with number weights for one species at one location. Subtract each directional drift, sum the three variances and divide by three degrees of freedom. The result is a thermal voltage kBT/e in volts.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a5"><span lang="zh-CN">同高度、同口径的温度</span><span lang="en">Common height and sampling volume</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">由粒子流平衡求每粒子净热损失</span><span lang="en">Calculate the excess energy lost per escaping particle</span></span></summary>
   <div class="l01-body"><span class="l01-equation">A_w=\frac12+\frac12\ln\!\left(\frac{m_2}{2\pi m_e}\right)</span><p><span lang="zh-CN">令 Maxwell 电子的越垒通量等于离子声速出流，得无量纲壁垒。电子穿越时带走的能量还包含两个热单位，扣去体区每粒子的 3/2 个热单位，得损失系数 Aw。</span><span lang="en">Equate Maxwellian electron transmission to ion outflow at sound speed to find the dimensionless barrier. Each lost electron carries two thermal units plus that barrier. Subtract the mean 3/2 thermal units already carried in the bulk inventory to obtain Aw.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-heatclock">(10∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">热能经两个端面流失</span><span lang="en">Heat loss through both ends</span></a> <a href="#orig-a2"><span lang="zh-CN">零电流热库的能量损失</span><span lang="en">Energy loss from a zero-current reservoir</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">从热库的能量收支求冷却时间</span><span lang="en">Integrate the reservoir energy loss</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\frac32\frac{dT_e}{d\tau}=-\frac{2A_w}{L}T_e\sqrt{eT_e/m_2},\qquad t_h=\frac{3L}{2A_w\sqrt{eT_0/m_2}}</span><p><span lang="zh-CN">取空间均匀电子热库，初始热电压 T₀=3 V。以声速穿过两个有效损失面的粒子带走热能，A_w 是每个流失粒子的无量纲能量损失系数，L 是柱长，m₂ 是氢分子离子质量。分离变量积分 Tₑ 的 −3/2 次幂得到冷却时间。</span><span lang="en">Start a uniform electron reservoir at T₀=3 V. Loss through two effective faces at the ion sound speed removes energy; A_w is a dimensionless energy-loss coefficient per lost particle, L is the column length and m₂ the molecular ion mass. Separating the equation gives an integral of Tₑ to the power −3/2.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-heatclock">(10∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a3"><span lang="zh-CN">两个端面的温度方程</span><span lang="en">Two-ended cooling equation</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">从关光时的能谱接续温度</span><span lang="en">Match the temperature from switch-off energy spectra</span></span></summary>
   <div class="l01-body"><span class="l01-equation">T_{\rm sw}=(1-\eta)T_{\rm tr}+\eta g_{\rm rel}T_{\rm loc},\qquad 0&lt;\tau\le\tau_i</span><p><span lang="zh-CN">由气相与壁发射电子的关光能谱和局地能量矩初始化。Ttr 是按热库能量归一的开关瞬态，Tloc 为包含残余空间温差的局地热电压，grel 是冻结负鞘的谱形因子。翻转前 η=0，之后按电子混合时标增加。这是早期匹配近似。</span><span lang="en">Initialize with gas and emission spectra and local energy moments at extinction. Ttr is the energy-normalized switch transient, Tloc carries residual spatial temperature variations and grel is a frozen-sheath shape factor. The mixing weight η vanishes before reversal and grows thereafter. This is an early matching prescription.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p2"><span lang="zh-CN">关光时的理论能谱</span><span lang="en">Theoretical spectrum at switch-off</span></a> <a href="#orig-p5"><span lang="zh-CN">离子响应前的温度接续</span><span lang="en">Temperature before ion response</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">由壁势垒裁剪能量和方向</span><span lang="en">Restrict occupied energies and directions</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\mu_c=\min(1,\sqrt{(B-\psi)/x}),\quad a_0=(1+\mu_c)/2,\quad R_x=\sqrt{x}\,e^{-x-\psi-\ell(x+\psi)},\quad \mathcal N(\psi)=\int_0^\infty R_xa_0\,dx</span><p><span lang="zh-CN">反馈段内 ψ=−φ/A，x 是以 eA 为单位的局地动能，B 是壁面无量纲势垒。对角度余弦从 −1 到 μc 积分得占有比例 a₀，再对耗尽修正 ℓ 后的能谱积分，得相对粒子数。</span><span lang="en">In the feedback stage let ψ=−φ/A and x denote local kinetic energy in units of eA. B is the dimensionless wall barrier. Integrate direction cosine from −1 to μc for the occupied fraction a₀, then integrate the energy spectrum corrected by its logarithmic depletion ℓ.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-spectrum">(13∗)</a> <a href="../formulas.html#l01-eq-angulart">(28∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">损失锥中的方向和速度</span><span lang="en">Directions and speeds in the loss cone</span></a> <a href="#orig-p3"><span lang="zh-CN">超越势垒的电子优先逃逸</span><span lang="en">Preferential escape over the barrier</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">由能量损失更新热库温标</span><span lang="en">Update the reservoir by energy balance</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\frac32\dot T=-P_g-\frac{(\bar E_{\rm hit}-3T/2)G_e}{n_{\rm ref}L}-T\!\left[\nu_{\rm side}+\frac{c_s}{L_{\rm exp}+\int_0^\tau c_s(s)ds}\right]</span><p><span lang="zh-CN">Pg 为每电子碰撞损能率，第二项为越过壁垒电子相对平均热能的超额，按单向入壁率 Ge 加权。最后两项是横向及轴向膨胀损耗。按式（29）推进 T，再用热库矩归一局地谱温度。</span><span lang="en">Pg is the collisional loss per electron. Multiply the excess energy of escaping electrons over the mean by their hit rate Ge. Add transverse and axial expansion losses. Advance T with Eq. (29), then normalize the spectral energy scale at the reservoir.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-energy">(29)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p4"><span lang="zh-CN">体区热库的能量收支</span><span lang="en">Bulk reservoir energy balance</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">在截断谱中扣除有向速度平方</span><span lang="en">Center the truncated spectral energy</span></span></summary>
   <div class="l01-body"><span class="l01-equation">a_1=(\mu_c^2-1)/4,\quad U=\frac{\int_0^\infty R_x\sqrt{x}\,a_1\,dx}{\mathcal N},\quad \mathcal G=\frac23\left[\frac{\int_0^\infty R_x x a_0dx}{\mathcal N}-U^2\right]</span><p><span lang="zh-CN">对占有角域的一阶矩积分得到 a₁。先求无量纲有向均速 U，再从同谱平均动能扣去 U²，系数 2/3 给三自由度热电压。</span><span lang="en">The first angular integral on the occupied cone gives a₁. Compute its directed dimensionless speed U and subtract U² from the mean energy of the same spectrum. The factor 2/3 converts to three-dimensional thermal voltage.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-angulart">(28∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">损失锥中的方向和速度</span><span lang="en">Directions and speeds in the loss cone</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 最终表达式</span><span lang="en">AB · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">代入关光温度得到均匀冷却律</span><span lang="en">Insert the switch-off temperature to obtain the cooling law</span></span><span class="l01-equation">T_e^{\rm AB}(z,t_L+\tau)=\frac{T_0}{(1+\tau/t_h)^2},\qquad T_0=3~\mathrm V,\quad t_h=679.178~\mathrm{ns}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">积分得 √(T₀/Tₑ)=1+τ/tₕ，再平方取倒数即论文式（10）。数值为论文基准，温度无高度依赖。τ=0 返回关光初温，τ=tₕ 时为四分之一。</span><span lang="en">Integrating gives √(T₀/Tₑ)=1+τ/tₕ. Square and invert for paper Eq. (10). The quoted parameters are the benchmark values. The profile is uniform in height, returns T₀ at extinction and reaches T₀/4 at delay tₕ.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a4"><span lang="zh-CN">温度平方根的倒数</span><span lang="en">Inverse square root of temperature</span></a> <a href="#orig-a5"><span lang="zh-CN">同高度、同口径的温度</span><span lang="en">Common height and sampling volume</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-heatclock">(10∗)</a><a class="l01-compare-link" href="#l01-off-e-temperature-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 最终表达式</span><span lang="en">TS · Final expression</span></span><span class="l01-node-title"><span lang="zh-CN">由局地谱形和热库能标求电子温度</span><span lang="en">Recover local temperature from the spectrum and reservoir scale</span></span><span class="l01-equation">T_e^{\rm TS}=\begin{cases}T_{\rm sw},&amp;0&lt;\tau\le\tau_i,\\ T\mathcal G(\psi)/\mathcal G(0),&amp;\tau&gt;\tau_i,~0\le\psi\le B,\\ T,&amp;\tau&gt;\tau_i,~\phi&gt;0.\end{cases}</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">令 A=T/𝒢(0) 后，反馈时的热矩就是式（13）、（28）的 A𝒢(ψ)，热库处恰等于 T。正势区用正文的等温陷获近似，离子响应之前用早期接续。</span><span lang="en">Setting A=T/𝒢(0) gives the local feedback result A𝒢(ψ) of Eqs. (13) and (28) and recovers T at the reservoir. The text prescribes isothermal trapped electrons for positive pockets; before ion response use the early matched solution.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">损失锥中的方向和速度</span><span lang="en">Directions and speeds in the loss cone</span></a> <a href="#orig-p4"><span lang="zh-CN">体区热库的能量收支</span><span lang="en">Bulk reservoir energy balance</span></a> <a href="#orig-p5"><span lang="zh-CN">离子响应前的温度接续</span><span lang="en">Temperature before ion response</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-spectrum">(13∗)</a> <a href="../formulas.html#l01-eq-angulart">(28∗)</a> <a href="../formulas.html#l01-eq-energy">(29)</a><a class="l01-compare-link" href="#l01-off-e-temperature-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-off-e-temperature-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <div id="l01-explorer" data-fields="Te" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. _l01-off-e-temperature-temp:

1. Thermal moment · 热运动矩
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Thermal voltage is the kinetic-energy trace about the mean drift, divided by three and expressed per unit charge. Compute the zeroth, vector first and total squared-speed moments from the same distribution. A broad pair of counterpropagating beams can have zero mean drift and finite scalar temperature.

.. container:: ap-lang ap-lang-zh

   热电压由相对于平均漂移的速度方差迹求得，再按三个自由度和元电荷换算。零阶矩、矢量一阶矩和速率平方矩须取自同一分布。两束反向运动的粒子可有零净漂移而标量温度有限。


.. math::

   T_s=\frac{m_s}{3e}\left[\frac{\int|\mathbf v|^2 f_s\,d^3v}{n_s}-\left|\frac{\int\mathbf v f_s\,d^3v}{n_s}\right|^2\right].

.. _l01-off-e-temperature-cool:

2. AB energy balance · 整体冷却
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   AB assumes a uniform electron thermal voltage. In a slab of length L two loss surfaces each remove a sound-speed flux. Subtract the mean energy carried by the lost particles from the total energy loss. Sound speed scales as the square root of temperature, so integrating the remaining energy balance gives algebraic cooling.

.. container:: ap-lang ap-lang-zh

   AB 取全柱均匀的电子热电压。长度 L 的能量损失模型两端均以声速通量损失粒子。总能损中扣除粒子数减少本就带走的平均能量。因声速正比于温度平方根，积分余下的能量方程得到代数冷却律。


.. math::

   \tfrac32\dot T_e=-2 A_wc_sT_e/L,\quad c_s=\sqrt{eT_e/m_2},\quad T_e=T_0(1+\tau/t_h)^{-2},\quad t_h=3L/(2A_wc_{s0}).

.. _l01-off-e-temperature-reverse:

3. Charge reversal · 电荷翻转
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   The returning emitted electrons continue to remove positive surface charge after switch-off. Integrate the one-way particle currents and emitted-electron return fluence to the first zero of surface charge. Until the proton response time the potential changes while ions are treated as frozen for the electron closure. The published short-delay inner solution also uses local electron trajectories.

.. container:: ap-lang ap-lang-zh

   关光后的折返电子仍会消耗表面正电荷。积分单向粒子流和发射电子的累计返回量，以表面电荷的首个零点定义翻转。直至质子响应时刻，电子闭合可冻结离子估计势；论文短延时近壁结果还使用局部电子轨道。


.. math::

   0=\sigma_L+e[(G_i^L-G_e^0)\tau_r-\mathcal F_{\rm ret}(\tau_r)],\qquad \tau_i=\sqrt{\epsilon_0m_p/(e^2 n_b)}.

.. _l01-off-e-temperature-spectral:

4. TS energy spectrum · 逃逸能谱
--------------------------------------------------------

.. container:: ap-lang ap-lang-en

   After the ions respond, TS excludes velocity directions lost over the wall barrier. An integral over the occupied direction cosines gives (1+μc)/2. Weight the energy spectrum by this factor, integrate and normalize at the reference reservoir. A separate trapped-electron continuation handles positive potential pockets.

.. container:: ap-lang ap-lang-zh

   离子开始响应后，TS 排除能越过壁势垒而损失的速度方向。占据方向余弦的积分给出 (1+μc)/2。用其加权能谱、积分，再以内区参考热库归一化。局部正电势区域另用俘获电子延拓。


.. math::

   \mu_c=\min(1,\sqrt{(B-\psi)/x}),\quad R_x=\sqrt{x}e^{-x-\psi-\ell(x+\psi)},\quad \mathcal N=\int R_x(1+\mu_c)dx/2,\quad n_e=n_{\rm ref}\mathcal N(\psi)/\mathcal N(0).

.. _l01-off-e-temperature-energy:

5. TS energy balance · 热库能量
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Integrating the first angular moment gives the directed spectral speed U. Subtract its square from the energy moment for the local thermal voltage. The reservoir temperature changes by collisions, preferential loss of high-energy electrons and expansion. Its temperature supplies the next energy scale A.

.. container:: ap-lang ap-lang-zh

   对方向的一阶矩积分得到定向谱速度 U，再从能量矩中扣除 U 的平方，得到局地热电压。碰撞、选择性逃逸和膨胀共同改变热库温度；热库温度设定下一步能量尺度 A。


.. math::

   a_0=(1+\mu_c)/2,\quad a_1=(\mu_c^2-1)/4,\quad U=\int R_x\sqrt{x}\,a_1dx/\mathcal N,\quad T_e=\frac{2A}{3}\left(\frac{\int R_x x a_0dx}{\mathcal N}-U^2\right).

Continuing the switch-off energy profile · 衔接关光温度剖面
------------------------------------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   The switch-off profile T_L(z) contains spatial differences that the mean reservoir temperature alone cannot represent. Start the single reservoir with the electron-column-weighted T_L. Evolve a local collisional cooling profile, subtract its contemporaneous weighted mean, and retain its spatial variation with a decaying mixing factor M. This term has zero weighted mean, so it transports the inherited spatial contrast without counting the energy twice.

.. container:: ap-lang ap-lang-zh

   关光末温度 T_L(z) 随高度而异，单一热库平均值不足以表示这种差异。以电子柱密度对 T_L 加权初始化热库。按局地碰撞冷却演化各高度温度，扣除其当时的加权均值，再用混合记忆因子 M 衰减剩下的空间起伏。由于该项的加权平均为零，既保留早期空间差异，又避免重复计入热能。

.. math::

   T_{\rm glob}(z,\tau)=T_{\rm res}(\tau)+M(\tau)\big[T_{\rm loc}(z,\tau)-\langle T_{\rm loc}(\tau)\rangle_L\big],\quad \langle f\rangle_L=\frac{\int f\,n_{e,L}\,dz}{\int n_{e,L}\,dz}.

.. container:: ap-lang ap-lang-en

   During reversal the uncollided electrons born before switch-off and the remaining cold population supply the temperature shape. Beyond the first zero of surface charge the time available for electron transit progressively weights the loss-cone shape. After the ion response the coupled spectral moments and field supply the temperature.

.. container:: ap-lang ap-lang-zh

   翻转初期，关光前出生但尚未碰撞的电子与剩余冷群决定温度形状。表面电荷首次变零后，随着电子获得足够的穿越时间，损失锥的形状逐渐接管。离子能够响应后，以耦合的能谱矩与电场决定温度。

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   At τ=0 the AB temperature equals T₀; at τ=t_h it falls to T₀/4. The TS local spectrum is filtered by the local potential, so this AB check does not prescribe its profile.

.. container:: ap-lang ap-lang-zh

   AB 在 τ=0 恢复 T₀，在 τ=t_h 降至 T₀/4。TS 的谱由局地势垒筛选，故此 AB 极限只检验冷却律。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 余辉电子温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mi mathvariant="normal">AB</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0002B;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>T</mi><mn>0</mn></msub></mrow><mrow><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x0002B;</mo><mi>&#x003C4;</mi><mo>&#x0002F;</mo><msub><mi>t</mi><mi>c</mi></msub><msup><mo stretchy="false">&#x00029;</mo><mn>2</mn></msup></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mi mathvariant="normal">AB</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>T</mi><mi>p</mi></msub><mo>&#x0002B;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>T</mi><mn>0</mn></msub></mrow><mrow><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x0002B;</mo><mi>&#x003C4;</mi><mo>&#x0002F;</mo><msub><mi>t</mi><mi>c</mi></msub><msup><mo stretchy="false">&#x00029;</mo><mn>2</mn></msup></mrow></mfrac></mrow></math></div><p>以开光末的模型温度为初值。这是空间均匀的余辉冷却曲线。对照图中的 z 方向变化全部来自 PIC，因而可以单独检查模型温度随时间下降的速度。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">求冷却时标</span> 热能经两个端面流失</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>t</mi><mi>c</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><mn>3</mn><mi>L</mi></mrow><mrow><mn>2</mn><msub><mi>A</mi><mi>w</mi></msub><msub><mi>c</mi><mrow><mi>s</mi><mn>0</mn></mrow></msub></mrow></mfrac><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>c</mi><mrow><mi>s</mi><mn>0</mn></mrow></msub><mo>&#x0003D;</mo><msqrt><mrow><mi>e</mi><msub><mi>T</mi><mn>0</mn></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mn>2</mn></msub></mrow></msqrt></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>t</mi><mi>c</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><mn>3</mn><mi>L</mi></mrow><mrow><mn>2</mn><msub><mi>A</mi><mi>w</mi></msub><msub><mi>c</mi><mrow><mi>s</mi><mn>0</mn></mrow></msub></mrow></mfrac><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>c</mi><mrow><mi>s</mi><mn>0</mn></mrow></msub><mo>&#x0003D;</mo><msqrt><mrow><mi>e</mi><msub><mi>T</mi><mn>0</mn></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mn>2</mn></msub></mrow></msqrt></mrow></math></div><p>AB 在这一温度律中沿用原来的两个等面积吸收出口，鞘边密度近似取体区密度。一维粒子空间传播仍可采用向上开放的几何；两个近似分别作用于热收支和空间输运。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">确定每粒子净冷却量</span> 零电流热库的能量损失</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>A</mi><mi>w</mi></msub><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>1</mn><mn>2</mn></mfrac></mstyle><mo>&#x0002B;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>1</mn><mn>2</mn></mfrac></mstyle><mi>ln</mi><mo stretchy="false">[</mo><msub><mi>m</mi><mn>2</mn></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>&#x003C0;</mi><msub><mi>m</mi><mi>e</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>A</mi><mi>w</mi></msub><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>1</mn><mn>2</mn></mfrac></mstyle><mo>&#x0002B;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>1</mn><mn>2</mn></mfrac></mstyle><mi>ln</mi><mo stretchy="false">[</mo><msub><mi>m</mi><mn>2</mn></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><mi>&#x003C0;</mi><msub><mi>m</mi><mi>e</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><p>麦克斯韦电子越过静电势垒，离子以声速出流。令两者粒子流相等，给出无量纲势垒 ½ ln[m₂/(2πmₑ)]。越垒电子的平均能量为两个热单位加势垒，扣除体区每个电子的 3/2 个热单位，得到 A𝑤。</p></div></details></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">沿时间积分</span> 两个端面的温度方程</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>3</mn><mn>2</mn></mfrac></mstyle><msub><mover><mi>T</mi><mo>&#x002D9;</mo></mover><mi>e</mi></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><mn>2</mn><msub><mi>A</mi><mi>w</mi></msub></mrow><mrow><mi>L</mi></mrow></mfrac></mstyle><msqrt><mrow><mi>e</mi><msub><mi>T</mi><mi>e</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mn>2</mn></msub></mrow></msqrt><mspace width="0.167em" /><msub><mi>T</mi><mi>e</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>3</mn><mn>2</mn></mfrac></mstyle><msub><mover><mi>T</mi><mo>&#x002D9;</mo></mover><mi>e</mi></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><mn>2</mn><msub><mi>A</mi><mi>w</mi></msub></mrow><mrow><mi>L</mi></mrow></mfrac></mstyle><msqrt><mrow><mi>e</mi><msub><mi>T</mi><mi>e</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mn>2</mn></msub></mrow></msqrt><mspace width="0.167em" /><msub><mi>T</mi><mi>e</mi></msub></mrow></math></div><p>两端面积与体积之比为 2/L；能量式中扣除随粒子离开而减少的库存项，剩余每粒子的超额热损失。由于声速随温度的平方根变化，冷却率正比于温度的 3/2 次幂。</p></div><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">带入关光初值</span> 温度平方根的倒数</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msqrt><mrow><msub><mi>T</mi><mn>0</mn></msub><mo>&#x0002F;</mo><msub><mi>T</mi><mi>e</mi></msub></mrow></msqrt><mo>&#x0003D;</mo><mn>1</mn><mo>&#x0002B;</mo><mi>&#x003C4;</mi><mo>&#x0002F;</mo><msub><mi>t</mi><mi>c</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msqrt><mrow><msub><mi>T</mi><mn>0</mn></msub><mo>&#x0002F;</mo><msub><mi>T</mi><mi>e</mi></msub></mrow></msqrt><mo>&#x0003D;</mo><mn>1</mn><mo>&#x0002B;</mo><mi>&#x003C4;</mi><mo>&#x0002F;</mo><msub><mi>t</mi><mi>c</mi></msub></mrow></math></div><p>对温度方程分离变量即可得到每个时刻的值。以从开光算起的 t = 150、300 ns 代入，τ 分别为 50、200 ns，对应 2.603、1.790 eV。</p></div></details></details><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">核对 PIC 诊断</span> 同高度、同口径的温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><msub><mi>m</mi><mi>e</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac></mstyle><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><msub><mi>m</mi><mi>e</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac></mstyle><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>有限脉冲后，AB 忽略非弹性碰撞损能和快电子逃逸引起的能谱形变。图上虚线沿用原 AB 的条件延拓标记；它不构成另一条近壁温度律。</p></div></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 局地势垒筛选后的标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>T</mi><mi>b</mi></msub><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mfrac><mrow><mi>g</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C8;</mi><mo stretchy="false">&#x00029;</mo></mrow><mrow><mi>g</mi><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></mfrac><mo>&#x0002C;</mo><mspace width="2em" /><mn>0</mn><mo>&#x02264;</mo><mi>&#x003C8;</mi><mo>&#x02264;</mo><mi>b</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>T</mi><mi>b</mi></msub><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mfrac><mrow><mi>g</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C8;</mi><mo stretchy="false">&#x00029;</mo></mrow><mrow><mi>g</mi><mo stretchy="false">&#x00028;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></mfrac><mo>&#x0002C;</mo><mspace width="2em" /><mn>0</mn><mo>&#x02264;</mo><mi>&#x003C8;</mi><mo>&#x02264;</mo><mi>b</mi></mrow></math></div><p>ψ=−φ/Θ* 为用当前能标 Θ*=T_b/g(0) 归一的局地势，b 是壁势垒。此支用于 t&gt;126.08 ns。高于热库电势的格心采用等温延拓。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">取同一谱的中心矩</span> 损失锥中的方向和速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>g</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C8;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>2</mn><mn>3</mn></mfrac></mstyle><mo minsize="1.2em" maxsize="1.2em">[</mo><mi>&#x027E8;</mi><mi>x</mi><msub><mi>&#x027E9;</mi><mi>&#x003C8;</mi></msub><mo>&#x02212;</mo><mi>&#x027E8;</mi><msqrt><mrow><mi>x</mi></mrow></msqrt><mspace width="0.167em" /><mi>&#x003BE;</mi><msubsup><mi>&#x027E9;</mi><mi>&#x003C8;</mi><mn>2</mn></msubsup><mo minsize="1.2em" maxsize="1.2em">]</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>g</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C8;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>2</mn><mn>3</mn></mfrac></mstyle><mo minsize="1.2em" maxsize="1.2em">[</mo><mi>&#x027E8;</mi><mi>x</mi><msub><mi>&#x027E9;</mi><mi>&#x003C8;</mi></msub><mo>&#x02212;</mo><mi>&#x027E8;</mi><msqrt><mrow><mi>x</mi></mrow></msqrt><mspace width="0.167em" /><mi>&#x003BE;</mi><msubsup><mi>&#x027E9;</mi><mi>&#x003C8;</mi><mn>2</mn></msubsup><mo minsize="1.2em" maxsize="1.2em">]</mo></mrow></math></div><p>能量权重为 √x exp[−x−ψ−ℓ(x+ψ)]。截断方向范围 −1≤ξ≤min[1,√((b−ψ)/x)]。用同一归一分布求两个均值，得到以 Θ* 计的标量温度。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">确定谱的初态</span> 关光时的理论能谱</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo>&#x0222B;</mo><mi>E</mi><msub><mi>f</mi><mn>0</mn></msub><mo stretchy="false">&#x00028;</mo><mi>E</mi><mo>&#x0002C;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>E</mi><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>3</mn><mn>2</mn></mfrac></mstyle><msub><mi>n</mi><mn>0</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>T</mi><mn>0</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo>&#x0222B;</mo><mi>E</mi><msub><mi>f</mi><mn>0</mn></msub><mo stretchy="false">&#x00028;</mo><mi>E</mi><mo>&#x0002C;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>E</mi><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>3</mn><mn>2</mn></mfrac></mstyle><msub><mi>n</mi><mn>0</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>T</mi><mn>0</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>E 在此表示角度混合后用于余辉推进的热能坐标。保留各来源的能谱形状，先按来源的能量矩校正能标，再按同一格心的开光末理论温度统一缩放。以 n₀Δz 加权构成体区代表谱。仅给密度与温度不能唯一确定能谱，故这一重建属于模型假设。</p></div></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">更新能量和角度权重</span> 超越势垒的电子优先逃逸</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mrow><mo stretchy="true" fence="true" form="prefix" /><msub><mo>&#x02202;</mo><mi>t</mi></msub><mi>&#x02113;</mi><mo stretchy="false">&#x00028;</mo><mi>x</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">s</mi><mi mathvariant="normal">c</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msqrt><mrow><mn>2</mn><mi>e</mi><msub><mi>&#x00398;</mi><mo>&#x0002A;</mo></msub><mi>x</mi><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt></mrow><mrow><mn>4</mn><mi>L</mi></mrow></mfrac><mspace width="0.167em" /><mo stretchy="false">[</mo><mn>1</mn><mo>&#x02212;</mo><mi>b</mi><mo>&#x0002F;</mo><mi>x</mi><msub><mo stretchy="false">]</mo><mo>&#x0002B;</mo></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mrow><mo stretchy="true" fence="true" form="prefix" /><msub><mo>&#x02202;</mo><mi>t</mi></msub><mi>&#x02113;</mi><mo stretchy="false">&#x00028;</mo><mi>x</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">s</mi><mi mathvariant="normal">c</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msqrt><mrow><mn>2</mn><mi>e</mi><msub><mi>&#x00398;</mi><mo>&#x0002A;</mo></msub><mi>x</mi><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt></mrow><mrow><mn>4</mn><mi>L</mi></mrow></mfrac><mspace width="0.167em" /><mo stretchy="false">[</mo><mn>1</mn><mo>&#x02212;</mo><mi>b</mi><mo>&#x0002F;</mo><mi>x</mi><msub><mo stretchy="false">]</mo><mo>&#x0002B;</mo></msub></mrow></math></div><p>L=20 mm 为代表性单侧逃逸长度。除此逃逸损失，初始能谱形状的记忆还随非弹性碰撞和有限光斑中的侧向迁移衰减。</p></div></details></details><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">推进体区温度</span> 体区热库的能量收支</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>3</mn><mn>2</mn></mfrac></mstyle><msub><mover><mi>T</mi><mo>&#x002D9;</mo></mover><mi>b</mi></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><msub><mi>P</mi><mi>g</mi></msub><mo>&#x02212;</mo><mfrac><mrow><mo stretchy="false">&#x00028;</mo><msub><mi>E</mi><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><mn>3</mn><msub><mi>T</mi><mi>b</mi></msub><mo>&#x0002F;</mo><mn>2</mn><mo stretchy="false">&#x00029;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">f</mi></mrow></msub><mi>L</mi></mrow></mfrac><mo>&#x02212;</mo><msub><mi>P</mi><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">x</mi><mi mathvariant="normal">p</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mstyle displaystyle="false" scriptlevel="0"><mfrac><mn>3</mn><mn>2</mn></mfrac></mstyle><msub><mover><mi>T</mi><mo>&#x002D9;</mo></mover><mi>b</mi></msub><mo>&#x0003D;</mo><mo>&#x02212;</mo><msub><mi>P</mi><mi>g</mi></msub><mo>&#x02212;</mo><mfrac><mrow><mo stretchy="false">&#x00028;</mo><msub><mi>E</mi><mrow><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><mn>3</mn><msub><mi>T</mi><mi>b</mi></msub><mo>&#x0002F;</mo><mn>2</mn><mo stretchy="false">&#x00029;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">f</mi></mrow></msub><mi>L</mi></mrow></mfrac><mo>&#x02212;</mo><msub><mi>P</mi><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">x</mi><mi mathvariant="normal">p</mi></mrow></msub></mrow></math></div><p>各项按电子数归一，单位 eV/s。Γₑ,hit 为朝壁单向通量，E_hit 为这些电子的平均能量；P_exp 合计横向和开放方向的膨胀功。反馈段的谱、泊松方程和表面充电在同一步更新，离子响应改变势垒。</p></div></details><details id="orig-p5" class="l01-branch"><summary><span class="l01-edge">接续关光初态</span> 离子响应前的温度接续</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">w</mi></mrow></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><mi>&#x003B7;</mi><mo stretchy="false">&#x00029;</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">t</mi><mi mathvariant="normal">r</mi></mrow></msub><mo>&#x0002B;</mo><mi>&#x003B7;</mi><mspace width="0.167em" /><msub><mi>g</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">l</mi></mrow></msub><msub><mi>&#x00398;</mi><mrow><mi mathvariant="normal">l</mi><mi mathvariant="normal">o</mi><mi mathvariant="normal">c</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">w</mi></mrow></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><mi>&#x003B7;</mi><mo stretchy="false">&#x00029;</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">t</mi><mi mathvariant="normal">r</mi></mrow></msub><mo>&#x0002B;</mo><mi>&#x003B7;</mi><mspace width="0.167em" /><msub><mi>g</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">l</mi></mrow></msub><msub><mi>&#x00398;</mi><mrow><mi mathvariant="normal">l</mi><mi mathvariant="normal">o</mi><mi mathvariant="normal">c</mi></mrow></msub></mrow></math></div><p>Θ_loc 为体区能量预算加上由速度随机化输运的剩余局部温差，T_tr 是开关瞬态温度按该预算归一后的结果，g_rel 是转负鞘时谱的局部形状因子。翻转前 η=0；翻转后 η=1−exp[−(τ−τ_rev)√(8eΘ_loc/(πmₑ))/L]。约 126.08 ns 后改用本页中心所示的反馈热矩。</p></div></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

Molecular-ion temperature after switch-off · 关光余辉分子离子标量温度
==================================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **Can the molecular thermal energy be inferred from the afterglow density and drift?**

.. container:: ap-lang ap-lang-zh

   **能否从余辉分子离子的密度与漂移恢复其热能？**

.. container:: ap-lang ap-lang-en

   Thermal voltage is k_B T/e in volts. Here nₛ weights one species, mₛ is its mass, and the brackets are particle-weighted velocity averages. T_g in a thermal-moment expression is converted from kelvin to volts. The components of m_j are density and signed number flux. ω_j is a molecular near-wall mixing weight and α_j a column-inventory normalization. The kinetic and replenishing populations must use the same area and time window.

.. container:: ap-lang ap-lang-zh

   热电压为 k_B T/e（V）。nₛ 是该物种密度，mₛ 为其质量，尖括号是按粒子数加权的速度平均。热矩中的气体温度须从开尔文换成热电压。 m_j 的两个分量为数密度和法向有号数通量；ω_j 为分子离子近壁补给权重，α_j 为保持柱库存的归一化因子。轨道群和补给群须取同一面积和时间窗。

**Manuscript equations · 论文式号**　:ref:`Eq. (17) <l01-eq-momentstart>`, :ref:`Eq. (15∗) <l01-eq-ionmix>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-off-m-temperature-edge">Inherited inventory · 关光接续</a></li><li><a href="#l01-off-m-temperature-mix">TS ion feedback · 离子反馈</a></li><li><a href="#l01-off-m-temperature-temp">Thermal moment · 热运动矩</a></li><li><a href="#l01-off-m-temperature-tmol">Missing transverse energy · 横向能量</a></li></ol></nav>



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
   <div class="l01-body"><span class="l01-equation">T_j=\frac{m_j}{3e}\sum_{d=x,y,z}\!\left(\langle v_d^2\rangle_j-\langle v_d\rangle_j^2\right),\quad n_j&gt;0</span><p><span lang="zh-CN">对同种粒子在同一位置的速度分布作数密度加权平均。每个方向分别扣除平均漂移，三个方向的方差相加，再除以三个自由度并换算成伏特。这里使用热电压 kBT/e。</span><span lang="en">Average with number weights for one species at one location. Subtract each directional drift, sum the three variances and divide by three degrees of freedom. The result is a thermal voltage kBT/e in volts.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">每一方向扣去漂移</span><span lang="en">Drift subtraction in each direction</span></a> <a href="#orig-p2"><span lang="zh-CN">PIC 的标量温度</span><span lang="en">PIC scalar temperature</span></a></div></div>
   </details>
   </div>
   <div class="l01-paths">
   <div class="l01-path" data-model="AB"><span class="l01-path-name">AB · <span lang="zh-CN">解析基线</span><span lang="en">Analytical baseline</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">检查输运模型求得的矩</span><span lang="en">Identify the moments supplied by transport</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\mathbf m_j^{\rm AB}=(n_j,\Gamma_j),\qquad u_{z,j}=\Gamma_j/n_j,\quad j=2,3</span><p><span lang="zh-CN">基线传播库存与定向流，得到的两个量只够确定数密度与平均法向速度。求均速所需一阶矩不等于求热运动所需的中心二阶矩。</span><span lang="en">The baseline propagates number and signed flux. Their ratio gives mean normal velocity. These two observables cannot recover the centered second moments needed for thermal motion.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-aball">(11∗)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">标量温度所需的三个方向</span><span lang="en">Three velocity components</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">AB</span><span class="l01-node-title"><span lang="zh-CN">区分法向温度与三维标量温度</span><span lang="en">Distinguish a normal temperature from the three-dimensional scalar</span></span></summary>
   <div class="l01-body"><span class="l01-equation">T_{zz,j}=\frac{m_j}{e}(\langle v_z^2\rangle-u_{z,j}^2),\qquad T_j=\tfrac13(T_{xx,j}+T_{yy,j}+T_{zz,j})</span><p><span lang="zh-CN">一个法向二阶矩仅给上式的最后一个加数。保持相同的法向分布并增加横向速度方差，数密度、法向通量和法向温度都保持原值，标量温度却改变。</span><span lang="en">A normal second moment supplies only the last summand. Holding the normal distribution fixed while increasing transverse variance leaves density, normal flux and normal temperature unchanged but changes the scalar temperature.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">标量温度所需的三个方向</span><span lang="en">Three velocity components</span></a></div></div>
   </details>
   </div>
   <div class="l01-path" data-model="TS"><span class="l01-path-name">TS · <span lang="zh-CN">轨迹修正半解析模型</span><span lang="en">Trajectory-corrected model</span></span>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">合并零阶矩和一阶矩</span><span lang="en">Combine the zeroth and first moments</span></span></summary>
   <div class="l01-body"><span class="l01-equation">\mathbf m_j=(n_j,\Gamma_j),\quad\mathbf m_j^{\rm TS}=\omega_j\mathbf m_{j,\rm ref}+\alpha_j(1-\omega_j)\mathbf m_{j,\rm kin}</span><p><span lang="zh-CN">对密度与通量使用相同的补给权重和柱归一化，保持两者对应于同一混合群。物理格输入反馈场；与 PIC 对比时，两个矩分别进行相同的格心投影。</span><span lang="en">Use the same replenishment and column-normalization factors for number and flux so both describe the same mixture. Physical-cell inventories enter the field solve. When comparing to PIC, project each moment to the same sampling cells.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a href="../formulas.html#l01-eq-turnover">(27)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p3"><span lang="zh-CN">TS 已保存的离子矩</span><span lang="en">Ion moments available in TS</span></a></div></div>
   </details>
   <details class="l01-step">
   <summary><span class="l01-role">TS</span><span class="l01-node-title"><span lang="zh-CN">区分法向温度与三维标量温度</span><span lang="en">Distinguish a normal temperature from the three-dimensional scalar</span></span></summary>
   <div class="l01-body"><span class="l01-equation">T_{zz,j}=\frac{m_j}{e}(\langle v_z^2\rangle-u_{z,j}^2),\qquad T_j=\tfrac13(T_{xx,j}+T_{yy,j}+T_{zz,j})</span><p><span lang="zh-CN">一个法向二阶矩仅给上式的最后一个加数。保持相同的法向分布并增加横向速度方差，数密度、法向通量和法向温度都保持原值，标量温度却改变。</span><span lang="en">A normal second moment supplies only the last summand. Holding the normal distribution fixed while increasing transverse variance leaves density, normal flux and normal temperature unchanged but changes the scalar temperature.</span></p><div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-momentstart">(17)</a></div><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p1"><span lang="zh-CN">每一方向扣去漂移</span><span lang="en">Drift subtraction in each direction</span></a> <a href="#orig-p2"><span lang="zh-CN">PIC 的标量温度</span><span lang="en">PIC scalar temperature</span></a> <a href="#orig-p3"><span lang="zh-CN">TS 已保存的离子矩</span><span lang="en">Ion moments available in TS</span></a></div></div>
   </details>
   </div>
   </div>
   <div class="l01-results"><strong><span lang="zh-CN">结果与论文对应</span><span lang="en">Results and manuscript correspondence</span></strong>
   <div class="l01-end" data-model="AB">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">AB · 标量温度的闭合限制</span><span lang="en">AB · Scalar-temperature closure limit</span></span><span class="l01-node-title"><span lang="zh-CN">终点：两种分子离子的标量热电压缺少闭合</span><span lang="en">Endpoint: the molecular scalar temperatures are unclosed</span></span><span class="l01-equation">T_j=\frac{m_j}{3e}\big[\operatorname{Var}_j(v_x)+\operatorname{Var}_j(v_y)+\operatorname{Var}_j(v_z)\big],\qquad j=2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">式（17）的热矩定义确定了需要的量。AB 的余辉输运式（11）仅给密度与通量，两项横向速度方差没有给定；公共输运系数所用的气体热电压不能当作分子温度结果。本式是定义，标量输出缺失。</span><span lang="en">The energy moment in Eq. (17) identifies what is needed. AB transport in Eq. (11) delivers density and flux but lacks transverse velocity variances. The gas thermal voltage used for transport supplies no molecular temperature prediction. The displayed equation is a definition; the scalar output is missing.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-a1"><span lang="zh-CN">标量温度所需的三个方向</span><span lang="en">Three velocity components</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-aball">(11∗)</a> <a href="../formulas.html#l01-eq-momentstart">(17)</a><a class="l01-compare-link" href="#l01-off-m-temperature-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   <div class="l01-end" data-model="TS">
   <details>
   <summary><span class="l01-role"><span lang="zh-CN">TS · 标量温度的闭合限制</span><span lang="en">TS · Scalar-temperature closure limit</span></span><span class="l01-node-title"><span lang="zh-CN">终点：两种分子离子的标量热电压缺少闭合</span><span lang="en">Endpoint: the molecular scalar temperatures are unclosed</span></span><span class="l01-equation">T_j=\frac{m_j}{3e}\big[\operatorname{Var}_j(v_x)+\operatorname{Var}_j(v_y)+\operatorname{Var}_j(v_z)\big],\qquad j=2,3</span></summary>
   <div class="l01-body"><p><span lang="zh-CN">式（15）仅对密度与一阶流作补给匹配。关光时的法向二阶矩不足以计算后续横向方差。因此该式是三维热矩的定义，论文没有两种分子离子的 TS 标量温度解。</span><span lang="en">Eq. (15) matches only density and normal flux. A switch-off normal second moment cannot determine the subsequent transverse variances. The displayed equation defines the scalar moment; the paper has no TS scalar-temperature solution for either molecular ion.</span></p><div class="l01-algebra"><span lang="zh-CN">展开原始演算</span><span lang="en">Algebra notes (Chinese)</span> <a href="#orig-p3"><span lang="zh-CN">TS 已保存的离子矩</span><span lang="en">Ion moments available in TS</span></a></div></div>
   </details>
   <div class="l01-paper"><span lang="zh-CN">论文依据</span><span lang="en">Manuscript</span> <a href="../formulas.html#l01-eq-ionmix">(15∗)</a> <a href="../formulas.html#l01-eq-momentstart">(17)</a><a class="l01-compare-link" href="#l01-off-m-temperature-comparison"><span lang="zh-CN">查看互动图 ↓</span><span lang="en">Compare with PIC ↓</span></a></div>
   </div>
   </div></div></div></section>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-off-m-temperature-comparison:

.. rubric:: PIC comparison · PIC 互动对比

.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.css">
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/topic-pic.js"></script>
   <div id="l01-explorer" data-fields="TH2,TH3" data-stage="off" data-window="full" data-time-ns="300" data-atlas="../formulas.html" data-diagnostics="../diagnostics.html"></div>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/explorer.js"></script>

.. _l01-off-m-temperature-edge:

1. Inherited inventory · 关光接续
----------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Measure afterglow time τ from switch-off. The gas and ions keep their switch-off inventory and velocities. Direct photon and surface sources stop, but a primary born before switch-off can still undergo its first collision. Its flight age must fall between τ and τ+tL.

.. container:: ap-lang ap-lang-zh

   以关光为余辉时间 τ 的零点，保留关光前的气相粒子库存和速度。直接光生和表面发射停止，但光生初级电子仍可首次碰撞。其出生早于关光、晚于开光，故飞行年龄介于 τ 与 τ+tL 之间。


.. math::

   \tau=t-t_L,\qquad S_{j,\rm rem}=Q\sigma_2b_j\int_\tau^{t_L+\tau}K(z,a)\,da.

.. _l01-off-m-temperature-mix:

2. TS ion feedback · 离子反馈
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   TS restarts from physical-cell number, momentum and normal second moment, follows directed survivors, and assigns scattered particles to ambipolar transport. After ions respond, update the field from their density and wall loss. Combine molecular near-wall supply and the kinetic moments with one weight per species; normalize to preserve its column inventory. The proton supply weight is zero.

.. container:: ap-lang ap-lang-zh

   TS 从物理网格内的数、动量和法向二阶矩接续，跟踪定向存活群，将散射群纳入双极输运。离子可响应后，用离子密度和入壁流更新场。分子离子的近壁补给和动理学矩按物种加权，归一化保持柱库存；质子的补给权重为零。


.. math::

   \mathbf m_j=(n_j,\Gamma_j),\qquad\mathbf m_j^{\rm TS}=\omega_j\mathbf m_{j,\rm ref}+\alpha_j(1-\omega_j)\mathbf m_{j,\rm kin},\quad\omega_p=0.

.. _l01-off-m-temperature-temp:

3. Thermal moment · 热运动矩
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Thermal voltage is the kinetic-energy trace about the mean drift, divided by three and expressed per unit charge. Compute the zeroth, vector first and total squared-speed moments from the same distribution. A broad pair of counterpropagating beams can have zero mean drift and finite scalar temperature.

.. container:: ap-lang ap-lang-zh

   热电压由相对于平均漂移的速度方差迹求得，再按三个自由度和元电荷换算。零阶矩、矢量一阶矩和速率平方矩须取自同一分布。两束反向运动的粒子可有零净漂移而标量温度有限。


.. math::

   T_s=\frac{m_s}{3e}\left[\frac{\int|\mathbf v|^2 f_s\,d^3v}{n_s}-\left|\frac{\int\mathbf v f_s\,d^3v}{n_s}\right|^2\right].

.. _l01-off-m-temperature-tmol:

4. Missing transverse energy · 横向能量
----------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Consider two distributions with the same normal speeds and different transverse spreads. They have identical number, normal flux and normal second moment but different total thermal energies. The illuminated trajectory data can give normal variance; the afterglow also omits evolution of the two transverse variances. A molecular scalar temperature therefore has no closed AB/TS value here.

.. container:: ap-lang ap-lang-zh

   设两种分布的法向速度相同、横向展宽不同。数密度、法向流和法向二阶矩完全一致，三维热能却不同。开光轨道可给出法向方差；余辉同样没有推进两个横向方差。因此这里不能闭合两种分子离子的标量温度。


.. math::

   T_{zz}=(m_s/e)(\langle v_z^2\rangle-u_z^2),\qquad T_s=(T_{xx}+T_{yy}+T_{zz})/3.

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   Adding two equal and opposite transverse velocities changes the deposited thermal energy without changing the normal density or flux. Full three-component particle diagnostics would distinguish the two populations.

.. container:: ap-lang ap-lang-zh

   增加两个等权反向的横向速度会改变热能，同时保持法向密度、通量不变；完整三维粒子速度诊断才可区分两者。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 温度矩条件</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mo minsize="1.2em" maxsize="1.2em">(</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><msub><mi>&#x027E9;</mi><mi>s</mi></msub><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><msub><mi>&#x027E9;</mi><mi>s</mi></msub><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo minsize="1.2em" maxsize="1.2em">)</mo></mrow></math></div><div lang="zh-CN"><p>H₂⁺ 和 H₃⁺ 各自的标量温度需要三向速度方差。相同密度和平均法向速度可以对应不同的随机动能。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">所需输入</span> 标量温度所需的三个方向</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mn>3</mn><mi>e</mi><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>m</mi><mi>s</mi></msub><munder><mo>&#x02211;</mo><mrow><mi>&#x003B1;</mi><mo>&#x0003D;</mo><mi>x</mi><mo>&#x0002C;</mo><mi>y</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></munder><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msubsup><mi>v</mi><mi>&#x003B1;</mi><mn>2</mn></msubsup><msub><mi>&#x027E9;</mi><mi>s</mi></msub><mo>&#x02212;</mo><mi>&#x027E8;</mi><msub><mi>v</mi><mi>&#x003B1;</mi></msub><msubsup><mi>&#x027E9;</mi><mi>s</mi><mn>2</mn></msubsup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><p>图中的 PIC 按同一区域、同一时刻累加三向速度矩并扣去平均流速。有效样本不足的格心保留为空。</p></div></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 两种分子离子的标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>T</mi><mrow><mi>x</mi><mi>x</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>y</mi><mi>y</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>z</mi><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mn>3</mn><mo>&#x0002C;</mo><mspace width="1em" /><mi>s</mi><mo>&#x0003D;</mo><mn>2</mn><mo>&#x0002C;</mo><mn>3</mn></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>T</mi><mrow><mi>x</mi><mi>x</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>y</mi><mi>y</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>z</mi><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mn>3</mn><mo>&#x0002C;</mo><mspace width="1em" /><mi>s</mi><mo>&#x0003D;</mo><mn>2</mn><mo>&#x0002C;</mo><mn>3</mn></mrow></math></div><p>下标 2、3 为 H₂⁺、H₃⁺。可从 PIC 的三维速度矩求两物种温度，AB 和 TS 正式曲线均缺少这一诊断。原专题有限平板的热模型采用独立的边界与能量假设。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">确定热矩</span> 每一方向扣去漂移</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi>&#x003B1;</mi><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mfrac><mrow><msub><mi>M</mi><mrow><mn>2</mn><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mi>s</mi></msub></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msubsup><mi>J</mi><mrow><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow><mn>2</mn></msubsup></mrow><mrow><msubsup><mi>n</mi><mi>s</mi><mn>2</mn></msubsup></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi>&#x003B1;</mi><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mfrac><mrow><msub><mi>M</mi><mrow><mn>2</mn><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mi>s</mi></msub></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msubsup><mi>J</mi><mrow><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow><mn>2</mn></msubsup></mrow><mrow><msubsup><mi>n</mi><mi>s</mi><mn>2</mn></msubsup></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><p>每个方向都需要该物种的同格心数目、一阶与二阶矩。法向漂移不能确定切向随机动能，反应放热也不能单独确定平动与内激发之间的分配。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">对照同格心</span> PIC 的标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>s</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mi>&#x027E8;</mi><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>s</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mi>&#x027E8;</mi><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><p>与原温度诊断一致，仅显示有效粒子数达到 10 的格心。无粒子或统计量不足时显示缺测。</p></div></details></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">核对已知状态</span> TS 已保存的离子矩</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0002C;</mo><msub><mi>J</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0002C;</mo><msub><mi>J</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>近壁的加速与吸收具有方向性。将法向温度复制到 x、y 会另加各向同性假设，不能作为正式标量温度。AB 对气温与扩散率的输入亦不足以重建局地分子平动温度。</p></div></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800
.. Contributor: OpenAI Codex 2026-12-01 20:21 +0800

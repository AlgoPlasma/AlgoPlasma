Illuminated electron scalar temperature · 开光阶段电子标量温度
========================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How do the gas-born and emitted electrons, with different drifts, set a single local scalar temperature?**

.. container:: ap-lang ap-lang-zh

   **气生与壁射电子有不同漂移，怎样由两群得到一个局地标量温度？**

.. container:: ap-lang ap-lang-en

   Thermal voltage is k_B T/e in volts. Here nₛ weights one species, mₛ is its mass, and the brackets are particle-weighted velocity averages. T_g in a thermal-moment expression is converted from kelvin to volts. The mask emits an outgoing half-Maxwellian at thermal voltage V_s with number flux Γ₀. v_T is its one-component velocity scale, m_e the electron mass, and n_w⁺ the surface density of that outgoing population. N₀ is the locally predicted gas-ion background.

.. container:: ap-lang ap-lang-zh

   热电压为 k_B T/e（V）。nₛ 是该物种密度，mₛ 为其质量，尖括号是按粒子数加权的速度平均。热矩中的气体温度须从开尔文换成热电压。 掩模出射半麦氏分布，热电压为 V_s，数通量为 Γ₀；v_T 是单个分量的速度尺度，m_e 为电子质量，n_w⁺ 是出射半群的表面密度。N₀ 为局地气相离子背景。

**Manuscript equations · 论文式号**　:ref:`Eq. (9∗) <l01-eq-temp>`, :ref:`Eq. (21) <l01-eq-heatmemory>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-on-e-temperature-temp">Thermal moment · 热运动矩</a></li><li><a href="#l01-on-e-temperature-etemp">Two populations · 两群能量</a></li><li><a href="#l01-on-e-temperature-return">Transported thermal pressure · 热压输运</a></li></ol></nav>



.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.css">
   <div class="l01-map-frame"><div class="l01-map-bar"><strong><span lang="zh-CN">AB 与 TS 推导思维导图</span><span lang="en">AB and TS derivation map</span></strong><button type="button" class="l01-zoom-out" aria-label="Zoom out">−</button><button type="button" class="l01-center"><span lang="zh-CN">回到起点</span><span lang="en">Center</span></button><button type="button" class="l01-zoom-in" aria-label="Zoom in">+</button></div><div class="l01-map-viewport" tabindex="0"><svg role="group" aria-label="AB and TS derivation branches"></svg></div><div class="l01-node-content"></div><a class="l01-read-formula"><span lang="zh-CN">完整节点</span><span lang="en">Original Chinese notes</span></a></div>
   <script type="application/json" class="l01-map-data">{"note":"AB 在各高度取 3 eV。TS 从气体光生和掩膜发射两群的三维速度矩求标量温度；反鞘形成以后，计入电子飞行所经历的时变电场，以及建立瞬间热量差的输运。","nodes":[{"id":"root","label":"电子标量温度","x":0,"y":0,"branch":"TS"},{"id":"a0","label":"AB · 开光电子温度","x":-298,"y":0,"branch":"AB"},{"id":"a1","label":"掩膜发射的热速度","x":-569,"y":-115,"branch":"AB"},{"id":"a2","label":"出射方向与谱宽","x":-840,"y":-115,"branch":"AB"},{"id":"a3","label":"同一尺度推广到所有高度","x":-569,"y":0,"branch":"AB"},{"id":"a4","label":"PIC 怎样读取标量温度","x":-569,"y":115,"branch":"AB"},{"id":"a5","label":"初始真空与统计阈值","x":-840,"y":115,"branch":"AB"},{"id":"p0","label":"TS · 两源热矩与建立期的热量差","x":298,"y":0,"branch":"TS"},{"id":"p1","label":"从速度矩扣除定向漂移","x":569,"y":-57,"branch":"TS"},{"id":"p2","label":"气相电子的速度矩","x":840,"y":-115,"branch":"TS"},{"id":"p3","label":"穿过时变反鞘的发射电子","x":840,"y":0,"branch":"TS"},{"id":"p4","label":"保留鞘建立时的热矩","x":569,"y":115,"branch":"TS"},{"id":"p5","label":"散射、逃出光斑与热量损失","x":840,"y":115,"branch":"TS"}],"edges":[["root","a0"],["a0","a1"],["a1","a2"],["a0","a3"],["a0","a4"],["a4","a5"],["root","p0"],["p0","p1"],["p1","p2"],["p1","p3"],["p0","p4"],["p4","p5"]]}</script>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-on-e-temperature-temp:

1. Thermal moment · 热运动矩
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Thermal voltage is the kinetic-energy trace about the mean drift, divided by three and expressed per unit charge. Compute the zeroth, vector first and total squared-speed moments from the same distribution. A broad pair of counterpropagating beams can have zero mean drift and finite scalar temperature.

.. container:: ap-lang ap-lang-zh

   热电压由相对于平均漂移的速度方差迹求得，再按三个自由度和元电荷换算。零阶矩、矢量一阶矩和速率平方矩须取自同一分布。两束反向运动的粒子可有零净漂移而标量温度有限。


.. math::

   T_s=\frac{m_s}{3e}\left[\frac{\int|\mathbf v|^2 f_s\,d^3v}{n_s}-\left|\frac{\int\mathbf v f_s\,d^3v}{n_s}\right|^2\right].

.. _l01-on-e-temperature-etemp:

2. Two populations · 两群能量
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   AB assigns the emission voltage across the illuminated column. TS combines gas and wall moments and removes the directed energy. At collective onset carry the old-minus-new thermal pressure as a residual that spreads and relaxes. Dividing this residual by the moment population N preserves the matching temperature at onset.

.. container:: ap-lang ap-lang-zh

   AB 在开光时全柱取发射温度。TS 合并气生和壁射两群的速度矩，再扣除定向能。集体响应建立时，将前后两种闭合的热压差作为余项，按扩散与损失传播。用矩的粒子数 N 作分母，保证衔接时刻的温度连续。


.. math::

   T_e^{\rm AB}=V_s,\quad T_e^{\rm TS}=\frac{Q_v}{3N}-\frac{m_e}{3e}|\mathbf J/N|^2+\frac{K_T}{N},\quad K_{T0}=N(t_c)[T_e(t_c)-T_{\rm mom}(t_c)].

.. _l01-on-e-temperature-return:

3. Transporting the matching pressure · 传递衔接热压
--------------------------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Let f be the sum of gas-born and wall-emitted distributions. Form N, the vector number flux J and the energy moment Q_v by quadrature. Compute the instantaneous central thermal moment T_mom first. It can differ from the previous closure at t_c, before any particles have had time to lose energy.

.. container:: ap-lang ap-lang-zh

   令 f 为气生和壁射两群分布之和。对速度求积得到数密度 N、矢量数通量 J 和能量矩 Q_v。先计算瞬时中心热矩 T_mom。由于闭合方式切换，即使来不及发生能量损失，t_c 处的新旧热矩也可能不等。

.. math::

   N=\int f\,d^3v,\quad \mathbf J=\int\mathbf v f\,d^3v,\quad Q_v=\frac{m_e}{e}\int |\mathbf v|^2 f\,d^3v,\quad T_{\rm mom}=\frac{Q_v}{3N}-\frac{m_e}{3e}\left|\mathbf J/N\right|^2.

.. container:: ap-lang ap-lang-en

   Multiply the mismatch by N to obtain a pressure-like residual K_T (V m⁻³). Over Δt it spreads with the cold-electron displacement variance σ², including finite-aperture loss through the operator 𝒜, and decays with the collisional energy-loss frequency ν_ε. The observable T_e adds the surviving residual per particle to T_mom.

.. container:: ap-lang ap-lang-zh

   将温度差乘 N 得到热压余项 K_T（V m⁻³）。经过 Δt，余项随冷电子位移方差 σ² 展宽，算子 𝒜 还计入有限条带的损失；碰撞能损率 ν_ε 使余项衰减。最后用每个粒子分得的剩余热压修正 T_mom。

.. math::

   K_T(t_c)=N(t_c)[T_e(t_c^-)-T_{\rm mom}(t_c)],\quad K_T(t)=e^{-\nu_\epsilon\Delta t}\mathcal A_{\sigma^2/2}K_T(t_c),\quad T_e=T_{\rm mom}+K_T/N.

.. container:: ap-lang ap-lang-en

   At 10 ns the first millimeter supplies 72% of the PIC electron-column weight. The density-weighted mean absolute temperature errors over 0–20 mm are 4.11 eV for AB and 0.68 eV for TS. Weighting only by sampled thickness gives 15.58 and 2.05 eV. Thus a reader can distinguish agreement in the dense surface layer from agreement across height. :doc:`Benchmark diagnostics <../diagnostics>`.

.. container:: ap-lang ap-lang-zh

   在 10 ns，最靠壁的 1 mm 占 PIC 电子柱库存权重的 72%。0–20 mm 的温度绝对差按电子库存加权，AB 和 TS 分别为 4.11 与 0.68 eV；若仅按交叠厚度加权，则分别为 15.58 与 2.05 eV。两组误差分别侧重电子密集的壁层和全高度。:doc:`论文算例诊断 <../diagnostics>`。

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   At the matching time the residual restores the preceding thermal voltage exactly. The zeroth moment N, drift numerator and energy numerator must all use the same two populations.

.. container:: ap-lang ap-lang-zh

   在衔接时刻，热压余项恰好恢复前一分支的温度。零阶矩 N、漂移分子与能量分子都必须来自同一组粒子。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 开光电子温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mi mathvariant="normal">AB</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>T</mi><mn>0</mn></msub><mo>&#x0003D;</mo><mn>3</mn><mtext>&#x000A0;</mtext><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">V</mi></mrow></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mi mathvariant="normal">AB</mi></msubsup><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>T</mi><mn>0</mn></msub><mo>&#x0003D;</mo><mn>3</mn><mtext>&#x000A0;</mtext><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">V</mi></mrow></mrow></math></div><p>t 从点亮时算起，Tₚ = 100 ns。温度以 kBT 的电子伏特数表示。3 eV 来自掩膜光电子的给定发射能量尺度，AB 将其作为当地单温电子群的闭合值。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">确定温度尺度</span> 掩膜发射的热速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>v</mi><mi>T</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mi>e</mi><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>v</mi><mi>T</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><mi>e</mi><msub><mi>V</mi><mi>s</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>e</mi></msub></mrow></msqrt></mrow></math></div><p>mₑ 为电子质量，e 为正的元电荷。Vₛ 是能量尺度所对应的电压数值。它与掩膜相对于周围等离子体的浮置电位是两个独立的量。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">识别谱宽</span> 出射方向与谱宽</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mrow><mi mathvariant="normal">o</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0221D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><msubsup><mi>v</mi><mi>T</mi><mn>2</mn></msubsup><mo stretchy="false">&#x00029;</mo></mrow></msup><mtext>&#x000A0;</mtext><mtext>&#x000A0;</mtext><mo stretchy="false">&#x00028;</mo><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mrow><mi mathvariant="normal">o</mi><mi mathvariant="normal">u</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x0221D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>2</mn><msubsup><mi>v</mi><mi>T</mi><mn>2</mn></msubsup><mo stretchy="false">&#x00029;</mo></mrow></msup><mtext>&#x000A0;</mtext><mtext>&#x000A0;</mtext><mo stretchy="false">&#x00028;</mo><msub><mi>v</mi><mi>z</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>AB 从发射谱参数选取 3 eV。若对只含出射、带有净漂移的半空间分布直接求三向中心方差，所得值还取决于速度截断。因此将 3 eV 用于整个气体区域是额外的物理近似。</p></div></details></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">确定空间形状</span> 同一尺度推广到所有高度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msubsup><mi>T</mi><mi>e</mi><mi mathvariant="normal">AB</mi></msubsup><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msubsup><mi>T</mi><mi>e</mi><mi mathvariant="normal">AB</mi></msubsup><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><p>气相快电子可能占有相当的随机动能。AB 没有单独求各高度快、慢群的数目份额和能量，因此无法给出体区温升的空间梯度。以 10 ns 的完整中央柱剖面即可看出这一点。</p></div></details><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">对应可测量的量</span> PIC 怎样读取标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><msub><mi>m</mi><mi>e</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac></mstyle><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>e</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mstyle displaystyle="false" scriptlevel="0"><mfrac><mrow><msub><mi>m</mi><mi>e</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac></mstyle><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>相同高度、相同时刻、相同取样宽度下比较标量温度。第二项包含三个漂移分量；仅扣除法向漂移会将横向有序能量计入温度。</p></div><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">识别无定义点</span> 初始真空与统计阈值</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>0</mn></mrow></math></div><p>PIC 点按有效粒子数至少 10 筛选。粒子不足只影响该点的检验。从开光的第一个有电子时刻开始，AB 才有温度值。</p></div></details></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 两源热矩与建立期的热量差</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>e</mi></msub><mo>&#x0003D;</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo>&#x0002B;</mo><mi>K</mi><mo>&#x0002F;</mo><mi>N</mi><mspace width="2em" /><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0003E;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>e</mi></msub><mo>&#x0003D;</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo>&#x0002B;</mo><mi>K</mi><mo>&#x0002F;</mo><mi>N</mi><mspace width="2em" /><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x0003E;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>本算例 t_c≈3.415 ns。t≤t_c 用早期气相、壁面与剩余冷电子的速度矩估计，t=0 的真空温度无定义。温度用三向中心矩，体区热电子可使其显著高于 3 eV。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">求混合热矩</span> 从速度矩扣除定向漂移</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>Q</mi><mi>g</mi></msub><mo>&#x0002B;</mo><msub><mi>Q</mi><mi>w</mi></msub></mrow><mrow><mn>3</mn><mi>N</mi></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msub><mi>m</mi><mi>e</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><msup><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007C;</mo><mfrac><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>g</mi></msub><mo>&#x0002B;</mo><msub><mi mathvariant="bold-italic">J</mi><mi>w</mi></msub></mrow><mrow><mi>N</mi></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mn>2</mn></msup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>Q</mi><mi>g</mi></msub><mo>&#x0002B;</mo><msub><mi>Q</mi><mi>w</mi></msub></mrow><mrow><mn>3</mn><mi>N</mi></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msub><mi>m</mi><mi>e</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><msup><mrow><mo stretchy="true" fence="true" form="prefix">&#x0007C;</mo><mfrac><mrow><msub><mi mathvariant="bold-italic">J</mi><mi>g</mi></msub><mo>&#x0002B;</mo><msub><mi mathvariant="bold-italic">J</mi><mi>w</mi></msub></mrow><mrow><mi>N</mi></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x0007C;</mo></mrow><mn>2</mn></msup></mrow></math></div><p>N=N_g+N_w，J=∫v f d³v，Q=(mₑ/e)∫|v|² f d³v。该 N、J 用于热矩归一，独立密度与电子净流各自采用相应的闭合。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">累计气体出生与碰撞</span> 气相电子的速度矩</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>M</mi><mi>g</mi></msub><mo stretchy="false">[</mo><mi>P</mi><mo stretchy="false">]</mo><mo>&#x0003D;</mo><munderover><mo>&#x02211;</mo><mrow><mi>k</mi><mo>&#x0003D;</mo><mn>0</mn></mrow><mrow><mn>7</mn></mrow></munderover><mo>&#x0222B;</mo><mi>P</mi><mo stretchy="false">&#x00028;</mo><mi mathvariant="bold-italic">v</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><msubsup><mi>N</mi><mi>g</mi><mrow><mo stretchy="false">&#x00028;</mo><mi>k</mi><mo stretchy="false">&#x00029;</mo></mrow></msubsup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>M</mi><mi>g</mi></msub><mo stretchy="false">[</mo><mi>P</mi><mo stretchy="false">]</mo><mo>&#x0003D;</mo><munderover><mo>&#x02211;</mo><mrow><mi>k</mi><mo>&#x0003D;</mo><mn>0</mn></mrow><mrow><mn>7</mn></mrow></munderover><mo>&#x0222B;</mo><mi>P</mi><mo stretchy="false">&#x00028;</mo><mi mathvariant="bold-italic">v</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><msubsup><mi>N</mi><mi>g</mi><mrow><mo stretchy="false">&#x00028;</mo><mi>k</mi><mo stretchy="false">&#x00029;</mo></mrow></msubsup></mrow></math></div><p>在三条光生通道输出的出生速度谱上，考虑有限源宽、氢气碰撞、横向运动和几何可达性。令 P 取 1、v、(mₑ/e)|v|² 即得到所需的零、一、二阶原始矩。</p></div></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">计算金属发射群</span> 穿过时变反鞘的发射电子</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B4;</mi><mi>w</mi><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>z</mi></msubsup><mo stretchy="false">[</mo><mi>h</mi><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>h</mi><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mspace width="0.167em" /><mi>d</mi><mi>s</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>&#x003B4;</mi><mi>w</mi><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>z</mi></msubsup><mo stretchy="false">[</mo><mi>h</mi><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><mi>h</mi><mo stretchy="false">&#x00028;</mo><mi>s</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mspace width="0.167em" /><mi>d</mi><mi>s</mi></mrow></math></div><p>h=−∂ψ/∂z，ψ 用壁面温标 V_s=3 V 归一。参考飞行时间由瞬时轨道求得，出生时间须非负。通过群的 Maxwell 权重乘 exp(−δw)，折返群沿用冻结轨道；同时保留方向散射和有限发射面积。</p></div></details></details><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">接续早期温度</span> 保留鞘建立时的热矩</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>K</mi><mn>0</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>N</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">[</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">l</mi><mi mathvariant="normal">y</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>K</mi><mn>0</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>N</mi><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">[</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">e</mi><mi mathvariant="normal">a</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">l</mi><mi mathvariant="normal">y</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x02212;</mo><msub><mi>T</mi><mrow><mi mathvariant="normal">s</mi><mi mathvariant="normal">r</mi><mi mathvariant="normal">c</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><p>早期按气相未碰撞群、壁射群和剩余冷群的原始矩求 T_early。剩余冷群取可用密度扣去热群和壁群后的非负部分；当这些群的估计超过可用库存时，热矩按实际贡献的总数重新归一并标为条件延拓。</p></div><details id="orig-p5" class="l01-branch"><summary><span class="l01-edge">传播热矩差</span> 散射、逃出光斑与热量损失</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>K</mi><mo>&#x0003D;</mo><msub><mi>A</mi><mi>&#x027C2;</mi></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C3;</mi><mo stretchy="false">&#x00029;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>&#x003B5;</mi></msub><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x02212;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></msup><mspace width="0.167em" /><msub><mi mathvariant="script">K</mi><mrow><mi>&#x003C3;</mi></mrow></msub><msub><mi>K</mi><mn>0</mn></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>K</mi><mo>&#x0003D;</mo><msub><mi>A</mi><mi>&#x027C2;</mi></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C3;</mi><mo stretchy="false">&#x00029;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>&#x003B5;</mi></msub><mo stretchy="false">&#x00028;</mo><mi>t</mi><mo>&#x02212;</mo><msub><mi>t</mi><mi>c</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></msup><mspace width="0.167em" /><msub><mi mathvariant="script">K</mi><mrow><mi>&#x003C3;</mi></mrow></msub><msub><mi>K</mi><mn>0</mn></msub></mrow></math></div><p>A⊥ 为 Gaussian 光斑在横向展宽后的中央窗口留存比例，𝒦 为半空间 Gaussian 差核积分。法向位移方差 σ²=2v_T²[Δt−(1−e^(−ν_mΔt))/ν_m]/ν_m；ν_m≈1.60×10⁸ s⁻¹，能损率 ν_ε≈4.50×10⁶ s⁻¹，均来自 3 eV 低能群的氢气碰撞输入。</p></div></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800

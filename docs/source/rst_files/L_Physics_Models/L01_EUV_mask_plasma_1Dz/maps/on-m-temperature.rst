Molecular-ion temperature during illumination · 开光阶段分子离子标量温度
========================================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **Can the illuminated ion trajectories determine both molecular scalar temperatures?**

.. container:: ap-lang ap-lang-zh

   **开光离子轨道是否足以确定两种分子离子的标量温度？**

.. container:: ap-lang ap-lang-en

   Thermal voltage is k_B T/e in volts. Here nₛ weights one species, mₛ is its mass, and the brackets are particle-weighted velocity averages. T_g in a thermal-moment expression is converted from kelvin to volts. TS uses the ion mass m_j, positive elementary charge e, orbit position Z and speed V. The element dℬ counts reaction-weighted births per area. χ_j counts survivors of species j, W_i is the dimensionless deposition weight and Δz_i is cell thickness.

.. container:: ap-lang ap-lang-zh

   热电压为 k_B T/e（V）。nₛ 是该物种密度，mₛ 为其质量，尖括号是按粒子数加权的速度平均。热矩中的气体温度须从开尔文换成热电压。 TS 中 m_j 为离子质量，e 为正元电荷，Z、V 为轨迹位置与速度。dℬ 表示每单位面积的反应加权出生数，χ_j 挑选终态 j 的存活者，W_i 是无量纲格心沉积权重，Δz_i 是格厚。

**Manuscript equations · 论文式号**　:ref:`Eq. (17) <l01-eq-momentstart>`, :ref:`Eq. (4∗) <l01-eq-raymom>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-on-m-temperature-mom">Number and flux · 数与流</a></li><li><a href="#l01-on-m-temperature-ray">TS trajectories · 受力轨道</a></li><li><a href="#l01-on-m-temperature-temp">Thermal moment · 热运动矩</a></li><li><a href="#l01-on-m-temperature-tmol">Missing transverse energy · 横向能量</a></li></ol></nav>



.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.css">
   <div class="l01-map-frame"><div class="l01-map-bar"><strong><span lang="zh-CN">AB 与 TS 推导思维导图</span><span lang="en">AB and TS derivation map</span></strong><button type="button" class="l01-zoom-out" aria-label="Zoom out">−</button><button type="button" class="l01-center"><span lang="zh-CN">回到起点</span><span lang="en">Center</span></button><button type="button" class="l01-zoom-in" aria-label="Zoom in">+</button></div><div class="l01-map-viewport" tabindex="0"><svg role="group" aria-label="AB and TS derivation branches"></svg></div><div class="l01-node-content"></div><a class="l01-read-formula"><span lang="zh-CN">完整节点</span><span lang="en">Original Chinese notes</span></a></div>
   <script type="application/json" class="l01-map-data">{"note":"A、F′ 均无正式标量温度曲线。F′ 的开光分子离子轨道有法向二阶矩；缺少切向中心矩，不能从它还原三维标量温度。","nodes":[{"id":"root","label":"分子离子标量温度","x":0,"y":0,"branch":"TS"},{"id":"a0","label":"AB · A 的温度矩条件","x":-298,"y":0,"branch":"AB"},{"id":"a1","label":"标量温度所需的三个方向","x":-569,"y":0,"branch":"AB"},{"id":"p0","label":"TS · 两种分子离子的标量温度","x":298,"y":0,"branch":"TS"},{"id":"p1","label":"每一方向扣去漂移","x":569,"y":-57,"branch":"TS"},{"id":"p2","label":"PIC 的标量温度","x":840,"y":-57,"branch":"TS"},{"id":"p3","label":"TS 已保存的离子矩","x":569,"y":57,"branch":"TS"}],"edges":[["root","a0"],["a0","a1"],["root","p0"],["p0","p1"],["p1","p2"],["p0","p3"]]}</script>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-on-m-temperature-mom:

1. Number and flux · 数与流
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Start with the species distribution f. Integrating over velocity counts particles. Multiplying by signed normal velocity before integration counts the net number crossing a plane per area per second. Divide the two moments only in populated cells.

.. container:: ap-lang ap-lang-zh

   从物种分布 f 出发，速度积分计数粒子。先乘带符号的法向速度再积分，得到单位面积、单位时间的净过面数。只在密度非零处用两者相除求平均速度。


.. math::

   n_s=\int f_s\,d^3v,\qquad \Gamma_s=\int v_zf_s\,d^3v,\qquad u_s=\Gamma_s/n_s.

.. _l01-on-m-temperature-ray:

2. TS trajectories · 受力轨道
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   Release a weighted birth at its actual position and time. TS integrates acceleration in the ion-driving field, removes the ion at first wall contact and follows the new molecular species after conversion. Deposit the surviving particle count and momentum with the same cell weights; compression of trajectories changes density without creating particles.

.. container:: ap-lang ap-lang-zh

   按实际位置和时刻释放出生权重。TS 用离子驱动场积分加速度，首次撞壁即移除，转化后继续跟踪子离子。用相同格心权重沉积存活数与动量，轨道聚拢会提高密度而不产生粒子。


.. math::

   \dot Z=V,\quad \dot V=eE_z/m_j,\qquad (n_{j,i},\Gamma_{j,i})=\frac{1}{\Delta z_i}\int\chi_jW_i(Z)(1,V)\,d\mathcal B.

.. _l01-on-m-temperature-temp:

3. Thermal moment · 热运动矩
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Thermal voltage is the kinetic-energy trace about the mean drift, divided by three and expressed per unit charge. Compute the zeroth, vector first and total squared-speed moments from the same distribution. A broad pair of counterpropagating beams can have zero mean drift and finite scalar temperature.

.. container:: ap-lang ap-lang-zh

   热电压由相对于平均漂移的速度方差迹求得，再按三个自由度和元电荷换算。零阶矩、矢量一阶矩和速率平方矩须取自同一分布。两束反向运动的粒子可有零净漂移而标量温度有限。


.. math::

   T_s=\frac{m_s}{3e}\left[\frac{\int|\mathbf v|^2 f_s\,d^3v}{n_s}-\left|\frac{\int\mathbf v f_s\,d^3v}{n_s}\right|^2\right].

.. _l01-on-m-temperature-tmol:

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

   Holding the complete z distribution fixed while increasing transverse spread changes Tₛ but leaves n, Γ and Tzz unchanged. The missing variances are not encoded in the deposited moments.

.. container:: ap-lang ap-lang-zh

   固定完整法向速度分布而增大横向展宽，Tₛ 会改变，n、Γ 和 Tzz 均不变。这两个缺失的方差无法从已沉积矩反演。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. In these source notes A denotes AB and F′ denotes TS. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。原图的 A、F′ 分别对应论文 AB、TS，节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · A 的温度矩条件</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mo minsize="1.2em" maxsize="1.2em">(</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><msub><mi>&#x027E9;</mi><mi>s</mi></msub><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><msub><mi>&#x027E9;</mi><mi>s</mi></msub><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo minsize="1.2em" maxsize="1.2em">)</mo></mrow></math></div><div lang="zh-CN"><p>H₂⁺ 和 H₃⁺ 各自的标量温度需要三向速度方差。相同密度和平均法向速度可以对应不同的随机动能。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">所需输入</span> 标量温度所需的三个方向</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mn>3</mn><mi>e</mi><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>m</mi><mi>s</mi></msub><munder><mo>&#x02211;</mo><mrow><mi>&#x003B1;</mi><mo>&#x0003D;</mo><mi>x</mi><mo>&#x0002C;</mo><mi>y</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></munder><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msubsup><mi>v</mi><mi>&#x003B1;</mi><mn>2</mn></msubsup><msub><mi>&#x027E9;</mi><mi>s</mi></msub><mo>&#x02212;</mo><mi>&#x027E8;</mi><msub><mi>v</mi><mi>&#x003B1;</mi></msub><msubsup><mi>&#x027E9;</mi><mi>s</mi><mn>2</mn></msubsup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><p>图中的 PIC 按同一区域、同一时刻累加三向速度矩并扣去平均流速。有效样本不足的格心保留为空。</p></div></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 两种分子离子的标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>T</mi><mrow><mi>x</mi><mi>x</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>y</mi><mi>y</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>z</mi><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mn>3</mn><mo>&#x0002C;</mo><mspace width="1em" /><mi>s</mi><mo>&#x0003D;</mo><mn>2</mn><mo>&#x0002C;</mo><mn>3</mn></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>T</mi><mrow><mi>x</mi><mi>x</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>y</mi><mi>y</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>z</mi><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mn>3</mn><mo>&#x0002C;</mo><mspace width="1em" /><mi>s</mi><mo>&#x0003D;</mo><mn>2</mn><mo>&#x0002C;</mo><mn>3</mn></mrow></math></div><p>下标 2、3 为 H₂⁺、H₃⁺。可从 PIC 的三维速度矩求两物种温度，A 和 F′ 正式曲线均缺少这一诊断。原专题有限平板的热模型采用独立的边界与能量假设。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">确定热矩</span> 每一方向扣去漂移</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi>&#x003B1;</mi><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mfrac><mrow><msub><mi>M</mi><mrow><mn>2</mn><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mi>s</mi></msub></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msubsup><mi>J</mi><mrow><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow><mn>2</mn></msubsup></mrow><mrow><msubsup><mi>n</mi><mi>s</mi><mn>2</mn></msubsup></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi>&#x003B1;</mi><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mfrac><mrow><msub><mi>M</mi><mrow><mn>2</mn><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mi>s</mi></msub></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msubsup><mi>J</mi><mrow><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow><mn>2</mn></msubsup></mrow><mrow><msubsup><mi>n</mi><mi>s</mi><mn>2</mn></msubsup></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><p>每个方向都需要该物种的同格心数目、一阶与二阶矩。法向漂移不能确定切向随机动能，反应放热也不能单独确定平动与内激发之间的分配。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">对照同格心</span> PIC 的标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>s</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mi>&#x027E8;</mi><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>s</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mi>&#x027E8;</mi><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><p>与原温度诊断一致，仅显示有效粒子数达到 10 的格心。无粒子或统计量不足时显示缺测。</p></div></details></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">核对已知状态</span> F′ 已保存的离子矩</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0002C;</mo><msub><mi>J</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002C;</mo><msub><mi>M</mi><mrow><mn>2</mn><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0002C;</mo><msub><mi>J</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002C;</mo><msub><mi>M</mi><mrow><mn>2</mn><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>近壁的加速与吸收具有方向性。将法向温度复制到 x、y 会另加各向同性假设，不能作为正式标量温度。A 对气温与扩散率的输入亦不足以重建局地分子平动温度。</p></div></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800

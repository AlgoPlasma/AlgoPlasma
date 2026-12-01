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
   <div class="l01-map-frame"><div class="l01-map-bar"><strong><span lang="zh-CN">AB 与 TS 推导思维导图</span><span lang="en">AB and TS derivation map</span></strong><button type="button" class="l01-zoom-out" aria-label="Zoom out">−</button><button type="button" class="l01-center"><span lang="zh-CN">回到起点</span><span lang="en">Center</span></button><button type="button" class="l01-zoom-in" aria-label="Zoom in">+</button></div><div class="l01-map-viewport" tabindex="0"><svg role="group" aria-label="AB and TS derivation branches"></svg></div><div class="l01-node-content"></div><a class="l01-read-formula"><span lang="zh-CN">完整节点</span><span lang="en">Original Chinese notes</span></a></div>
   <script type="application/json" class="l01-map-data">{"note":"A、F′ 均无正式标量温度曲线。余辉反馈只传递分子离子库存与一阶法向矩；初始的法向二阶矩不能给出当前的三维热能。","nodes":[{"id":"root","label":"分子离子标量温度","x":0,"y":0,"branch":"TS"},{"id":"a0","label":"AB · A 的温度矩条件","x":-298,"y":0,"branch":"AB"},{"id":"a1","label":"标量温度所需的三个方向","x":-569,"y":0,"branch":"AB"},{"id":"p0","label":"TS · 两种分子离子的标量温度","x":298,"y":0,"branch":"TS"},{"id":"p1","label":"每一方向扣去漂移","x":569,"y":-57,"branch":"TS"},{"id":"p2","label":"PIC 的标量温度","x":840,"y":-57,"branch":"TS"},{"id":"p3","label":"TS 已保存的离子矩","x":569,"y":57,"branch":"TS"}],"edges":[["root","a0"],["a0","a1"],["root","p0"],["p0","p1"],["p1","p2"],["p0","p3"]]}</script>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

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

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. In these source notes A denotes AB and F′ denotes TS. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。原图的 A、F′ 分别对应论文 AB、TS，节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · A 的温度矩条件</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mo minsize="1.2em" maxsize="1.2em">(</mo><mi>&#x027E8;</mi><msup><mi>v</mi><mn>2</mn></msup><msub><mi>&#x027E9;</mi><mi>s</mi></msub><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><msub><mi>&#x027E9;</mi><mi>s</mi></msub><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo minsize="1.2em" maxsize="1.2em">)</mo></mrow></math></div><div lang="zh-CN"><p>H₂⁺ 和 H₃⁺ 各自的标量温度需要三向速度方差。相同密度和平均法向速度可以对应不同的随机动能。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">所需输入</span> 标量温度所需的三个方向</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mn>3</mn><mi>e</mi><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>m</mi><mi>s</mi></msub><munder><mo>&#x02211;</mo><mrow><mi>&#x003B1;</mi><mo>&#x0003D;</mo><mi>x</mi><mo>&#x0002C;</mo><mi>y</mi><mo>&#x0002C;</mo><mi>z</mi></mrow></munder><mo stretchy="false">&#x00028;</mo><mi>&#x027E8;</mi><msubsup><mi>v</mi><mi>&#x003B1;</mi><mn>2</mn></msubsup><msub><mi>&#x027E9;</mi><mi>s</mi></msub><mo>&#x02212;</mo><mi>&#x027E8;</mi><msub><mi>v</mi><mi>&#x003B1;</mi></msub><msubsup><mi>&#x027E9;</mi><mi>s</mi><mn>2</mn></msubsup><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><p>图中的 PIC 按同一区域、同一时刻累加三向速度矩并扣去平均流速。有效样本不足的格心保留为空。</p></div></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 两种分子离子的标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>T</mi><mrow><mi>x</mi><mi>x</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>y</mi><mi>y</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>z</mi><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mn>3</mn><mo>&#x0002C;</mo><mspace width="1em" /><mi>s</mi><mo>&#x0003D;</mo><mn>2</mn><mo>&#x0002C;</mo><mn>3</mn></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><msub><mi>T</mi><mrow><mi>x</mi><mi>x</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>y</mi><mi>y</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>T</mi><mrow><mi>z</mi><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mn>3</mn><mo>&#x0002C;</mo><mspace width="1em" /><mi>s</mi><mo>&#x0003D;</mo><mn>2</mn><mo>&#x0002C;</mo><mn>3</mn></mrow></math></div><p>下标 2、3 为 H₂⁺、H₃⁺。可从 PIC 的三维速度矩求两物种温度，A 和 F′ 正式曲线均缺少这一诊断。原专题有限平板的热模型采用独立的边界与能量假设。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">确定热矩</span> 每一方向扣去漂移</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi>&#x003B1;</mi><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mfrac><mrow><msub><mi>M</mi><mrow><mn>2</mn><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mi>s</mi></msub></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msubsup><mi>J</mi><mrow><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow><mn>2</mn></msubsup></mrow><mrow><msubsup><mi>n</mi><mi>s</mi><mn>2</mn></msubsup></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>T</mi><mrow><mi>&#x003B1;</mi><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mfrac><mrow><msub><mi>M</mi><mrow><mn>2</mn><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mi>s</mi></msub></mrow></mfrac><mo>&#x02212;</mo><mfrac><mrow><msubsup><mi>J</mi><mrow><mi>&#x003B1;</mi><mo>&#x0002C;</mo><mi>s</mi></mrow><mn>2</mn></msubsup></mrow><mrow><msubsup><mi>n</mi><mi>s</mi><mn>2</mn></msubsup></mrow></mfrac><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><p>每个方向都需要该物种的同格心数目、一阶与二阶矩。法向漂移不能确定切向随机动能，反应放热也不能单独确定平动与内激发之间的分配。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">对照同格心</span> PIC 的标量温度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>s</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mi>&#x027E8;</mi><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>T</mi><mi>s</mi><mrow><mi mathvariant="normal">P</mi><mi mathvariant="normal">I</mi><mi mathvariant="normal">C</mi></mrow></msubsup><mo>&#x0003D;</mo><mfrac><mrow><msub><mi>m</mi><mi>s</mi></msub></mrow><mrow><mn>3</mn><mi>e</mi></mrow></mfrac><mrow><mo stretchy="true" fence="true" form="prefix">&#x00028;</mo><mi>&#x027E8;</mi><mo stretchy="false">&#x0007C;</mo><mi mathvariant="bold-italic">v</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mi>&#x027E9;</mi><mo>&#x02212;</mo><mo stretchy="false">&#x0007C;</mo><mi>&#x027E8;</mi><mi mathvariant="bold-italic">v</mi><mi>&#x027E9;</mi><msup><mo stretchy="false">&#x0007C;</mo><mn>2</mn></msup><mo stretchy="true" fence="true" form="postfix">&#x00029;</mo></mrow></mrow></math></div><p>与原温度诊断一致，仅显示有效粒子数达到 10 的格心。无粒子或统计量不足时显示缺测。</p></div></details></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">核对已知状态</span> F′ 已保存的离子矩</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0002C;</mo><msub><mi>J</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0002C;</mo><msub><mi>J</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>近壁的加速与吸收具有方向性。将法向温度复制到 x、y 会另加各向同性假设，不能作为正式标量温度。A 对气温与扩散率的输入亦不足以重建局地分子平动温度。</p></div></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800

Afterglow proton velocity and flux · 关光余辉质子法向速度
==============================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **Why can an absorbing wall carry finite proton flux while the extrapolated density is small?**

.. container:: ap-lang ap-lang-zh

   **吸收壁附近密度很低时，为何质子通量仍可有限？**

.. container:: ap-lang ap-lang-en

   τ=t−t_L is time since the pulse ends. ν_m is the momentum relaxation frequency, μ the effective mobility, H the integrated diffusivity (m²), D=dH/dτ the diffusivity (m² s⁻¹), and ξ a source height. AB imposes an absorbing plane at z=0 on the half-space transport kernels. Here fₛ is a velocity distribution, nₛ number per m³, Γₛ signed number flux (m⁻² s⁻¹), uₛ mean normal speed (m s⁻¹) and v_z the signed normal component of an individual velocity. The components of m_j are density and signed number flux. ω_j is a molecular near-wall mixing weight and α_j a column-inventory normalization. The kinetic and replenishing populations must use the same area and time window.

.. container:: ap-lang ap-lang-zh

   τ=t−t_L 是关光后时间，ν_m 为动量弛豫频率，μ 为有效迁移率，H 是积累扩散量（m²），D=dH/dτ 为扩散系数（m² s⁻¹），ξ 为源高度。AB 在半空间核的 z=0 处设吸收平板。 fₛ 是速度分布，nₛ 为数密度（m⁻³），Γₛ 为有号数通量（m⁻² s⁻¹），uₛ 是平均法向速度（m s⁻¹），v_z 是单粒子的有号法向速度。 m_j 的两个分量为数密度和法向有号数通量；ω_j 为分子离子近壁补给权重，α_j 为保持柱库存的归一化因子。轨道群和补给群须取同一面积和时间窗。

**Manuscript equations · 论文式号**　:ref:`Eq. (11∗) <l01-eq-aball>`, :ref:`Eq. (15∗) <l01-eq-ionmix>`, :ref:`Eq. (25) <l01-eq-cxtags>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-off-p-velocity-mom">Number and flux · 数与流</a></li><li><a href="#l01-off-p-velocity-edge">Inherited inventory · 关光接续</a></li><li><a href="#l01-off-p-velocity-history">Reaction histories · 反应标签</a></li><li><a href="#l01-off-p-velocity-darkflux">AB afterglow flux · 余辉通量</a></li><li><a href="#l01-off-p-velocity-mix">TS ion feedback · 离子反馈</a></li></ol></nav>



.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.css">
   <div class="l01-map-frame"><div class="l01-map-bar"><strong><span lang="zh-CN">AB 与 TS 推导思维导图</span><span lang="en">AB and TS derivation map</span></strong><button type="button" class="l01-zoom-out" aria-label="Zoom out">−</button><button type="button" class="l01-center"><span lang="zh-CN">回到起点</span><span lang="en">Center</span></button><button type="button" class="l01-zoom-in" aria-label="Zoom in">+</button></div><div class="l01-map-viewport" tabindex="0"><svg role="group" aria-label="AB and TS derivation branches"></svg></div><div class="l01-node-content"></div><a class="l01-read-formula"><span lang="zh-CN">完整节点</span><span lang="en">Original Chinese notes</span></a></div>
   <script type="application/json" class="l01-map-data">{"note":"速度比值相同。TS 继承 100 ns 时的开光反鞘轨道，加上散射和物种转化；约 126.08 ns 起用电子与离子的反馈场重新推进。","nodes":[{"id":"root","label":"质子法向速度","x":0,"y":0,"branch":"TS"},{"id":"a0","label":"AB · 余辉质子的法向速度","x":-298,"y":0,"branch":"AB"},{"id":"a1","label":"仍为 H⁺ 的反冲组","x":-569,"y":-115,"branch":"AB"},{"id":"a2","label":"单个反冲组的运动","x":-840,"y":-172,"branch":"AB"},{"id":"a3","label":"吸收壁与镜像传播","x":-840,"y":-57,"branch":"AB"},{"id":"a4","label":"全部质子的扩散通量","x":-569,"y":57,"branch":"AB"},{"id":"a5","label":"余辉扩散如何建立","x":-840,"y":57,"branch":"AB"},{"id":"a6","label":"近壁速度为何失准","x":-569,"y":172,"branch":"AB"},{"id":"p0","label":"TS · 质子法向速度","x":298,"y":0,"branch":"TS"},{"id":"p1","label":"定向轨道、随机化离子与余辉新生源","x":569,"y":-57,"branch":"TS"},{"id":"p2","label":"100 ns 时每个离子群的初值","x":840,"y":-115,"branch":"TS"},{"id":"p3","label":"早期鞘场与随后的反馈","x":840,"y":0,"branch":"TS"},{"id":"p4","label":"从物理库存投影到 PIC 格心","x":569,"y":115,"branch":"TS"},{"id":"p5","label":"电荷交换与质子的定向存活","x":840,"y":115,"branch":"TS"}],"edges":[["root","a0"],["a0","a1"],["a1","a2"],["a1","a3"],["a0","a4"],["a4","a5"],["a0","a6"],["root","p0"],["p0","p1"],["p1","p2"],["p1","p3"],["p0","p4"],["p4","p5"]]}</script>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-off-p-velocity-mom:

1. Number and flux · 数与流
------------------------------------------------

.. container:: ap-lang ap-lang-en

   Start with the species distribution f. Integrating over velocity counts particles. Multiplying by signed normal velocity before integration counts the net number crossing a plane per area per second. Divide the two moments only in populated cells.

.. container:: ap-lang ap-lang-zh

   从物种分布 f 出发，速度积分计数粒子。先乘带符号的法向速度再积分，得到单位面积、单位时间的净过面数。只在密度非零处用两者相除求平均速度。


.. math::

   n_s=\int f_s\,d^3v,\qquad \Gamma_s=\int v_zf_s\,d^3v,\qquad u_s=\Gamma_s/n_s.

.. _l01-off-p-velocity-edge:

2. Inherited inventory · 关光接续
----------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Measure afterglow time τ from switch-off. The gas and ions keep their switch-off inventory and velocities. Direct photon and surface sources stop, but a primary born before switch-off can still undergo its first collision. Its flight age must fall between τ and τ+tL.

.. container:: ap-lang ap-lang-zh

   以关光为余辉时间 τ 的零点，保留关光前的气相粒子库存和速度。直接光生和表面发射停止，但光生初级电子仍可首次碰撞。其出生早于关光、晚于开光，故飞行年龄介于 τ 与 τ+tL 之间。


.. math::

   \tau=t-t_L,\qquad S_{j,\rm rem}=Q\sigma_2b_j\int_\tau^{t_L+\tau}K(z,a)\,da.

.. _l01-off-p-velocity-history:

3. Reaction histories · 反应标签
--------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Apply the survival factor to the molecular parent inventory and transfer its complement to H₃⁺. For each new residual birth, use only the transport time left after that birth. Direct recoil protons lose directed speed by drag and may exchange charge; the newly formed H₂⁺ can in turn convert to H₃⁺. The three reaction tags sum to one.

.. container:: ap-lang ap-lang-zh

   给原有母分子离子乘存活因子，其余转入 H₃⁺。每个延迟新生项只传播其出生后剩余的时长。反冲质子受阻减速后可交换电荷，生成的 H₂⁺ 还可转为 H₃⁺。三种终态标签概率之和为一。


.. math::

   p_p=e^{-\int_0^\tau c_x(s)ds},\quad p_2=\int_0^\tau c_x(s)p_p(s)e^{-\nu(\tau-s)}\,ds,\quad p_3=1-p_p-p_2.

.. _l01-off-p-velocity-darkflux:

4. AB afterglow flux · 余辉通量
------------------------------------------------------

.. container:: ap-lang ap-lang-en

   AB adds a directed survivor flux to a flux down the density gradient; D is the derivative of H. For a direct recoil packet the surviving directed speed is damped by drag. Its directed term requires the even image kernel; density uses the odd one. The ratio can be large near an absorbing wall as density tends to zero.

.. container:: ap-lang ap-lang-zh

   AB 通量由存活的定向流与逆密度梯度的扩散流构成，D 为 H 的导数。直接反冲群的定向速度随阻力衰减；定向通量含偶镜像核，而密度含奇镜像核。在吸收壁附近密度趋零，速度比可变得很大。


.. math::

   D=dH/d\tau,\quad K_+=G_H(z-\xi)+G_H(z+\xi),\quad \Gamma_j^b=e^{-\nu_m\tau}[C(\tau)\mathbf J_L^b]_j-D\partial_z n_j^b,\quad u_j=\Gamma_j/n_j.

.. _l01-off-p-velocity-mix:

5. TS ion feedback · 离子反馈
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   TS restarts from physical-cell number, momentum and normal second moment, follows directed survivors, and assigns scattered particles to ambipolar transport. After ions respond, update the field from their density and wall loss. Combine molecular near-wall supply and the kinetic moments with one weight per species; normalize to preserve its column inventory. The proton supply weight is zero.

.. container:: ap-lang ap-lang-zh

   TS 从物理网格内的数、动量和法向二阶矩接续，跟踪定向存活群，将散射群纳入双极输运。离子可响应后，用离子密度和入壁流更新场。分子离子的近壁补给和动理学矩按物种加权，归一化保持柱库存；质子的补给权重为零。


.. math::

   \mathbf m_j=(n_j,\Gamma_j),\qquad\mathbf m_j^{\rm TS}=\omega_j\mathbf m_{j,\rm ref}+\alpha_j(1-\omega_j)\mathbf m_{j,\rm kin},\quad\omega_p=0.

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   At the mathematical absorbing surface n=0, so a finite one-way flux cannot be divided by the surface density to obtain a mean velocity. Compare at the first physical cell instead.

.. container:: ap-lang ap-lang-zh

   理想吸收边界上 n=0，有限的单向入壁流无法除以壁面密度求漂移；速度应在首个物理网格内比较。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · 余辉质子的法向速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msubsup><mi>&#x00393;</mi><mi>r</mi><mrow><mi mathvariant="normal">d</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">r</mi></mrow></msubsup><mo>&#x02212;</mo><mi>D</mi><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>n</mi><mi>p</mi></msub></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mi>p</mi></msub><mo>&#x0003D;</mo><mfrac><mrow><msubsup><mi>&#x00393;</mi><mi>r</mi><mrow><mi mathvariant="normal">d</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">r</mi></mrow></msubsup><mo>&#x02212;</mo><mi>D</mi><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>n</mi><mi>p</mi></msub></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub></mrow></mfrac></mrow></math></div><p>τ = t − T，T = 100 ns。速度取当地的净粒子通量除以质子总密度 nₚ = nᵣ + nₛ，每项随 z 和 τ 变化。旧的快电子仍可经首次碰撞生成慢质子；这些质子贡献于 nₚ 和扩散通量。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">传播定向通量</span> 仍为 H⁺ 的反冲组</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>&#x00393;</mi><mi>r</mi><mrow><mi mathvariant="normal">d</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">r</mi></mrow></msubsup><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>v</mi></munder><msub><mi>P</mi><mi>v</mi></msub><mspace width="0.167em" /><msub><mi>v</mi><mrow><mi>z</mi><mn>0</mn></mrow></msub><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mi>v</mi></msub><mi>&#x003C4;</mi></mrow></msup></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>&#x00393;</mi><mi>r</mi><mrow><mi mathvariant="normal">d</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">r</mi></mrow></msubsup><mo>&#x0003D;</mo><munder><mo>&#x02211;</mo><mi>v</mi></munder><msub><mi>P</mi><mi>v</mi></msub><mspace width="0.167em" /><msub><mi>v</mi><mrow><mi>z</mi><mn>0</mn></mrow></msub><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mi>v</mi></msub><mi>&#x003C4;</mi></mrow></msup></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mspace width="2em" /><mrow /><mo>&#x000D7;</mo><msub><mi>X</mi><mi>v</mi></msub><mo stretchy="false">&#x00028;</mo><msubsup><mi>K</mi><mi>H</mi><mo>&#x0002B;</mo></msubsup><msub><mi>F</mi><mi>v</mi></msub><mo stretchy="false">&#x00029;</mo><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo></mrow></math></div><p>Fᵥ(ξ) = Bᵥ(ξ − d_z)，其中 Bᵥ 是该速度组开光末的密度，已含出生通道和样本权重。Xᵥ 为横向位移和光斑展宽后仍落入中央柱的归一权重。H 为余辉扩散面积。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">随年龄减速</span> 单个反冲组的运动</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>d</mi><mi>z</mi></msub><mo>&#x0003D;</mo><msub><mi>v</mi><mrow><mi>z</mi><mn>0</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mi>v</mi></msub><mi>&#x003C4;</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003B3;</mi><mi>v</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>d</mi><mi>z</mi></msub><mo>&#x0003D;</mo><msub><mi>v</mi><mrow><mi>z</mi><mn>0</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mi>v</mi></msub><mi>&#x003C4;</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003B3;</mi><mi>v</mi></msub></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mi>v</mi></msub><mo>&#x0003D;</mo><mi>exp</mi><mo stretchy="false">[</mo><mo>&#x02212;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x003C4;</mi></msubsup><msub><mi>k</mi><mrow><mi mathvariant="normal">c</mi><mi mathvariant="normal">x</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><msub><mi>E</mi><mn>0</mn></msub><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mn>2</mn><msub><mi>&#x003B3;</mi><mi>v</mi></msub><mi>u</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>u</mi><mo stretchy="false">]</mo></mrow></math></div><p>γᵥ 为含中性气体质量比的动量转移率。k_cx = n_g σ_cx(E) v 是 H⁺ + H₂ → H + H₂⁺ 的反应频率。开光末按 Pᵥ = 1 初始化，各组随时间经历不同的交换率。</p></div></details><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">施加半空间边界</span> 吸收壁与镜像传播</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msubsup><mi>K</mi><mi>q</mi><mi>&#x000B1;</mi></msubsup><mi>f</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mo>&#x0221E;</mo></msubsup><mo stretchy="false">[</mo><msub><mi>G</mi><mi>q</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x02212;</mo><mi>&#x003BE;</mi><mo stretchy="false">&#x00029;</mo><mi>&#x000B1;</mi><msub><mi>G</mi><mi>q</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002B;</mo><mi>&#x003BE;</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mi>f</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003BE;</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>&#x003BE;</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mo stretchy="false">&#x00028;</mo><msubsup><mi>K</mi><mi>q</mi><mi>&#x000B1;</mi></msubsup><mi>f</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mo>&#x0221E;</mo></msubsup><mo stretchy="false">[</mo><msub><mi>G</mi><mi>q</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x02212;</mo><mi>&#x003BE;</mi><mo stretchy="false">&#x00029;</mo><mi>&#x000B1;</mi><msub><mi>G</mi><mi>q</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002B;</mo><mi>&#x003BE;</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mi>f</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003BE;</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>&#x003BE;</mi></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>G</mi><mi>q</mi></msub><mo stretchy="false">&#x00028;</mo><mi>y</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msup><mi>y</mi><mn>2</mn></msup><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mn>4</mn><mi>q</mi><mo stretchy="false">&#x00029;</mo></mrow></msup><mo>&#x0002F;</mo><msqrt><mrow><mn>4</mn><mi>&#x003C0;</mi><mi>q</mi></mrow></msqrt></mrow></math></div><p>q 是以 m² 计的扩散面积。两个核分别作用于相应的密度和有向通量权重。密度在掩膜处取零，而粒子可流入掩膜。远处采用半空间开放延拓。</p></div></details></details><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">传播梯度通量</span> 全部质子的扩散通量</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>&#x00393;</mi><mi>p</mi><mrow><mi mathvariant="normal">d</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">f</mi></mrow></msubsup><mo>&#x0003D;</mo><mo>&#x02212;</mo><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><msub><mo>&#x02202;</mo><mi>z</mi></msub><mo stretchy="false">[</mo><msub><mi>n</mi><mi>r</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><msub><mi>n</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>&#x00393;</mi><mi>p</mi><mrow><mi mathvariant="normal">d</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">f</mi></mrow></msubsup><mo>&#x0003D;</mo><mo>&#x02212;</mo><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><msub><mo>&#x02202;</mo><mi>z</mi></msub><mo stretchy="false">[</mo><msub><mi>n</mi><mi>r</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><msub><mi>n</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo></mrow></math></div><p>nᵣ 由反冲各组的 PᵥXᵥK⁻Fᵥ 加总；nₛ 同时包括开光末库存和先前产生的电子在余辉的剩余首碰源。对这些密度传播式求空间导数。</p></div><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">求扩散系数</span> 余辉扩散如何建立</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><msub><mi>&#x003BC;</mi><mi>i</mi></msub><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x003C4;</mi></msubsup><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo>&#x02212;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo></mrow></msup><mo stretchy="false">[</mo><msub><mi>&#x00398;</mi><mi>i</mi></msub><mo>&#x0002B;</mo><msub><mi>&#x00398;</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mspace width="0.167em" /><mi>d</mi><mi>u</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><msub><mi>&#x003BC;</mi><mi>i</mi></msub><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x003C4;</mi></msubsup><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mi>m</mi></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo>&#x02212;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo></mrow></msup><mo stretchy="false">[</mo><msub><mi>&#x00398;</mi><mi>i</mi></msub><mo>&#x0002B;</mo><msub><mi>&#x00398;</mi><mi>e</mi></msub><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo><mo stretchy="false">]</mo><mspace width="0.167em" /><mi>d</mi><mi>u</mi></mrow></math></div><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>H</mi><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x003C4;</mi></msubsup><mi>D</mi><mo stretchy="false">&#x00028;</mo><mi>u</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>u</mi></mrow></math></div><p>Θ 表示 kBT/e（伏）。AB 采用 Θᵢ = 0.025852 V、Θₑ(u) = 3 V / (1 + u/t_c)²，冷却时间 t_c = 679.18 ns。共同有效迁移率 μᵢ = 30.0103 m²/(V·s)，动量弛豫频率 νₘ = 1.27584 × 10⁶ s⁻¹。D 的单位是 m²/s，H 的单位是 m²。</p></div></details></details><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">检验近壁范围</span> 近壁速度为何失准</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x0003C;</mo><mn>3</mn><msub><mi>&#x003BB;</mi><mi>D</mi></msub><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>&#x003BB;</mi><mi>D</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><msub><mi>&#x003B5;</mi><mn>0</mn></msub><msub><mi>&#x00398;</mi><mi>e</mi></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mi>e</mi><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></msqrt></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>z</mi><mo>&#x0003C;</mo><mn>3</mn><msub><mi>&#x003BB;</mi><mi>D</mi></msub><mo>&#x0002C;</mo><mspace width="1em" /><msub><mi>&#x003BB;</mi><mi>D</mi></msub><mo>&#x0003D;</mo><msqrt><mrow><msub><mi>&#x003B5;</mi><mn>0</mn></msub><msub><mi>&#x00398;</mi><mi>e</mi></msub><mo>&#x0002F;</mo><mo stretchy="false">&#x00028;</mo><mi>e</mi><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo stretchy="false">&#x00029;</mo></mrow></msqrt></mrow></math></div><p>完整中央柱 300 ns，在 z = 1.936 mm，AB 和 PIC 分别为 −16.39、−16.90 km/s。在 150 ns 最靠壁的格心 z = 0.04055 mm，AB 延拓为 −316.63 km/s，PIC 为 −44.05 km/s。</p><p>AB 用同一归档公式延拓到紧邻壁面的格心，并在图上标出。这个近似只规定到壁损失，对鞘内电场加速与速度分布的截断没有独立求解。</p><p>PIC 的速度是同一取样体内粒子法向速度的一阶矩。完整中央柱和中央窄条分别取样，只比较有效粒子数至少为 10 的格心。图的速度单位为 km/s。</p></div></details></details><details id="orig-p0" class="l01-branch"><summary>TS · 质子法向速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>J</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002F;</mo><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>u</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><msub><mi>J</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002F;</mo><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub></mrow></math></div><p>速度是一阶条件平均，分子与分母必须使用同一存活条件及观测权重。粒子数为零时均速没有定义。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">合并三类库存</span> 定向轨道、随机化离子与余辉新生源</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>n</mi><mi>s</mi><mi>r</mi></msubsup><mo>&#x0003D;</mo><msub><mi>w</mi><mi>s</mi></msub><msub><mi>K</mi><mi>s</mi></msub><mo>&#x0002B;</mo><msub><mi>c</mi><mi>s</mi></msub><msubsup><mi>n</mi><mi>s</mi><mi>b</mi></msubsup><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">p</mi><mi mathvariant="normal">o</mi><mi mathvariant="normal">s</mi><mi mathvariant="normal">t</mi></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>n</mi><mi>s</mi><mi>r</mi></msubsup><mo>&#x0003D;</mo><msub><mi>w</mi><mi>s</mi></msub><msub><mi>K</mi><mi>s</mi></msub><mo>&#x0002B;</mo><msub><mi>c</mi><mi>s</mi></msub><msubsup><mi>n</mi><mi>s</mi><mi>b</mi></msubsup><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">p</mi><mi mathvariant="normal">o</mi><mi mathvariant="normal">s</mi><mi mathvariant="normal">t</mi></mrow></msub></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msubsup><mi>J</mi><mi>s</mi><mi>r</mi></msubsup><mo>&#x0003D;</mo><msub><mi>w</mi><mi>s</mi></msub><msub><mi>L</mi><mi>s</mi></msub><mo>&#x0002B;</mo><msub><mi>c</mi><mi>s</mi></msub><msubsup><mi>J</mi><mi>s</mi><mi>b</mi></msubsup><mo>&#x0002B;</mo><msub><mi>J</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">p</mi><mi mathvariant="normal">o</mi><mi mathvariant="normal">s</mi><mi mathvariant="normal">t</mi></mrow></msub></mrow></math></div><p>K_s、L_s 为未随机化轨道的零、一阶矩，已计入有限光斑横向展宽；暴露在开光鞘的物质按轨道绝对数计，外区还与零场参考传播做密度和速度匹配。</p><p>w_s=P_ss(τ,0)exp(−ν_m,s τ)。转移矩阵 P 包含 H⁺ 电荷交换产生 H₂⁺ 和 H₂⁺ 转化成 H₃⁺。c_s 为该物种随机化库存除以背景参考库存，n_s^b、J_s^b 为去除新生源后的背景形状。post 项为剩余电子首次碰撞产生的粒子及其输运。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">承接开光末分布</span> 100 ns 时每个离子群的初值</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>V</mi><mo accent="true">&#x02015;</mo></mover><mn>0</mn></msub><mo>&#x0003D;</mo><msub><mi>J</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mn>0</mn></mrow></msub><mo>&#x0002F;</mo><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mn>0</mn></mrow></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mover><mi>V</mi><mo accent="true">&#x02015;</mo></mover><mn>0</mn></msub><mo>&#x0003D;</mo><msub><mi>J</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mn>0</mn></mrow></msub><mo>&#x0002F;</mo><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mn>0</mn></mrow></msub></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>V</mi><mn>0</mn></msub><mo>&#x0003D;</mo><msub><mover><mi>V</mi><mo accent="true">&#x02015;</mo></mover><mn>0</mn></msub><mo>&#x0002B;</mo><mi>&#x003B7;</mi><msqrt><mrow><msub><mi>M</mi><mrow><mn>2</mn><mi>z</mi><mo>&#x0002C;</mo><mi>s</mi><mo>&#x0002C;</mo><mn>0</mn></mrow></msub><mo>&#x0002F;</mo><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mn>0</mn></mrow></msub><mo>&#x02212;</mo><msubsup><mover><mi>V</mi><mo accent="true">&#x02015;</mo></mover><mn>0</mn><mn>2</mn></msubsup></mrow></msqrt></mrow></math></div><p>M₂z 是单位体积法向速度平方矩；η 为标准正态随机变量，在计算中用固定求积节点展开。高斯补全保留前两阶法向矩。</p><p>这些初值均由开光阶段的出生与反应轨道计算。在 100 ns 各物种密度和通量按开光末原沉积承接。</p></div></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">由电场更新轨道</span> 早期鞘场与随后的反馈</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="1em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mn>0</mn></msub><mi>V</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="1em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mn>0</mn></msub><mi>V</mi></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><munder><mo>&#x02211;</mo><mi>s</mi></munder><msub><mi>n</mi><mi>s</mi></msub><mo>&#x02212;</mo><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></math></div><p>翻转前按剩余正鞘势退去，在离子响应前用冻结离子近似。随后由三种离子的物理格密度与边界入壁通量求出电子响应和电场，将场送回轨道。重复同一段余辉历程至势与离子密度收敛。</p><p>仍记忆初速度的离子沿特征线运动，数值推进保留 γ₀=1 s⁻¹ 的近零阻尼。粒子首先碰到 z=0 便吸收。这里只在一维代表柱内作场反馈。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mspace width="0.167em" /><msub><mo>&#x02202;</mo><mi>t</mi></msub><msub><mi>E</mi><mi>w</mi></msub><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><munder><mo>&#x02211;</mo><mi>s</mi></munder><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div></div></details></details><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">与格心诊断对齐</span> 从物理库存投影到 PIC 格心</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>n</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>n</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>J</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>J</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><p>S_i 是第 i 个格心的线性沉积形函数。边界半格的权重归最近的格心。Δz_i 是对应物理格的厚度。物理格的库存驱动电场，投影后的格心值与 PIC 的格心诊断对照。</p></div><details id="orig-p5" class="l01-branch"><summary><span class="l01-edge">确定物种权重</span> 电荷交换与质子的定向存活</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>w</mi><mi>p</mi></msub><mo>&#x0003D;</mo><msub><mi>P</mi><mrow><mi>p</mi><mi>p</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo>&#x0002C;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mrow><mi>m</mi><mo>&#x0002C;</mo><mi>p</mi></mrow></msub><mi>&#x003C4;</mi></mrow></msup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>w</mi><mi>p</mi></msub><mo>&#x0003D;</mo><msub><mi>P</mi><mrow><mi>p</mi><mi>p</mi></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>&#x003C4;</mi><mo>&#x0002C;</mo><mn>0</mn><mo stretchy="false">&#x00029;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><msub><mi>&#x003BD;</mi><mrow><mi>m</mi><mo>&#x0002C;</mo><mi>p</mi></mrow></msub><mi>&#x003C4;</mi></mrow></msup></mrow></math></div><p>P_pp 是质子在所给气体中尚未发生电荷交换的化学存活率，按初生反冲能群和气体截面求取。ν_m,p 为热极限质子动量弛豫率。</p><p>未发生电荷转移但已失去原方向的质子计入质子随机化库存。发生电荷交换的新正电荷计入分子离子收支。质子不使用分子离子的负鞘库存更新权重。</p></div></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800

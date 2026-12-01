Fraction of positive ions present as H₃⁺ · 首脉冲H₃⁺占比
======================================================================================================


.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>
   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/maps.css">

:doc:`Formula atlas · 公式总览 <../formulas>` · :doc:`Python interface · Python 接口 <../scripts>` · :doc:`L01 model · 模型入口 <../../L01_EUV_mask_plasma_1Dz>`

.. container:: ap-lang ap-lang-en

   **How much of the total positive charge is carried by H₃⁺?**

.. container:: ap-lang ap-lang-zh

   **总正电荷有多少由 H₃⁺ 携带？**

.. container:: ap-lang ap-lang-en

   w is a signed birth speed; a is the subsequent flight time and S is the outer limit of the optical source. D and M average the surviving ages with weights 1 and w. K is a primary electron’s first-collision probability density, b a channel probability and ν the H₂⁺ conversion rate. AB straight-line transport neglects acceleration during illumination. The components of m_j are density and signed number flux. ω_j is a molecular near-wall mixing weight and α_j a column-inventory normalization. The kinetic and replenishing populations must use the same area and time window.

.. container:: ap-lang ap-lang-zh

   w 是有号出生速度，a 是飞行年龄，S 是光源上界；D、M 分别对存活年龄按 1 与 w 加权平均，K 为初级电子首碰概率密度，b 表示首碰通道概率，ν 为 H₂⁺ 的转化率。AB 开光离子输运忽略加速，采用直线回溯。 m_j 的两个分量为数密度和法向有号数通量；ω_j 为分子离子近壁补给权重，α_j 为保持柱库存的归一化因子。轨道群和补给群须取同一面积和时间窗。

**Manuscript equations · 论文式号**　:ref:`Eq. (3∗) <l01-eq-onions>`, :ref:`Eq. (4∗) <l01-eq-raymom>`, :ref:`Eq. (11∗) <l01-eq-aball>`, :ref:`Eq. (15∗) <l01-eq-ionmix>`.


.. raw:: html

   <nav aria-label="Derivation steps"><ol class="l01-stepnav"><li><a href="#l01-triatomic-fraction-molecule">AB conversion · 分子转化</a></li><li><a href="#l01-triatomic-fraction-ray">TS trajectories · 受力轨道</a></li><li><a href="#l01-triatomic-fraction-history">Reaction histories · 反应标签</a></li><li><a href="#l01-triatomic-fraction-mix">TS ion feedback · 离子反馈</a></li><li><a href="#l01-triatomic-fraction-sum">Charge inventory · 正电库存</a></li><li><a href="#l01-triatomic-fraction-ratio">Composition · 离子占比</a></li></ol></nav>



.. raw:: html

   <link rel="stylesheet" href="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.css">
   <div class="l01-map-frame"><div class="l01-map-bar"><strong><span lang="zh-CN">AB 与 TS 推导思维导图</span><span lang="en">AB and TS derivation map</span></strong><button type="button" class="l01-zoom-out" aria-label="Zoom out">−</button><button type="button" class="l01-center"><span lang="zh-CN">回到起点</span><span lang="en">Center</span></button><button type="button" class="l01-zoom-in" aria-label="Zoom in">+</button></div><div class="l01-map-viewport" tabindex="0"><svg role="group" aria-label="AB and TS derivation branches"></svg></div><div class="l01-node-content"></div><a class="l01-read-formula"><span lang="zh-CN">完整节点</span><span lang="en">Original Chinese notes</span></a></div>
   <script type="application/json" class="l01-map-data">{"note":"AB 与 TS 使用同一占比定义。开光反鞘、余辉轨道和近壁分子补给改变 H₃⁺ 与三种离子的库存，因此比例可以不同。","nodes":[{"id":"root","label":"H₃⁺ 占总正离子的比例","x":0,"y":0,"branch":"TS"},{"id":"a0","label":"AB · H₃⁺ 占总正离子的比例","x":-298,"y":0,"branch":"AB"},{"id":"a1","label":"开光时生成多少 H₃⁺","x":-569,"y":-115,"branch":"AB"},{"id":"a2","label":"母离子的转化概率","x":-840,"y":-172,"branch":"AB"},{"id":"a3","label":"从年龄求有效累积时间","x":-1112,"y":-172,"branch":"AB"},{"id":"a4","label":"余辉中的 H₃⁺","x":-840,"y":-57,"branch":"AB"},{"id":"a5","label":"总正离子密度","x":-569,"y":115,"branch":"AB"},{"id":"a6","label":"从格心库存得到百分数","x":-840,"y":57,"branch":"AB"},{"id":"a7","label":"真空与零占比","x":-840,"y":172,"branch":"AB"},{"id":"p0","label":"TS · H₃⁺ 占总正离子的比例","x":298,"y":0,"branch":"TS"},{"id":"p1","label":"H₂⁺ 转为 H₃⁺ 时的速度","x":569,"y":-115,"branch":"TS"},{"id":"p2","label":"离子从出生点飞到哪里","x":840,"y":-115,"branch":"TS"},{"id":"p3","label":"早期鞘场与随后的反馈","x":569,"y":57,"branch":"TS"},{"id":"p4","label":"负鞘内的分子离子库存更新","x":840,"y":0,"branch":"TS"},{"id":"p5","label":"从物理库存投影到 PIC 格心","x":840,"y":115,"branch":"TS"}],"edges":[["root","a0"],["a0","a1"],["a1","a2"],["a2","a3"],["a1","a4"],["a0","a5"],["a5","a6"],["a5","a7"],["root","p0"],["p0","p1"],["p1","p2"],["p0","p3"],["p3","p4"],["p3","p5"]]}</script>
   <script defer src="../../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/map-reader.js"></script>

.. _l01-triatomic-fraction-molecule:

1. AB conversion · 分子转化
----------------------------------------------

.. container:: ap-lang ap-lang-en

   Molecular parents survive to age a with probability exp(−νa). Their complement has converted to a triatomic ion. Apply the same bookkeeping to slow electron-impact births, which have zero mean birth drift in AB. Adding both densities cancels the conversion terms.

.. container:: ap-lang ap-lang-zh

   二氢离子活到年龄 a 的概率为 exp(−νa)，余下部分转化为三氢离子。首碰的慢离子同样按反应历史计数，在 AB 中平均出生漂移为零。两种分子离子密度相加后，转化项相消。


.. math::

   \frac{n_2}{Q\sigma_2}=D_m^\nu+b_2J_\nu,\qquad \frac{n_3}{Q\sigma_2}=D_m^0-D_m^\nu+b_2(J_0-J_\nu).

.. _l01-triatomic-fraction-ray:

2. TS trajectories · 受力轨道
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   Release a weighted birth at its actual position and time. TS integrates acceleration in the ion-driving field, removes the ion at first wall contact and follows the new molecular species after conversion. Deposit the surviving particle count and momentum with the same cell weights; compression of trajectories changes density without creating particles.

.. container:: ap-lang ap-lang-zh

   按实际位置和时刻释放出生权重。TS 用离子驱动场积分加速度，首次撞壁即移除，转化后继续跟踪子离子。用相同格心权重沉积存活数与动量，轨道聚拢会提高密度而不产生粒子。


.. math::

   \dot Z=V,\quad \dot V=eE_z/m_j,\qquad (n_{j,i},\Gamma_{j,i})=\frac{1}{\Delta z_i}\int\chi_jW_i(Z)(1,V)\,d\mathcal B.

.. _l01-triatomic-fraction-history:

3. Reaction histories · 反应标签
--------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Apply the survival factor to the molecular parent inventory and transfer its complement to H₃⁺. For each new residual birth, use only the transport time left after that birth. Direct recoil protons lose directed speed by drag and may exchange charge; the newly formed H₂⁺ can in turn convert to H₃⁺. The three reaction tags sum to one.

.. container:: ap-lang ap-lang-zh

   给原有母分子离子乘存活因子，其余转入 H₃⁺。每个延迟新生项只传播其出生后剩余的时长。反冲质子受阻减速后可交换电荷，生成的 H₂⁺ 还可转为 H₃⁺。三种终态标签概率之和为一。


.. math::

   p_p=e^{-\int_0^\tau c_x(s)ds},\quad p_2=\int_0^\tau c_x(s)p_p(s)e^{-\nu(\tau-s)}\,ds,\quad p_3=1-p_p-p_2.

.. _l01-triatomic-fraction-mix:

4. TS ion feedback · 离子反馈
--------------------------------------------------

.. container:: ap-lang ap-lang-en

   TS restarts from physical-cell number, momentum and normal second moment, follows directed survivors, and assigns scattered particles to ambipolar transport. After ions respond, update the field from their density and wall loss. Combine molecular near-wall supply and the kinetic moments with one weight per species; normalize to preserve its column inventory. The proton supply weight is zero.

.. container:: ap-lang ap-lang-zh

   TS 从物理网格内的数、动量和法向二阶矩接续，跟踪定向存活群，将散射群纳入双极输运。离子可响应后，用离子密度和入壁流更新场。分子离子的近壁补给和动理学矩按物种加权，归一化保持柱库存；质子的补给权重为零。


.. math::

   \mathbf m_j=(n_j,\Gamma_j),\qquad\mathbf m_j^{\rm TS}=\omega_j\mathbf m_{j,\rm ref}+\alpha_j(1-\omega_j)\mathbf m_{j,\rm kin},\quad\omega_p=0.

.. _l01-triatomic-fraction-sum:

5. Charge inventory · 正电库存
----------------------------------------------------

.. container:: ap-lang ap-lang-en

   Each of the three ions carries one positive elementary charge. Sum their densities at the same location, time and sampling volume. Conversion from H₂⁺ to H₃⁺ removes one parent and adds one child, so conversion alone contributes no net source to this sum.

.. container:: ap-lang ap-lang-zh

   三种正离子均带一个元电荷。应取同一位置、时刻和采样体积的密度求和。H₂⁺ 转为 H₃⁺ 时少一个母离子、多一个子离子，因此转化本身不改变总数。


.. math::

   n_i=n_p+n_2+n_3,\qquad \rho=e(n_i-n_e).

.. _l01-triatomic-fraction-ratio:

6. Composition · 离子占比
------------------------------------------

.. container:: ap-lang ap-lang-en

   Divide the triatomic inventory by the sum of all three ions. In a mixture containing protons this differs from the fraction within molecular ions alone. The ratio is undefined for an empty cell and must lie between zero and one for positive populations.

.. container:: ap-lang ap-lang-zh

   将三氢离子密度除以三种正离子的总密度。有质子时，这与仅在分子离子中求占比不同。空格点无此比值；各密度为正时占比位于零和一之间。


.. math::

   f_3=\frac{n_3}{n_p+n_2+n_3},\qquad 0\le f_3\le1\quad (n_i>0).

Physical check · 物理检验
------------------------------------------

.. container:: ap-lang ap-lang-en

   A pure H₃⁺ population gives one; a nonempty H₂⁺ population with no H₃⁺ gives zero. If densities and charges are given per species, singly charged H₃⁺ counts once, regardless of its mass.

.. container:: ap-lang ap-lang-zh

   纯 H₃⁺ 群占比为一，只有 H₂⁺ 时占比为零。H₃⁺ 虽由三个氢核组成，作为单价离子在电荷占比中只计一次。

Explore the original branches · 展开原导图
--------------------------------------------------------------------------

.. container:: ap-lang ap-lang-en

   Follow a branch to see the original dependencies, intermediate formulas and numerical examples in Chinese. Times or percentages quoted beside sample cells refer to the original preset. The numbered equations above use the current manuscript notation.

.. container:: ap-lang ap-lang-zh

   展开分支可沿原中文导图追溯中间公式、假设和算例。节点中的特定时刻或格点统计取自原算例。若需对照当前论文符号，可用页首式号返回公式总览。


.. raw:: html

   <div class="l01-archive" lang="zh-CN"><details id="orig-a0" class="l01-branch"><summary>AB · H₃⁺ 占总正离子的比例</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mspace width="0.278em" /><mfrac><mrow><msub><mi>n</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><msub><mi>n</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><msub><mi>n</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mspace width="0.278em" /><mfrac><mrow><msub><mi>n</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo></mrow><mrow><msub><mi>n</mi><mi>p</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><msub><mi>n</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002B;</mo><msub><mi>n</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo></mrow></mfrac></mrow></math></div><p>下标 p、2、3 分别表示 H⁺、H₂⁺、H₃⁺。三者均为单价正离子，占比无量纲；图中以百分数表示。分子转化和三种离子不同的输运都可改变当地占比。</p></div><details id="orig-a1" class="l01-branch"><summary><span class="l01-edge">确定分子离子数</span> 开光时生成多少 H₃⁺</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mn>3</mn></msub><mo>&#x0003D;</mo><msub><mi>S</mi><mn>0</mn></msub><mo stretchy="false">[</mo><msub><mi>D</mi><mn>3</mn></msub><mo>&#x0002B;</mo><msub><mi>b</mi><mn>2</mn></msub><msub><mi>J</mi><mn>3</mn></msub><mo stretchy="false">]</mo></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mn>3</mn></msub><mo>&#x0003D;</mo><msub><mi>S</mi><mn>0</mn></msub><mo stretchy="false">[</mo><msub><mi>D</mi><mn>3</mn></msub><mo>&#x0002B;</mo><msub><mi>b</mi><mn>2</mn></msub><msub><mi>J</mi><mn>3</mn></msub><mo stretchy="false">]</mo></mrow></math></div><p>S₀ 是主光电离通道的体积出生率，b₂ 是快电子首次碰撞生成 H₂⁺ 的概率，D₃ 与 J₃ 分别由直接与间接出生的母离子年龄求得，单位均为秒。</p></div><details id="orig-a2" class="l01-branch"><summary><span class="l01-edge">按反应年龄加权</span> 母离子的转化概率</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mrow><mn>2</mn><mo>&#x02192;</mo><mn>3</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="2em" /><mi>&#x003BD;</mi><mo>&#x0003D;</mo><msub><mi>k</mi><mrow><mn>23</mn></mrow></msub><msub><mi>n</mi><mi>g</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mrow><mn>2</mn><mo>&#x02192;</mo><mn>3</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="2em" /><mi>&#x003BD;</mi><mo>&#x0003D;</mo><msub><mi>k</mi><mrow><mn>23</mn></mrow></msub><msub><mi>n</mi><mi>g</mi></msub></mrow></math></div><p>a 为 H₂⁺ 出生后的时间，k₂₃ 为反应速率系数，n_g 为中性氢分子密度。在反应率恒定的近似下，母离子的存留概率满足 dP₂/da=−νP₂，初值 P₂(0)=1。</p></div><details id="orig-a3" class="l01-branch"><summary><span class="l01-edge">累加已转化的粒子</span> 从年龄求有效累积时间</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>F</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>&#x02113;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x02113;</mi></msubsup><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi><mo>&#x0003D;</mo><mi>&#x02113;</mi><mo>&#x02212;</mo><mfrac><mrow><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>&#x02113;</mi></mrow></msup></mrow><mrow><mi>&#x003BD;</mi></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>F</mi><mn>3</mn></msub><mo stretchy="false">&#x00028;</mo><mi>&#x02113;</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msubsup><mo>&#x0222B;</mo><mn>0</mn><mi>&#x02113;</mi></msubsup><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>a</mi><mo>&#x0003D;</mo><mi>&#x02113;</mi><mo>&#x02212;</mo><mfrac><mrow><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>&#x02113;</mi></mrow></msup></mrow><mrow><mi>&#x003BD;</mi></mrow></mfrac></mrow></math></div><p>对直接光电离产生的 H₂⁺，ℓ 取脉冲持续时间与从出生区边界到达观测点的飞行时间中的较小值。对首碰源，还要对电子完成首碰的年龄分布积分。</p></div></details></details><details id="orig-a4" class="l01-branch"><summary><span class="l01-edge">继承关光时的组成</span> 余辉中的 H₃⁺</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mn>3</mn></msub><mo>&#x0003D;</mo><msub><mi>B</mi><mn>3</mn></msub><mo>&#x0002B;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>&#x003C4;</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><msub><mi>B</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi>S</mi><mn>3</mn></msub><mo>&#x0002B;</mo><msub><mi>R</mi><mn>3</mn></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mn>3</mn></msub><mo>&#x0003D;</mo><msub><mi>B</mi><mn>3</mn></msub><mo>&#x0002B;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>&#x003C4;</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><msub><mi>B</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi>S</mi><mn>3</mn></msub><mo>&#x0002B;</mo><msub><mi>R</mi><mn>3</mn></msub></mrow></math></div><p>τ=t−100 ns。B₂、B₃ 由两种分子离子的开光末密度和通量传播而来；S₃ 为关光后由残余首碰出生并转化的分量，R₃ 为直接反冲质子经电荷交换、分子转化后留下的分量。</p></div></details></details><details id="orig-a5" class="l01-branch"><summary><span class="l01-edge">确定全部正离子数</span> 总正离子密度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mi>p</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mn>3</mn></msub></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003D;</mo><msub><mi>n</mi><mi>p</mi></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mn>3</mn></msub></mrow></math></div><p>同理，H⁺ 通过电荷交换转为 H₂⁺ 时仍保留一个正电荷。生成、流入和流出可以改变同一格心的总离子密度。</p></div><details id="orig-a6" class="l01-branch"><summary><span class="l01-edge">对齐空间取样</span> 从格心库存得到百分数</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mn>3</mn></msub><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mspace width="0.278em" /><mfrac><mrow><msub><mi mathvariant="script">N</mi><mn>3</mn></msub></mrow><mrow><msub><mi mathvariant="script">N</mi><mi>p</mi></msub><mo>&#x0002B;</mo><msub><mi mathvariant="script">N</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi mathvariant="script">N</mi><mn>3</mn></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mn>3</mn></msub><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mspace width="0.278em" /><mfrac><mrow><msub><mi mathvariant="script">N</mi><mn>3</mn></msub></mrow><mrow><msub><mi mathvariant="script">N</mi><mi>p</mi></msub><mo>&#x0002B;</mo><msub><mi mathvariant="script">N</mi><mn>2</mn></msub><mo>&#x0002B;</mo><msub><mi mathvariant="script">N</mi><mn>3</mn></msub></mrow></mfrac></mrow></math></div><p>某个横向窗口内，分子和分母同时除以相同体积就得到密度之比。若各子格心的离子总数不同，应按总库存加权，直接平均各子格心的百分数会给出不同结果。</p></div></details><details id="orig-a7" class="l01-branch"><summary><span class="l01-edge">检查分母</span> 真空与零占比</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo>&#x0002C;</mo><mspace width="2em" /><mn>0</mn><mo>&#x02264;</mo><msub><mi>f</mi><mn>3</mn></msub><mo>&#x02264;</mo><mn>100</mn><mi>&#x00025;</mi></mrow></math></div><div lang="zh-CN"><div class="eq detail-formula"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>N</mi><mi mathvariant="normal">AB</mi></msub><mo>&#x0003E;</mo><mn>0</mn><mo>&#x0002C;</mo><mspace width="2em" /><mn>0</mn><mo>&#x02264;</mo><msub><mi>f</mi><mn>3</mn></msub><mo>&#x02264;</mo><mn>100</mn><mi>&#x00025;</mi></mrow></math></div><p>点光前各物种密度均为零。图上只比较分母为正的格心。早期 PIC 若记录了正离子但未记录到 H₃⁺，零值仍是有效的取样结果。</p></div></details></details></details><details id="orig-p0" class="l01-branch"><summary>TS · H₃⁺ 占总正离子的比例</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mfrac><mrow><msub><mi>n</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mn>2</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>f</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0003D;</mo><mn>100</mn><mi>&#x00025;</mi><mfrac><mrow><msub><mi>n</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub></mrow><mrow><msub><mi>n</mi><mrow><mi>p</mi><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mn>2</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub><mo>&#x0002B;</mo><msub><mi>n</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mi>k</mi></mrow></msub></mrow></mfrac></mrow></math></div><p>初始真空时分母为零，占比没有定义。三种离子均带单个正电荷，百分比为该处 H₃⁺ 对正离子总数的份额。</p></div><details id="orig-p1" class="l01-branch"><summary><span class="l01-edge">转化时更换物种</span> H₂⁺ 转为 H₃⁺ 时的速度</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>p</mi><mrow><mn>23</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>r</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003BD;</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>r</mi></mrow></msup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>P</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>a</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>a</mi></mrow></msup><mo>&#x0002C;</mo><mspace width="2em" /><msub><mi>p</mi><mrow><mn>23</mn></mrow></msub><mo stretchy="false">&#x00028;</mo><mi>r</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003BD;</mi><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mi>&#x003BD;</mi><mi>r</mi></mrow></msup></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>V</mi><mrow><mn>3</mn><mo>&#x0002C;</mo><mn>0</mn></mrow></msub><mo>&#x0003D;</mo><msub><mi>V</mi><mn>2</mn></msub><mo stretchy="false">&#x00028;</mo><mi>r</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><mn>2</mn><mo>&#x0002B;</mo><msub><mi>v</mi><mrow><mi mathvariant="normal">r</mi><mi mathvariant="normal">e</mi><mi mathvariant="normal">c</mi></mrow></msub><mi>&#x003BC;</mi></mrow></math></div><p>ν=k₂₃ n_g=2.73×10⁶ s⁻¹。出生年龄为 a 的母离子仍为 H₂⁺ 的概率为 P₂；r 是母离子实际反应的年龄，0&lt;r&lt;a。</p><p>母群与中性分子的质量近似相等。V₂(r)/2 是忽略热中性定向速度后的质心法向速度。μ 是各向同性反冲的法向方向余弦。反应放热 1.73 eV，结合碰撞能与可达内部激发，估计产物平动反冲。转换后轨道使用 H₃⁺ 质量。</p></div><details id="orig-p2" class="l01-branch"><summary><span class="l01-edge">追踪出生轨道</span> 离子从出生点飞到哪里</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="2em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="2em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo stretchy="false">&#x00028;</mo><mi>Z</mi><mo>&#x0002C;</mo><mi>t</mi><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mi>Z</mi><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><mi>&#x003BE;</mi><mo>&#x0002C;</mo><mspace width="2em" /><mi>V</mi><mo stretchy="false">&#x00028;</mo><msub><mi>t</mi><mi>b</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0003D;</mo><msub><mi>v</mi><mrow><mi>z</mi><mo>&#x0002C;</mo><mn>0</mn></mrow></msub></mrow></math></div><p>t_b、ξ、v_z,0 分别是出生时刻、位置和法向初速，m_s 取当前离子种类的质量。初生源覆盖 0–40 mm，20 mm 为取样面；离子可以穿过此面。</p><p>反鞘的时变非均匀电场使靠壁和较高处出生的离子得到不同的冲量。该分支需要数值求轨道并对连续出生求积。</p></div></details></details><details id="orig-p3" class="l01-branch"><summary><span class="l01-edge">由电场更新轨道</span> 早期鞘场与随后的反馈</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="1em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mn>0</mn></msub><mi>V</mi></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><mover><mi>Z</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>V</mi><mo>&#x0002C;</mo><mspace width="1em" /><mover><mi>V</mi><mo>&#x002D9;</mo></mover><mo>&#x0003D;</mo><mi>e</mi><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0002F;</mo><msub><mi>m</mi><mi>s</mi></msub><mo>&#x02212;</mo><msub><mi>&#x003B3;</mi><mn>0</mn></msub><mi>V</mi></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mo>&#x02202;</mo><mi>z</mi></msub><msub><mi>E</mi><mi>z</mi></msub><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><munder><mo>&#x02211;</mo><mi>s</mi></munder><msub><mi>n</mi><mi>s</mi></msub><mo>&#x02212;</mo><msub><mi>n</mi><mi>e</mi></msub><mo stretchy="false">&#x00029;</mo><mo>&#x0002F;</mo><msub><mi>&#x003F5;</mi><mn>0</mn></msub></mrow></math></div><p>翻转前按剩余正鞘势退去，在离子响应前用冻结离子近似。随后由三种离子的物理格密度与边界入壁通量求出电子响应和电场，将场送回轨道。重复同一段余辉历程至势与离子密度收敛。</p><p>仍记忆初速度的离子沿特征线运动，数值推进保留 γ₀=1 s⁻¹ 的近零阻尼。粒子首先碰到 z=0 便吸收。这里只在一维代表柱内作场反馈。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>&#x003F5;</mi><mn>0</mn></msub><mspace width="0.167em" /><msub><mo>&#x02202;</mo><mi>t</mi></msub><msub><mi>E</mi><mi>w</mi></msub><mo>&#x0003D;</mo><mi>e</mi><mo stretchy="false">&#x00028;</mo><munder><mo>&#x02211;</mo><mi>s</mi></munder><msub><mi>&#x00393;</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo>&#x02212;</mo><msub><mi>&#x00393;</mi><mrow><mi>e</mi><mo>&#x0002C;</mo><mi mathvariant="normal">h</mi><mi mathvariant="normal">i</mi><mi mathvariant="normal">t</mi></mrow></msub><mo stretchy="false">&#x00029;</mo></mrow></math></div></div><details id="orig-p4" class="l01-branch"><summary><span class="l01-edge">匹配近壁补给</span> 负鞘内的分子离子库存更新</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>W</mi><mi>s</mi></msub><msubsup><mi>n</mi><mi>s</mi><mi>w</mi></msubsup><mo>&#x0002B;</mo><msub><mi>&#x003B1;</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msub><mi>W</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><msubsup><mi>n</mi><mi>s</mi><mi>r</mi></msubsup></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>W</mi><mi>s</mi></msub><msubsup><mi>n</mi><mi>s</mi><mi>w</mi></msubsup><mo>&#x0002B;</mo><msub><mi>&#x003B1;</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msub><mi>W</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><msubsup><mi>n</mi><mi>s</mi><mi>r</mi></msubsup></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>J</mi><mi>s</mi></msub><mo>&#x0003D;</mo><msub><mi>W</mi><mi>s</mi></msub><msubsup><mi>J</mi><mi>s</mi><mi>w</mi></msubsup><mo>&#x0002B;</mo><msub><mi>&#x003B1;</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msub><mi>W</mi><mi>s</mi></msub><mo stretchy="false">&#x00029;</mo><msubsup><mi>J</mi><mi>s</mi><mi>r</mi></msubsup></mrow></math></div><p>n_s^w、J_s^w 来自独立的有限入壁供给近似。Γ_s^w&gt;0 为该支的入壁供给通量，N_s^w(z) 是壁至 z 的参考面库存。Δφ≥0 表示鞘入口至该位置的有效加速势降，反馈后含电势修正。Θ_b、Θ_i 为以伏特计的体区电子和离子温标。</p><p>W_s 以负鞘翻转后累计的库存更新比例乘场功份额，在固定的局部鞘入口以外设为零。α_s 使同物种匹配前后的全柱库存相等。同一种正权重也用于通量。这是局地闭合选择。</p><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>W</mi><mi>s</mi></msub><mo>&#x0003D;</mo><mo stretchy="false">&#x00028;</mo><mn>1</mn><mo>&#x02212;</mo><msup><mi>e</mi><mrow><mo>&#x02212;</mo><mo>&#x0222B;</mo><msubsup><mi>&#x00393;</mi><mi>s</mi><mi>w</mi></msubsup><mo>&#x0002F;</mo><msubsup><mi>N</mi><mi>s</mi><mi>w</mi></msubsup><mspace width="0.167em" /><mi>d</mi><mi>t</mi></mrow></msup><mo stretchy="false">&#x00029;</mo><mfrac><mrow><mn>2</mn><mi>&#x00394;</mi><mi>&#x003D5;</mi></mrow><mrow><msub><mi>&#x00398;</mi><mi>b</mi></msub><mo>&#x0002B;</mo><msub><mi>&#x00398;</mi><mi>i</mi></msub><mo>&#x0002B;</mo><mn>2</mn><mi>&#x00394;</mi><mi>&#x003D5;</mi></mrow></mfrac></mrow></math></div></div></details><details id="orig-p5" class="l01-branch"><summary><span class="l01-edge">与格心诊断对齐</span> 从物理库存投影到 PIC 格心</summary><div class="l01-old-eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>n</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><div lang="zh-CN"><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>n</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>n</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><div class="eq"><math xmlns="http://www.w3.org/1998/Math/MathML" display="block"><mrow><msub><mi>J</mi><mrow><mi>s</mi><mo>&#x0002C;</mo><mi>i</mi></mrow></msub><mo>&#x0003D;</mo><mfrac><mrow><mo>&#x0222B;</mo><msub><mi>S</mi><mi>i</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><msub><mi>J</mi><mi>s</mi></msub><mo stretchy="false">&#x00028;</mo><mi>z</mi><mo stretchy="false">&#x00029;</mo><mspace width="0.167em" /><mi>d</mi><mi>z</mi></mrow><mrow><mi>&#x00394;</mi><msub><mi>z</mi><mi>i</mi></msub></mrow></mfrac></mrow></math></div><p>S_i 是第 i 个格心的线性沉积形函数。边界半格的权重归最近的格心。Δz_i 是对应物理格的厚度。物理格的库存驱动电场，投影后的格心值与 PIC 的格心诊断对照。</p></div></details></details></details></div>

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800

.. Contributor: OpenAI Codex 2026-12-01 09:07 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800
.. Contributor: OpenAI Codex 2026-12-01 13:58 +0800

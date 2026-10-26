.. rst-class:: ap-eb

第二节：复杂边界通量与多重网格求解
============================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   从附近网格的电势构造面通量、读出矩阵系数，再用图结构组织粗层，以多重网格加快联立求解。

   论文配图与固定算例 · 通量构造 → 图结构 → 粗化与多重网格

.. container:: ap-lang ap-lang-en

   Construct face fluxes from nearby potentials, identify the matrix coefficients, organize coarse levels with a connectivity graph, and accelerate the coupled solve with multigrid.

   Paper figures and fixed examples · Flux construction → Connectivity graph → Coarsening and multigrid

.. _l02-l2-balance:

2.1 第一节已经解决了什么，还剩下什么？
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   第  :math:`i`  格参与求解的区域记为  :math:`V_i` ，对应第一节的  :math:`\Omega_i` ；给定壁面电势  :math:`\phi^B`  对应  :math:`\phi_D` 。开放网格面记为  :math:`A_f` ，真实壁面记为  :math:`A_i^B` 。二维中  :math:`|V_i|`  是面积， :math:`|A_f|=\ell_f`  与  :math:`|A_i^B|`  是边长；电压单位写直立的  :math:`\mathrm V` 。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/balance.svg
      :alt: 放大查看 Devendran 2017 图 1
      :align: center
      :width: 430px

      Devendran 等（2017）图 1。阴影位于求解域外， :math:`V_{(i,j)}`  为保留区域， :math:`A_{B,(i,j)}`  为真实 EB 面， :math:`\hat{\mathbf n}_{(i,j)}`  为外法向。图中双下标是二维格子编号，对应正文简写的单元号  :math:`i` 。 `[3] <#l02-l2-ref-dev17>`__

   固定算例取格宽  :math:`h=10\,\mathrm{mm}` 、壁面  :math:`y=0.5x+2\,\mathrm{mm}` ，保留上方，面积比例  :math:`\kappa_i=0.55` 。 :math:`s_i`  是本格体源。上标  :math:`(1)`  标记第一节的积分电场通量， :math:`F^{(1)}_{i,B}`  即第一节的  :math:`F_{i,\mathrm{EB}}` ：

   .. math::

      \underbrace{\sum_fF^{(1)}_{i,f}}_{\text{开放网格边}}
      +\underbrace{F^{(1)}_{i,B}}_{\text{真实壁面}}
      =\underbrace{s_i\kappa_i h^2}_{\text{内部源项}}.

   现在要解决的是 **每一个通量怎样近似** 。 :math:`\mathbf F=\nabla\phi`  是电势  :math:`\phi`  的梯度， :math:`F_f^d`  是其沿第  :math:`d`  个坐标方向的分量； :math:`\mathbf n_f,\mathbf n_i^B`  分别为开放边和壁面的单位外法向， :math:`F_i^B=\nabla\phi\cdot\mathbf n_i^B`  是壁面外法向梯度，单位均为  :math:`\mathrm{V/m}` 。第一节用  :math:`\mathbf E=-\nabla\phi` ，还对边长积分，二维单位为  :math:`\mathrm V` ；两者转换为  `[1, §2] <#l02-l2-ref-schwartz06>`__  `[3, §2.1] <#l02-l2-ref-dev17>`__ ：

   .. math::

      F^{(1)}_{i,f}=-\int_{A_f}\mathbf F\cdot\mathbf n_f\,\mathrm d\ell,
      \qquad F^{(1)}_{i,B}\approx-|A_i^B|F_i^B.

   .. raw:: html

      <details class="supplement" id="l02-l2-known-field"><summary>本页数值例子采用什么电势场？</summary><div class="supplement-body">
      <p>为核对插值、梯度和积分，本页数值例子选用一个已知二次电势。令 \(s\) 表示从平直壁面向求解区域量取的带符号法向距离：</p>
      <div class="equation">\[
      s=\frac{y-0.5x-0.002\,\mathrm m}{\sqrt{1.25}},\qquad
      \phi=1\,\mathrm V+(100\,\mathrm{V/m})s+(10^4\,\mathrm{V/m^2})s^2.
      \]</div>
      <p>这里 \(x,y\) 统一用 m，壁面上 \(s=0\)、\(\phi^B=1\,\mathrm V\)，截距为 2 mm。\(s\) 是距离，与体源 \(s_i\) 区分。实际装配时各网格电势仍为未知量；已知场仅用于核对本页固定算例。</p>
      <p>2015、2017 论文写 \(\nabla^2\phi=\rho\)，其中 \(\rho\) 是数学源项；第一节写 \(-\nabla^2\phi=s_i\)。对同一电势场，应取 \(\rho_{\text{论文}}=-s_i\)，也要区分它与物理电荷密度 \(\rho_{\text{电荷}}\)。</p>
      </div></details>

.. container:: ap-lang ap-lang-en

   The part of cell :math:`i` included in the solve is denoted by :math:`V_i`, corresponding to :math:`\Omega_i` in Lesson 1. The prescribed wall potential :math:`\phi^B` corresponds to :math:`\phi_D`. Let :math:`A_f` denote an open grid face and :math:`A_i^B` the physical wall. In two dimensions, :math:`|V_i|` is an area, while :math:`|A_f|=\ell_f` and :math:`|A_i^B|` are lengths. Voltage units use the upright symbol :math:`\mathrm V`.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/balance.svg
      :alt: Figure 1 from Devendran et al. (2017)
      :align: center
      :width: 430px

      Figure 1 from Devendran et al. (2017). Shading lies outside the solution domain. :math:`V_{(i,j)}` is the retained region, :math:`A_{B,(i,j)}` the physical EB face, and :math:`\hat{\mathbf n}_{(i,j)}` the outward normal. The two subscripts identify a two-dimensional cell; the text abbreviates them as the cell index :math:`i`. `[3] <#l02-l2-ref-dev17-en>`__

   The fixed example uses cell width :math:`h=10\,\mathrm{mm}` and wall :math:`y=0.5x+2\,\mathrm{mm}`, retaining the region above it with area fraction :math:`\kappa_i=0.55`. :math:`s_i` is the cell source. Superscript :math:`(1)` marks the integrated electric-field flux of Lesson 1; :math:`F^{(1)}_{i,B}` is its :math:`F_{i,\mathrm{EB}}`:

   .. math::

      \underbrace{\sum_fF^{(1)}_{i,f}}_{\text{open grid faces}}
      +\underbrace{F^{(1)}_{i,B}}_{\text{physical wall}}
      =\underbrace{s_i\kappa_i h^2}_{\text{volume source}}.

   We now need an approximation for **each flux**. :math:`\mathbf F=\nabla\phi` is the potential gradient, :math:`F_f^d` its component along coordinate direction :math:`d`, and :math:`\mathbf n_f,\mathbf n_i^B` the unit outward normals to the open face and wall. :math:`F_i^B=\nabla\phi\cdot\mathbf n_i^B` is the outward normal gradient at the wall; these gradient quantities have units of :math:`\mathrm{V/m}`. Lesson 1 uses :math:`\mathbf E=-\nabla\phi` and integrates over edge length, giving two-dimensional units of :math:`\mathrm V`. The conversion is `[1, §2] <#l02-l2-ref-schwartz06-en>`__ `[3, §2.1] <#l02-l2-ref-dev17-en>`__:

   .. math::

      F^{(1)}_{i,f}=-\int_{A_f}\mathbf F\cdot\mathbf n_f\,\mathrm d\ell,
      \qquad F^{(1)}_{i,B}\approx-|A_i^B|F_i^B.

   .. raw:: html

      <details class="supplement" id="l02-l2-known-field-en"><summary>Which potential field is used for the numerical examples?</summary><div class="supplement-body">
      <p>A known quadratic potential checks the interpolation, gradients and integrals. Let \(s\) be the signed normal distance measured from the straight wall into the solution region:</p>
      <div class="equation">\[
      s=\frac{y-0.5x-0.002\,\mathrm m}{\sqrt{1.25}},\qquad
      \phi=1\,\mathrm V+(100\,\mathrm{V/m})s+(10^4\,\mathrm{V/m^2})s^2.
      \]</div>
      <p>Here \(x,y\) are in m. At the wall, \(s=0\) and \(\phi^B=1\,\mathrm V\); the intercept is 2 mm. This distance \(s\) differs from the source \(s_i\). Grid potentials remain unknown during actual assembly; the known field only checks the fixed examples.</p>
      <p>The 2015 and 2017 papers write \(\nabla^2\phi=\rho\), where \(\rho\) is a mathematical source, whereas Lesson 1 writes \(-\nabla^2\phi=s_i\). For the same potential, \(\rho_{\text{paper}}=-s_i\). Also distinguish this source from the physical charge density \(\rho_{\text{charge}}\).</p>
      </div></details>

.. _l02-l2-face:

2.2 开放面被切掉一部分，通量在哪儿算？
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   **网格中心** 存放第一节的电势点值  :math:`\phi_i` ； **完整面的中心** 是规则差分给出梯度的位置；实际开放面的质心  :math:`\mathbf x_f` 位于真正留下的那段面上。本例右边完整面中心在  :math:`y=5\,\mathrm{mm}` ，开放段为  :math:`7\sim10\,\mathrm{mm}` ，质心高度  :math:`y_f=8.5\,\mathrm{mm}` 。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/face-centroid.svg
      :alt: 放大查看 Day 1998 图 3
      :align: center
      :width: 560px

      Day 等（1998）图 3。Full edge-centered flux values 表示完整面中心的通量值；Center of Edge Fragment 是实际开放段的中心。将前者沿面内方向插值到后者，便得到这里需要的面通量近似。下文用固定二维数值说明同一步骤。 `[4, §2.1] <#l02-l2-ref-day98>`__

   左右两格的中心电势为  :math:`\phi_L,\phi_R` 。用电势差除以中心间距  :math:`h` ，得到本行完整面中心的  :math:`x`  向梯度  :math:`F_0^x` ；再与上一行的梯度  :math:`F_1^x`  插值，得到开放段质心处的  :math:`F_f^x` 。本行权重  :math:`\eta=1-(y_f-5\,\mathrm{mm})/h` ，默认  :math:`\eta=0.65` ，上一行权重为  :math:`1-\eta`   `[1, §2，式 (6)] <#l02-l2-ref-schwartz06>`__ ：

   .. math::

      \begin{aligned}
      F_0^x&\approx\frac{\phi_R-\phi_L}{h},\\
      F_f^x&\approx\eta F_0^x+(1-\eta)F_1^x,\qquad
      F^{(1)}_{i,f}\approx-\ell_f F_f^x.
      \end{aligned}

   同一已知场给出  :math:`F_0^x=-28.7214\,\mathrm{V/m}` 、 :math:`F_1^x=-108.7214\,\mathrm{V/m}` ，于是  :math:`F_f^x=-56.7214\,\mathrm{V/m}` 。再乘开放边长  :math:`\ell_f=3\,\mathrm{mm}`  并取负号，得到第一节约定下的  :math:`F^{(1)}_{i,f}=0.170164\,\mathrm V` 。 **开放比例决定剩下多少，质心决定在哪里近似平均通量。**

   .. raw:: html

      <details class="supplement" id="l02-l2-face-3d"><summary>展开：三维双线性插值与所需样点不足时的处理</summary><div class="supplement-body">
      <p>三维面有两个切向方向，\(\eta_1,\eta_2\) 是两个方向上的插值权重，均取“1 − 质心相对本行完整面中心的切向偏移量 ÷ \(h\)”；\(F_{00}^d,F_{10}^d,F_{01}^d,F_{11}^d\) 是相邻四个完整面中心的第 \(d\) 方向梯度，下标 0、1 区分两条切向上的本行与邻行：</p>
      <div class="equation">\[
      \begin{aligned}
      F_f^d\approx{}&amp;\eta_1\eta_2 F_{00}^d+(1-\eta_1)\eta_2 F_{10}^d\\
      &amp;+\eta_1(1-\eta_2)F_{01}^d+(1-\eta_1)(1-\eta_2)F_{11}^d.
      \end{aligned}
      \]</div>
      <p>正坐标方向一侧的积分电场通量为 \(F^{(1)}_{i,f}\approx-|A_f|F_f^d\)，其中 \(|A_f|\) 是实际开放面积，负坐标方向一侧符号相反，三维单位为 \(\mathrm{V\,m}\)。样点缺失时，Schwartz 2006 退回较低阶的分片常量近似；共用一张面的两格采用同一通量、相反符号，保持守恒。</p>
      </div></details>

.. container:: ap-lang ap-lang-en

   The **grid center** stores the point potential :math:`\phi_i` from Lesson 1. A regular difference gives the gradient at the **full-face center**. The **actual open-face centroid** :math:`\mathbf x_f` lies on the retained face fragment. In this example, the right full-face center is at :math:`y=5\,\mathrm{mm}`; the open segment spans :math:`7\sim10\,\mathrm{mm}` and has centroid height :math:`y_f=8.5\,\mathrm{mm}`.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/face-centroid.svg
      :alt: Figure 3 from Day et al. (1998)
      :align: center
      :width: 560px

      Figure 3 from Day et al. (1998). “Full edge-centered flux values” are evaluated at full-face centers; “Center of Edge Fragment” marks the actual open segment. Interpolating tangentially from the former to the latter gives the required face-flux approximation. The fixed two-dimensional example below illustrates this step. `[4, §2.1] <#l02-l2-ref-day98-en>`__

   Let :math:`\phi_L,\phi_R` be the left and right cell-center potentials. Their difference divided by the spacing :math:`h` gives the current-row full-face gradient :math:`F_0^x`. Interpolate it with the gradient :math:`F_1^x` in the row above to obtain :math:`F_f^x` at the open-face centroid. The current-row weight is :math:`\eta=1-(y_f-5\,\mathrm{mm})/h`, with default :math:`\eta=0.65`; the upper-row weight is :math:`1-\eta` `[1, §2, Eq. (6)] <#l02-l2-ref-schwartz06-en>`__:

   .. math::

      \begin{aligned}
      F_0^x&\approx\frac{\phi_R-\phi_L}{h},\\
      F_f^x&\approx\eta F_0^x+(1-\eta)F_1^x,\qquad
      F^{(1)}_{i,f}\approx-\ell_f F_f^x.
      \end{aligned}

   For the same known field, :math:`F_0^x=-28.7214\,\mathrm{V/m}` and :math:`F_1^x=-108.7214\,\mathrm{V/m}` give :math:`F_f^x=-56.7214\,\mathrm{V/m}`. Multiplying by the open length :math:`\ell_f=3\,\mathrm{mm}` and reversing the sign gives :math:`F^{(1)}_{i,f}=0.170164\,\mathrm V` in the convention of Lesson 1. **The aperture specifies how much face remains; the centroid specifies where its average flux is approximated.**

   .. raw:: html

      <details class="supplement" id="l02-l2-face-3d-en"><summary>More: Three-dimensional bilinear interpolation and missing samples</summary><div class="supplement-body">
      <p>A three-dimensional face has two tangential directions. Their interpolation weights \(\eta_1,\eta_2\) are each “1 minus the tangential centroid offset from the current full-face center divided by \(h\).” The four values \(F_{00}^d,F_{10}^d,F_{01}^d,F_{11}^d\) are direction-\(d\) gradients at neighboring full-face centers; subscripts 0 and 1 distinguish the current and neighboring rows in each tangential direction:</p>
      <div class="equation">\[
      \begin{aligned}
      F_f^d\approx{}&amp;\eta_1\eta_2 F_{00}^d+(1-\eta_1)\eta_2 F_{10}^d\\
      &amp;+\eta_1(1-\eta_2)F_{01}^d+(1-\eta_1)(1-\eta_2)F_{11}^d.
      \end{aligned}
      \]</div>
      <p>For a face on the positive coordinate side, the integrated electric-field flux is \(F^{(1)}_{i,f}\approx-|A_f|F_f^d\), with actual open area \(|A_f|\); the negative-side face has the opposite sign. Its three-dimensional units are \(\mathrm{V\,m}\). When samples are unavailable, Schwartz (2006) falls back to a lower-order piecewise-constant approximation. The adjacent cells use the same shared-face flux with opposite signs to preserve conservation.</p>
      </div></details>

.. _l02-l2-normal:

2.3 壁面倾斜后，法向梯度怎样算？
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   法向梯度就是 **沿着垂直壁面的方向，电势变化得有多快** 。先从壁面质心  :math:`\mathbf x_i^B`  沿向内法线选两个插值点： :math:`d_1,d_2`  分别是从壁面质心到第一、第二插值点的距离，两段距离都从壁面量起。由周围网格中心电势插值得到这两点的电势  :math:`\phi_1^I,\phi_2^I` ，再结合已知壁面电势  :math:`\phi^B`  计算斜率。

   实际构造先选两层可用于插值的网格中心线（三维为平面），再取它们与法线的交点， :math:`d_1,d_2`  由几何位置确定。后面的手算另取  :math:`d_1=4\,\mathrm{mm}` 、 :math:`d_2=8\,\mathrm{mm}` ，令  :math:`d_2=2d_1`  便于代入；这些数值没有特殊物理含义，也不是下方配图的刻度。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/normal-gradient.svg
      :alt: 放大查看 Day 1998 图 9b
      :align: center
      :width: 430px

      Day 等（1998）图 9(b)。黑点提供网格中心电势，空心圆是法线上的插值位置；先在相应网格中心线上插值，再结合壁面值拟合法向变化。上标  :math:`I`  表示插值， :math:`B`  表示壁面。三维的双平面构造见下方展开内容。 `[4, §2.3] <#l02-l2-ref-day98>`__

   用壁面电势与两个插值电势拟合二次曲线，取壁面处向外的法向导数  :math:`(\partial_n\phi)_B` ，即壁面梯度分量  :math:`F_i^B`   `[1, §2.1，式 (8)] <#l02-l2-ref-schwartz06>`__ ：

   .. math::

      F_i^B=(\partial_n\phi)_B\approx\frac{1}{d_2-d_1}
      \left[\frac{d_2}{d_1}(\phi^B-\phi_1^I)
      -\frac{d_1}{d_2}(\phi^B-\phi_2^I)\right].

   固定算例给定壁面电势  :math:`\phi^B=1\,\mathrm V` ，在上述两段演示距离处插值得到  :math:`\phi_1^I=1.56\,\mathrm V` 、 :math:`\phi_2^I=2.44\,\mathrm V` 。实际 EB 边长  :math:`|A_i^B|=11.1803\,\mathrm{mm}=0.0111803\,\mathrm m` 。先算向外梯度，再乘边长并取负号：

   .. math::

      \begin{aligned}
      F_i^B
      &\approx\frac{3(1\,\mathrm V)-4(1.56\,\mathrm V)+2.44\,\mathrm V}{2(0.004\,\mathrm m)}
      =-100\,\mathrm{V/m},\\
      F^{(1)}_{i,B}&\approx-(0.0111803\,\mathrm m)(-100\,\mathrm{V/m})
      \approx1.11803\,\mathrm V.
      \end{aligned}

   **插值点只是计算梯度的位置，不是新增的全局电势未知量。** 它们最终仍是原有网格电势的线性组合，因而可以整理成矩阵系数。

   .. raw:: html

      <details class="supplement" id="l02-l2-normal-details"><summary>展开：公式怎样得到、三维 18 点构造与低阶回退</summary><div class="supplement-body">
      <p>令 \(d\) 为从壁面向求解区域量取的法向距离，用 \(p(d)=\phi^B+a d+c d^2\) 拟合电势。其中 \(a\) 是壁面处向内斜率（单位 \(\mathrm{V/m}\)），\(c\) 是二次项系数（单位 \(\mathrm{V/m^2}\)）。让曲线经过 \((d_1,\phi_1^I)\)、\((d_2,\phi_2^I)\)，解出 \(a,c\)，向外导数即 \(-a\)。要求 \(0<d_1<d_2\)。</p>
      <p>三维构造选取两个与坐标轴垂直的网格平面 \(P_1,P_2\)；每个平面用 \(3\times3\) 个中心电势做双二次插值，得到法线与该平面交点处的 \(\phi_1^I,\phi_2^I\)。两个平面共需 18 个可用中心值，再结合壁面值做法向二次拟合：</p>
      <div class="plane-schematic"><div><strong>平面 \(P_1\)</strong><div aria-label="平面一的九个中心" class="sample-grid">● ● ●<br/>● ● ●<br/>● ● ●</div><span>插值得到 \(\phi_1^I\)</span></div><span aria-hidden="true" class="plane-arrow">→</span><div><strong>平面 \(P_2\)</strong><div aria-label="平面二的九个中心" class="sample-grid">● ● ●<br/>● ● ●<br/>● ● ●</div><span>插值得到 \(\phi_2^I\)</span></div></div>
      <p>由法线与所选平面确定的距离 \(d_1,d_2\) 不一定是 \(h\)、\(2h\)，也不要求 \(d_2=2d_1\)。所需中心值不足时，Schwartz 2006 式 (10) 改用线性最小二乘：三维最多使用 7 个邻近中心和一个已知壁面点；边界梯度降为一阶。对应的权重整理方法已在<a href="geometry_and_assembly.html#l02-slanted-weights">第一节</a>推导。</p>
      </d_1<d_2\)。<></p></div></details>

.. container:: ap-lang ap-lang-en

   The normal gradient measures **how quickly potential changes perpendicular to the wall**. Starting at the wall centroid :math:`\mathbf x_i^B`, choose two interpolation points along the inward normal. :math:`d_1,d_2` are their distances from the wall centroid; both distances start at the wall. Interpolate nearby cell-center potentials to obtain :math:`\phi_1^I,\phi_2^I`, then combine them with the prescribed wall value :math:`\phi^B` to estimate the slope.

   In the actual construction, first select two usable grid-center lines, or planes in three dimensions, and intersect them with the normal. Geometry then determines :math:`d_1,d_2`. The hand calculation below separately chooses :math:`d_1=4\,\mathrm{mm}` and :math:`d_2=8\,\mathrm{mm}` so that :math:`d_2=2d_1` is easy to substitute. These numbers have no special physical meaning and are not the scales of the figure below.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/normal-gradient.svg
      :alt: Figure 9(b) from Day et al. (1998)
      :align: center
      :width: 430px

      Figure 9(b) from Day et al. (1998). Black dots supply grid-center potentials and open circles are interpolation points on the normal. First interpolate on the relevant grid-center lines, then fit the normal variation together with the wall value. Superscripts :math:`I` and :math:`B` mean interpolation and boundary. The two-plane three-dimensional construction is described in the disclosure below. `[4, §2.3] <#l02-l2-ref-day98-en>`__

   Fit a quadratic through the wall value and the two interpolated values. Its outward derivative at the wall is :math:`(\partial_n\phi)_B`, or :math:`F_i^B` `[1, §2.1, Eq. (8)] <#l02-l2-ref-schwartz06-en>`__:

   .. math::

      F_i^B=(\partial_n\phi)_B\approx\frac{1}{d_2-d_1}
      \left[\frac{d_2}{d_1}(\phi^B-\phi_1^I)
      -\frac{d_1}{d_2}(\phi^B-\phi_2^I)\right].

   The fixed example prescribes :math:`\phi^B=1\,\mathrm V`. At the two demonstration distances, interpolation gives :math:`\phi_1^I=1.56\,\mathrm V` and :math:`\phi_2^I=2.44\,\mathrm V`. The actual EB length is :math:`|A_i^B|=11.1803\,\mathrm{mm}=0.0111803\,\mathrm m`. First evaluate the outward gradient, then multiply by length and change sign:

   .. math::

      \begin{aligned}
      F_i^B
      &\approx\frac{3(1\,\mathrm V)-4(1.56\,\mathrm V)+2.44\,\mathrm V}{2(0.004\,\mathrm m)}
      =-100\,\mathrm{V/m},\\
      F^{(1)}_{i,B}&\approx-(0.0111803\,\mathrm m)(-100\,\mathrm{V/m})
      \approx1.11803\,\mathrm V.
      \end{aligned}

   **Interpolation points are locations for evaluating the gradient, not additional global potential unknowns.** Their values are linear combinations of the original grid potentials, so they can be collected into matrix coefficients.

   .. raw:: html

      <details class="supplement" id="l02-l2-normal-details-en"><summary>More: Derivation, the three-dimensional 18-point construction and fallback</summary><div class="supplement-body">
      <p>Let \(d\) be normal distance from the wall into the solution region, and fit \(p(d)=\phi^B+a d+c d^2\). Here \(a\) is the inward wall slope in \(\mathrm{V/m}\), and \(c\) is the quadratic coefficient in \(\mathrm{V/m^2}\). Requiring the curve to pass through \((d_1,\phi_1^I)\) and \((d_2,\phi_2^I)\) determines \(a,c\). The outward derivative is \(-a\), with \(0<d_1<d_2\).</p>
      <p>The three-dimensional construction selects two coordinate-aligned planes \(P_1,P_2\). Each uses \(3\times3\) center potentials for biquadratic interpolation, giving \(\phi_1^I,\phi_2^I\) at the normal-plane intersections. The two planes require 18 usable center values; a normal quadratic fit then includes the wall value:</p>
      <div class="plane-schematic"><div><strong>Plane \(P_1\)</strong><div aria-label="Nine centers on plane one" class="sample-grid">● ● ●<br/>● ● ●<br/>● ● ●</div><span>Interpolate \(\phi_1^I\)</span></div><span aria-hidden="true" class="plane-arrow">→</span><div><strong>Plane \(P_2\)</strong><div aria-label="Nine centers on plane two" class="sample-grid">● ● ●<br/>● ● ●<br/>● ● ●</div><span>Interpolate \(\phi_2^I\)</span></div></div>
      <p>The geometry-derived distances \(d_1,d_2\) need not equal \(h,2h\), nor must \(d_2=2d_1\). When center values are unavailable, Schwartz (2006), Eq. (10), uses linear least squares: at most seven nearby centers and one known wall point in three dimensions. The boundary-gradient approximation is then first order. The corresponding weights are derived in <a href="geometry_and_assembly.html#l02-slanted-weights-en">Lesson 1</a>.</p>
      </d_1<d_2\)。<></p></div></details>

.. _l02-l2-moments:

2.4 面积、质心和几何矩从哪里来？
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   **几何矩（moment）就是给坐标乘上不同幂次后，在区域内积分。** 记为  :math:`m_v^{\mathbf p}` ：下标  :math:`v`  表示区域， :math:`\mathbf p`  记录各坐标的幂次。本例以  :math:`(0,0)`  为原点、记保留区域为  :math:`V=V_i` ，其质心坐标为  :math:`(\bar x_i,\bar y_i)` ：

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/moments.svg
      :alt: 放大查看 Schwartz 2015 图 3
      :align: center
      :width: 400px

      Schwartz 等（2015）图 3。曲线在一个背景格内未被充分解析时，局部细分，分别计算细区域的几何矩后汇总；虚线为细分线。这种几何细分用于求积分量。 `[2, §3.1] <#l02-l2-ref-schwartz15>`__

   .. math::

      \begin{aligned}
      m_v^{(0,0)}&=\int_V1\,\mathrm dA=|V|,\\
      m_v^{(1,0)}&=\int_Vx\,\mathrm dA,\qquad m_v^{(0,1)}=\int_Vy\,\mathrm dA,\\
      \bar x_i&=m_v^{(1,0)}/m_v^{(0,0)},\qquad\bar y_i=m_v^{(0,1)}/m_v^{(0,0)}.
      \end{aligned}

   零阶矩告诉我们区域有多大；一阶矩配合零阶矩给出质心。区域质心用于积分，第一节存储中心电势的位置仍固定在原网格中心。更高阶矩记录更细的形状分布，高阶通量积分会用到这些量。

   Schwartz 2015 用散度定理将区域积分转为边界积分。下面  :math:`\partial V`  是保留区域的整个边界， :math:`n_x`  是该处单位外法向的  :math:`x`  分量， :math:`\mathrm d\ell`  是边界上的微小长度  `[2, §3] <#l02-l2-ref-schwartz15>`__ ：

   .. math::

      \int_V1\,\mathrm dA=\oint_{\partial V}x n_x\,\mathrm d\ell,
      \qquad
      \int_Vx\,\mathrm dA=\oint_{\partial V}\frac{x^2}{2}n_x\,\mathrm d\ell.

   **高精度积分需要足够完整的几何信息，单独一个面积比例还不够。** 几何细分与求电势的网格加密可以分别进行，最后应检查几何误差与离散误差。

   .. raw:: html

      <details class="supplement" id="l02-l2-higher-moments"><summary>展开：更高阶矩、曲面法向与本例手算值</summary><div class="supplement-body">
      <p>完整定义是 \(m_v^{\mathbf p}(\bar{\mathbf x})=\int_V(\mathbf x-\bar{\mathbf x})^{\mathbf p}\,\mathrm dV\)，其中 \(\mathbf x\) 是区域内的位置，\(\bar{\mathbf x}\) 是参考点；\(\mathbf z\) 表示零向量，所以 \(m_v^{\mathbf z}=|V|\)。二维用面积微元 \(\mathrm dA\) 代替体积微元 \(\mathrm dV\)，取 \(\bar{\mathbf x}=\mathbf0\)、\(\mathbf p=(p,q)\)，即坐标因子 \(x^py^q\)。</p>
      <p>本例 \(m_v^{(0,0)}=55\,\mathrm{mm^2}\)、\(m_v^{(1,0)}=233.3333\,\mathrm{mm^3}\)、\(m_v^{(0,1)}=388.3333\,\mathrm{mm^3}\)。几何矩的单位随幂次改变；质心作比后恢复为长度单位。</p>
      <div class="equation">\[
      m_v^{(p,q)}=\frac{1}{p+1}\oint_{\partial V}x^{p+1}y^q n_x\,\mathrm d\ell.
      \]</div>
      <p>对真实壁面 \(A^B=A_i^B\) 积分，得到边界矩 \(m_B^{\mathbf p}\)；再乘随位置变化的外法向分量 \(n_d(\mathbf x)\)，得到法向加权矩 \(m_{B,d}^{\mathbf p}\)。曲线在格内的形状与法向分布都会进入这些积分：</p>
      <div class="equation">\[
      \begin{aligned}
      m_B^{\mathbf p}(\bar{\mathbf x})&amp;=\int_{A^B}(\mathbf x-\bar{\mathbf x})^{\mathbf p}\,\mathrm d\ell,\\
      m_{B,d}^{\mathbf p}(\bar{\mathbf x})&amp;=\int_{A^B}(\mathbf x-\bar{\mathbf x})^{\mathbf p}n_d(\mathbf x)\,\mathrm d\ell.
      \end{aligned}
      \]</div>
      <p>这里 \(d\) 是坐标方向编号；开放面的矩记为 \(m_{d\pm}^{\mathbf p}\)，\(\pm\) 区分该方向两侧的面。曲面上单位外法向 \(\mathbf n\) 随位置改变，积分需保留这种变化；几何未充分解析时，可局部细分，再将同一参考点下的几何矩相加。文献 [2] 以小写 \(m\) 表示精确矩、大写 \(M\) 表示其数值近似；下一小节的 \(M\) 则是矩阵。见 [2] 式 (3)–(6)、§3.1–3.2。</p>
      </div></details>

.. container:: ap-lang ap-lang-en

   A **geometric moment** integrates a product of coordinate powers over a region. In :math:`m_v^{\mathbf p}`, subscript :math:`v` identifies the region and :math:`\mathbf p` records the coordinate powers. This example uses origin :math:`(0,0)`, retained region :math:`V=V_i` and centroid :math:`(\bar x_i,\bar y_i)`:

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/moments.svg
      :alt: Figure 3 from Schwartz et al. (2015)
      :align: center
      :width: 400px

      Figure 3 from Schwartz et al. (2015). When the geometry is under-resolved within a background cell, subdivide locally, compute moments on the smaller regions and sum them. Dashed lines mark the subdivision used for geometric integration. `[2, §3.1] <#l02-l2-ref-schwartz15-en>`__

   .. math::

      \begin{aligned}
      m_v^{(0,0)}&=\int_V1\,\mathrm dA=|V|,\\
      m_v^{(1,0)}&=\int_Vx\,\mathrm dA,\qquad m_v^{(0,1)}=\int_Vy\,\mathrm dA,\\
      \bar x_i&=m_v^{(1,0)}/m_v^{(0,0)},\qquad\bar y_i=m_v^{(0,1)}/m_v^{(0,0)}.
      \end{aligned}

   The zeroth moment gives the size of the region; the first moments divided by it give the centroid. This centroid serves integration, while the potential point in Lesson 1 stays at the original grid center. Higher moments describe finer shape information needed by high-order flux integration.

   Schwartz (2015) uses the divergence theorem to convert region integrals into boundary integrals. Here :math:`\partial V` denotes the entire boundary of the retained region, :math:`n_x` the :math:`x` component of its unit outward normal, and :math:`\mathrm d\ell` an infinitesimal boundary length `[2, §3] <#l02-l2-ref-schwartz15-en>`__:

   .. math::

      \int_V1\,\mathrm dA=\oint_{\partial V}x n_x\,\mathrm d\ell,
      \qquad
      \int_Vx\,\mathrm dA=\oint_{\partial V}\frac{x^2}{2}n_x\,\mathrm d\ell.

   **Accurate integration requires more geometric information than a single area fraction.** Geometry subdivision and refinement of the potential grid can be performed separately; both geometry and discretization errors should be checked.

   .. raw:: html

      <details class="supplement" id="l02-l2-higher-moments-en"><summary>More: Higher moments, curved-wall normals and the example values</summary><div class="supplement-body">
      <p>The full definition is \(m_v^{\mathbf p}(\bar{\mathbf x})=\int_V(\mathbf x-\bar{\mathbf x})^{\mathbf p}\,\mathrm dV\). Here \(\mathbf x\) is position, \(\bar{\mathbf x}\) a reference point, and \(\mathbf z\) the zero multi-index, giving \(m_v^{\mathbf z}=|V|\). In two dimensions replace \(\mathrm dV\) by \(\mathrm dA\). With \(\bar{\mathbf x}=\mathbf0\) and \(\mathbf p=(p,q)\), the coordinate factor is \(x^py^q\).</p>
      <p>This example gives \(m_v^{(0,0)}=55\,\mathrm{mm^2}\), \(m_v^{(1,0)}=233.3333\,\mathrm{mm^3}\) and \(m_v^{(0,1)}=388.3333\,\mathrm{mm^3}\). Moment units depend on the powers; their ratios give centroid coordinates in length units.</p>
      <div class="equation">\[
      m_v^{(p,q)}=\frac{1}{p+1}\oint_{\partial V}x^{p+1}y^q n_x\,\mathrm d\ell.
      \]</div>
      <p>Integrating over the physical wall \(A^B=A_i^B\) gives boundary moments \(m_B^{\mathbf p}\). Including the position-dependent outward-normal component \(n_d(\mathbf x)\) gives normal-weighted moments \(m_{B,d}^{\mathbf p}\). Both the curved shape and its normal distribution enter these integrals:</p>
      <div class="equation">\[
      \begin{aligned}
      m_B^{\mathbf p}(\bar{\mathbf x})&amp;=\int_{A^B}(\mathbf x-\bar{\mathbf x})^{\mathbf p}\,\mathrm d\ell,\\
      m_{B,d}^{\mathbf p}(\bar{\mathbf x})&amp;=\int_{A^B}(\mathbf x-\bar{\mathbf x})^{\mathbf p}n_d(\mathbf x)\,\mathrm d\ell.
      \end{aligned}
      \]</div>
      <p>Here \(d\) indexes a coordinate direction. Open-face moments are denoted by \(m_{d\pm}^{\mathbf p}\), with \(\pm\) distinguishing the two sides. On a curved surface the unit outward normal \(\mathbf n\) varies with position, and integration must retain this variation. Under-resolved geometry can be subdivided locally; sum moments expressed about the same reference point. Reference [2] uses lowercase \(m\) for exact moments and uppercase \(M\) for numerical approximations. In the next section \(M\) instead denotes a matrix. See [2], Eqs. (3)–(6), §3.1–3.2.</p>
      </div></details>

.. _l02-l2-wls:

2.5 从二阶到四阶，具体改进了什么？
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   第一节的线性重建用于看清系数怎样产生。Schwartz 2006 给出了二阶方法的通量构造；Devendran 2017 则进一步用高阶多项式、加权最小二乘（WLS）与几何矩构造四阶离散  `[3, §2.2–2.3] <#l02-l2-ref-dev17>`__ 。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/reconstruction.svg
      :alt: 放大查看 Devendran 2017 图 3
      :align: center
      :width: 600px

      Devendran 等（2017）图 3。着色区域在求解域外，不同颜色的框示意不同目标面附近的搜索邻域。相同搜索范围内，可用单元的数量会因几何而变化，因此重建需要检查邻域是否提供足够的信息。 `[3, §2.3.3] <#l02-l2-ref-dev17>`__

   **数据定义也有变化。** 网格中心坐标为  :math:`\mathbf x_i` ，第一节的  :math:`\phi_i=\phi(\mathbf x_i)`  是该处电势点值；单元平均电势  :math:`\langle\phi\rangle_i`  则为：

   .. math::

      \langle\phi\rangle_i=\frac{1}{|V_i|}\int_{V_i}\phi(\mathbf x)\,\mathrm dA,
      \qquad \langle\phi\rangle_i\ \text{一般不同于}\ \phi(\mathbf x_i).

   同一电势场的中心点值为  :math:`1.04672\,\mathrm V` ，切格平均值为  :math:`1.36024\,\mathrm V` 。 :math:`C`  是待求多项式系数向量， :math:`\Phi`  是邻域单元平均电势组成的数据向量， :math:`M`  是由归一化几何矩构成的矩阵， :math:`W`  是控制各方程重要性的对角权重矩阵。 :math:`MC`  给出预测平均值，让预测偏差  :math:`MC-\Phi`  经  :math:`W`  加权后尽量小：

   .. math::

      \min_C\bigl\|W(MC-\Phi)\bigr\|_2^2.

   :math:`W`  调整拟合方程的重要性；第一节的  :math:`w_j`  则是最终法向导数对电势的系数，两者含义不同。得到多项式后，用导数与几何矩积分面通量。 **四阶构造同时改进重建和积分** ，还需配套的几何精度与稳定性检查。

   .. raw:: html

      <details class="supplement" id="l02-l2-wls-details"><summary>展开：平均值方程怎样写成 WLS，几何矩怎样进入通量</summary><div class="supplement-body">
      <p>将电势展开为 \(\phi(\mathbf x)\approx\sum_{|\mathbf q|\le Q}c_{\mathbf q}(\mathbf x-\bar{\mathbf x}_f)^{\mathbf q}\)。\(Q\) 是最高总次数，\(\mathbf q\) 记录各坐标幂次，\(|\mathbf q|\) 是这些幂次之和；\(c_{\mathbf q}\) 是对应单项式的系数，组成向量 \(C\)。\(\bar{\mathbf x}_f\) 为<strong>完整目标面的中心</strong>，与 2.2 实际开放面的质心 \(\mathbf x_f\) 区分。各系数的单位随幂次变化。</p>
      <p>将多项式在邻格保留区域 \(V_j\) 上积分，再除以其大小，就得到平均值方程。下式 \(m_j^{\mathbf q}\) 是相对目标面中心的单元几何矩；\(M\) 的行 \(j\) 对应邻格，列 \(\mathbf q\) 对应一个单项式：</p>
      <div class="equation">\[
      \begin{aligned}
      m_j^{\mathbf q}(\bar{\mathbf x}_f)&amp;=\int_{V_j}(\mathbf x-\bar{\mathbf x}_f)^{\mathbf q}\,\mathrm dA,\\
      M_{j,\mathbf q}&amp;=\frac{m_j^{\mathbf q}(\bar{\mathbf x}_f)}{m_j^{\mathbf z}},\qquad
      \Phi_j=\langle\phi\rangle_j,\qquad\Phi\approx MC.
      \end{aligned}
      \]</div>
      <p>\(\mathbf z\) 是零向量，\(m_j^{\mathbf z}=|V_j|\)，所以 \(M\) 的常数项列全为 1。已知边界数据也加入对应方程；2017 原文的 EB 平均电势记为 \(\phi^{\mathrm{EB}}=\langle\phi\rangle_i^{\mathrm{EB}}\)，与 2.3 的壁面点值 \(\phi^B\) 区分，本页常值边界下均为 \(1\,\mathrm V\)。</p>
      <p>文献 [3] 的对角权重随单元中心 \(\mathbf x_j\) 到目标面中心 \(\bar{\mathbf x}_f\) 的距离五次方衰减。这个欧氏距离在文中记为 \(D\)，与第一节存坐标位移的矩阵 \(D\) 含义不同。实际求解可用奇异值分解（SVD），并检查邻域信息是否足够独立。</p>
      <div class="equation">\[
      \begin{aligned}
      C&amp;=(WM)^\dagger W\Phi,\\
      |A_f|\langle F^d\rangle_f&amp;=GC=S^\mathsf T\Phi,\qquad
      S^\mathsf T=G(WM)^\dagger W.
      \end{aligned}
      \]</div>
      <p>\(\dagger\) 表示伪逆；\(\langle F^d\rangle_f\) 是实际开放面的平均梯度分量；\(G\) 是面矩构成的行向量，将多项式系数变成积分通量。\(S\) 收集各个电势数据在通量表达式中的系数，称为通量模板；上标 \(\mathsf T\) 表示转置，使 \(S^\mathsf T\Phi\) 成为加权和。接回第一节的正坐标方向面时，取 \(F^{(1)}_{i,f}=-S^\mathsf T\Phi\)；负方向面符号相反。曲面还需法向加权矩。见文献 [3] 式 (18)–(23) 与 §2.3.1–2.3.2。</p>
      </div></details>

.. container:: ap-lang ap-lang-en

   The linear reconstruction in Lesson 1 explains how coefficients arise. Schwartz (2006) constructs fluxes for a second-order method. Devendran (2017) combines higher-order polynomials, weighted least squares (WLS) and geometric moments for a fourth-order discretization `[3, §2.2–2.3] <#l02-l2-ref-dev17-en>`__.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/reconstruction.svg
      :alt: Figure 3 from Devendran et al. (2017)
      :align: center
      :width: 600px

      Figure 3 from Devendran et al. (2017). Colored regions lie outside the solution domain. Colored boxes show search neighborhoods around different target faces. Geometry changes the number of usable cells within the same search range, so reconstruction must check that the neighborhood supplies sufficient information. `[3, §2.3.3] <#l02-l2-ref-dev17-en>`__

   **The data representation also changes.** At grid-center coordinate :math:`\mathbf x_i`, Lesson 1 stores the point value :math:`\phi_i=\phi(\mathbf x_i)`. The cell-average potential is instead:

   .. math::

      \langle\phi\rangle_i=\frac{1}{|V_i|}\int_{V_i}\phi(\mathbf x)\,\mathrm dA,
      \qquad \langle\phi\rangle_i\ \text{generally differs from}\ \phi(\mathbf x_i).

   For the same field, the center value is :math:`1.04672\,\mathrm V` and the cut-cell average is :math:`1.36024\,\mathrm V`. :math:`C` is the unknown polynomial-coefficient vector, :math:`\Phi` the neighboring cell-average data vector, :math:`M` the normalized-moment matrix and :math:`W` the diagonal equation-weight matrix. :math:`MC` predicts the averages. Minimize the deviation :math:`MC-\Phi` after weighting by :math:`W`:

   .. math::

      \min_C\bigl\|W(MC-\Phi)\bigr\|_2^2.

   :math:`W` weights the fitting equations, while :math:`w_j` in Lesson 1 is a coefficient of potential in the final normal derivative. Once the polynomial is known, integrate its derivatives with geometric moments to obtain face fluxes. **Fourth-order construction improves both reconstruction and integration**, with corresponding geometric-accuracy and stability checks.

   .. raw:: html

      <details class="supplement" id="l02-l2-wls-details-en"><summary>More: WLS equations for averages and geometric moments in the flux</summary><div class="supplement-body">
      <p>Expand \(\phi(\mathbf x)\approx\sum_{|\mathbf q|\le Q}c_{\mathbf q}(\mathbf x-\bar{\mathbf x}_f)^{\mathbf q}\). \(Q\) is the maximum total degree, \(\mathbf q\) records coordinate powers and \(|\mathbf q|\) their sum. The coefficient of each monomial is \(c_{\mathbf q}\), collected in \(C\). The reference \(\bar{\mathbf x}_f\) is the <strong>full target-face center</strong>, distinct from the open-face centroid \(\mathbf x_f\) in §2.2. Coefficient units vary with the powers.</p>
      <p>Integrating the polynomial over a neighboring retained region \(V_j\) and dividing by its size gives an average-value equation. Below, \(m_j^{\mathbf q}\) is the cell moment about the target-face center. Row \(j\) of \(M\) corresponds to a neighboring cell, and column \(\mathbf q\) to a monomial:</p>
      <div class="equation">\[
      \begin{aligned}
      m_j^{\mathbf q}(\bar{\mathbf x}_f)&amp;=\int_{V_j}(\mathbf x-\bar{\mathbf x}_f)^{\mathbf q}\,\mathrm dA,\\
      M_{j,\mathbf q}&amp;=\frac{m_j^{\mathbf q}(\bar{\mathbf x}_f)}{m_j^{\mathbf z}},\qquad
      \Phi_j=\langle\phi\rangle_j,\qquad\Phi\approx MC.
      \end{aligned}
      \]</div>
      <p>The zero multi-index is \(\mathbf z\), with \(m_j^{\mathbf z}=|V_j|\), so the constant column of \(M\) contains ones. Known boundary data also enter corresponding equations. The 2017 paper denotes the EB-average potential by \(\phi^{\mathrm{EB}}=\langle\phi\rangle_i^{\mathrm{EB}}\), distinct from the wall point value \(\phi^B\) in §2.3. Both equal \(1\,\mathrm V\) for this constant boundary condition.</p>
      <p>The diagonal weights in [3] decay as the inverse fifth power of the distance from a cell center \(\mathbf x_j\) to the target-face center \(\bar{\mathbf x}_f\). The paper denotes this Euclidean distance by \(D\); it differs from the coordinate-displacement matrix \(D\) in Lesson 1. Singular value decomposition (SVD) can solve the fit while checking that the neighborhood supplies enough independent information.</p>
      <div class="equation">\[
      \begin{aligned}
      C&amp;=(WM)^\dagger W\Phi,\\
      |A_f|\langle F^d\rangle_f&amp;=GC=S^\mathsf T\Phi,\qquad
      S^\mathsf T=G(WM)^\dagger W.
      \end{aligned}
      \]</div>
      <p>The dagger \(\dagger\) denotes a pseudoinverse. \(\langle F^d\rangle_f\) is the average gradient component over the actual open face. The row vector \(G\), formed from face moments, converts polynomial coefficients into an integrated flux. \(S\) collects the coefficients multiplying the potential data and is called the flux stencil. Superscript \(\mathsf T\) denotes transpose, making \(S^\mathsf T\Phi\) a weighted sum. On the positive-coordinate face, Lesson 1 uses \(F^{(1)}_{i,f}=-S^\mathsf T\Phi\); the negative-side sign is reversed. Curved surfaces also require normal-weighted moments. See [3], Eqs. (18)–(23), §2.3.1–2.3.2.</p>
      </div></details>

.. _l02-l2-assembly:

2.6 算出的通量，怎样接回第一节？
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   回到第一节的 **中心点值和低阶线性重建** ，取本格  :math:`i`  与邻格  :math:`j,k`  的中心电势  :math:`\phi_i,\phi_j,\phi_k` 。几何位置已知，可先算出本面通量对这三个电势及壁面电势的系数  :math:`c_i,c_j,c_k,c_B` ；电势仍保留为未知量：

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/assembly.svg
      :alt: 放大查看面通量进入矩阵
      :align: center
      :width: 500px

      固定参数手算图：三个中心坐标为  :math:`\mathbf x_i=(5,5)\,\mathrm{mm}` 、 :math:`\mathbf x_j=(5,15)\,\mathrm{mm}` 、 :math:`\mathbf x_k=(-5,5)\,\mathrm{mm}` ，在同一壁面点做线性最小二乘，只展示该面的贡献。

   .. math::

      F^{(1)}_{i,B}=\underbrace{\tfrac3{68}}_{c_i}\phi_i
      +\underbrace{\tfrac{63}{68}}_{c_j}\phi_j
      +\underbrace{\tfrac12}_{c_k}\phi_k
      \underbrace{-\tfrac{25}{17}}_{c_B}\phi^B.

   :math:`A_{ij}`  表示第  :math:`i`  格方程中  :math:`\phi_j`  的系数， :math:`b_i`  是该行右端的已知量。未知电势的通量系数进入这一行，已知壁面项移到右端；其他面继续向相同位置累加。这里  :math:`c_i,c_j,c_k,c_B`  是积分通量系数，与多项式系数  :math:`c_{\mathbf q}`  区分：

   .. math::

      \begin{aligned}
      A_{ii}&\mathrel{+}=3/68,\qquad A_{ij}\mathrel{+}=63/68,\qquad A_{ik}\mathrel{+}=1/2,\\
      b_i&\mathrel{+}=-c_B\phi^B=(25/17)\phi^B.
      \end{aligned}

   **重建改变了面通量的系数，未知项入矩阵、已知项移到右端的原则一直相同。** 若采用 2.5 的平均值方法，矩阵列对应  :math:`\langle\phi\rangle_j` ，装配时需继续保持平均值的数据定义。

   .. raw:: html

      <div class="self-check"><p><strong>自测：</strong>通量中的 \(-\tfrac{25}{17}\phi^B\) 应怎样处理？</p><div class="check-options"><button data-answer="matrix" type="button">加入矩阵 A</button><button data-answer="rhs" type="button">移到右端 b</button></div><p aria-live="polite" id="l02-assembly-feedback" role="status"></p></div>

.. container:: ap-lang ap-lang-en

   Return to the **center point values and low-order linear reconstruction** of Lesson 1. Use cell :math:`i` and neighboring potentials :math:`\phi_i,\phi_j,\phi_k`. Their known geometry gives flux coefficients :math:`c_i,c_j,c_k,c_B` multiplying those three potentials and the wall potential. The potentials remain unknown:

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/assembly.svg
      :alt: How face-flux coefficients enter a matrix row
      :align: center
      :width: 500px

      Hand-calculation diagram with centers :math:`\mathbf x_i=(5,5)\,\mathrm{mm}`, :math:`\mathbf x_j=(5,15)\,\mathrm{mm}` and :math:`\mathbf x_k=(-5,5)\,\mathrm{mm}`. Linear least squares is formed about the same wall point. Only this face's contribution is shown.

   .. math::

      F^{(1)}_{i,B}=\underbrace{\tfrac3{68}}_{c_i}\phi_i
      +\underbrace{\tfrac{63}{68}}_{c_j}\phi_j
      +\underbrace{\tfrac12}_{c_k}\phi_k
      \underbrace{-\tfrac{25}{17}}_{c_B}\phi^B.

   :math:`A_{ij}` is the coefficient of :math:`\phi_j` in cell :math:`i`'s equation, and :math:`b_i` its known right-hand side. Add unknown-potential coefficients to that row and move the known wall term to the right. Other faces continue accumulating at the same entries. Here :math:`c_i,c_j,c_k,c_B` are integrated-flux coefficients, distinct from polynomial coefficients :math:`c_{\mathbf q}`:

   .. math::

      \begin{aligned}
      A_{ii}&\mathrel{+}=3/68,\qquad A_{ij}\mathrel{+}=63/68,\qquad A_{ik}\mathrel{+}=1/2,\\
      b_i&\mathrel{+}=-c_B\phi^B=(25/17)\phi^B.
      \end{aligned}

   **Reconstruction changes the face-flux coefficients; unknown terms still enter the matrix and known terms the right-hand side.** If the average-value method of §2.5 is used, the columns correspond to :math:`\langle\phi\rangle_j` and assembly must preserve that data definition.

   .. raw:: html

      <div class="self-check"><p><strong>Check:</strong> How should the flux term \(-\tfrac{25}{17}\phi^B\) be handled?</p><div class="check-options"><button data-answer="matrix" type="button">Add to matrix A</button><button data-answer="rhs" type="button">Move to right-hand side b</button></div><p aria-live="polite" id="l02-assembly-feedback-en" role="status"></p></div>

.. _l02-l2-graph-connectivity:

2.7 用图结构记录切格之间的连接
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   前面已经组好电势方程。网格很细时，逐格迭代往往需要许多轮；多重网格让较粗的层帮助计算误差修正。对于 EB，首先要保证粗层仍知道 **哪些求解区域相通、哪些被固体隔开** 。下面按 Day 等（1998）的图 7、图 10 和算法 1，串起这三个环节  `[4, §2.2、§3] <#l02-l2-ref-day98>`__ 。

   第一节默认每个背景格内只有一块求解区域。薄固体穿过格子时，同一格可能留下几块互不相通的部分，每块都要有自己的电势未知量。将这些控制体记为节点  :math:`v` ，通过开放网格面连接的两块之间记一条图边  :math:`e` ，便得到图  :math:`G=(V,E)` ： :math:`V`  是节点集合， :math:`E`  是边集合。它记录的是 **通量可以在哪些控制体之间传递** 。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/eb-graph.svg
      :alt: 放大查看 Day 1998 图 7
      :align: center
      :width: 650px

      Day 等（1998）图 7。左图是几何，灰色 Body 表示固体；右图将带字母的切格部分画成节点。虚线表示与图外规则完整格相接的接口。箭头标记坐标方向，实际通量的正负仍由电势决定。点击可放大。

   对照左图， :math:`F,G`  位于同一个背景格， :math:`I,J`  也位于同一个背景格，但分别处在薄固体两侧，因此右图保留为不同节点。图边中有  :math:`F\!-\!I`  和  :math:`G\!-\!J` ，却没有穿过固体的  :math:`F\!-\!G`  或  :math:`I\!-\!J` 。远离 EB 的完整格仍可用规则数组存储，只在复杂连接处补充这种图结构。

.. container:: ap-lang ap-lang-en

   The potential equations are assembled. On fine grids, cell-by-cell iteration may need many sweeps; multigrid uses coarser levels to compute error corrections. For EB, coarse levels must retain **which solution regions communicate and which are separated by solid**. Figures 7 and 10 and Algorithm 1 in Day et al. (1998) connect these steps `[4, §2.2 and §3] <#l02-l2-ref-day98-en>`__.

   Lesson 1 assumed one solution region per background cell. A thin solid can leave several disconnected pieces within one cell, each requiring its own potential unknown. Represent each control volume as a node :math:`v` and an open face between two volumes as an edge :math:`e`. This gives :math:`G=(V,E)`, with node set :math:`V` and edge set :math:`E`, recording **where flux can pass between control volumes**.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/eb-graph.svg
      :alt: Figure 7 from Day et al. (1998)
      :align: center
      :width: 650px

      Figure 7 from Day et al. (1998). The left panel shows geometry; the gray “Body” is solid. The right panel turns lettered cut-cell pieces into nodes. Dashed edges connect to regular cells outside the graph. Arrows mark coordinate directions; the potential determines the flux sign. Click to enlarge.

   In the left panel, :math:`F,G` share a background cell, as do :math:`I,J`, but lie on opposite sides of the thin solid. They remain separate nodes. Edges :math:`F\!-\!I` and :math:`G\!-\!J` exist, whereas :math:`F\!-\!G` and :math:`I\!-\!J` would cross solid and do not. Regular cells away from EB may still use regular arrays, supplemented by a graph only for complex connections.

.. _l02-l2-coarsening:

.. _l02-l2-graph-coarsen:

2.8 按连通关系粗化网格
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   二维将格宽从  :math:`h`  变为  :math:`2h` ，一个粗背景格覆盖  :math:`2\times2`  个细背景格。合并时先看这些细格部分是否通过开放面连通； **同一个粗背景格可以包含多个粗节点** 。图 10 接着使用刚才的几何：

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/coarsening.svg
      :alt: 放大查看 Day 1998 图 10
      :align: center
      :width: 700px

      Day 等（1998）图 10。(a)(b) 是加入必要完整格后的细层几何与图，(c)(d) 是粗层几何与图。图中的字母和数字都是控制体标签。

   #. **补齐参与合并的细格。** 完整格  :math:`B,D`  原本存在规则数组中；它们也属于本次粗格，所以暂时加入细层图，得到 (b)。
   #. **按粗格内部的连通分组。**  :math:`A,B,C,D`  合成节点 1； :math:`E,F,H,I`  合成节点 2； :math:`G,J`  合成节点 3。节点 2、3 虽落在同一个粗背景格内，仍被固体隔开，必须分别保留。
   #. **汇总外侧连接与几何量。** 细层的  :math:`C\!-\!E` 、 :math:`D\!-\!F`  合成粗层边  :math:`1\!-\!2` 。合并组内部的面不再是粗控制体边界；每个粗节点的实际体积、每条粗边的实际开放面积分别由所属细层部分相加得到。

   论文用  :math:`\Lambda(v)`  表示控制体的保留比例，对应前文  :math:`\kappa` ； :math:`\mathcal A(e)`  表示图边对应面的开放比例，对应  :math:`\alpha` 。上标  :math:`f,c`  分别表示细层、粗层。二维粗化后，完整格面积变成 4 倍、完整边长变成 2 倍，因此：

   .. math::

      \Lambda(v^c)=\frac14\sum_{v^f\mapsto v^c}\Lambda(v^f),
      \qquad
      \mathcal A(e^c)=\frac12\sum_{e^f\mapsto e^c}\mathcal A(e^f).

   求和只包含归并到这个粗节点或粗边的细层部分。连通关系决定“哪些可以合并”，体积与开放面积决定合并后的几何量；再用这些粗层数据构造该层的离散方程。静态几何的各层及粗细对应表可以预先生成，后续多次迭代共用。

.. container:: ap-lang ap-lang-en

   In two dimensions, increasing the spacing from :math:`h` to :math:`2h` makes each coarse background cell cover :math:`2\times2` fine background cells. Group the fine pieces according to their connections through open faces. **One coarse background cell can contain several coarse nodes.** Figure 10 continues with the same geometry:

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/coarsening.svg
      :alt: Figure 10 from Day et al. (1998)
      :align: center
      :width: 700px

      Figure 10 from Day et al. (1998). Panels (a,b) show fine geometry and graph after adding the required regular cells; (c,d) show coarse geometry and graph. Letters and numbers label control volumes.

   #. **Add the fine cells that participate in merging.** Regular cells :math:`B,D` were stored in arrays but belong to this coarse cell. Temporarily add them to the fine graph, giving panel (b).
   #. **Group by connectivity within each coarse cell.** :math:`A,B,C,D` become node 1; :math:`E,F,H,I` become node 2; :math:`G,J` become node 3. Nodes 2 and 3 lie in the same coarse background cell but remain separated by solid.
   #. **Combine external connections and geometry.** Fine edges :math:`C\!-\!E` and :math:`D\!-\!F` become coarse edge :math:`1\!-\!2`. Faces internal to a merged group cease to be control-volume boundaries. Sum actual fine volumes and open areas to obtain each coarse node's volume and coarse edge's area.

   The paper uses :math:`\Lambda(v)` for the retained-volume fraction, corresponding to :math:`\kappa`, and :math:`\mathcal A(e)` for the open-face fraction, corresponding to :math:`\alpha`. Superscripts :math:`f,c` indicate fine and coarse levels. In two dimensions, a full coarse cell has four times the area and a full coarse edge twice the length:

   .. math::

      \Lambda(v^c)=\frac14\sum_{v^f\mapsto v^c}\Lambda(v^f),
      \qquad
      \mathcal A(e^c)=\frac12\sum_{e^f\mapsto e^c}\mathcal A(e^f).

   Each sum includes only pieces mapped to that coarse node or edge. Connectivity determines which pieces can merge; volume and open area determine the merged geometry. Construct the discrete equations from these coarse data. For static geometry, levels and fine-to-coarse maps can be prepared once and reused.

.. _l02-l2-multigrid:

2.9 用多重网格迭代修正电势
------------------------------------------------------------

.. _l02-l2-mg-correction:

粗层求什么：当前电势还需要补上的修正量
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   逐点松弛（例如 Gauss–Seidel）依次按每格方程更新该格电势，并使用刚更新的邻格值。做几轮这样的局部迭代称为 **平滑（Smooth）** ：它通常先削弱相邻格之间剧烈起伏的误差，剩下跨很多格缓慢变化的误差。放到粗网格上，同样的变化只跨较少的格子，因而可以更有效地处理。

   用论文的层号  :math:`m`  表示网格层： :math:`m`  越大越细， :math:`m=0`  是最粗层。 :math:`\varphi^m`  是该层当前电势， :math:`L^m`  是离散泊松算子， :math:`\rho^m`  是包含该层边界处理的离散右端。它们组成的  :math:`L^m\varphi^m=\rho^m` ，对应前文的  :math:`A\boldsymbol\phi=\mathbf b` 。残差  :math:`R^m`  是当前方程尚未平衡的量：

   .. math::

      R^m=\rho^m-L^m\varphi^m,
      \qquad L^m e^m=R^m.

   这里  :math:`e^m`  是要加到当前电势上的修正，单位为  :math:`\mathrm V` 。因为  :math:`L^m`  是线性算子，将修正方程与当前电势的算子值相加，便有  :math:`L^m(\varphi^m+e^m)=\rho^m` 。实际只近似求得修正，再重复迭代。若原壁面电势已固定，修正量在该壁面上取  :math:`e^B=0` ，使加回修正后仍满足给定电势。

.. container:: ap-lang ap-lang-en

   Point relaxation, such as Gauss–Seidel, updates each potential from its cell equation using the latest neighboring values. A few sweeps constitute **smoothing**: they usually reduce rapidly oscillating errors first, leaving errors that vary slowly across many cells. On a coarser grid the same variation spans fewer cells and can be treated more efficiently.

   Use level index :math:`m` as in the paper: larger :math:`m` means finer grids, with :math:`m=0` coarsest. :math:`\varphi^m` is the current potential, :math:`L^m` the discrete Poisson operator, and :math:`\rho^m` the discrete right-hand side including that level's boundary treatment. Thus :math:`L^m\varphi^m=\rho^m` corresponds to :math:`A\boldsymbol\phi=\mathbf b`. Residual :math:`R^m` is the remaining equation imbalance:

   .. math::

      R^m=\rho^m-L^m\varphi^m,
      \qquad L^m e^m=R^m.

   :math:`e^m` is the correction to add to the current potential, in :math:`\mathrm V`. Linearity gives :math:`L^m(\varphi^m+e^m)=\rho^m` when the correction equation is solved exactly. In practice the correction is approximate and the cycle is repeated. At a wall with fixed original potential, impose :math:`e^B=0` so that adding the correction preserves the boundary value.

.. _l02-l2-mg-vcycle:

一次 V-cycle：残差下传，修正上送
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   先在细层平滑几轮并重算残差，再用  **Coarsen（限制）** 把残差汇集到粗层作为修正方程的右端。粗层继续同样的过程，直到最粗层求解；返回时用  **Refine（延拓）** 把粗层修正传回细层并加到当前解上，再做几轮平滑：

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/v-cycle.svg
      :alt: 放大查看三级多重网格 V-cycle 流程
      :align: center
      :width: 760px

      依据文献 [4] §3.1、算法 1 整理的中文流程图，以三级网格为例。最细层更新电势  :math:`\varphi^2` ，进入粗层后求的是修正  :math:`e^1,e^0` 。左侧下行处理残差，右侧上行加回修正；

   .. math::

      L^{m-1}e^{m-1}\approx\operatorname{Coarsen}(R^m),
      \qquad
      \varphi^m\leftarrow\varphi^m+\operatorname{Refine}(e^{m-1}).

   Day 等采用体积加权的限制与分片常量的延拓：后者把一个粗节点的修正复制给它所对应的细节点。例如节点 2 的修正只传给  :math:`E,F,H,I` ，不会传给固体另一侧的  :math:`G,J` 。粗细对应表因此也决定误差修正该传到哪里。按前文积分方程存储的残差是通量总量的不平衡，可对所属细控制体相加；按单位体积存储时则需结合体积权重。论文的归一化定义见 §3.3。

   回到最细层后重新检查残差  :math:`R^{m_{\mathrm{hi}}}` ，其中  :math:`m_{\mathrm{hi}}`  是最细层号；未达到收敛要求就再走一轮 V-cycle。 **多重网格主要减少同一离散方程的迭代误差。** 最细层网格、几何和通量离散仍决定空间离散误差；粗化、细网格加密与高阶重建承担不同的工作。

.. container:: ap-lang ap-lang-en

   Smooth on the fine level and recompute its residual. **Coarsen (restriction)** transfers the residual to the coarse correction equation. Recurse to the coarsest solve. On the return path, **Refine (prolongation)** transfers the coarse correction to the finer level, adds it to the current solution, and is followed by smoothing:

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/v-cycle.svg
      :alt: Three-level multigrid V-cycle
      :align: center
      :width: 760px

      Three-level flow diagram based on [4], §3.1, Algorithm 1. The finest level updates potential :math:`\varphi^2`; the coarse levels solve for corrections :math:`e^1,e^0`. The downward path handles residuals; the upward path adds corrections. This diagram is based on the paper algorithm.

   .. math::

      L^{m-1}e^{m-1}\approx\operatorname{Coarsen}(R^m),
      \qquad
      \varphi^m\leftarrow\varphi^m+\operatorname{Refine}(e^{m-1}).

   Day et al. use volume-weighted restriction and piecewise-constant prolongation. Prolongation copies each coarse-node correction to its mapped fine nodes: node 2 corrects :math:`E,F,H,I`, but not :math:`G,J` across the solid. Fine-to-coarse maps therefore determine where corrections propagate. A residual stored as an integrated flux imbalance can be summed over fine control volumes. A residual stored per unit volume requires volume weights. See the paper's normalization in §3.3.

   On returning to the finest level, check :math:`R^{m_{\mathrm{hi}}}`, where :math:`m_{\mathrm{hi}}` is the finest index. Repeat the V-cycle until the convergence criterion is met. **Multigrid primarily reduces iteration error for the same discrete equations.** The finest mesh, geometry and flux discretization still determine spatial error. Coarsening, mesh refinement and higher-order reconstruction serve different purposes.

延伸阅读：多材料界面
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   界面两侧都需求解时，再展开下面的补充。

   .. raw:: html

      <details class="supplement" id="l02-l2-materials"><summary>壁面另一侧也是要求解的材料怎么办？——界面两侧耦合</summary><div class="supplement-body">
      <p>用 \(\pm\) 标记界面两侧材料，\(\varphi^\pm\) 表示两侧未知的解，\(\beta^\pm\) 是各材料内部的常数系数；上标 \(B\) 表示在界面上取值，界面通量为 \(\mathbf F^{B,\pm}=\beta^\pm\nabla\varphi^\pm|_B\)。应用到静电问题时，\(\varphi\) 对应电势 \(\phi\)，\(\beta^\pm\) 对应介电常数 \(\varepsilon^\pm\)，物理电位移为 \(-\mathbf F\) <a href="#l02-l2-ref-crockett11">[5, §1]</a>。</p>
      <figure><a href="../../../_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/materials.svg"><img alt="EB 方法配图，出处及读图说明见图注" src="../../../_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/materials.svg" style="width:560px"/></a><figcaption>两材料符号示意：单位法向 \(\hat{\mathbf n}^B\) 从负侧指向正侧，两侧电势都参与求解，界面值由耦合条件确定。</figcaption></figure>
      <p>用 \([a]=a^+-a^-\) 表示某个量从负侧到正侧的跳跃，界面条件写为：</p>
      <div class="equation">\[
      [\varphi^B]=g_D,\qquad [\mathbf F^B\cdot\hat{\mathbf n}^B]=g_N.
      \]</div>
      <p>这里 \(g_D,g_N\) 是<strong>两侧解与通量的已知跳跃量</strong>；\(g_D\) 与第一节的单侧壁面电势 \(\phi_D\) 含义不同。普通理想介质界面且无自由面电荷时，二者均为零。在两侧分别重建梯度，再联立跳跃条件，就能得到两侧通量与矩阵耦合。</p>
      </div></details>

.. container:: ap-lang ap-lang-en

   Expand the following supplement when both sides of an interface must be solved.

   .. raw:: html

      <details class="supplement" id="l02-l2-materials-en"><summary>What if the material on the other side must also be solved?</summary><div class="supplement-body">
      <p>Superscripts \(\pm\) identify the materials on either side. Their unknown solutions are \(\varphi^\pm\), with constant material coefficients \(\beta^\pm\). Superscript \(B\) means an interface value, and the interface gradient flux is \(\mathbf F^{B,\pm}=\beta^\pm\nabla\varphi^\pm|_B\). In electrostatics, \(\varphi\) corresponds to potential \(\phi\), \(\beta^\pm\) to permittivities \(\varepsilon^\pm\), and physical electric displacement to \(-\mathbf F\) <a href="#l02-l2-ref-crockett11-en">[5, §1]</a>.</p>
      <figure><a href="../../../_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/materials.svg"><img alt="Two-material interface; definitions and source are in the caption" src="../../../_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/materials.svg" style="width:560px"/></a><figcaption>Notation diagram: the unit normal \(\hat{\mathbf n}^B\) points from the minus side to the plus side. Both potentials are unknown; coupling conditions determine the interface values.</figcaption></figure>
      <p>With the jump convention \([a]=a^+-a^-\), the interface conditions are:</p>
      <div class="equation">\[
      [\varphi^B]=g_D,\qquad [\mathbf F^B\cdot\hat{\mathbf n}^B]=g_N.
      \]</div>
      <p>The prescribed \(g_D,g_N\) are <strong>jumps in the solution and coefficient-weighted normal gradient flux</strong>. \(g_D\) differs from the one-sided wall potential \(\phi_D\) in Lesson 1. Both jumps vanish at an ordinary ideal dielectric interface without free surface charge. Reconstruct gradients on both sides and enforce the jump conditions to obtain interface fluxes and matrix coupling.</p>
      </div></details>

.. _l02-l2-references:

参考文献与本节对应内容
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   .. raw:: html

      <ol>
      <li id="l02-l2-ref-schwartz06"><strong>开放面插值、三维法向梯度与低阶回退</strong><p>Schwartz, P.; Barad, M.; Colella, P.; Ligocki, T. (2006). <a href="https://doi.org/10.1016/j.jcp.2005.06.010" rel="noopener noreferrer" target="_blank">A Cartesian Grid Embedded Boundary Method for the Heat Equation and Poisson’s Equation in Three Dimensions</a>. <em>Journal of Computational Physics</em>, 211(2), 531–550.</p><p class="ref-scope">§2 式 (6)–(7) 对应 2.2；§2.1 式 (8)、(10) 对应 2.3。图中的二维数据是本页自定的手算案例。</p></li>
      <li id="l02-l2-ref-schwartz15"><strong>高精度几何矩生成</strong><p>Schwartz, P. et al. (2015). <a href="https://doi.org/10.2140/camcos.2015.10.83" rel="noopener noreferrer" target="_blank">High-accuracy embedded boundary grid generation using the divergence theorem</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 10(1), 83–96.</p><p class="ref-scope">§3 对应 2.4 的几何积分构造，§3.1–3.2 讨论未充分解析的几何与法向信息。</p></li>
      <li id="l02-l2-ref-dev17"><strong>单元平均值、WLS 与四阶通量离散</strong><p>Devendran, D.; Graves, D. T.; Johansen, H.; Ligocki, T. (2017). <a href="https://doi.org/10.2140/camcos.2017.12.51" rel="noopener noreferrer" target="_blank">A fourth-order Cartesian grid embedded boundary method for Poisson’s equation</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 12(1), 51–79.</p><p class="ref-scope">式 (4) 定义单元平均值，式 (18)–(23) 对应 \(M,C,\Phi,W,G,S\) 与通量模板；本页保留原文 \(\mathbf F=\nabla\phi\)，接回第一节时再转换为积分电场通量。</p></li>
      <li id="l02-l2-ref-day98"><strong>图结构、粗层几何与多重网格</strong><p>Day, M. S.; Colella, P.; Lijewski, M. J.; Rendleman, C. A.; Marcus, D. L. (1998). <a href="https://escholarship.org/uc/item/7xq402q1" rel="noopener noreferrer" target="_blank">Embedded Boundary Algorithms for Solving the Poisson Equation on Complex Domains</a>. LBNL-41811. <a href="https://ccse.lbl.gov/Publications/day/dclrm98/dclrm_abs.html" rel="noopener noreferrer" target="_blank">LBNL 作者稿入口</a>。</p><p class="ref-scope">图 7对应切格图结构；图 10及 §3.2 算法 2–4 对应连通合并；§3.1 算法 1 与 §3.3 对应 V-cycle、平滑和层间传递。本页两幅配图取自作者发布的 PostScript 版本，保留原有字母与面板标签。</p></li>
      <li id="l02-l2-ref-crockett11"><strong>不连续系数与材料界面耦合</strong><p>Crockett, R. K.; Colella, P.; Graves, D. T. (2011). <a href="https://doi.org/10.1016/j.jcp.2010.12.017" rel="noopener noreferrer" target="_blank">A Cartesian grid embedded boundary method for solving the Poisson and heat equations with discontinuous coefficients in three dimensions</a>. <em>Journal of Computational Physics</em>, 230(7), 2451–2469.</p><p class="ref-scope">对应多材料选读框：界面两侧的解与通量由跳跃条件耦合。</p></li>
      </ol>

.. container:: ap-lang ap-lang-en

   .. raw:: html

      <ol>
      <li id="l02-l2-ref-schwartz06-en"><strong>Open-face interpolation, three-dimensional normal gradients and fallback</strong><p>Schwartz, P.; Barad, M.; Colella, P.; Ligocki, T. (2006). <a href="https://doi.org/10.1016/j.jcp.2005.06.010" rel="noopener noreferrer" target="_blank">A Cartesian Grid Embedded Boundary Method for the Heat Equation and Poisson’s Equation in Three Dimensions</a>. <em>Journal of Computational Physics</em>, 211(2), 531–550.</p><p class="ref-scope">Section 2, Eqs. (6)–(7), supports §2.2; §2.1, Eqs. (8) and (10), supports §2.3. The two-dimensional numerical data are authored hand-calculation examples.</p></li>
      <li id="l02-l2-ref-schwartz15-en"><strong>Accurate geometric moments</strong><p>Schwartz, P. et al. (2015). <a href="https://doi.org/10.2140/camcos.2015.10.83" rel="noopener noreferrer" target="_blank">High-accuracy embedded boundary grid generation using the divergence theorem</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 10(1), 83–96.</p><p class="ref-scope">Section 3 supports the geometric integrals in §2.4; §3.1–3.2 discuss under-resolved geometry and normal information.</p></li>
      <li id="l02-l2-ref-dev17-en"><strong>Cell averages, WLS and fourth-order flux discretization</strong><p>Devendran, D.; Graves, D. T.; Johansen, H.; Ligocki, T. (2017). <a href="https://doi.org/10.2140/camcos.2017.12.51" rel="noopener noreferrer" target="_blank">A fourth-order Cartesian grid embedded boundary method for Poisson’s equation</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 12(1), 51–79.</p><p class="ref-scope">Equation (4) defines cell averages; Eqs. (18)–(23) define \(M,C,\Phi,W,G,S\) and the flux stencil. This lesson retains the paper convention \(\mathbf F=\nabla\phi\), converting to integrated electric-field flux when returning to Lesson 1.</p></li>
      <li id="l02-l2-ref-day98-en"><strong>Graphs, coarse geometry and multigrid</strong><p>Day, M. S.; Colella, P.; Lijewski, M. J.; Rendleman, C. A.; Marcus, D. L. (1998). <a href="https://escholarship.org/uc/item/7xq402q1" rel="noopener noreferrer" target="_blank">Embedded Boundary Algorithms for Solving the Poisson Equation on Complex Domains</a>. LBNL-41811. <a href="https://ccse.lbl.gov/Publications/day/dclrm98/dclrm_abs.html" rel="noopener noreferrer" target="_blank">LBNL author version</a>.</p><p class="ref-scope">Figure 7 explains cut-cell graphs; Figure 10 and §3.2, Algorithms 2–4, explain connectivity-based merging. Section 3.1, Algorithm 1, and §3.3 explain the V-cycle, smoothing and level transfer. The two figures use the author-hosted PostScript version and retain its original letters and panel labels.</p></li>
      <li id="l02-l2-ref-crockett11-en"><strong>Discontinuous coefficients and material-interface coupling</strong><p>Crockett, R. K.; Colella, P.; Graves, D. T. (2011). <a href="https://doi.org/10.1016/j.jcp.2010.12.017" rel="noopener noreferrer" target="_blank">A Cartesian grid embedded boundary method for solving the Poisson and heat equations with discontinuous coefficients in three dimensions</a>. <em>Journal of Computational Physics</em>, 230(7), 2451–2469.</p><p class="ref-scope">Supports the material-interface supplement: solution and flux on the two sides are coupled through jump conditions.</p></li>
      </ol>

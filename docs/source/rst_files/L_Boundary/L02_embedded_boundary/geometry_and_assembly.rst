.. rst-class:: ap-eb

Lesson 1: Geometry and Poisson Assembly
============================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   从切格写出电势方程，再用一个几何案例说明 EB 边界怎样生成。

   二维推导与三维几何示例 · 均匀介质 · 狄利克雷（给定壁面电势） · 网格中心存储

.. container:: ap-lang ap-lang-en

   Build a potential equation from a cut cell, then use one geometry example to explain how EB data are generated.

   Two-dimensional derivation and three-dimensional geometry example · Uniform medium · Dirichlet wall values · Cell-center potentials

.. _l02-geometry:

1.1 Cut-Cell Geometry
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   EB 是 Embedded Boundary（嵌入边界）的缩写，指在规则背景网格中表示穿过单元的真实几何边界。

   阶梯式边界（Step）按整格保留或排除单元。EB 让真实壁面穿过规则网格，用切割后属于求解区域的部分计算方程。 **电势点仍放在原网格中心；改变的是参与积分的面积、开放边和壁面位置。**

   本页求解  :math:`-\nabla^2\phi=s` ，其中  :math:`\phi`  是电势，体源  :math:`s=\rho/\varepsilon`  为净电荷密度  :math:`\rho`  除以均匀介电常数  :math:`\varepsilon` ；EB 壁面给定电势  :math:`\phi_D` 。二维按单位出平面厚度计算，以下使用面积与边长。

   方框圈出一个背景格。左下的浅蓝色是保留控制体 :math:`v_{i,j}`，右上的浅橙色是固体。左侧 :math:`f_{i-1/2,j}` 和下侧 :math:`f_{i,j-1/2}` 整段开放，上边靠左和右边靠下还各有一段绿色开口。橙色曲线 :math:`f^B_{i,j}` 是真实 EB 面，外法向 :math:`\hat{\mathbf n}_{i,j}` 从保留区指向固体。这里 :math:`|v|` （也就是后文的 :math:`|\Omega_i|` ）是保留区域的面积， :math:`|f|` 是二维开口的长度。面符号 :math:`f` 与 1.4 的几何函数 :math:`f(\mathbf x)` 各有含义。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/core-cell.svg
      :alt: 曲线切格的保留区域、四条开放边、物理壁面及外法向
      :align: center
      :width: 540px

      曲线切格示意。浅蓝区为保留控制体，绿线为开放网格边，橙线为物理壁面。讲义自绘，几何构造参考 Schwartz 等（2015）图 1。 `[7] <#l02-ref-eb-geometry-accuracy>`__

   .. list-table:: 本节核心符号速查（二维，单位出平面厚度）
      :class: l02-api-table
      :header-rows: 1
      :widths: 22 38 40

      * - 符号
        - 物理含义
        - 表达式或本页例子
      * - :math:`\Omega_i=v_{i,j}`，:math:`|\Omega_i|`
        - 第 :math:`i` 格留下的求解区域（控制体）及其面积（三维为体积）
        - :math:`|\Omega_i|=\kappa_i h^2`；:math:`h` 为完整格宽，:math:`\kappa_i` 为保留比例，体源总量为 :math:`s_i|\Omega_i|`
      * - :math:`\ell_f=|f|`
        - 两格共享网格边中落在求解区域内的开放边长
        - :math:`\ell_f=\alpha_f h`；:math:`\alpha_f` 为该边的开放比例
      * - :math:`\ell_{i,\mathrm{EB}}`
        - 真实壁面在这一格内截出的实际长度
        - 单独记录；1.2 节水平壁面手算例中为 :math:`h`
      * - :math:`d_{i,\mathrm{EB}}`、:math:`\mathbf n_{\mathrm{EB}}`
        - 网格中心到壁面的法向距离，以及指向求解区域之外的单位外法向
        - 1.2 节手算例取 :math:`d_{i,\mathrm{EB}}=3\,\mathrm{mm}`；电压单位记作直立的 :math:`\mathrm V`

   本页按保留区域决定是否分配未知量： :math:`\kappa_i>0`  的格子参与求解， :math:`\kappa_i=0`  的完全覆盖格不参与；切格的中心即使落在导体里，也仍可能需要保留。

   .. raw:: html

      <details class="supplement" id="l02-covered-cell-centre"><summary>中心落在导体里时，电势未知量怎样处理？</summary><div class="supplement-body">
      <p>在本页采用的网格中心方法中，只要 \(|\Omega_i|&gt;0\)，该格仍保留中心未知量 \(\phi_i\)。中心处于导体内时，\(\phi_i\) 表示求解侧电势向该点的<strong>数值延拓</strong>；给定的导体电势 \(\phi_D\) 施加在真实 EB 壁面上，两者分别进入离散方程。参见文献 <a href="#l02-ref-eb2d">[1]</a>。</p>
      <figure><a aria-label="放大查看中心落入导体的两种切格" href="../../../_static/L_Boundary/L02_embedded_boundary/figures/en/covered-cell-centre.svg"><img alt="EB 方法配图，出处及读图说明见图注" src="../../../_static/L_Boundary/L02_embedded_boundary/figures/en/covered-cell-centre.svg" style="width:600px"/></a><figcaption>固定几何对照：格宽均为 \(10\,\mathrm{mm}\)，中心点均在 \((5,5)\,\mathrm{mm}\)，并位于棕色导体内。绿色为参与积分的区域 \(\Omega_i\)。</figcaption></figure>
      <p>左图水平壁面位于 \(y=7\,\mathrm{mm}\)，上方保留高度为 \(3\,\mathrm{mm}\)，所以 \(\kappa_i=0.3\)。对单一直线或平面切割规则方格、立方格的情况，中心在导体内确实对应 \(\kappa_i&lt;0.5\)。右图是圆弧切割：中心也在导体内，但 \(\kappa_i\approx0.5295&gt;0.5\)。一般几何需分别检查中心位置与保留比例。</p>
      <p>第 1.2 小节用正距离计算的两点壁面公式，适用于中心位于求解侧、连线沿法向的情形。中心落入导体或恰好位于壁面时，应由邻近求解数据与真实壁面条件重建梯度，并一致地处理延拓值；不能将中心到壁面的距离取绝对值后直接套用该式。后面的壁面梯度重建用于说明这条处理路径。</p>
      </div></details>

   程序因此需要记录：每格的中心坐标与保留面积  :math:`|\Omega_i|` ，每条边的邻接单元  :math:`i,j`  与开放边长  :math:`\ell_f` ，以及 EB 壁面的位置、边长  :math:`\ell_{i,\mathrm{EB}}`  和外法向  :math:`\mathbf n_{\mathrm{EB}}` 。壁面电势  :math:`\phi_D`  作为边界条件给定。

.. container:: ap-lang ap-lang-en

   EB stands for **embedded boundary**: a physical geometric boundary that cuts through cells of a regular background mesh.

   A staircase boundary (Step) retains or excludes whole cells. EB allows the physical wall to cut a cell and integrates over the part belonging to the solution region. **Potential points stay at the original grid centers; the integration region, open faces and wall positions change.**

   We solve :math:`-\nabla^2\phi=s`, where :math:`\phi` is electric potential and :math:`s=\rho/\varepsilon` is net charge density :math:`\rho` divided by uniform permittivity :math:`\varepsilon`. The EB wall has prescribed potential :math:`\phi_D`. Two-dimensional calculations use unit out-of-plane thickness, so the derivation uses areas and edge lengths.

   The square is the background cell. The light blue region at lower left is the retained control volume :math:`v_{i,j}`. Light orange marks solid at upper right. The left face :math:`f_{i-1/2,j}` and the bottom face :math:`f_{i,j-1/2}` are fully open. The green segments on the top and right edges are partially open faces. The orange curve :math:`f^B_{i,j}` is the EB wall, with outward normal :math:`\hat{\mathbf n}_{i,j}` pointing from the retained region into solid. Here :math:`|v|`, denoted :math:`|\Omega_i|` below, is the retained area, and :math:`|f|` is the two-dimensional aperture length. Section 1.4 uses :math:`f(\mathbf x)` for the geometry function.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/core-cell.svg
      :alt: Retained region, four open edges, physical wall and outward normal for a curved cut cell
      :align: center
      :width: 540px

      Cut-cell schematic. Blue marks the retained control volume, green marks open grid edges and orange marks the wall. Independently drawn for this lesson, with Schwartz et al. (2015), Fig. 1, as the geometric reference. `[7] <#l02-ref-eb-geometry-accuracy-en>`__

   .. list-table:: Core notation for this section (2-D, unit out-of-plane thickness)
      :class: l02-api-table
      :header-rows: 1
      :widths: 22 38 40

      * - Symbol
        - Meaning
        - Formula or value in this lesson
      * - :math:`\Omega_i=v_{i,j}`, :math:`|\Omega_i|`
        - Retained control volume of cell :math:`i` and its area (volume in 3-D)
        - :math:`|\Omega_i|=\kappa_i h^2`; :math:`h` is full cell width, :math:`\kappa_i` is retained fraction, total source is :math:`s_i|\Omega_i|`
      * - :math:`\ell_f=|f|`
        - Open length of a shared grid edge lying in the solution region
        - :math:`\ell_f=\alpha_f h`; :math:`\alpha_f` is the open fraction
      * - :math:`\ell_{i,\mathrm{EB}}`
        - Actual physical wall length cut inside this cell
        - Stored separately; equals :math:`h` for the horizontal wall in §1.2
      * - :math:`d_{i,\mathrm{EB}}`, :math:`\mathbf n_{\mathrm{EB}}`
        - Perpendicular distance from cell center to wall, and unit outward normal pointing out of the solution region
        - §1.2 uses :math:`d_{i,\mathrm{EB}}=3\,\mathrm{mm}`; voltage uses upright :math:`\mathrm V`

   Unknown allocation depends on the retained region: cells with :math:`\kappa_i>0` participate in the solve, while fully covered cells with :math:`\kappa_i=0` do not. A cut-cell center may lie inside the conductor and still need to be retained.

   .. raw:: html

      <details class="supplement" id="l02-covered-cell-centre-en"><summary>What happens when the cell center lies inside the conductor?</summary><div class="supplement-body">
      <p>In this cell-centered method, a cell retains its unknown \(\phi_i\) whenever \(|\Omega_i|&gt;0\). If the center lies inside the conductor, \(\phi_i\) represents a <strong>numerical extension</strong> of the solution-side potential to that point. The prescribed conductor potential \(\phi_D\) is imposed on the physical EB wall; the two enter the equation separately. See <a href="#l02-ref-eb2d-en">[1]</a>.</p>
      <figure><a aria-label="Enlarge the two cut cells with centers inside the conductor" href="../../../_static/L_Boundary/L02_embedded_boundary/figures/en/covered-cell-centre.svg"><img alt="Planar and curved cut cells with centers inside the conductor" src="../../../_static/L_Boundary/L02_embedded_boundary/figures/en/covered-cell-centre.svg" style="width:600px"/></a><figcaption>Geometry comparison. Both cells have width \(10\,\mathrm{mm}\) and center \((5,5)\,\mathrm{mm}\) inside the brown conductor. Green denotes the integration region \(\Omega_i\).</figcaption></figure>
      <p>The left wall is at \(y=7\,\mathrm{mm}\), retaining a \(3\,\mathrm{mm}\) height and hence \(\kappa_i=0.3\). For a square or cube cut by a single line or plane, a center inside solid does imply \(\kappa_i&lt;0.5\). The right example has a circular wall and a center inside solid but \(\kappa_i\approx0.5295&gt;0.5\). General geometry requires separate checks of center location and retained fraction.</p>
      <p>The positive-distance, two-point wall formula in §1.2 applies when the center is on the solution side and the connecting line follows the normal. If the center is inside the conductor or on the wall, reconstruct the gradient from nearby solution data and the physical boundary condition, treating the extension consistently. Taking the absolute center-to-wall distance and inserting it directly into that formula is insufficient. The later wall-gradient reconstruction explains the appropriate approach.</p>
      </div></details>

   The program therefore records each cell's center and retained area :math:`|\Omega_i|`; the adjacent cell indices :math:`i,j` and open length :math:`\ell_f` of each shared edge; and the position, length :math:`\ell_{i,\mathrm{EB}}` and outward normal :math:`\mathbf n_{\mathrm{EB}}` of its EB wall. :math:`\phi_D` is prescribed as a boundary condition.

.. _l02-equation:

1.2 Local Poisson Equation
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   对保留区域积分，散度定理将泊松方程变成边界通量之和：开放面通量  :math:`F_{i,f}`  与 EB 壁面通量  :math:`F_{i,\mathrm{EB}}`  相加，等于源项总量  :math:`s_i|\Omega_i|` 。 :math:`F`  是法向电场分量  :math:`\mathbf E\cdot\mathbf n`  沿边积分的结果； :math:`\mathbf E=-\nabla\phi` ， :math:`\mathbf n`  为该边的外法向。

   .. math::

      \sum_{f\in\mathcal F_i}F_{i,f}+F_{i,\mathrm{EB}}=s_i\kappa_i h^2.

   :math:`\mathcal F_i`  是这一格的开放网格边集合。以中心位于求解侧的水平壁面说明正交两点近似：共享面用两格电势差  :math:`\phi_i-\phi_j`  除以中心间距  :math:`h` ，估计法向电场分量  :math:`\mathbf E\cdot\mathbf n` ，再乘开放边长  :math:`\ell_f` ，得到  :math:`F_{i,f}` ；壁面同理，用电势差  :math:`\phi_i-\phi_D`  除以法向距离  :math:`d_{i,\mathrm{EB}}` ，再乘实际 EB 边长  :math:`\ell_{i,\mathrm{EB}}` ，得到  :math:`F_{i,\mathrm{EB}}` 。

   .. math::

      \begin{aligned}
      F_{i,f}&\approx T_{ij}(\phi_i-\phi_j),
      &T_{ij}&=\frac{\ell_f}{h},\\[5pt]
      F_{i,\mathrm{EB}}&\approx T_{i,\mathrm{EB}}(\phi_i-\phi_D),
      &T_{i,\mathrm{EB}}&=\frac{\ell_{i,\mathrm{EB}}}{d_{i,\mathrm{EB}}}.
      \end{aligned}

   第一行连接本格与邻格的未知电势  :math:`\phi_i,\phi_j` ；第二行连接本格与已知壁面电势  :math:`\phi_D` 。字母  :math:`T`  表示几何通量系数，与电势  :math:`\phi_D`  分开记。同一共享面在两格中的外法向相反，因此  :math:`F_{j,f}=-F_{i,f}` 。

   三维仍按正交两点近似，将边长换成开放面积： :math:`T_{ij}=|A_f|/d_{ij}` 、 :math:`T_{i,\mathrm{EB}}=|A_{i,\mathrm{EB}}|/d_{i,\mathrm{EB}}` ，其中  :math:`d_{ij}`  是两格电势点沿面法向的间距（均匀网格为  :math:`h` ），体源总量相应为  :math:`s_i|\Omega_i|=s_i\kappa_i h^3` 。

   将通量表达式代回守恒式并展开，把含未知电势  :math:`\phi_i,\phi_j`  的项留在左边，将已知壁面项  :math:`-T_{i,\mathrm{EB}}\phi_D`  移到右边：

   .. math::

      \underbrace{\left(\sum_{j\text{ 为邻格}}T_{ij}+T_{i,\mathrm{EB}}\right)}_{A_{ii}}\phi_i
      +\sum_{j\text{ 为邻格}}\underbrace{(-T_{ij})}_{A_{ij}}\phi_j
      =\underbrace{s_i\kappa_i h^2+T_{i,\mathrm{EB}}\phi_D}_{b_i}.

   下括号标出了要填入第  :math:`i`  行的量：本格电势前的系数是  :math:`A_{ii}` ，邻格电势前的系数是  :math:`A_{ij}` ，右边已知量合为  :math:`b_i` 。把本格也纳入求和，得到  :math:`\sum_j A_{ij}\phi_j=b_i` 。所有行组成系数矩阵  :math:`A` ，所有中心电势组成未知向量  :math:`\boldsymbol\phi` ，所有右端组成已知向量  :math:`\mathbf b` ，合写为  :math:`A\boldsymbol\phi=\mathbf b` 。

.. container:: ap-lang ap-lang-en

   Integrating over the retained region and applying the divergence theorem converts Poisson's equation into a boundary-flux balance. Open-face fluxes :math:`F_{i,f}` plus wall flux :math:`F_{i,\mathrm{EB}}` equal total source :math:`s_i|\Omega_i|`. Here :math:`F` integrates the normal electric field :math:`\mathbf E\cdot\mathbf n` over edge length, with :math:`\mathbf E=-\nabla\phi` and outward edge normal :math:`\mathbf n`.

   .. math::

      \sum_{f\in\mathcal F_i}F_{i,f}+F_{i,\mathrm{EB}}=s_i\kappa_i h^2.

   :math:`\mathcal F_i` is the set of open grid edges. For a horizontal wall with the center on the solution side, a two-point orthogonal approximation divides :math:`\phi_i-\phi_j` by center spacing :math:`h` to estimate :math:`\mathbf E\cdot\mathbf n`, then multiplies by open length :math:`\ell_f`. At the wall, divide :math:`\phi_i-\phi_D` by normal distance :math:`d_{i,\mathrm{EB}}` and multiply by actual length :math:`\ell_{i,\mathrm{EB}}`:

   .. math::

      \begin{aligned}
      F_{i,f}&\approx T_{ij}(\phi_i-\phi_j),
      &T_{ij}&=\frac{\ell_f}{h},\\[5pt]
      F_{i,\mathrm{EB}}&\approx T_{i,\mathrm{EB}}(\phi_i-\phi_D),
      &T_{i,\mathrm{EB}}&=\frac{\ell_{i,\mathrm{EB}}}{d_{i,\mathrm{EB}}}.
      \end{aligned}

   The first line connects unknown cell potentials :math:`\phi_i,\phi_j`; the second connects :math:`\phi_i` to known wall value :math:`\phi_D`. :math:`T` denotes a geometric flux coefficient, separate from potential. Opposite outward normals on a shared face give :math:`F_{j,f}=-F_{i,f}`.

   In three dimensions, the orthogonal two-point approximation replaces length with open area: :math:`T_{ij}=|A_f|/d_{ij}` and :math:`T_{i,\mathrm{EB}}=|A_{i,\mathrm{EB}}|/d_{i,\mathrm{EB}}`. :math:`d_{ij}` is the normal separation of the two potential points, equal to :math:`h` on a uniform grid. The source becomes :math:`s_i|\Omega_i|=s_i\kappa_i h^3`.

   Substitute the flux expressions and expand. Keep terms containing unknown :math:`\phi_i,\phi_j` on the left and move the known wall term :math:`-T_{i,\mathrm{EB}}\phi_D` to the right:

   .. math::

      \underbrace{\left(\sum_{j\text{ neighboring }i}T_{ij}+T_{i,\mathrm{EB}}\right)}_{A_{ii}}\phi_i
      +\sum_{j\text{ neighboring }i}\underbrace{(-T_{ij})}_{A_{ij}}\phi_j
      =\underbrace{s_i\kappa_i h^2+T_{i,\mathrm{EB}}\phi_D}_{b_i}.

   The underbraces identify row :math:`i`: :math:`A_{ii}` multiplies its own potential, :math:`A_{ij}` a neighboring potential, and :math:`b_i` combines known terms. Including the diagonal in the sum gives :math:`\sum_j A_{ij}\phi_j=b_i`. The rows form matrix :math:`A`, the center potentials form :math:`\boldsymbol\phi`, and the known terms form :math:`\mathbf b`, giving :math:`A\boldsymbol\phi=\mathbf b`.

Numerical Substitution
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/worked-cell.svg
      :alt: 放大查看手算参数图
      :align: center
      :width: 420px

      手算图：矩形切格，绿色为保留区。

   本格中心电势记  :math:`\phi_i` ，壁面给定  :math:`\phi_D=1\,\mathrm V` 。背景格为  :math:`10\times10\,\mathrm{mm}` ，保留区是该格上方  :math:`10\times8\,\mathrm{mm}`  的矩形，因此  :math:`\kappa_i=0.8` ；中心到壁面的距离为  :math:`d_{i,\mathrm{EB}}=3\,\mathrm{mm}` 。开放边长取自图中： :math:`\ell_L=\ell_R=8\,\mathrm{mm}` 、 :math:`\ell_T=10\,\mathrm{mm}` 、 :math:`h=\ell_{i,\mathrm{EB}}=10\,\mathrm{mm}` 。净电荷密度  :math:`\rho=500\,\mathrm{nC/m^3}` ，介电常数取真空值  :math:`\varepsilon=\varepsilon_0` 。手算另给定左、右、上邻格电势  :math:`\phi_L=\phi_R=\phi_T=1\,\mathrm V` 。下标  :math:`L,R,T`  分别指左、右、上邻格。由此得到对应共享面和壁面的几何系数：

   :math:`T_L=T_R=0.8` ， :math:`T_T=1` ，  :math:`T_{i,\mathrm{EB}}=10/3` 。

   体源总量  :math:`s_i\kappa_i h^2\approx 4.517637\,\mathrm V` 。于是对角系数为 :math:`A_{ii}=0.8+0.8+1+10/3=89/15`，右端已知量为 :math:`b_i=s_i\kappa_i h^2+T_{i,\mathrm{EB}}\phi_D\approx 4.517637+(10/3)\times1\approx 7.850970\,\mathrm V`。

   代入后，本格方程为：

   .. math::

      \begin{aligned}
      \frac{89}{15}\phi_i-0.8\phi_L
      &-0.8\phi_R-\phi_T\\
      &\approx7.850970\,\mathrm V.
      \end{aligned}

   代入上文给定的邻点电势，得到  :math:`\phi_i\approx 1.761399\,\mathrm V` 。

   整张网格中，邻点电势也要与本格一起求解。

.. container:: ap-lang ap-lang-en

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/worked-cell.svg
      :alt: Dimensions and parameters for the hand calculation
      :align: center
      :width: 420px

      Hand-calculation figure: a rectangular cut cell; green is the retained region.

   Let :math:`\phi_i` be the cell-center potential and :math:`\phi_D=1\,\mathrm V` the wall value. The background cell is :math:`10\times10\,\mathrm{mm}`; the retained region is the :math:`10\times8\,\mathrm{mm}` rectangle above the wall, so :math:`\kappa_i=0.8`. The center-to-wall distance is :math:`d_{i,\mathrm{EB}}=3\,\mathrm{mm}`. The open lengths read from the figure are :math:`\ell_L=\ell_R=8\,\mathrm{mm}`, :math:`\ell_T=10\,\mathrm{mm}`, and :math:`h=\ell_{i,\mathrm{EB}}=10\,\mathrm{mm}`. Net charge density is :math:`\rho=500\,\mathrm{nC/m^3}` and permittivity is :math:`\varepsilon=\varepsilon_0`. For this calculation, the left, right and top neighbor potentials are additionally prescribed as :math:`\phi_L=\phi_R=\phi_T=1\,\mathrm V`. Subscripts :math:`L,R,T` denote those neighbors. Hence the geometric coefficients are:

   :math:`T_L=T_R=0.8`, :math:`T_T=1`, :math:`T_{i,\mathrm{EB}}=10/3`.

   The integrated source is :math:`s_i\kappa_i h^2\approx 4.517637\,\mathrm V`. Thus the diagonal entry is :math:`A_{ii}=0.8+0.8+1+10/3=89/15` and the right-hand side is :math:`b_i=s_i\kappa_i h^2+T_{i,\mathrm{EB}}\phi_D\approx 4.517637+(10/3)\times1\approx 7.850970\,\mathrm V`.

   Substitution gives the cell equation:

   .. math::

      \begin{aligned}
      \frac{89}{15}\phi_i-0.8\phi_L
      &-0.8\phi_R-\phi_T\\
      &\approx7.850970\,\mathrm V.
      \end{aligned}

   Using the neighboring values prescribed above gives :math:`\phi_i\approx 1.761399\,\mathrm V`.

   On a complete mesh, neighboring potentials are also solved together with this cell.

.. _l02-assembly:

1.3 Global Assembly and Solution
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   为每个参与求解的单元分配编号，对应一个网格中心电势  :math:`\phi_i`  和矩阵的一行。先置  :math:`A=0` 、 :math:`\mathbf b=0` ，再按下面的规则累加。每张共享面只遍历一次，同时写入相邻两行。

   共享面要写入两行，是因为从第  :math:`i`  格流出的通量，同时流入第  :math:`j`  格，所以两格的外向通量互为相反数。下面分别展开这两项； :math:`A_{ij}`  的第一个下标  :math:`i`  指方程所在的行，第二个下标  :math:`j`  指它所乘的电势  :math:`\phi_j` 。

   .. list-table::
      :header-rows: 1
      :widths: 1 1 1

      * - 来自哪里
        - 矩阵  :math:`A`  增加什么
        - 右端  :math:`\mathbf b`  增加什么
      * - 第  :math:`i`  格的体源  :math:`s_i`
        - —
        - :math:`b_i\mathrel{+}=s_i\kappa_i h^2`
      * - 共享面  :math:`i\leftrightarrow j`
        - 写入第  :math:`i`  格方程： :math:`F_{i,f}\approx\underbrace{T_{ij}}_{\text{加到 }A_{ii}}\phi_i+\underbrace{(-T_{ij})}_{\text{加到 }A_{ij}}\phi_j`
        - —
      * - 共享面  :math:`i\leftrightarrow j`
        - 写入第  :math:`j`  格方程： :math:`F_{j,f}\approx\underbrace{(-T_{ij})}_{\text{加到 }A_{ji}}\phi_i+\underbrace{T_{ij}}_{\text{加到 }A_{jj}}\phi_j`
        - —
      * - 1.2 节手算图中的正交 EB 壁面
        - :math:`A_{ii}\mathrel{+}=T_{i,\mathrm{EB}}`
        - :math:`b_i\mathrel{+}=T_{i,\mathrm{EB}}\phi_D`

   表中的“加到”和  :math:`\mathrel{+}=`  都表示累加：这张面贡献的系数填入对应位置后，其他面还会继续往这些位置加数。

.. container:: ap-lang ap-lang-en

   Number each participating cell, assigning one center potential :math:`\phi_i` and one matrix row. Initialize :math:`A=0` and :math:`\mathbf b=0`, then accumulate the contributions below. Traverse each shared face once and update both adjacent rows.

   A shared face contributes to two rows because flux leaving cell :math:`i` enters cell :math:`j`, so their outward fluxes have opposite signs. In :math:`A_{ij}`, the first subscript identifies the equation row and the second the potential :math:`\phi_j` it multiplies.

   .. list-table::
      :header-rows: 1
      :widths: 1 1 1

      * - Contribution
        - Increment to matrix :math:`A`
        - Increment to right-hand side :math:`\mathbf b`
      * - Cell :math:`i` source :math:`s_i`
        - —
        - :math:`b_i\mathrel{+}=s_i\kappa_i h^2`
      * - Shared face :math:`i\leftrightarrow j`
        - Row :math:`i`: :math:`F_{i,f}\approx\underbrace{T_{ij}}_{\text{add to }A_{ii}}\phi_i+\underbrace{(-T_{ij})}_{\text{add to }A_{ij}}\phi_j`
        - —
      * - Shared face :math:`i\leftrightarrow j`
        - Row :math:`j`: :math:`F_{j,f}\approx\underbrace{(-T_{ij})}_{\text{add to }A_{ji}}\phi_i+\underbrace{T_{ij}}_{\text{add to }A_{jj}}\phi_j`
        - —
      * - Orthogonal EB wall in the §1.2 hand-calculation figure
        - :math:`A_{ii}\mathrel{+}=T_{i,\mathrm{EB}}`
        - :math:`b_i\mathrel{+}=T_{i,\mathrm{EB}}\phi_D`

   “Add to” and :math:`\mathrel{+}=` both mean accumulation: after inserting this face's coefficients, other faces continue adding to the same entries.

Wall-Normal Reconstruction
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/slanted-wall.svg
      :alt: 放大查看斜壁示意图
      :align: center
      :width: 560px

      线性拟合示意：蓝色虚线从壁面点指向网格中心，长  :math:`d_{\mathrm{line}}` ；绿色箭头为单位外法向  :math:`\mathbf n_{\mathrm{EB}}` 。

   电势差  :math:`\phi_j-\phi_D`  除以连线长度  :math:`d_{\mathrm{line}}` ，估计的是从壁面点走向该中心的变化率。壁面通量需要的法向导数  :math:`(\partial_n\phi)_{\mathrm{EB}}` ，则是梯度  :math:`\nabla\phi`  在单位外法向  :math:`\mathbf n_{\mathrm{EB}}`  上的分量。因此用周围网格电势  :math:`\phi_j`  拟合局部平面，再取法向分量。

   由中心位置与壁面几何，可先算出乘在各中心电势前的权重  :math:`w_j` ，以及乘在壁面电势前的权重  :math:`w_{\mathrm{EB}}` ，单位均为  :math:`\mathrm{m^{-1}}` 。保留电势  :math:`\phi_j`  为未知量，壁面通量写成：

   .. math::

      F_{i,\mathrm{EB}}\approx-\ell_{i,\mathrm{EB}}
      \left(\sum_j w_j\phi_j+w_{\mathrm{EB}}\phi_D\right).

   于是把  :math:`-\ell_{i,\mathrm{EB}}w_j`  加进  :math:`A_{ij}` ，把已知项  :math:`+\ell_{i,\mathrm{EB}}w_{\mathrm{EB}}\phi_D`  加进  :math:`b_i` 。它继续遵循“未知项在左、已知项在右”的规则，只是会用到更多周围电势。

   .. raw:: html

      <details class="supplement" id="l02-slanted-weights">
      <summary>推导补充：斜壁面的权重 \(w_j,w_{\mathrm{EB}}\) 从哪里来？</summary>
      <div class="supplement-body">
      <p>目标是把壁面法向导数写成各网格中心电势 \(\phi_j\) 的线性组合。先用附近电势拟合一个局部平面，再取它沿壁面外法向 \(\mathbf n_{\mathrm{EB}}\) 的斜率；整理后，每个电势前的乘数就是权重。</p>
      <h4>1. 用坐标差描述这个平面</h4>
      <p>选壁面点 \(\mathbf x_{\mathrm{EB}}\)，其电势为给定值 \(\phi_D\)；周围网格中心组成采样集合 \(S_i\)。令 \(\mathbf a=(a_x,a_y)^\top\) 表示待拟合的电势梯度，单位为 \(\mathrm{V/m}\)：</p>
      <div class="equation">\[
      \phi(\mathbf x)\approx \phi_D+\mathbf a\cdot(\mathbf x-\mathbf x_{\mathrm{EB}}).
      \]</div>
      <p>记第 \(j\) 个网格中心坐标为 \(\mathbf x_j\)，将它相对壁面点的坐标差写成矩阵 \(D\) 的一行，电势差写成向量 \(\mathbf v\) 的一项。下标 \(j,:\) 表示第 \(j\) 行，上标 \(\top\) 表示转置：</p>
      <div class="equation">\[
      D_{j,:}=(\mathbf x_j-\mathbf x_{\mathrm{EB}})^\top,\qquad v_j=\phi_j-\phi_D,\qquad D\mathbf a\approx\mathbf v.
      \]</div>
      <h4>2. 选出最贴近这些点的梯度</h4>
      <p>采样点多于两个时，一个平面通常无法恰好通过所有点。最小二乘让预测电势差 \(D\mathbf a\) 与实际电势差 \(\mathbf v\) 的总平方偏差最小。对 \(\mathbf a\) 求导并令其为零，得到：</p>
      <div class="equation">\[
      \min_{\mathbf a}\|D\mathbf a-\mathbf v\|^2
      \ \Longrightarrow\ D^\top D\mathbf a=D^\top\mathbf v
      \ \Longrightarrow\ \mathbf a=(D^\top D)^{-1}D^\top\mathbf v.
      \]</div>
      <p>二维要求这些位移提供两个独立方向，即 \(D\) 满列秩。公式中的逆矩阵用于说明关系；程序可用 QR 分解直接求最小二乘解，避免显式求逆。</p>
      <h4>3. 取法向分量，读出权重</h4>
      <p>梯度 \(\mathbf a\) 与外法向 \(\mathbf n_{\mathrm{EB}}\) 点乘，就得到法向导数。将上式代入，并把只依赖几何的部分记为 \(\mathbf w\)：</p>
      <div class="equation">\[
      \begin{aligned}
      \mathbf w^\top&amp;=\mathbf n_{\mathrm{EB}}^\top(D^\top D)^{-1}D^\top,\\[4pt]
      (\partial_n\phi)_{\mathrm{EB}}
      &amp;\approx\mathbf w^\top\mathbf v
      =\sum_{j\in S_i}w_j(\phi_j-\phi_D)\\
      &amp;=\sum_{j\in S_i}w_j\phi_j
      +\underbrace{\left(-\sum_{j\in S_i}w_j\right)}_{w_{\mathrm{EB}}}\phi_D.
      \end{aligned}
      \]</div>
      <p>权重 \(w_j,w_{\mathrm{EB}}\) 的单位为 \(\mathrm{m^{-1}}\)，由坐标和法向先行算出；电势 \(\phi_j\) 仍是全局方程的未知量。最后乘 \(-\ell_{i,\mathrm{EB}}\)，便得到上面的壁面通量和装配系数。</p>
      <p>改用只保留法向变化的正交两点近似时，\(w_i=-1/d_{i,\mathrm{EB}}\)、\(w_{\mathrm{EB}}=1/d_{i,\mathrm{EB}}\)，于是 \(F_{i,\mathrm{EB}}\approx(\ell_{i,\mathrm{EB}}/d_{i,\mathrm{EB}})(\phi_i-\phi_D)\)，与第 1.2 小节一致。</p>
      <p class="source-note">对应文献 <a href="#l02-ref-eb3d">[2]</a> §2.1 式 (10) 的线性最小二乘思路；这里写成二维权重形式。若进一步采用高阶多项式、加权最小二乘与高精度几何积分，可参见 Devendran 等（2017）的四阶 EB 方法 <a href="#l02-ref-eb-fourth-order">[8]</a>。</p>
      </div></details>

   把上表与斜壁规则放进循环，便得到完整的装配顺序。计算域外边界也必须施加边界条件；下列流程以各边界均给定电势为例。

   装配顺序 · 伪代码

   .. code-block:: text

      A, b = 零矩阵, 零向量
      for 每个求解单元 i:
          b[i] += s[i] * kappa[i] * h**2   # 体源 × 保留面积

      for 每个共享面 f（相邻单元 i, j）:
          T = ell[f] / h                 # 开放边长 / 中心间距
          按上表把 ±T 写入相邻两行

      for 每块 EB 或计算域外边界（所属单元 i）:
          根据几何重建法向梯度权重 w
          将未知电势 phi[j] 的系数加入 A[i,j]
          将给定边界电势 phi_D 的贡献加入 b[i]

      phi = 求解线性系统(A, b)

   所有行合起来就是  :math:`A\boldsymbol\phi=\mathbf b` 。求解后，每个编号  :math:`i`  得到电势  :math:`\phi_i` 。检查时同时看两件事：残差  :math:`A\boldsymbol\phi-\mathbf b`  是否小，以及在已知解问题上电势  :math:`\phi_i`  是否正确。残差衡量这套方程解得怎样，已知解对照检验离散关系是否写对。

.. container:: ap-lang ap-lang-en

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/slanted-wall.svg
      :alt: Inclined-wall geometry and normal-gradient reconstruction
      :align: center
      :width: 560px

      Linear-fit diagram. The blue dashed segment from the wall point to a grid center has length :math:`d_{\mathrm{line}}`. The green arrow is the unit outward normal :math:`\mathbf n_{\mathrm{EB}}`.

   Dividing :math:`\phi_j-\phi_D` by connecting length :math:`d_{\mathrm{line}}` estimates the rate of change toward that center. Wall flux instead needs :math:`(\partial_n\phi)_{\mathrm{EB}}`, the component of :math:`\nabla\phi` along :math:`\mathbf n_{\mathrm{EB}}`. Fit a local plane to nearby potentials :math:`\phi_j` and take its normal component.

   The center positions and wall geometry determine weights :math:`w_j` for the center potentials and :math:`w_{\mathrm{EB}}` for the wall value, all in :math:`\mathrm{m^{-1}}`. Keeping :math:`\phi_j` unknown, write:

   .. math::

      F_{i,\mathrm{EB}}\approx-\ell_{i,\mathrm{EB}}
      \left(\sum_j w_j\phi_j+w_{\mathrm{EB}}\phi_D\right).

   Add :math:`-\ell_{i,\mathrm{EB}}w_j` to :math:`A_{ij}` and the known contribution :math:`+\ell_{i,\mathrm{EB}}w_{\mathrm{EB}}\phi_D` to :math:`b_i`. Unknown terms stay on the left and known terms move right; the reconstruction simply uses more nearby potentials.

   .. raw:: html

      <details class="supplement" id="l02-slanted-weights-en">
      <summary>Derivation: Where do the inclined-wall weights \(w_j,w_{\mathrm{EB}}\) come from?</summary>
      <div class="supplement-body">
      <p>Express the wall-normal derivative as a linear combination of center potentials \(\phi_j\). Fit a local plane to nearby potentials, then take its slope along \(\mathbf n_{\mathrm{EB}}\). The multipliers of the potentials are the required weights.</p>
      <h4>1. Describe the plane using coordinate differences</h4>
      <p>Choose wall point \(\mathbf x_{\mathrm{EB}}\) with prescribed value \(\phi_D\), and nearby center set \(S_i\). Let \(\mathbf a=(a_x,a_y)^\top\) be the fitted potential gradient, in \(\mathrm{V/m}\):</p>
      <div class="equation">\[
      \phi(\mathbf x)\approx \phi_D+\mathbf a\cdot(\mathbf x-\mathbf x_{\mathrm{EB}}).
      \]</div>
      <p>For center \(\mathbf x_j\), put its displacement from the wall point into one row of matrix \(D\), and its potential difference into vector \(\mathbf v\). Subscript \(j,:\) means row \(j\), and \(\top\) denotes transpose:</p>
      <div class="equation">\[
      D_{j,:}=(\mathbf x_j-\mathbf x_{\mathrm{EB}})^\top,\qquad v_j=\phi_j-\phi_D,\qquad D\mathbf a\approx\mathbf v.
      \]</div>
      <h4>2. Find the gradient that best fits the samples</h4>
      <p>With more than two samples, a plane usually cannot fit all values exactly. Least squares minimizes the total squared difference between predicted \(D\mathbf a\) and observed \(\mathbf v\). Differentiate with respect to \(\mathbf a\) and set the result to zero:</p>
      <div class="equation">\[
      \min_{\mathbf a}\|D\mathbf a-\mathbf v\|^2
      \ \Longrightarrow\ D^\top D\mathbf a=D^\top\mathbf v
      \ \Longrightarrow\ \mathbf a=(D^\top D)^{-1}D^\top\mathbf v.
      \]</div>
      <p>In two dimensions the displacements must provide two independent directions, so \(D\) needs full column rank. The inverse expresses the mathematical relation; an implementation can solve the least-squares problem with QR factorization without explicitly forming an inverse.</p>
      <h4>3. Take the normal component and identify the weights</h4>
      <p>The dot product of \(\mathbf a\) and \(\mathbf n_{\mathrm{EB}}\) gives the normal derivative. Substitute the expression above and collect the geometry-dependent part in \(\mathbf w\):</p>
      <div class="equation">\[
      \begin{aligned}
      \mathbf w^\top&amp;=\mathbf n_{\mathrm{EB}}^\top(D^\top D)^{-1}D^\top,\\[4pt]
      (\partial_n\phi)_{\mathrm{EB}}
      &amp;\approx\mathbf w^\top\mathbf v
      =\sum_{j\in S_i}w_j(\phi_j-\phi_D)\\
      &amp;=\sum_{j\in S_i}w_j\phi_j
      +\underbrace{\left(-\sum_{j\in S_i}w_j\right)}_{w_{\mathrm{EB}}}\phi_D.
      \end{aligned}
      \]</div>
      <p>Weights \(w_j,w_{\mathrm{EB}}\), in \(\mathrm{m^{-1}}\), are precomputed from positions and the normal. Potentials \(\phi_j\) remain global unknowns. Multiplication by \(-\ell_{i,\mathrm{EB}}\) gives the wall flux and assembly coefficients used above.</p>
      <p>The orthogonal two-point approximation retains only normal variation: \(w_i=-1/d_{i,\mathrm{EB}}\) and \(w_{\mathrm{EB}}=1/d_{i,\mathrm{EB}}\). Hence \(F_{i,\mathrm{EB}}\approx(\ell_{i,\mathrm{EB}}/d_{i,\mathrm{EB}})(\phi_i-\phi_D)\), matching §1.2.</p>
      <p class="source-note">This follows the linear least-squares idea in <a href="#l02-ref-eb3d-en">[2]</a>, §2.1, Eq. (10), written as two-dimensional weights. Higher-order polynomials, WLS and accurate geometric integration are developed in the fourth-order EB method of Devendran et al. (2017) <a href="#l02-ref-eb-fourth-order-en">[8]</a>.</p>
      </div></details>

   Combining the table and inclined-wall rule gives the full assembly sequence. The outer boundary also needs conditions; the following pseudocode assumes prescribed potential on all boundaries.

   Assembly sequence · Pseudocode

   .. code-block:: text

      A, b = zero_matrix, zero_vector
      for each solution cell i:
          b[i] += s[i] * kappa[i] * h**2   # source times retained area

      for each shared face f between cells i and j:
          T = ell[f] / h                 # open length / center spacing
          add the signed T coefficients to the two adjacent rows

      for each EB or outer-boundary patch belonging to cell i:
          reconstruct normal-gradient weights w from geometry
          add unknown-potential coefficients to A[i,j]
          add the prescribed potential phi_D contribution to b[i]

      phi = solve_linear_system(A, b)

   Together the rows form :math:`A\boldsymbol\phi=\mathbf b`. The solve assigns :math:`\phi_i` to each index :math:`i`. Check both the residual :math:`A\boldsymbol\phi-\mathbf b` and agreement with a known solution. The residual tests how well these equations were solved; the known solution tests the discretization itself.

.. _l02-geometry-input:

1.4 EB Geometry Generation
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   前面假设壁面位置已经知道。现在用一个案例说明它从哪里来：在边长  :math:`100\,\mathrm{mm}`  的规则盒子中，放入球心  :math:`\mathbf c=(50,50,50)\,\mathrm{mm}` 、半径  :math:`R=20\,\mathrm{mm}`  的球形电极，球外是求解区域。我们先定义球面，再让它与背景网格相交。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/geometry-inputs.svg
      :alt: 放大查看函数、STL 与切格示意图
      :align: center
      :width: 760px

      本页球形电极案例：左右为  :math:`z=50\,\mathrm{mm}`  切片，中间为对应 STL。棕色为电极，绿色为求解域；右图蓝段为开放边，绿色外法向朝电极内部。

.. container:: ap-lang ap-lang-en

   The preceding sections assumed a known wall. Consider a :math:`100\,\mathrm{mm}` box containing a spherical electrode centered at :math:`\mathbf c=(50,50,50)\,\mathrm{mm}` with radius :math:`R=20\,\mathrm{mm}`. The solution region is outside the sphere. First define its surface, then intersect it with the background grid.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/geometry-inputs.svg
      :alt: Analytic geometry, STL surface and cut-cell construction
      :align: center
      :width: 760px

      Spherical-electrode example. The left and right panels are :math:`z=50\,\mathrm{mm}` slices; the middle panel shows the corresponding STL. Brown is electrode, green is solution region. Blue segments on the right are open edges, and the green outward normal points into the electrode.

.. _l02-geometry-function:

Option 1: Analytic Surfaces
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   以空间位置  :math:`\mathbf x`  为输入，定义几何函数  :math:`f(\mathbf x)` ：电极内部为正、求解区域为负，零等值面就是 EB。下式  :math:`\|\mathbf x-\mathbf c\|`  是该位置到球心的距离； :math:`f`  描述形状，与电势  :math:`\phi`  区分：

   .. math::

      f(\mathbf x)=R-\|\mathbf x-\mathbf c\|,
      \qquad
      \begin{cases}
      f>0 &: \text{电极内部},\\
      f=0 &: \text{EB 表面},\\
      f<0 &: \text{求解区域}.
      \end{cases}

   把球心  :math:`\mathbf c`  和半径  :math:`R`  代进去，就能判断任意位置在哪一侧。例如球心处  :math:`f=20\,\mathrm{mm}` ，点  :math:`(80,50,50)\,\mathrm{mm}`  处  :math:`f=-10\,\mathrm{mm}` 。画出  :math:`f=0`  就得到球面；对于光滑表面，求解区域外法向为  :math:`\mathbf n_{\mathrm{EB}}=\nabla f/\|\nabla f\|` ，本例指向球心。

   .. note::

      **正负号约定因库而异**：本节按 AMReX 等几何库的常见习惯取“电极内部为正、求解区域为负”；而 :doc:`L02 程序说明 <program_guide>` 中的 C++ 接口取相反约定（**气相/求解区域为正，固体为负**）。把这里的隐函数写进 L02 代码时，整体取负号即可。

.. container:: ap-lang ap-lang-en

   Define geometry function :math:`f(\mathbf x)` from position :math:`\mathbf x`: positive inside the electrode, negative in the solution region and zero on EB. :math:`\|\mathbf x-\mathbf c\|` is distance to the sphere center. The shape function :math:`f` is distinct from potential :math:`\phi`:

   .. math::

      f(\mathbf x)=R-\|\mathbf x-\mathbf c\|,
      \qquad
      \begin{cases}
      f>0 &: \text{inside electrode},\\
      f=0 &: \text{EB surface},\\
      f<0 &: \text{solution region}.
      \end{cases}

   Substituting :math:`\mathbf c` and :math:`R` identifies either side at any position. At the center, :math:`f=20\,\mathrm{mm}`; at :math:`(80,50,50)\,\mathrm{mm}`, :math:`f=-10\,\mathrm{mm}`. The zero contour gives the sphere. On a smooth surface, the solution-region outward normal is :math:`\mathbf n_{\mathrm{EB}}=\nabla f/\|\nabla f\|`, pointing toward the sphere center here.

   .. note::

      **Sign conventions vary by library**: this section uses the common convention (e.g. AMReX) where solid is positive and the solution region is negative. By contrast, L02's own C++ API in the :doc:`program guide <program_guide>` uses **positive in gas (solution region) and negative in solid**; simply negate :math:`f(\mathbf x)` when porting formulas to L02.

.. _l02-geometry-primitives:

Option 2: Built-in Geometry
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   对于同一个球，也可以直接给几何库提供“球心  :math:`\mathbf c`  + 半径  :math:`R` ”。平面、球、圆柱和盒子通常都有对应几何对象。复杂形状可由基本体做并集、交集或挖孔；沿用“内部为正”的约定，两个几何函数  :math:`f_A,f_B`  可组合为：

   .. math::

      \begin{aligned}
      \text{并集 }A\cup B:&\quad f=\max(f_A,f_B),\\
      \text{交集 }A\cap B:&\quad f=\min(f_A,f_B),\\
      \text{挖去 }B\ (A\setminus B):&\quad f=\min(f_A,-f_B).
      \end{aligned}

   例如两个球形电极取并集，或从一个盒状电极中挖去圆柱孔。组合结果仍用正负号表示两侧；交线、棱角处需要按各局部表面处理法向。

.. container:: ap-lang ap-lang-en

   The same sphere can be supplied as center :math:`\mathbf c` plus radius :math:`R` to a geometry library. Planes, spheres, cylinders and boxes usually have built-in representations. Combine them using unions, intersections or subtraction. With the positive-inside convention, two functions :math:`f_A,f_B` give:

   .. math::

      \begin{aligned}
      \text{Union }A\cup B:&\quad f=\max(f_A,f_B),\\
      \text{Intersection }A\cap B:&\quad f=\min(f_A,f_B),\\
      \text{Subtract }B\ (A\setminus B):&\quad f=\min(f_A,-f_B).
      \end{aligned}

   Examples include the union of two spherical electrodes or a cylindrical hole in a box electrode. The combined sign still identifies the two sides. At edges and intersections, treat the normals of the local surfaces appropriately.

.. _l02-geometry-stl:

Option 3: STL Import
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   在 CAD 中建立同一个球，导出 STL，球面就被一组小三角片近似。读入三角片后，几何模块判断网格与这些片的相交关系。STL 三角片描述电极表面，电势未知量仍放在规则背景网格中心。

   导出时应形成闭合、朝向一致的实体表面，并约定坐标单位：本例 STL 坐标按 mm 保存，进入以 m 为单位的计算时乘  :math:`10^{-3}` 。STL 的实体外法向通常朝球外；本例求解区域的外法向  :math:`\mathbf n_{\mathrm{EB}}`  朝球内，使用时按求解侧确定方向。三角片粗细决定曲面近似精度，需随背景网格一起检查。几何库入口与格式说明见  `[4] <#l02-ref-eb-geometry>`__ 、 `[6] <#l02-ref-stl>`__ 。

   .. raw:: html

      <details class="supplement" id="l02-geometry-input-examples"><summary>可选：第三方库 AMReX 中的几何输入示例（对照参考）</summary><div class="supplement-body">
      <p>下面以常用的第三方网格库 AMReX 为例，展示上述球形电极的三维几何初始化（L02 本身独立编译，不依赖 AMReX；L02 自己的 C++ 入口见 <a href="program_guide.html">程序说明</a>）。设 \(\texttt{geom}\) 已描述计算盒与规则网格，长度统一用 m；内置球体中 \(\texttt{false}\) 表示求解区域在球外：</p>
      <pre><code>amrex::EB2::SphereIF sphere(0.020, {0.050, 0.050, 0.050}, false);
      auto shop = amrex::EB2::makeShop(sphere);
      amrex::EB2::Build(shop, geom, 0, 0);</code></pre>
      <p>若改为 STL 输入，可使用本例的 <a download="" href="../../../_static/L_Boundary/L02_embedded_boundary/sphere-mm.stl">sphere-mm.stl</a>（960 个三角片，坐标单位约定为 mm），在输入文件中设置：</p>
      <pre><code>eb2.geom_type = stl
      eb2.stl_file = sphere-mm.stl
      eb2.stl_scale = 0.001</code></pre>
      <p>随后调用 \(\texttt{amrex::EB2::Build(geom, 0, 0)}\)。两种输入都交给 EB 几何模块生成切格数据；这些是 AMReX 的接口示例，几何输入仍需与实际求解器连接。见 <a href="https://amrex-codes.github.io/amrex/docs_html/EB.html#initializing-the-geometric-database" rel="noopener noreferrer" target="_blank">AMReX 几何初始化说明</a>。</p>
      </div></details>

.. container:: ap-lang ap-lang-en

   Build the same sphere in CAD and export STL, approximating its surface with triangles. The geometry module intersects the grid with those triangles. They describe the electrode surface; potential unknowns remain at the regular background-grid centers.

   Export a closed, consistently oriented solid surface and specify coordinate units. This example stores STL coordinates in mm, requiring a :math:`10^{-3}` scale in an m-based calculation. STL solid normals usually point out of the sphere, whereas the solution-region normal :math:`\mathbf n_{\mathrm{EB}}` points inward here. Select directions according to the solution side. Check surface triangulation accuracy together with grid resolution. See the geometry interfaces in `[4] <#l02-ref-eb-geometry-en>`__ and format description in `[6] <#l02-ref-stl-en>`__.

   .. raw:: html

      <details class="supplement" id="l02-geometry-input-examples-en"><summary>Optional: Third-party AMReX geometry input example (for reference)</summary><div class="supplement-body">
      <p>As a reference from the third-party library AMReX (L02 itself is standalone and does not depend on AMReX; see the <a href="program_guide.html">program guide</a> for L02's own C++ API), assume \(\texttt{geom}\) already describes the computational box and regular mesh, with lengths in m. For the built-in sphere, \(\texttt{false}\) selects the solution region outside the sphere:</p>
      <pre><code>amrex::EB2::SphereIF sphere(0.020, {0.050, 0.050, 0.050}, false);
      auto shop = amrex::EB2::makeShop(sphere);
      amrex::EB2::Build(shop, geom, 0, 0);</code></pre>
      <p>For STL input, use the example <a download="" href="../../../_static/L_Boundary/L02_embedded_boundary/sphere-mm.stl">sphere-mm.stl</a>, containing 960 triangles with coordinates in mm, and set:</p>
      <pre><code>eb2.geom_type = stl
      eb2.stl_file = sphere-mm.stl
      eb2.stl_scale = 0.001</code></pre>
      <p>Then call \(\texttt{amrex::EB2::Build(geom, 0, 0)}\). Both inputs let the EB geometry module generate cut-cell data. These are AMReX interface examples; geometry input must still be connected to the actual solver. See <a href="https://amrex-codes.github.io/amrex/docs_html/EB.html#initializing-the-geometric-database" rel="noopener noreferrer" target="_blank">AMReX geometry initialization</a>.</p>
      </div></details>

Grid Intersections
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   三种方式最终都要确定哪些格子被壁面切到，计算保留体积  :math:`|\Omega_i|` 、开放面积  :math:`|A_f|` 、EB 面积  :math:`|A_{i,\mathrm{EB}}|` 、位置与法向。仅检查格子顶点可能漏掉格内的小物体，因此需要几何相交检测，必要时细分近边界区域。

   先在右图的二维切片上看一条边： :math:`x=40\,\mathrm{mm}` 、 :math:`y\in[30,40]\,\mathrm{mm}` 。代入圆方程，求出这段边上交点的纵坐标  :math:`y_*` ，再计算开放边长  :math:`\ell_f`  和开放比例  :math:`\alpha_f` ：

   .. math::

      \begin{aligned}
      y_*&=50\,\mathrm{mm}-\sqrt{(20\,\mathrm{mm})^2-(10\,\mathrm{mm})^2}
      \approx32.6795\,\mathrm{mm},\\
      \ell_f&=y_*-30\,\mathrm{mm}\approx2.6795\,\mathrm{mm},\\
      \alpha_f&=\frac{\ell_f}{h}=\frac{2.6795\,\mathrm{mm}}{10\,\mathrm{mm}}\approx0.26795.
      \end{aligned}

   这里算的是切片中的开放边长比例。真正的三维计算使用  :math:`\alpha_f=|A_f|/h^2` 、 :math:`\kappa_i=|\Omega_i|/h^3` ，由表面与网格面的求交、封闭多面体积分得到。几何确定后，再给壁面施加电势  :math:`\phi_D`  或其他边界条件，接回第 1.2、1.3 小节的通量与装配。利用散度定理高精度生成这些几何量及更高阶几何积分的方法，见 Schwartz 等（2015） `[7] <#l02-ref-eb-geometry-accuracy>`__ 。

.. container:: ap-lang ap-lang-en

   All three approaches identify cut cells and compute retained volume :math:`|\Omega_i|`, open area :math:`|A_f|`, EB area :math:`|A_{i,\mathrm{EB}}|`, positions and normals. Checking vertices alone can miss small objects inside a cell; use geometric intersection tests and subdivide near the boundary when necessary.

   Consider one edge in the right-hand two-dimensional slice: :math:`x=40\,\mathrm{mm}` and :math:`y\in[30,40]\,\mathrm{mm}`. Use the circle equation to find intersection height :math:`y_*`, then calculate open length :math:`\ell_f` and fraction :math:`\alpha_f`:

   .. math::

      \begin{aligned}
      y_*&=50\,\mathrm{mm}-\sqrt{(20\,\mathrm{mm})^2-(10\,\mathrm{mm})^2}
      \approx32.6795\,\mathrm{mm},\\
      \ell_f&=y_*-30\,\mathrm{mm}\approx2.6795\,\mathrm{mm},\\
      \alpha_f&=\frac{\ell_f}{h}=\frac{2.6795\,\mathrm{mm}}{10\,\mathrm{mm}}\approx0.26795.
      \end{aligned}

   This calculation gives an open-length fraction in a slice. A three-dimensional solver uses :math:`\alpha_f=|A_f|/h^2` and :math:`\kappa_i=|\Omega_i|/h^3` from surface-face intersections and enclosed-volume integration. After geometry is known, apply :math:`\phi_D` or other wall conditions and return to the flux construction and assembly in §1.2–1.3. For accurate geometric quantities and higher moments using the divergence theorem, see Schwartz et al. (2015) `[7] <#l02-ref-eb-geometry-accuracy-en>`__.

.. _l02-boundary-extras:

Other Boundary Conditions and Curved EB
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   以下沿用  :math:`-\nabla^2\phi=s`  和外向电场通量  :math:`F=-\int\partial_n\phi\,\mathrm d\ell`  的约定，说明其他边界条件与曲线几何怎样进入方程，按需要展开。

   .. raw:: html

      <details class="supplement" id="l02-neumann-boundary">
      <summary>番外一 · 诺依曼（Neumann）：已知穿过壁面的通量</summary>
      <div class="supplement-body">
      <p>这里给定电场的外法向分量 \(q_N=\mathbf E\cdot\mathbf n_{\mathrm{EB}}=-\partial_n\phi\)，单位为 \(\mathrm{V/m}\)。当它在这段壁面上为常量时，壁面通量已经知道：</p>
      <div class="equation">\[
      F_{i,\mathrm{EB}}=\ell_{i,\mathrm{EB}}q_N,\qquad
      \sum_fF_{i,f}=s_i\kappa_i h^2-\ell_{i,\mathrm{EB}}q_N.
      \]</div>
      <p>因此，这块壁面只修改右端：\(b_i\mathrel{-}=\ell_{i,\mathrm{EB}}q_N\)，矩阵 \(A\) 无新增项。减号来自把已知的外向通量从等式左边移到右边。例如 \(\ell_{i,\mathrm{EB}}=0.010\,\mathrm m\)、\(q_N=100\,\mathrm{V/m}\)，壁面通量为 \(1\,\mathrm V\)，右端就减去 \(1\,\mathrm V\)。</p>
      <p>零通量对应 \(q_N=0\)。如果输入给的是电势法向导数 \(g_N=\partial_n\phi\)，则先取 \(q_N=-g_N\)，相应地 \(b_i\mathrel{+}=\ell_{i,\mathrm{EB}}g_N\)。这里使用电场通量；若给定电位移通量 \(\mathbf D\cdot\mathbf n\)，需先除以介电常数 \(\varepsilon\)。</p>
      <p><strong>全部边界都是 Neumann 时</strong>，每个连通求解区域的边界总通量必须等于内部源项总量：</p>
      <div class="equation">\[
      \sum_{\text{全部边界段}}F_{\mathrm{boundary}}
      =\sum_i s_i\kappa_i h^2.
      \]</div>
      <p>还需给每个连通区域选一个电势参考，例如固定一点电势或指定平均电势；因为只给梯度时，所有电势同时加一个常数仍满足原方程。</p>
      <p class="source-note">边界条件定义见参考文献 <a href="#l02-ref-boundary-types">[3]</a>，纯 Neumann 问题的相容条件与电势参考见 <a href="#l02-ref-pure-neumann">[5]</a>。</p>
      </div></details>

   .. raw:: html

      <details class="supplement" id="l02-robin-boundary">
      <summary>番外二 · Robin：壁面电势与法向变化率满足一个关系</summary>
      <div class="supplement-body">
      <p>Robin 条件同时包含壁面电势 \(\phi_{\mathrm{EB}}\) 和法向导数 \(\partial_n\phi\)：</p>
      <div class="equation">\[
      a_R\phi_{\mathrm{EB}}+b_R\partial_n\phi=c_R.
      \]</div>
      <p>\(a_R,b_R,c_R\) 是给定的边界参数，\(b_R\) 与方程右端 \(b_i\) 不同。一种单位约定是 \(a_R\) 无量纲、\(b_R\) 为长度、\(c_R\) 为电势。比如取 \(a_R=1\)、\(b_R=L_R&gt;0\)、\(c_R=\phi_{\mathrm{ext}}\)，其中 \(L_R\) 是控制响应强弱的长度，\(\phi_{\mathrm{ext}}\) 是外界参考电势；外向电场分量 \(q=(\phi_{\mathrm{EB}}-\phi_{\mathrm{ext}})/L_R\) 随两者的电势差变化。</p>
      <h4>先看正文的正交壁面</h4>
      <p>为缩短算式，这里记 \(d=d_{i,\mathrm{EB}}&gt;0\)、\(\ell=\ell_{i,\mathrm{EB}}\)，中心位于壁面的求解侧。沿外法向从中心走到壁面，\(\partial_n\phi\approx(\phi_{\mathrm{EB}}-\phi_i)/d\)。代入边界条件，先解出壁面电势，再写出通量：</p>
      <div class="equation">\[
      \begin{aligned}
      a_R\phi_{\mathrm{EB}}+b_R\frac{\phi_{\mathrm{EB}}-\phi_i}{d}&amp;=c_R,\\[3pt]
      \phi_{\mathrm{EB}}&amp;=\frac{c_Rd+b_R\phi_i}{a_Rd+b_R},\\[3pt]
      F_{i,\mathrm{EB}}\approx\ell\frac{\phi_i-\phi_{\mathrm{EB}}}{d}
      &amp;=\underbrace{\frac{\ell a_R}{a_Rd+b_R}}_{\text{加到 }A_{ii}}\phi_i
      -\underbrace{\frac{\ell c_R}{a_Rd+b_R}}_{\text{移到右端，加到 }b_i}.
      \end{aligned}
      \]</div>
      <p>这就把未知的壁面电势消去了。取 \(d=0.003\,\mathrm m\)、\(\ell=0.010\,\mathrm m\)、\(a_R=1\)、\(b_R=0.002\,\mathrm m\)、\(c_R=1\,\mathrm V\)，得到 \(A_{ii}\mathrel{+}=2\)、\(b_i\mathrel{+}=2\,\mathrm V\)。若本格暂取 \(\phi_i=2\,\mathrm V\)，则这块壁面通量为 \(2(2\,\mathrm V)-2\,\mathrm V=2\,\mathrm V\)。</p>
      <p>令 \(b_R=0\)、\(a_R\ne0\)，就回到给定电势 \(\phi_D=c_R/a_R\)；令 \(a_R=0\)、\(b_R\ne0\)，就回到给定通量 \(q_N=-c_R/b_R\)。</p>
      <h4>斜壁处，使用上面推导的权重</h4>
      <p>将梯度写成 \(\partial_n\phi\approx\sum_jw_j\phi_j+w_{\mathrm{EB}}\phi_{\mathrm{EB}}\)，与 Robin 条件联立，同样消去 \(\phi_{\mathrm{EB}}\)。记 \(\Delta_R=a_R+b_Rw_{\mathrm{EB}}\)，得到：</p>
      <div class="equation">\[
      \begin{aligned}
      F_{i,\mathrm{EB}}&amp;\approx-\ell\frac{a_R\sum_jw_j\phi_j+w_{\mathrm{EB}}c_R}{\Delta_R},\\[4pt]
      A_{ij}&amp;\mathrel{+}=-\frac{\ell a_Rw_j}{\Delta_R},\qquad
      b_i\mathrel{+}=\frac{\ell w_{\mathrm{EB}}c_R}{\Delta_R}.
      \end{aligned}
      \]</div>
      <p>这些消元式要求分母非零；若局部消元退化，可保留壁面电势为额外未知量，与边界关系联立。正交情形代入 \(w_i=-1/d\)、\(w_{\mathrm{EB}}=1/d\)，即得到前一组系数。</p>
      <p class="source-note">边界条件定义见参考文献 <a href="#l02-ref-boundary-types">[3]</a> §4.4；以上装配式按本页的外向通量约定推得。</p>
      </div></details>

   .. raw:: html

      <details class="supplement" id="l02-curved-boundary">
      <summary>番外三 · 曲线 EB：沿曲线分段计算，再把通量相加</summary>
      <div class="supplement-body">
      <p>曲线的不同位置有不同法向。可以把格内的 EB 曲线 \(\Gamma_{i,\mathrm{EB}}\) 分成若干短线段，对每段分别计算通量；三维则用小面片。<strong>电势未知量 \(\phi_j\) 仍存放在原网格中心，边界积分点只是计算通量的位置。</strong></p>
      <ol>
      <li><strong>更新切割几何。</strong>用同一份曲线近似计算保留面积 \(|\Omega_i|=\kappa_i h^2\)、开放边长 \(\ell_f\)，以及第 \(k\) 段的长度 \(\Delta\ell_k\)、中点 \(\mathbf x_k\) 和向外单位法向 \(\mathbf n_k\)。两侧单元共用同一张开放面的几何和通量。</li>
      <li><strong>逐段求通量。</strong>在 \(\mathbf x_k\) 处按 \(\mathbf n_k\) 重建法向导数，再乘该段长度 \(\Delta\ell_k\)。若给定 Neumann 通量 \(q_N(\mathbf x_k)\)，直接使用它；Robin 则逐段套用上一框的消元式。</li>
      <li><strong>累加到所属格。</strong>把各小段对矩阵 \(A\) 与右端 \(\mathbf b\) 的贡献相加，得到整块曲线 EB 的贡献。</li>
      </ol>
      <div class="equation">\[
      F_{i,\mathrm{EB}}=-\int_{\Gamma_{i,\mathrm{EB}}}\partial_n\phi\,\mathrm d\ell
      \approx-\sum_k\Delta\ell_k\,\nabla\phi(\mathbf x_k)\cdot\mathbf n_k.
      \]</div>
      <p>以 Dirichlet 条件为例，每段的壁面值是 \(\phi_D(\mathbf x_k)\)，几何权重记为 \(w_{kj},w_{k,\mathrm{EB}}\)。其中 \(w_{kj}\) 对应第 \(k\) 段重建时使用的第 \(j\) 个网格电势，未使用的点权重记为零：</p>
      <div class="equation">\[
      \begin{aligned}
      F_{i,\mathrm{EB}}&amp;\approx-\sum_k\Delta\ell_k
      \left(\sum_jw_{kj}\phi_j+w_{k,\mathrm{EB}}\phi_D(\mathbf x_k)\right),\\[4pt]
      A_{ij}&amp;\mathrel{+}=-\sum_k\Delta\ell_k w_{kj},\\
      b_i&amp;\mathrel{+}=\sum_k\Delta\ell_k w_{k,\mathrm{EB}}\phi_D(\mathbf x_k).
      \end{aligned}
      \]</div>
      <p>细分小段可以改善曲线与边界积分的近似；梯度重建仍使用周围网格电势。需要随网格与边界分段加密检查误差。三维时，将 \(\Delta\ell_k\) 换为小面片面积 \(\Delta A_k\)，体源使用保留体积 \(\kappa_i h^3\)。</p>
      <p class="source-note">不规则区域的三维 EB 离散见参考文献 <a href="#l02-ref-eb3d">[2]</a> §2，几何数据结构见 <a href="#l02-ref-eb-geometry">[4]</a>。上面的逐段求和式按本页的边界积分展开。</p>
      </div></details>

   多材料界面的扩展可参见 Crockett 等（2011） `[9] <#l02-ref-eb-material-interface>`__ ：当两侧材料系数不同且两侧均需求解时，用解与通量的跳跃条件连接两侧。

.. container:: ap-lang ap-lang-en

   The following supplements retain :math:`-\nabla^2\phi=s` and outward electric-field flux :math:`F=-\int\partial_n\phi\,\mathrm d\ell`, explaining how other boundary conditions and curved geometry enter the equations.

   .. raw:: html

      <details class="supplement" id="l02-neumann-boundary-en">
      <summary>Supplement 1 · Neumann: Prescribed wall flux</summary>
      <div class="supplement-body">
      <p>Prescribe the normal electric field \(q_N=\mathbf E\cdot\mathbf n_{\mathrm{EB}}=-\partial_n\phi\), in \(\mathrm{V/m}\). If constant along this wall segment, its integrated flux is already known:</p>
      <div class="equation">\[
      F_{i,\mathrm{EB}}=\ell_{i,\mathrm{EB}}q_N,\qquad
      \sum_fF_{i,f}=s_i\kappa_i h^2-\ell_{i,\mathrm{EB}}q_N.
      \]</div>
      <p>This wall changes only the right-hand side: \(b_i\mathrel{-}=\ell_{i,\mathrm{EB}}q_N\), with no new matrix term. The minus sign moves the known outward flux from the left to the right. For \(\ell_{i,\mathrm{EB}}=0.010\,\mathrm m\) and \(q_N=100\,\mathrm{V/m}\), the flux is \(1\,\mathrm V\), so subtract \(1\,\mathrm V\) from the right-hand side.</p>
      <p>Zero flux means \(q_N=0\). If the input is potential derivative \(g_N=\partial_n\phi\), use \(q_N=-g_N\), giving \(b_i\mathrel{+}=\ell_{i,\mathrm{EB}}g_N\). These formulas use electric-field flux. Prescribed displacement flux \(\mathbf D\cdot\mathbf n\) must first be divided by permittivity \(\varepsilon\).</p>
      <p>For <strong>pure Neumann boundaries</strong>, total boundary flux must equal total volume source in each connected solution region:</p>
      <div class="equation">\[
      \sum_{\text{all boundary segments}}F_{\mathrm{boundary}}
      =\sum_i s_i\kappa_i h^2.
      \]</div>
      <p>Each connected region also needs a potential reference, for example one fixed value or a prescribed average. With gradients alone, adding a constant to every potential leaves the equations unchanged.</p>
      <p class="source-note">Boundary definitions are given in <a href="#l02-ref-boundary-types-en">[3]</a>; pure-Neumann compatibility and the potential reference are explained in <a href="#l02-ref-pure-neumann-en">[5]</a>.</p>
      </div></details>

   .. raw:: html

      <details class="supplement" id="l02-robin-boundary-en">
      <summary>Supplement 2 · Robin: Relating wall potential and normal derivative</summary>
      <div class="supplement-body">
      <p>A Robin condition includes both wall potential \(\phi_{\mathrm{EB}}\) and its normal derivative \(\partial_n\phi\):</p>
      <div class="equation">\[
      a_R\phi_{\mathrm{EB}}+b_R\partial_n\phi=c_R.
      \]</div>
      <p>The boundary parameters \(a_R,b_R,c_R\) are prescribed; \(b_R\) differs from right-hand side \(b_i\). One unit convention makes \(a_R\) dimensionless, \(b_R\) a length and \(c_R\) a potential. For example, \(a_R=1\), \(b_R=L_R&gt;0\), \(c_R=\phi_{\mathrm{ext}}\) use response length \(L_R\) and external reference potential \(\phi_{\mathrm{ext}}\). The outward field \(q=(\phi_{\mathrm{EB}}-\phi_{\mathrm{ext}})/L_R\) responds to the potential difference.</p>
      <h4>Start with the orthogonal wall</h4>
      <p>Write \(d=d_{i,\mathrm{EB}}&gt;0\) and \(\ell=\ell_{i,\mathrm{EB}}\), with the center on the solution side. Along the outward normal, \(\partial_n\phi\approx(\phi_{\mathrm{EB}}-\phi_i)/d\). Substitute into the boundary relation, eliminate the wall potential and evaluate the flux:</p>
      <div class="equation">\[
      \begin{aligned}
      a_R\phi_{\mathrm{EB}}+b_R\frac{\phi_{\mathrm{EB}}-\phi_i}{d}&amp;=c_R,\\[3pt]
      \phi_{\mathrm{EB}}&amp;=\frac{c_Rd+b_R\phi_i}{a_Rd+b_R},\\[3pt]
      F_{i,\mathrm{EB}}\approx\ell\frac{\phi_i-\phi_{\mathrm{EB}}}{d}
      &amp;=\underbrace{\frac{\ell a_R}{a_Rd+b_R}}_{\text{add to }A_{ii}}\phi_i
      -\underbrace{\frac{\ell c_R}{a_Rd+b_R}}_{\text{move right; add to }b_i}.
      \end{aligned}
      \]</div>
      <p>The wall potential has been eliminated. With \(d=0.003\,\mathrm m\), \(\ell=0.010\,\mathrm m\), \(a_R=1\), \(b_R=0.002\,\mathrm m\), \(c_R=1\,\mathrm V\), the increments are \(A_{ii}\mathrel{+}=2\) and \(b_i\mathrel{+}=2\,\mathrm V\). A temporary value \(\phi_i=2\,\mathrm V\) gives wall flux \(2(2\,\mathrm V)-2\,\mathrm V=2\,\mathrm V\).</p>
      <p>Taking \(b_R=0\), \(a_R\ne0\) recovers Dirichlet value \(\phi_D=c_R/a_R\). Taking \(a_R=0\), \(b_R\ne0\) recovers prescribed flux \(q_N=-c_R/b_R\).</p>
      <h4>At an inclined wall, use the reconstructed weights</h4>
      <p>Write \(\partial_n\phi\approx\sum_jw_j\phi_j+w_{\mathrm{EB}}\phi_{\mathrm{EB}}\), combine it with the Robin relation and again eliminate \(\phi_{\mathrm{EB}}\). With \(\Delta_R=a_R+b_Rw_{\mathrm{EB}}\), this gives:</p>
      <div class="equation">\[
      \begin{aligned}
      F_{i,\mathrm{EB}}&amp;\approx-\ell\frac{a_R\sum_jw_j\phi_j+w_{\mathrm{EB}}c_R}{\Delta_R},\\[4pt]
      A_{ij}&amp;\mathrel{+}=-\frac{\ell a_Rw_j}{\Delta_R},\qquad
      b_i\mathrel{+}=\frac{\ell w_{\mathrm{EB}}c_R}{\Delta_R}.
      \end{aligned}
      \]</div>
      <p>These eliminations require nonzero denominators. If local elimination degenerates, retain the wall potential as an extra unknown and solve it with the boundary relation. Substituting \(w_i=-1/d\) and \(w_{\mathrm{EB}}=1/d\) recovers the orthogonal coefficients.</p>
      <p class="source-note">See <a href="#l02-ref-boundary-types-en">[3]</a>, §4.4, for the boundary definition. The assembly expressions above follow this lesson's outward-flux convention.</p>
      </div></details>

   .. raw:: html

      <details class="supplement" id="l02-curved-boundary-en">
      <summary>Supplement 3 · Curved EB: Sum fluxes over boundary segments</summary>
      <div class="supplement-body">
      <p>A curved wall has position-dependent normals. Divide the cell's EB curve \(\Gamma_{i,\mathrm{EB}}\) into short segments and evaluate each flux separately; use surface patches in three dimensions. <strong>Potentials \(\phi_j\) stay at the original grid centers; boundary integration points only evaluate flux.</strong></p>
      <ol>
      <li><strong>Update cut-cell geometry.</strong> Use the same curve approximation for retained area \(|\Omega_i|=\kappa_i h^2\), open lengths \(\ell_f\), and each segment's length \(\Delta\ell_k\), midpoint \(\mathbf x_k\) and outward unit normal \(\mathbf n_k\). Adjacent cells share the same open-face geometry and flux.</li>
      <li><strong>Evaluate segment fluxes.</strong> Reconstruct the normal derivative at \(\mathbf x_k\) along \(\mathbf n_k\), then multiply by \(\Delta\ell_k\). Use a prescribed Neumann flux \(q_N(\mathbf x_k)\) directly. For Robin conditions, apply the preceding elimination to each segment.</li>
      <li><strong>Accumulate into the owning cell.</strong> Sum all segment contributions to matrix \(A\) and right-hand side \(\mathbf b\).</li>
      </ol>
      <div class="equation">\[
      F_{i,\mathrm{EB}}=-\int_{\Gamma_{i,\mathrm{EB}}}\partial_n\phi\,\mathrm d\ell
      \approx-\sum_k\Delta\ell_k\,\nabla\phi(\mathbf x_k)\cdot\mathbf n_k.
      \]</div>
      <p>For Dirichlet data, each segment has prescribed value \(\phi_D(\mathbf x_k)\) and geometric weights \(w_{kj},w_{k,\mathrm{EB}}\). Here \(w_{kj}\) multiplies grid potential \(j\) in the reconstruction on segment \(k\); unused points have zero weight:</p>
      <div class="equation">\[
      \begin{aligned}
      F_{i,\mathrm{EB}}&amp;\approx-\sum_k\Delta\ell_k
      \left(\sum_jw_{kj}\phi_j+w_{k,\mathrm{EB}}\phi_D(\mathbf x_k)\right),\\[4pt]
      A_{ij}&amp;\mathrel{+}=-\sum_k\Delta\ell_k w_{kj},\\
      b_i&amp;\mathrel{+}=\sum_k\Delta\ell_k w_{k,\mathrm{EB}}\phi_D(\mathbf x_k).
      \end{aligned}
      \]</div>
      <p>Segmentation improves the curved geometry and boundary-integration approximation; gradient reconstruction still uses nearby grid potentials. Check errors under mesh and segment refinement. In three dimensions, replace \(\Delta\ell_k\) by patch area \(\Delta A_k\) and use retained source volume \(\kappa_i h^3\).</p>
      <p>See <a href="#l02-ref-eb3d-en">[2]</a>, §2, for three-dimensional EB discretization and <a href="#l02-ref-eb-geometry-en">[4]</a> for geometric data. The segment sums above expand this lesson's boundary integral.</p>
      </div></details>

   For material interfaces, see Crockett et al. (2011) `[9] <#l02-ref-eb-material-interface-en>`__: when coefficients differ and both sides must be solved, couple the sides using jumps in solution and flux.

.. _l02-references:

.. _l02-references-heading:

References
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   .. raw:: html

      <ol>
      <li id="l02-ref-eb2d"><strong>EB 切格方法、二维 Dirichlet 边界</strong>
      <p>Johansen, H.; Colella, P. (1998). <a href="https://doi.org/10.1006/jcph.1998.5965" rel="noopener noreferrer" target="_blank">A Cartesian Grid Embedded Boundary Method for Poisson’s Equation on Irregular Domains</a>. <em>Journal of Computational Physics</em>, 147(1), 60–85.</p>
      <p class="ref-scope">对应规则网格中心存储、切割控制体、守恒通量与给定壁面电势的处理。正文的正交两点手算用于说明这一装配思路。</p></li>
      <li id="l02-ref-eb3d"><strong>三维 EB、Dirichlet 壁面梯度与斜壁重建</strong>
      <p>Schwartz, P.; Barad, M.; Colella, P.; Ligocki, T. (2006). <a href="https://doi.org/10.1016/j.jcp.2005.06.010" rel="noopener noreferrer" target="_blank">A Cartesian Grid Embedded Boundary Method for the Heat Equation and Poisson’s Equation in Three Dimensions</a>. <em>Journal of Computational Physics</em>, 211(2), 531–550. <a href="https://escholarship.org/content/qt0fp606kk/qt0fp606kk_noSplash_f5b9c099c28a06afb6da86b9206d9597.pdf" rel="noopener noreferrer" target="_blank">作者稿 PDF</a>。</p>
      <p class="ref-scope">§2 给出三维几何与有限体积离散；§2.1 式 (8) 是高阶 Dirichlet 法向梯度，式 (10) 是线性最小二乘重建。本页权重推导采用后者的二维写法。</p></li>
      <li id="l02-ref-boundary-types"><strong>Dirichlet、Neumann、Robin 的定义与符号</strong>
      <p>Langtangen, H. P.; Logg, A. (2016). <a href="https://doi.org/10.1007/978-3-319-52462-7" rel="noopener noreferrer" target="_blank"><em>Solving PDEs in Python: The FEniCS Tutorial I</em></a>. Springer, §4.4 “Setting multiple Dirichlet, Neumann, and Robin conditions”.</p>
      <p class="ref-scope">对应三类边界条件的含义。番外中的 Robin 消元与矩阵增量按本页有限体积通量约定推导。</p></li>
      <li id="l02-ref-eb-geometry"><strong>几何函数、组合几何、STL 输入与 EB 数据（实现文档）</strong>
      <p>AMReX Development Team. <a href="https://amrex-codes.github.io/amrex/docs_html/EB.html" rel="noopener noreferrer" target="_blank"><em>AMReX Documentation — Embedded Boundaries</em></a>.</p>
      <p class="ref-scope">对应第 1.4 小节的几何初始化与 STL 入口，以及保留体积分数、开放面面积比例、边界位置与法向的记录方式；与文献 [2] 配合阅读。</p></li>
      <li id="l02-ref-pure-neumann"><strong>纯 Neumann 的相容条件与电势参考（示例文档）</strong>
      <p>FEniCS Project. <a href="https://olddocs.fenicsproject.org/dolfin/2016.1.0/python/demo/documented/neumann-poisson/python/documentation.html" rel="noopener noreferrer" target="_blank"><em>Poisson Equation with Pure Neumann Boundary Conditions</em></a>. DOLFIN 2016.1.0 documentation.</p>
      <p class="ref-scope">对应边界总通量与体源的平衡条件，以及通过固定平均值等方式确定电势常数。</p></li>
      <li id="l02-ref-stl"><strong>STL 表面三角片与法向约定（格式文档）</strong>
      <p>Library of Congress. <a href="https://www.loc.gov/preservation/digital/formats/fdd/fdd000504.shtml" rel="noopener noreferrer" target="_blank"><em>STL (STereoLithography) File Format Family</em></a>.</p>
      <p class="ref-scope">对应三角片顶点、实体外法向、顶点顺序与闭合表面的表达方式。</p></li>
      <li id="l02-ref-eb-geometry-accuracy"><strong>高精度 EB 几何生成 · 第 1.4 小节的进一步依据</strong>
      <p>Schwartz, P.; Percelay, J.; Ligocki, T. J.; Johansen, H.; Graves, D. T.; Devendran, D.; Colella, P.; Ateljevich, E. (2015). <a href="https://doi.org/10.2140/camcos.2015.10.83" rel="noopener noreferrer" target="_blank">High-accuracy embedded boundary grid generation using the divergence theorem</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 10(1), 83–96.</p>
      <p class="ref-scope">对应切格体积、面积及高阶几何积分的高精度生成，补充第 1.4 小节“几何描述如何变成离散所需数据”的理论依据。</p></li>
      <li id="l02-ref-eb-fourth-order"><strong>四阶 EB 离散 · 高阶重建进阶参考</strong>
      <p>Devendran, D.; Graves, D. T.; Johansen, H.; Ligocki, T. (2017). <a href="https://doi.org/10.2140/camcos.2017.12.51" rel="noopener noreferrer" target="_blank">A fourth-order Cartesian grid embedded boundary method for Poisson’s equation</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 12(1), 51–79.</p>
      <p class="ref-scope">对应由高阶多项式、加权最小二乘和几何积分构造四阶通量离散。本页讲解线性重建，该文供进一步学习高阶方法。</p></li>
      <li id="l02-ref-eb-material-interface"><strong>不连续材料系数与界面耦合 · 多材料扩展参考</strong>
      <p>Crockett, R. K.; Colella, P.; Graves, D. T. (2011). <a href="https://doi.org/10.1016/j.jcp.2010.12.017" rel="noopener noreferrer" target="_blank">A Cartesian grid embedded boundary method for solving the Poisson and heat equations with discontinuous coefficients in three dimensions</a>. <em>Journal of Computational Physics</em>, 230(7), 2451–2469.</p>
      <p class="ref-scope">对应材料界面两侧的解与通量跳跃条件，以及相应的 EB 离散和几何多重网格。适合从本页的均匀介质问题扩展到多材料界面时查阅。</p></li>
      </ol>

.. container:: ap-lang ap-lang-en

   .. raw:: html

      <ol>
      <li id="l02-ref-eb2d-en"><strong>Cut-cell EB methods and two-dimensional Dirichlet boundaries</strong>
      <p>Johansen, H.; Colella, P. (1998). <a href="https://doi.org/10.1006/jcph.1998.5965" rel="noopener noreferrer" target="_blank">A Cartesian Grid Embedded Boundary Method for Poisson’s Equation on Irregular Domains</a>. <em>Journal of Computational Physics</em>, 147(1), 60–85.</p>
      <p class="ref-scope">Regular cell-center storage, cut control volumes, conservative fluxes and prescribed wall potentials. The orthogonal two-point calculation illustrates this assembly approach.</p></li>
      <li id="l02-ref-eb3d-en"><strong>Three-dimensional EB, Dirichlet wall gradients and inclined-wall reconstruction</strong>
      <p>Schwartz, P.; Barad, M.; Colella, P.; Ligocki, T. (2006). <a href="https://doi.org/10.1016/j.jcp.2005.06.010" rel="noopener noreferrer" target="_blank">A Cartesian Grid Embedded Boundary Method for the Heat Equation and Poisson’s Equation in Three Dimensions</a>. <em>Journal of Computational Physics</em>, 211(2), 531–550. <a href="https://escholarship.org/content/qt0fp606kk/qt0fp606kk_noSplash_f5b9c099c28a06afb6da86b9206d9597.pdf" rel="noopener noreferrer" target="_blank">Author-version PDF</a>.</p>
      <p class="ref-scope">Section 2 gives three-dimensional geometry and finite-volume discretization. Section 2.1, Eq. (8), constructs the higher-order Dirichlet normal gradient; Eq. (10) gives linear least squares. The weight derivation here is its two-dimensional form.</p></li>
      <li id="l02-ref-boundary-types-en"><strong>Definitions and signs for Dirichlet, Neumann and Robin conditions</strong>
      <p>Langtangen, H. P.; Logg, A. (2016). <a href="https://doi.org/10.1007/978-3-319-52462-7" rel="noopener noreferrer" target="_blank"><em>Solving PDEs in Python: The FEniCS Tutorial I</em></a>. Springer, §4.4 “Setting multiple Dirichlet, Neumann, and Robin conditions”.</p>
      <p class="ref-scope">Definitions of the three boundary types. The Robin elimination and matrix increments in the supplement use this lesson's finite-volume flux convention.</p></li>
      <li id="l02-ref-eb-geometry-en"><strong>Implicit and combined geometry, STL input and EB data</strong>
      <p>AMReX Development Team. <a href="https://amrex-codes.github.io/amrex/docs_html/EB.html" rel="noopener noreferrer" target="_blank"><em>AMReX Documentation — Embedded Boundaries</em></a>.</p>
      <p class="ref-scope">Geometry initialization and STL input in §1.4, including retained-volume and open-area fractions, boundary positions and normals. Read with [2].</p></li>
      <li id="l02-ref-pure-neumann-en"><strong>Pure-Neumann compatibility and potential reference</strong>
      <p>FEniCS Project. <a href="https://olddocs.fenicsproject.org/dolfin/2016.1.0/python/demo/documented/neumann-poisson/python/documentation.html" rel="noopener noreferrer" target="_blank"><em>Poisson Equation with Pure Neumann Boundary Conditions</em></a>. DOLFIN 2016.1.0 documentation.</p>
      <p class="ref-scope">The balance between total boundary flux and volume source, and fixing the additive potential constant through an average-value or other reference constraint.</p></li>
      <li id="l02-ref-stl-en"><strong>STL surface triangles and normal conventions</strong>
      <p>Library of Congress. <a href="https://www.loc.gov/preservation/digital/formats/fdd/fdd000504.shtml" rel="noopener noreferrer" target="_blank"><em>STL (STereoLithography) File Format Family</em></a>.</p>
      <p class="ref-scope">Triangle vertices, solid outward normals, vertex order and the representation of a closed surface.</p></li>
      <li id="l02-ref-eb-geometry-accuracy-en"><strong>Accurate EB geometry generation: Further basis for §1.4</strong>
      <p>Schwartz, P.; Percelay, J.; Ligocki, T. J.; Johansen, H.; Graves, D. T.; Devendran, D.; Colella, P.; Ateljevich, E. (2015). <a href="https://doi.org/10.2140/camcos.2015.10.83" rel="noopener noreferrer" target="_blank">High-accuracy embedded boundary grid generation using the divergence theorem</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 10(1), 83–96.</p>
      <p class="ref-scope">Accurate cut-cell volumes, areas and higher geometric integrals, explaining how a geometric description becomes the data required by discretization.</p></li>
      <li id="l02-ref-eb-fourth-order-en"><strong>Fourth-order EB discretization and higher-order reconstruction</strong>
      <p>Devendran, D.; Graves, D. T.; Johansen, H.; Ligocki, T. (2017). <a href="https://doi.org/10.2140/camcos.2017.12.51" rel="noopener noreferrer" target="_blank">A fourth-order Cartesian grid embedded boundary method for Poisson’s equation</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 12(1), 51–79.</p>
      <p class="ref-scope">Fourth-order flux discretization using high-order polynomials, weighted least squares and geometric integration. This lesson explains linear reconstruction; the paper develops the higher-order method.</p></li>
      <li id="l02-ref-eb-material-interface-en"><strong>Discontinuous material coefficients and interface coupling</strong>
      <p>Crockett, R. K.; Colella, P.; Graves, D. T. (2011). <a href="https://doi.org/10.1016/j.jcp.2010.12.017" rel="noopener noreferrer" target="_blank">A Cartesian grid embedded boundary method for solving the Poisson and heat equations with discontinuous coefficients in three dimensions</a>. <em>Journal of Computational Physics</em>, 230(7), 2451–2469.</p>
      <p class="ref-scope">Solution and flux jump conditions across material interfaces, with EB discretization and geometric multigrid. Relevant when extending the uniform-medium problem to multiple materials.</p></li>
      </ol>

.. L02 contribution history (Git author dates; edit times include timezone).
   2026-10-26 12:19 +08:00 | Zhe Liu | git abf2349
   2026-11-02 12:19 +08:00 | Zhe Liu | git 89c20eb
   2026-11-02 13:08 +08:00 | Zhe Liu | git ddf84ee
   2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
   2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

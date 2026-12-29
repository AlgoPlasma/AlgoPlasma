04. Geometric Analysis
======================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 顶点采样的局限

   在正方形中心画一个半径为边长 0.275 倍的圆。取任意一点到圆心的距离，用距离的平方减去半径的平方，得到隐函数值。四个角上都为正，中心却为负。沿中心水平线走一遍，会遇到两个根。三维球也会出现八个角都同号的情形。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/bounds.svg
      :align: center
      :width: 800px
      :alt: 中心圆、八乘八子块的范围判定及水平截线上的两根。

      解析示意。中图用每个子块到圆心的最近和最远距离分类。蓝色必在内部，沙色必在外部，白色仍需继续分析。右图横坐标沿虚线增大，红点是两个过零位置。

   把图中的圆看作单位立方体中一个球的正中截面。八个顶点的函数值都是 :math:`3/4-0.275^2>0`，球心处却为 :math:`-0.275^2`。沿着球心把立方体八等分，球心就成了每个子块的一个顶点。于是每个子块都有异号顶点。这个构造说明局部细分为何有用。换成更小的偏心球，同样的一次细分仍可能漏过它。

   .. rubric:: 函数值区间与符号判定

   用 :math:`K` 表示一个网格单元或其中的一块区域。设隐函数 :math:`f` 在 :math:`K` 上有定义，计算得到的 **函数值区间** 为 :math:`[l,u]`。这里 :math:`l` 和 :math:`u` 分别是函数值的下界和上界。对区域内任意一点 :math:`\mathbf{x}`，都有

   .. math::

      l\le f(\mathbf{x})\le u,\qquad \mathbf{x}\in K.

   若 :math:`u<0`，整块区域都在负侧。若 :math:`l>0`，整块区域都在正侧。若区间包含零，还需进一步判断区域内是否真的存在零点。

   计算得到的区间可能比实际值域宽。例如，取 :math:`x\in[0,1]`，函数 :math:`f(x)=x-x+1/2` 恒等于 :math:`1/2`。若把两处 x 分别代入区间计算，得到 :math:`[0,1]-[0,1]+1/2=[-1/2,3/2]`。这个区间包含零，但函数处处为正。

   M02 使用 :ref:`IBEX 与 MPFR <m02-software-zh>` 做区间计算和向外舍入。多材料下还必须把已知符号代回所有相关规则。对整块能证明的结果可以复用，剩余部分再检查棱、面和内部。

   **手算一个子块。** 第一章球面的函数在 :math:`[0,1/4]^3` 上至多为 :math:`3/16-1/4=-1/16`，所以整个小立方体都在等离子体内部。在 :math:`[1/2,1]^3` 上最小值为 :math:`3/4-1/4=1/2`，可整块归为壁材。换成 :math:`[1/4,1/2]^3`，沿体对角线从坐标最小的顶点走到坐标最大的顶点，两端函数值异号，连续性保证途中有根，根的位置和连通方式还需要进一步确定。

   .. rubric:: 简化计算的几何条件

   **沿一个方向严格单调。** 取下式，:math:`x,y\in[0,1]`，:math:`z\in[0,1/8]`，坐标用米的数值。

   .. math::

      f=z+\exp(x^2+y^2)-\tfrac54,\qquad \partial_z f=1.

   固定 x、y，一条竖线上至多有一个根。比较两个端点就可判断线上是否有根。对整个格子，这两个端面各自都能同时出现正值和负值。在高度 z 上令 :math:`f=0`，得到四分之一圆的半径

   .. math::

      R(z)=\sqrt{\log(5/4-z)}.

   .. plot:: images/M_Boundary/M02_multimaterial_eb_geometry/material_sections.py
      :include-source: false
      :width: 710px
      :align: center
      :alt: Plasma and wall on the two z faces, in metres.

      解析截面。比较两个圆弧在 x 轴上的截距，从约 0.472 m 减至 0.343 m。两条弧之间的投影带正是竖线在格内穿过曲面的地方。

   .. container:: m02-section-lab

      试着把截面从底部移向顶部。先预测半径增加还是减小，再用滑块核对。左图放大原点附近 550 mm 的区域，虚线是底部圆弧。右图红点跟随当前高度。

   **可分离的截面。** 若材料划分只随 x、y 改变，沿 z 方向延伸，可以先解截面再连接各层。若有独立的轴向切面，需在切面处重新判断两侧。例如，霍尔推力器的环形通道在出口以下由内外两圈壁材围成，出口以上则全是等离子体。

   **多项式与极值。** 对 :math:`f=C+p(x)+q(y)+s(z)`，若三项分别是一元二次或一次式，可用区间端点及区间内的驻点求各自最大、最小值，再相加。含交叉项的函数需要其他依据。对多个凸分支构成的包络，仍需核实哪些分支真正出现在界面上。满足适用条件时，可用 :ref:`CGAL 的代数工具 <m02-software-zh>` 隔离实根，确定根的先后与交会。

   .. rubric:: 局部细分与识别限度

   对支持局部分析的路径，先在棱上隔离根，再跟踪面内的曲线及其两侧，在体内检查能否连成一致的区域。困难部分可在允许的深度和工作量内细分。这些子块只用于判定几何，宿主仍只有原来的格子。辅助分割线稍后会消去。这样保留的曲面可以通过原函数和裁剪范围查询，只有真正的直边才可以用两个交点之间的线段精确表示。

   完全藏在最细网格单元内部的小区域，程序未必都能识别。如果在允许的细分深度和计算量内仍无法确认连接关系，程序会报告未决结果。先根据诊断定位格子，再判断是需要加密网格、增加计算预算，还是调整隐函数表达式。

   下一步看 :doc:`子区域怎样组成材料体 <topology>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Limits of corner sampling

   Place a circle of radius 0.275 times the side length at the centre of a square. Subtract its squared radius from squared distance to its centre. All four corners are positive, yet the centre is negative. A horizontal line through the centre crosses two roots. A sphere can likewise have all eight corner signs equal.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/bounds.svg
      :align: center
      :width: 800px
      :alt: Circle, eight by eight box classification and two roots on a line.

      Analytical sketch. Classify boxes by their nearest and farthest distances from the centre. Blue is inside, sand is outside and white needs further work. The plot follows the dashed line in increasing x. Red dots mark zeros.

   Imagine the circle in the figure as a central section of a sphere in a unit cube. All eight corner values are :math:`3/4-0.275^2>0`, while the center gives :math:`-0.275^2`. Bisecting all three axes makes the center a vertex of each of eight sub-boxes. Each now has opposite signs at two vertices. A smaller off-center sphere could still evade this particular sampling.

   .. rubric:: Function bounds and sign tests

   Let :math:`K` denote a cell or a box inside it. For an implicit function :math:`f` defined throughout :math:`K`, compute an interval :math:`[l,u]` enclosing its **function values**. The lower bound :math:`l` and upper bound :math:`u` apply at every point in the box.

   .. math::

      l\le f(\mathbf{x})\le u,\qquad \mathbf{x}\in K.

   If :math:`u<0`, the entire box lies on the negative side. If :math:`l>0`, it lies on the positive side. An interval containing zero calls for a further check for roots.

   The enclosure can be wider than the actual range. For :math:`x\in[0,1]`, the function :math:`f(x)=x-x+1/2` is always :math:`1/2`. Evaluating the two occurrences of x separately gives :math:`[0,1]-[0,1]+1/2=[-1/2,3/2]`. This interval contains zero even though the function is positive everywhere.

   M02 uses :ref:`IBEX and MPFR <m02-software-en>` for interval arithmetic and outward rounding. For multiple materials, apply the resulting signs to all relevant rules. Reuse conclusions valid throughout a block, then examine edges, faces and interiors where needed.

   **Check a sub-box by hand.** For the sphere in Chapter 1, on :math:`[0,1/4]^3` the maximum is :math:`3/16-1/4=-1/16`, so the whole box is plasma. On :math:`[1/2,1]^3` the minimum is :math:`3/4-1/4=1/2`, giving wall throughout. On :math:`[1/4,1/2]^3` opposite corners have different signs. Continuity gives a root along the diagonal. Its location and the connectivity still need analysis.

   .. rubric:: Geometric conditions that simplify the analysis

   **Strict monotonicity along one axis.** Use numerical coordinates in metres with :math:`x,y\in[0,1]` and :math:`z\in[0,1/8]`.

   .. math::

      f=z+\exp(x^2+y^2)-\tfrac54,\qquad \partial_z f=1.

   At fixed x and y a vertical line has at most one root. Its endpoint values determine whether it meets the surface. Across the cell, both caps can contain both signs. At height z, setting :math:`f=0` gives a quarter circle of radius

   .. math::

      R(z)=\sqrt{\log(5/4-z)}.

   .. plot:: images/M_Boundary/M02_multimaterial_eb_geometry/material_sections.py
      :include-source: false
      :width: 710px
      :align: center
      :alt: Plasma and wall on the two z faces, in metres.

      Analytical sections. Compare the x intercepts, approximately 0.472 m and 0.343 m. Vertical lines projected into the band between the arcs cross the surface inside the cell.

   .. container:: m02-section-lab

      Predict how the radius changes as the slice rises. Move the slider to check. The left panel zooms into the first 550 mm from the origin. The dashed arc marks the base section and the red dot tracks the selected height.

   **Separable sections.** A partition depending only on x and y can be solved in a section and extended through z layers. An independent axial cut requires a fresh check of the two sides. For example, the annular channel of a Hall thruster has an inner and an outer wall below the exit. Above the exit the entire section is plasma.

   **Polynomials and extrema.** For :math:`f=C+p(x)+q(y)+s(z)`, with each term linear or quadratic in one coordinate, evaluate endpoints and interior stationary points to bound each term, then add the extrema. Mixed terms require other evidence. An envelope of convex branches still needs a check of which branches actually reach the interface. Where applicable, :ref:`CGAL algebraic tools <m02-software-en>` isolate real roots and resolve their order and intersections.

   .. rubric:: Local subdivision and detection limits

   Paths supporting local analysis isolate edge roots, trace face curves and their sides, then check that the volume regions fit together. Difficult pieces can be subdivided within the depth and work limits. The host retains its original cells. Auxiliary seams disappear later. Surface queries can use the original law and its clipping region. Joining two points with a chord only represents a straight edge exactly.

   Tiny regions entirely inside a finest-level cell can escape detection. If connectivity remains uncertain within the subdivision and work limits, the program reports an unresolved result. Use the diagnostic to locate the cell and decide whether to refine the mesh, increase the work budget or revise the expression.

   Next, :doc:`assemble fragments from subregions <topology>`.

.. include:: contributors.inc

.. 2026-12-28 13:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)

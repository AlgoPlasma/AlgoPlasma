.. rst-class:: ap-eb

Lesson 2: Boundary Fluxes and Multigrid
============================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   第一节给每个切格列了一行泊松方程。遇到斜壁或只剩一部分的网格面时，这一行里的通量该怎么算？等所有方程列齐了，又怎样求出各格的电势？前半页用同一个直线壁面算例讲装配，后半页从普通迭代为什么会变慢讲起。

.. container:: ap-lang ap-lang-en

   Lesson 1 wrote one row of the Poisson system for each cut cell. How do we compute the fluxes in that row when a wall is slanted or only part of a grid face is open? Once the rows are assembled, how do we find the potentials? The first half follows one straight-wall example through assembly. The second starts with why a basic iterative solve can slow down.

.. _l02-l2-balance:

2.1 Setup and Notation
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   为了与所引用的几篇经典 EB 论文和配图保持一致，本节在第一节基础上微调了几个记号，先用下表快速对照：

   .. list-table:: 本节记号与第一节的对照
      :class: l02-api-table
      :header-rows: 1
      :widths: 26 26 48

      * - 本节记号
        - 对应第一节
        - 含义与单位（二维）
      * - :math:`V_i`、:math:`A_f`、:math:`A_i^B`、:math:`\phi^B`
        - :math:`\Omega_i`、开放边 :math:`f`、EB 壁面、:math:`\phi_D`
        - 保留区域（面积 :math:`|V_i|`）、开放边（长 :math:`\ell_f=|A_f|`）、壁面（长 :math:`|A_i^B|`）及给定壁面电势（:math:`\mathrm V`）
      * - :math:`F^{\mathrm E}_{i,f}`、:math:`F^{\mathrm E}_{i,B}`
        - :math:`F_{i,f}`、:math:`F_{i,\mathrm{EB}}`
        - **积分外向电场通量** （用 :math:`\mathbf E=-\nabla\phi` 沿边积分，单位 :math:`\mathrm V`，直接进入矩阵装配）
      * - :math:`\mathbf F=\nabla\phi` （分量 :math:`F_0^x,F_f^x,F_i^B` ）
        - —（论文与配图记号）
        - **电势梯度** （单位 :math:`\mathrm{V/m}`，与电场通量差一个负号和边长因子）

   本节各小节统一用 :math:`\phi` 表示电势，:math:`\phi_i` 为网格中心点值，:math:`\langle\phi\rangle_i` 为单元平均值，:math:`\phi^B` 为壁面电势；后文的网格层号和材料侧别均加在这套记号上。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/balance.svg
      :alt: 切格控制体及开放面和壁面的外向方向
      :align: center
      :width: 540px

      切格通量平衡示意。蓝箭头标出开放面的外向，橙箭头标出真实壁面的外法向。讲义自绘，控制体构造参考 Devendran 等（2017）图 1。 `[3] <#l02-l2-ref-dev17>`__

   浅蓝色的 :math:`V_{(i,j)}` （正文简写为 :math:`V_i` ）是保留区域。绿色的 :math:`A_{(i-1/2,j)}` 和 :math:`A_{(i,j-1/2)}` 是左、下两条完整开放面，上边和右边还各留下一个开口。蓝箭头给出这些开口的外向。橙色壁面 :math:`A_{B,(i,j)}` 的外法向 :math:`\hat{\mathbf n}_{(i,j)}` 指向固体。把开放面和 EB 面都看作保留区域的边界，各边界上的外向电场通量之和等于本格源项：:math:`s_i=\rho_i/\varepsilon` 是本格体源（单位 :math:`\mathrm{V/m^2}`），:math:`\rho_i` 专指物理净电荷密度（单位 :math:`\mathrm{C/m^3}`）。上标 :math:`\mathrm E` 明确标出这是“积分电场通量”：

   .. math::

      \underbrace{\sum_fF^{\mathrm E}_{i,f}}_{\text{开放网格边}}
      +\underbrace{F^{\mathrm E}_{i,B}}_{\text{真实壁面}}
      =\underbrace{s_i\kappa_i h^2}_{\text{内部源项}}.

   现在要解决的是 **每一个通量怎样近似** 。配图和论文使用电势梯度 :math:`\mathbf F=\nabla\phi` （ :math:`F_f^d` 为第 :math:`d` 坐标方向分量，:math:`F_i^B=\nabla\phi\cdot\mathbf n_i^B` 为壁面外法向梯度，单位均为 :math:`\mathrm{V/m}` ）；其中 :math:`\mathbf n_f,\mathbf n_i^B` 分别为开放边和壁面的单位外法向。因为 :math:`\mathbf E=-\nabla\phi=-\mathbf F`，把它沿边积分再取负号，就换算成装配用的积分电场通量 `[1, §2] <#l02-l2-ref-schwartz06>`__ `[3, §2.1] <#l02-l2-ref-dev17>`__ ：

   .. math::

      F^{\mathrm E}_{i,f}=-\int_{A_f}\mathbf F\cdot\mathbf n_f\,\mathrm d\ell,
      \qquad F^{\mathrm E}_{i,B}\approx-|A_i^B|F_i^B.

   .. admonition:: 本页算例：直线壁面与已知电势
      :class: l02-worked-example
      :name: l02-l2-known-field

      .. container:: l02-worked-example-body

         .. container:: l02-worked-example-intro

            2.2–2.6 节共用这一直线算例。下面给出几何与已知电势，后文各步都代入同一组数据。

         .. container:: l02-worked-example-grid

            .. container:: l02-worked-example-figure

               .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/known-field-example.svg
                  :alt: 直线壁面算例的方形计算格，显示绿色求解区域、浅褐色固体、壁面、内法向距离和壁面法向
                  :align: center
                  :width: 500px

                  直线算例：绿色为保留区域，浅褐色为固体； :math:`B` 为壁面上的示意点。坐标单位为 mm。

            .. container:: l02-worked-example-geometry

               **几何设置。** 计算方格为 :math:`0\le x\le10\,\mathrm{mm}`、:math:`0\le y\le10\,\mathrm{mm}`，格宽 :math:`h=10\,\mathrm{mm}`。保留 :math:`y\ge0.5x+2\,\mathrm{mm}` 的上方一侧，面积比例 :math:`\kappa_i=0.55`。

               **法向与边界值。** 令 :math:`\xi` 表示从平直壁面向求解区域量取的带符号法向距离，壁面上 :math:`\xi=0`。图中从 :math:`B` 指向求解区域的棕色箭头即 :math:`\xi>0` 的方向；壁面外法向 :math:`\mathbf n_i^B` 指向浅褐色固体。

               .. container:: l02-worked-example-field

                  为核对插值、梯度和积分，该算例选用一个已知二次电势：

                  .. math::

                     \begin{aligned}
                     \xi&=\frac{y-0.5x-0.002\,\mathrm m}{\sqrt{1.25}},\\
                     \phi&=1\,\mathrm V+(100\,\mathrm{V/m})\xi+(10^4\,\mathrm{V/m^2})\xi^2.
                     \end{aligned}

                  这里 :math:`x,y` 统一用 m，图中坐标轴用 mm， :math:`10\,\mathrm{mm}=0.01\,\mathrm m`；壁面上 :math:`\xi=0`、:math:`\phi^B=1\,\mathrm V`，截距为 2 mm。:math:`\xi` 是距离，与体源 :math:`s_i` 区分。实际装配时各网格电势仍为未知量；已知场仅用于核对下面各节的固定数值。

         .. container:: l02-worked-example-source

            2015、2017 论文写 :math:`\nabla^2\phi=\rho`，其中 :math:`\rho` 是数学源项；第一节写 :math:`-\nabla^2\phi=s_i`。对同一电势场，应取 :math:`\rho_{\text{论文}}=-s_i`，也要区分它与物理电荷密度 :math:`\rho_{\text{电荷}}`。

.. container:: ap-lang ap-lang-en

   To stay aligned with the cited EB papers and figures, this lesson adapts a few symbols from Lesson 1. Use this quick lookup table:

   .. list-table:: Notation bridge from Lesson 1
      :class: l02-api-table
      :header-rows: 1
      :widths: 26 26 48

      * - Lesson 2 symbol
        - Lesson 1 equivalent
        - Meaning and 2-D units
      * - :math:`V_i`, :math:`A_f`, :math:`A_i^B`, :math:`\phi^B`
        - :math:`\Omega_i`, open face :math:`f`, EB wall, :math:`\phi_D`
        - Retained region (area :math:`|V_i|`), open face (length :math:`\ell_f=|A_f|`), wall (length :math:`|A_i^B|`), and prescribed wall potential (:math:`\mathrm V`)
      * - :math:`F^{\mathrm E}_{i,f}`, :math:`F^{\mathrm E}_{i,B}`
        - :math:`F_{i,f}`, :math:`F_{i,\mathrm{EB}}`
        - **Integrated outward electric-field flux** (integrating :math:`\mathbf E=-\nabla\phi` along the edge; units :math:`\mathrm V`, assembled directly into the matrix)
      * - :math:`\mathbf F=\nabla\phi` (components :math:`F_0^x,F_f^x,F_i^B`)
        - — (paper & figure notation)
        - **Potential gradient** (units :math:`\mathrm{V/m}`; differs from electric-field flux by a minus sign and edge length)

   Throughout this lesson, :math:`\phi` denotes potential, :math:`\phi_i` a center point value, :math:`\langle\phi\rangle_i` a cell average, and :math:`\phi^B` a boundary point value. Level and material-side indices are added to this same notation below.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/balance.svg
      :alt: Cut-cell control volume and outward directions at open faces and the wall
      :align: center
      :width: 540px

      Schematic of the cut-cell flux balance. Blue arrows point out of the open faces and the orange arrow is the wall normal. Independently drawn for this lesson, with Devendran et al. (2017), Fig. 1, as the control-volume reference. `[3] <#l02-l2-ref-dev17-en>`__

   The light blue region :math:`V_{(i,j)}` (abbreviated :math:`V_i` in text) is the retained gas. The left face :math:`A_{(i-1/2,j)}` and bottom face :math:`A_{(i,j-1/2)}` are fully open, with shorter openings at the top and right. Blue arrows mark their outward directions. The orange wall :math:`A_{B,(i,j)}` has outward normal :math:`\hat{\mathbf n}_{(i,j)}` into solid. Treating the open faces and the EB face as boundaries of the retained region, the sum of outward electric-field fluxes equals the cell source: :math:`s_i=\rho_i/\varepsilon` is the cell source (in :math:`\mathrm{V/m^2}`), and :math:`\rho_i` denotes physical net charge density (in :math:`\mathrm{C/m^3}`). Superscript :math:`\mathrm E` marks the integrated electric-field flux:

   .. math::

      \underbrace{\sum_fF^{\mathrm E}_{i,f}}_{\text{open grid faces}}
      +\underbrace{F^{\mathrm E}_{i,B}}_{\text{physical wall}}
      =\underbrace{s_i\kappa_i h^2}_{\text{volume source}}.

   We now need an approximation for **each flux**. The papers and figures use the potential gradient :math:`\mathbf F=\nabla\phi` (with coordinate component :math:`F_f^d` and outward wall-normal gradient :math:`F_i^B=\nabla\phi\cdot\mathbf n_i^B`, all in :math:`\mathrm{V/m}`), where :math:`\mathbf n_f,\mathbf n_i^B` are unit outward normals. Because :math:`\mathbf E=-\nabla\phi=-\mathbf F`, integrating along the edge with a minus sign converts back to the electric-field flux used in assembly `[1, §2] <#l02-l2-ref-schwartz06-en>`__ `[3, §2.1] <#l02-l2-ref-dev17-en>`__:

   .. math::

      F^{\mathrm E}_{i,f}=-\int_{A_f}\mathbf F\cdot\mathbf n_f\,\mathrm d\ell,
      \qquad F^{\mathrm E}_{i,B}\approx-|A_i^B|F_i^B.

   .. admonition:: Worked example: straight wall and known potential
      :class: l02-worked-example
      :name: l02-l2-known-field-en

      .. container:: l02-worked-example-body

         .. container:: l02-worked-example-intro

            Sections 2.2–2.6 share this straight-wall example. The geometry and known potential are stated here once; every later step substitutes the same data.

         .. container:: l02-worked-example-grid

            .. container:: l02-worked-example-figure

               .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/known-field-example.svg
                  :alt: Square computational cell for the straight-wall example, showing the green solution region, tan solid, wall, inward normal distance and wall normal
                  :align: center
                  :width: 500px

                  Straight-wall example. Green denotes the retained region and tan the solid; :math:`B` marks a point on the wall. Coordinates are in mm.

            .. container:: l02-worked-example-geometry

               **Geometry.** The computational square is :math:`0\le x\le10\,\mathrm{mm}`, :math:`0\le y\le10\,\mathrm{mm}`, with spacing :math:`h=10\,\mathrm{mm}`. Retain the side above :math:`y\ge0.5x+2\,\mathrm{mm}`, with area fraction :math:`\kappa_i=0.55`.

               **Normal direction and wall value.** Let :math:`\xi` be the signed normal distance measured from the straight wall into the solution region, with :math:`\xi=0` at the wall. In the figure, the brown arrow from :math:`B` into the solution marks the direction :math:`\xi>0`; the outward wall normal :math:`\mathbf n_i^B` points into the tan solid.

               .. container:: l02-worked-example-field

                  A known quadratic potential checks the interpolation, gradients and integrals for this case:

                  .. math::

                     \begin{aligned}
                     \xi&=\frac{y-0.5x-0.002\,\mathrm m}{\sqrt{1.25}},\\
                     \phi&=1\,\mathrm V+(100\,\mathrm{V/m})\xi+(10^4\,\mathrm{V/m^2})\xi^2.
                     \end{aligned}

                  Here :math:`x,y` are in m, while the diagram axes are in mm (:math:`10\,\mathrm{mm}=0.01\,\mathrm m`); at the wall, :math:`\xi=0` and :math:`\phi^B=1\,\mathrm V`, and the intercept is 2 mm. This distance :math:`\xi` differs from the source :math:`s_i`. Grid potentials remain unknown during actual assembly; the known field only checks the fixed values in the following sections.

         .. container:: l02-worked-example-source

            The 2015 and 2017 papers write :math:`\nabla^2\phi=\rho`, where :math:`\rho` is a mathematical source, whereas Lesson 1 writes :math:`-\nabla^2\phi=s_i`. For the same potential, :math:`\rho_{\text{paper}}=-s_i`. Also distinguish this source from the physical charge density :math:`\rho_{\text{charge}}`.

.. _l02-l2-face:

2.2 Open-Face Flux Evaluation
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   两个邻格只通过还开着的那段面交换通量。要估算这段开口上的平均梯度，先找到它的中心，再用附近已有的梯度值插到那里。

   **网格中心** 存放第一节的电势点值 :math:`\phi_i`。规则差分在 **完整面的中心** 给出梯度，开口质心 :math:`\mathbf x_f` 则位于真正留下的那段面上。示意图左侧标出三个位置，右侧把两个完整面中心的值 :math:`F_0^x,F_1^x` 连成直线。在开口质心的切向坐标 :math:`y=8.5\,\mathrm{mm}` 处读取这条直线，就得到 :math:`F_f^x`。

   .. container:: l02-figure-pair

      .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/face-centroid.svg
         :alt: 开放段质心以及两个完整面中心梯度之间的线性插值
         :align: center
         :width: 700px

         左图是直线算例的开放段及梯度位置，右图在两个完整面中心的梯度之间作线性插值。讲义自绘，插值构造参考 Day 等（1998）图 3。 `[4, §2.1] <#l02-l2-ref-day98>`__

      .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/face-interpolation-plan-python.svg
         :alt: 直线切格的二维平面图，标出开放段、梯度位置、切向偏移和网格间距
         :align: center
         :width: 500px

         直线算例的二维平面图：灰色为固体，橙色线段为开放段。空心圆处的 :math:`F_0^x` 使用求解侧延拓的网格数据计算。

   图中 :math:`\Delta y=y_f-y_0` 沿面从完整面中心量到开放段中心；:math:`h=y_1-y_0` 是相邻两个完整面中心的间距。

   设左右两格的中心电势为  :math:`\phi_L,\phi_R` 。用电势差除以中心间距  :math:`h` ，得到本行完整面中心的  :math:`x`  向梯度  :math:`F_0^x` ；上一行对应位置为  :math:`F_1^x` 。若开放段质心相对本行完整面中心的切向偏移为  :math:`\Delta y` ，则本行权重  :math:`\eta=1-\Delta y/h` ，上一行权重为  :math:`1-\eta`   `[1, §2，式 (6)] <#l02-l2-ref-schwartz06>`__ ：

   .. math::

      \begin{aligned}
      F_0^x&\approx\frac{\phi_R-\phi_L}{h},\\
      F_f^x&\approx\eta F_0^x+(1-\eta)F_1^x,\qquad
      F^{\mathrm E}_{i,f}\approx-\ell_f F_f^x.
      \end{aligned}

   对 2.1 的直线算例代入：右边完整面中心在  :math:`y=5\,\mathrm{mm}` ，开放段为  :math:`7\sim10\,\mathrm{mm}` ，质心高度  :math:`y_f=8.5\,\mathrm{mm}` ，所以  :math:`\Delta y=3.5\,\mathrm{mm}` 、 :math:`\eta=1-3.5/10=0.65` 。同一已知场给出  :math:`F_0^x=-28.7214\,\mathrm{V/m}` 、 :math:`F_1^x=-108.7214\,\mathrm{V/m}` ，于是  :math:`F_f^x=-56.7214\,\mathrm{V/m}` 。再乘开放边长  :math:`\ell_f=3\,\mathrm{mm}`  并取负号，得到第一节约定下的电场通量 :math:`F^{\mathrm E}_{i,f}=0.170164\,\mathrm V` 。 **开放比例决定剩下多少，质心决定在哪里近似平均通量。**

   .. raw:: html

      <details class="supplement" id="l02-l2-face-3d"><summary>展开：三维双线性插值与所需样点不足时的处理</summary><div class="supplement-body">
      <p>三维面有两个切向方向，\(\eta_1,\eta_2\) 是两个方向上的插值权重，均取“1 − 质心相对本行完整面中心的切向偏移量 ÷ \(h\)”；\(F_{00}^d,F_{10}^d,F_{01}^d,F_{11}^d\) 是相邻四个完整面中心的第 \(d\) 方向梯度，下标 0、1 区分两条切向上的本行与邻行：</p>
      <div class="equation">\[
      \begin{aligned}
      F_f^d\approx{}&amp;\eta_1\eta_2 F_{00}^d+(1-\eta_1)\eta_2 F_{10}^d\\
      &amp;+\eta_1(1-\eta_2)F_{01}^d+(1-\eta_1)(1-\eta_2)F_{11}^d.
      \end{aligned}
      \]</div>
      <p>正坐标方向一侧的积分电场通量为 \(F^{\mathrm E}_{i,f}\approx-|A_f|F_f^d\)，其中 \(|A_f|\) 是实际开放面积，负坐标方向一侧符号相反，三维单位为 \(\mathrm{V\,m}\)。样点缺失时，Schwartz 2006 退回较低阶的分片常量近似；共用一张面的两格采用同一通量、相反符号，保持守恒。</p>
      </div></details>

   .. raw:: html

      <div class="self-check" id="l02-face-check" data-check-id="face" data-correct-answer="centroid" data-feedback-correct="正确。\(\eta=1-\Delta y/h=0.65\)，上一行权重为 \(1-\eta=0.35\)。质心位置决定插值权重，开放长度决定积分时乘的边长。" role="group" aria-labelledby="l02-face-question"><p id="l02-face-question"><strong>自测：</strong>若 \(h=10\,\mathrm{mm}\)，开放段质心相对本行完整面中心上移 \(\Delta y=3.5\,\mathrm{mm}\)，本行与上一行的插值权重分别是多少？</p><div class="check-options"><button type="button" data-answer="swap" data-feedback="两个权重反了。质心距本行中心更近，本行权重为 \(1-3.5/10=0.65\)。">本行 0.35，上一行 0.65</button><button type="button" data-answer="centroid">本行 0.65，上一行 0.35</button><button type="button" data-answer="aperture" data-feedback="0.30 是本例的开放长度比例，不能用作这里的插值权重。权重由质心偏移 \(\Delta y/h\) 决定。">本行 0.30，上一行 0.70</button></div><p id="l02-face-feedback" role="status" aria-live="polite"></p></div>

.. container:: ap-lang ap-lang-en

   Two neighboring cells exchange flux through the part of their shared face that remains open. To estimate the average gradient across that opening, locate its center and interpolate nearby gradient values to it.

   The **grid center** stores the point potential :math:`\phi_i` from Lesson 1. A regular difference gives the gradient at the **full-face center**, while the open-face centroid :math:`\mathbf x_f` lies on the actual aperture. The geometry panel locates all three positions. The plot joins the two full-face values :math:`F_0^x,F_1^x` by a straight line. Evaluating that line at the tangential coordinate :math:`y=8.5\,\mathrm{mm}` of the centroid gives :math:`F_f^x`.

   .. container:: l02-figure-pair

      .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/face-centroid.svg
         :alt: Open-segment centroid and linear interpolation between two full-face gradients
         :align: center
         :width: 700px

         The left panel locates the open segment and face gradients in the worked example. The right panel interpolates between the two full-face-center values. Independently drawn for this lesson, with Day et al. (1998), Fig. 3, as the interpolation reference. `[4, §2.1] <#l02-l2-ref-day98-en>`__

      .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/face-interpolation-plan-python.svg
         :alt: Two-dimensional straight cut-cell geometry, showing the open segment, gradient positions, tangential offset and grid spacing
         :align: center
         :width: 500px

         Plan view of the straight-wall example: gray denotes solid and the orange segment is open. The hollow point :math:`F_0^x` is calculated using grid data extended from the solution side.

   The offset :math:`\Delta y=y_f-y_0` is measured along the face from its full-face center to the open-segment center; :math:`h=y_1-y_0` is the distance between adjacent full-face centers.

   Let :math:`\phi_L,\phi_R` be the left and right cell-center potentials. Their difference divided by the spacing :math:`h` gives the current-row full-face gradient :math:`F_0^x`; the corresponding position in the row above gives :math:`F_1^x`. If the open-segment centroid is tangentially offset by :math:`\Delta y` from the current full-face center, the current-row weight is :math:`\eta=1-\Delta y/h` and the upper-row weight is :math:`1-\eta` `[1, §2, Eq. (6)] <#l02-l2-ref-schwartz06-en>`__:

   .. math::

      \begin{aligned}
      F_0^x&\approx\frac{\phi_R-\phi_L}{h},\\
      F_f^x&\approx\eta F_0^x+(1-\eta)F_1^x,\qquad
      F^{\mathrm E}_{i,f}\approx-\ell_f F_f^x.
      \end{aligned}

   Substitute the straight-wall example of §2.1: the right full-face center is at :math:`y=5\,\mathrm{mm}`, the open segment spans :math:`7\sim10\,\mathrm{mm}`, and its centroid is at :math:`y_f=8.5\,\mathrm{mm}`. Thus :math:`\Delta y=3.5\,\mathrm{mm}` and :math:`\eta=1-3.5/10=0.65`. For the same known field, :math:`F_0^x=-28.7214\,\mathrm{V/m}` and :math:`F_1^x=-108.7214\,\mathrm{V/m}` give :math:`F_f^x=-56.7214\,\mathrm{V/m}`. Multiplying by the open length :math:`\ell_f=3\,\mathrm{mm}` and reversing the sign gives the electric-field flux :math:`F^{\mathrm E}_{i,f}=0.170164\,\mathrm V` in the convention of Lesson 1. **The aperture specifies how much face remains; the centroid specifies where its average flux is approximated.**

   .. raw:: html

      <details class="supplement" id="l02-l2-face-3d-en"><summary>More: Three-dimensional bilinear interpolation and missing samples</summary><div class="supplement-body">
      <p>A three-dimensional face has two tangential directions. Their interpolation weights \(\eta_1,\eta_2\) are each “1 minus the tangential centroid offset from the current full-face center divided by \(h\).” The four values \(F_{00}^d,F_{10}^d,F_{01}^d,F_{11}^d\) are direction-\(d\) gradients at neighboring full-face centers; subscripts 0 and 1 distinguish the current and neighboring rows in each tangential direction:</p>
      <div class="equation">\[
      \begin{aligned}
      F_f^d\approx{}&amp;\eta_1\eta_2 F_{00}^d+(1-\eta_1)\eta_2 F_{10}^d\\
      &amp;+\eta_1(1-\eta_2)F_{01}^d+(1-\eta_1)(1-\eta_2)F_{11}^d.
      \end{aligned}
      \]</div>
      <p>For a face on the positive coordinate side, the integrated electric-field flux is \(F^{\mathrm E}_{i,f}\approx-|A_f|F_f^d\), with actual open area \(|A_f|\); the negative-side face has the opposite sign. Its three-dimensional units are \(\mathrm{V\,m}\). When samples are unavailable, Schwartz (2006) falls back to a lower-order piecewise-constant approximation. The adjacent cells use the same shared-face flux with opposite signs to preserve conservation.</p>
      </div></details>

   .. raw:: html

      <div class="self-check" id="l02-face-check-en" data-check-id="face" data-correct-answer="centroid" data-feedback-correct="Correct. \(\eta=1-\Delta y/h=0.65\), so the upper-row weight is \(1-\eta=0.35\). The centroid determines the interpolation weights; open length supplies the edge-length factor in the integral." role="group" aria-labelledby="l02-face-question-en"><p id="l02-face-question-en"><strong>Check:</strong> With \(h=10\,\mathrm{mm}\) and the open-segment centroid \(\Delta y=3.5\,\mathrm{mm}\) above the current full-face center, what are the current-row and upper-row interpolation weights?</p><div class="check-options"><button type="button" data-answer="swap" data-feedback="The weights are reversed. The centroid is closer to the current-row center, whose weight is \(1-3.5/10=0.65\).">Current 0.35; upper 0.65</button><button type="button" data-answer="centroid">Current 0.65; upper 0.35</button><button type="button" data-answer="aperture" data-feedback="0.30 is this example&#x27;s open-length fraction. These interpolation weights instead depend on the centroid displacement \(\Delta y/h\).">Current 0.30; upper 0.70</button></div><p id="l02-face-feedback-en" role="status" aria-live="polite"></p></div>

.. _l02-l2-normal:

2.3 Wall-Normal Gradients
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   上一小节算的是格子之间的通量。现在看切格的另一条边，也就是真实壁面。给定壁面电势后，还要用壁面内侧的电势变化来估算电场，才能算出穿过壁面的通量。

   法向梯度说明电势沿垂直壁面的方向变化得有多快。左图用橙色方块标出给定电势 :math:`\phi^B` 的壁点。两条绿虚线各经过三个蓝色格心。沿每条线做一维二次插值，得到空心交点处的电势 :math:`\phi_1^I,\phi_2^I`。再用壁点与这两个交点做法向二次拟合。下方的轴从壁点起量出 :math:`d_1,d_2`。

   从橙色方块走向空心圆是向内方向，外法向  :math:`\mathbf n`  指向相反方向。因此拟合式先给出向内斜率  :math:`a` ，壁面向外导数取  :math:`-a` ；下面的  :math:`F_i^B`  正是这个向外分量。

   实际构造先选两条可用的网格中心线（三维为平面），再取它们与法线的交点， :math:`d_1,d_2`  由几何位置确定。

   .. container:: l02-figure-pair l02-normal-pair

      .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/normal-gradient.svg
         :alt: 两条格心插值线、壁面法线的交点以及沿法线量取的距离
         :align: center
         :width: 460px

         法线上的二次重构示意。下方的小轴单独标出两个插值点相对壁点的距离。讲义自绘，样点构造参考 Day 等（1998）图 9(b)。 `[4, §2.3] <#l02-l2-ref-day98>`__

      .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/normal-gradient-example.svg
         :alt: 直线壁面周围的三乘三网格、中心电势、法线交点与法向距离
         :align: center
         :width: 460px

         直线算例的 3×3 背景网格：深绿方框为 2.1 的计算格；实心点为网格中心，蓝色空心点为法线与两条水平网格中心线的交点；加粗棕线为本格 EB 段。

   用壁面电势与两个插值电势拟合二次曲线，取壁面处向外的法向导数  :math:`(\partial_n\phi)_B` ，即壁面梯度分量  :math:`F_i^B`   `[1, §2.1，式 (8)] <#l02-l2-ref-schwartz06>`__ ：

   .. math::

      F_i^B=(\partial_n\phi)_B\approx\frac{1}{d_2-d_1}
      \left[\frac{d_2}{d_1}(\phi^B-\phi_1^I)
      -\frac{d_1}{d_2}(\phi^B-\phi_2^I)\right].

   右图沿用 2.1 的直线算例与 :math:`h=10\,\mathrm{mm}` 网格，选壁面点 :math:`B=(6,5)\,\mathrm{mm}`。法线与 :math:`y=15\,\mathrm{mm}`、 :math:`y=25\,\mathrm{mm}` 两条水平网格中心线相交于 :math:`(1,15)\,\mathrm{mm}`、 :math:`(-4,25)\,\mathrm{mm}`。因此 :math:`d_1=10\sqrt{1.25}\,\mathrm{mm}\approx11.18034\,\mathrm{mm}`， :math:`d_2=2d_1\approx22.36068\,\mathrm{mm}`。

   给定壁面电势 :math:`\phi^B=1\,\mathrm V`，在这两个交点代入 2.1 的已知场，得到 :math:`\phi_1^I\approx3.368034\,\mathrm V`、 :math:`\phi_2^I\approx8.236068\,\mathrm V`。本格 EB 边长仍为 :math:`|A_i^B|=11.1803\,\mathrm{mm}=0.0111803\,\mathrm m`。先算向外梯度，再乘边长并取负号：

   .. math::

      \begin{aligned}
      F_i^B
      &\approx\frac{3(1\,\mathrm V)-4(3.368034\,\mathrm V)+8.236068\,\mathrm V}{2(0.01118034\,\mathrm m)}
      \approx-100\,\mathrm{V/m},\\
      F^{\mathrm E}_{i,B}&\approx-(0.0111803\,\mathrm m)(-100\,\mathrm{V/m})
      \approx1.11803\,\mathrm V.
      \end{aligned}

   **插值点只是计算梯度的位置，不是新增的全局电势未知量。** 它们最终仍是原有网格电势的线性组合，因而可以整理成矩阵系数。

   .. raw:: html

      <details class="supplement" id="l02-l2-normal-details"><summary>展开：公式怎样得到、三维 18 点构造与低阶回退</summary><div class="supplement-body">
      <p><strong>1. 用壁面值固定常数项。</strong> 取 \(d=0\) 为壁面，\(d&gt;0\) 指向求解区域，且 \(0&lt;d_1&lt;d_2\)。壁面值 \(\phi^B\) 已知，因此二次多项式只剩 \(a,c\) 两个待定系数；它们的单位分别为 \(\mathrm{V/m}\)、\(\mathrm{V/m^2}\)。</p>
      <div class="equation">\[
      p(d)=\phi^B+a d+c d^2,\qquad p(0)=\phi^B.
      \]</div>
      <p><strong>2. 代入两个采样点。</strong> 两个插值电势要求 \(p(d_1)=\phi_1^I\)、\(p(d_2)=\phi_2^I\)。分别减去已知常数项 \(\phi^B\)，得到两个关于 \(a,c\) 的方程：</p>
      <div class="equation">\[
      \begin{aligned}
      a d_1+c d_1^2&amp;=\phi_1^I-\phi^B,\\
      a d_2+c d_2^2&amp;=\phi_2^I-\phi^B.
      \end{aligned}
      \]</div>
      <p><strong>3. 各自除以采样距离。</strong> 因为 \(d_1,d_2\) 均大于零，第一式除以 \(d_1\)，第二式除以 \(d_2\)：</p>
      <div class="equation">\[
      \begin{aligned}
      a+c d_1&amp;=\frac{\phi_1^I-\phi^B}{d_1},\\
      a+c d_2&amp;=\frac{\phi_2^I-\phi^B}{d_2}.
      \end{aligned}
      \]</div>
      <p><strong>4. 消去二次项系数，解出壁面斜率。</strong> 将第一式乘以 \(d_2\)，第二式乘以 \(d_1\)。这样两式中的 \(c\) 项都变为 \(c d_1d_2\)：</p>
      <div class="equation">\[
      \begin{aligned}
      d_2a+c d_1d_2&amp;=\frac{d_2}{d_1}(\phi_1^I-\phi^B),\\
      d_1a+c d_1d_2&amp;=\frac{d_1}{d_2}(\phi_2^I-\phi^B).
      \end{aligned}
      \]</div>
      <p>用第一式减去第二式，两个 \(c d_1d_2\) 正好抵消：</p>
      <div class="equation">\[
      (d_2-d_1)a=
      \frac{d_2}{d_1}(\phi_1^I-\phi^B)
      -\frac{d_1}{d_2}(\phi_2^I-\phi^B).
      \]</div>
      <p>再除以非零的 \(d_2-d_1\)，便得到向内斜率：</p>
      <div class="equation">\[
      a=\frac{1}{d_2-d_1}
      \left[\frac{d_2}{d_1}(\phi_1^I-\phi^B)
      -\frac{d_1}{d_2}(\phi_2^I-\phi^B)\right].
      \]</div>
      <p><strong>5. 换成外法向导数。</strong> 对拟合多项式求导有 \(p'(d)=a+2cd\)，所以壁面处 \(p'(0)=a\)。这是沿 \(d\) 增大方向的向内导数。若 \(\mathbf e_d\) 为该方向的单位向量，则壁面外法向为 \(\mathbf n_i^B=-\mathbf e_d\)，因此：</p>
      <div class="equation">\[
      F_i^B=(\partial_n\phi)_B\approx-p'(0)=-a.
      \]</div>
      <p>把上一步的 \(a\) 代入，并将负号移入括号，就得到正文中的公式：</p>
      <div class="equation">\[
      \boxed{F_i^B\approx\frac{1}{d_2-d_1}
      \left[\frac{d_2}{d_1}(\phi^B-\phi_1^I)
      -\frac{d_1}{d_2}(\phi^B-\phi_2^I)\right].}
      \]</div>
      <p><strong>6. 正文中的 3、−4、1 从哪里来？</strong> 正文图示的几何恰好给出 \(d_2=2d_1\)。将其代入通用公式，先有 \(d_2-d_1=d_1\)，再整理系数：</p>
      <div class="equation">\[
      \begin{aligned}
      F_i^B&amp;\approx
      \frac{2(\phi^B-\phi_1^I)-\tfrac12(\phi^B-\phi_2^I)}{d_1}\\
      &amp;=\frac{\tfrac32\phi^B-2\phi_1^I+\tfrac12\phi_2^I}{d_1}\\
      &amp;=\frac{3\phi^B-4\phi_1^I+\phi_2^I}{2d_1}.
      \end{aligned}
      \]</div>
      <p>这就是上面数值代入所用的三点式。一般几何不要求 \(d_2=2d_1\)，应使用未简化的公式。两种写法的单位均为 \(\mathrm{V/m}\)；三个电势相同时，计算结果为零。</p>
      <p><strong>得到梯度后怎样成为通量？</strong> 这里得到的 \(F_i^B\) 是壁面外法向电势梯度。接回第一节的二维积分电场通量时，使用 \(\mathbf E=-\nabla\phi\)，再乘实际 EB 边长：</p>
      <div class="equation">\[
      F^{\mathrm E}_{i,B}\approx-|A_i^B|F_i^B\qquad(\text{二维单位为 }\mathrm V).
      \]</div>
      <p><strong>三维中两个插值电势怎样得到？</strong> </p>
      <p>三维构造选取两个与坐标轴垂直的网格平面 \(P_1,P_2\)；每个平面用 \(3\times3\) 个中心电势做双二次插值，得到法线与该平面交点处的 \(\phi_1^I,\phi_2^I\)。两个平面共需 18 个可用中心值，再结合壁面值做法向二次拟合：</p>
      <div class="plane-schematic"><div><strong>平面 \(P_1\)</strong><div aria-label="平面一的九个中心" class="sample-grid">● ● ●<br/>● ● ●<br/>● ● ●</div><span>插值得到 \(\phi_1^I\)</span></div><span aria-hidden="true" class="plane-arrow">→</span><div><strong>平面 \(P_2\)</strong><div aria-label="平面二的九个中心" class="sample-grid">● ● ●<br/>● ● ●<br/>● ● ●</div><span>插值得到 \(\phi_2^I\)</span></div></div>
      <p>由法线与所选平面确定的距离 \(d_1,d_2\) 不一定是 \(h\)、\(2h\)，也不要求 \(d_2=2d_1\)。所需中心值不足时，Schwartz 2006 式 (10) 改用线性最小二乘：三维最多使用 7 个邻近中心和一个已知壁面点；边界梯度降为一阶。对应的权重整理方法已在<a href="geometry_and_assembly.html#l02-slanted-weights">第一节</a>推导。</p>
      </div></details>

   .. raw:: html

      <div class="self-check" id="l02-normal-check" data-check-id="normal" data-correct-answer="outward" data-feedback-correct="正确。走向求解区域是向内方向，外法向指向相反方向，因此 \(F_i^B=-100\,\mathrm{V/m}\)。这里判断的是方向与符号。" role="group" aria-labelledby="l02-normal-question"><p id="l02-normal-question"><strong>自测：</strong>从壁面沿法线走向求解区域时，电势的变化率为 \(+100\,\mathrm{V/m}\)。壁面外法向梯度 \(F_i^B\) 是多少？</p><div class="check-options"><button type="button" data-answer="inward" data-feedback="这是题目给出的向内变化率。外法向与向内方向相反，要改变符号。">+100 V/m</button><button type="button" data-answer="zero" data-feedback="题目已给出非零的向内变化率 \(+100\,\mathrm{V/m}\)。换成外法向时取负号，结果仍然非零。">0 V/m</button><button type="button" data-answer="outward">−100 V/m</button></div><p id="l02-normal-feedback" role="status" aria-live="polite"></p></div>

.. container:: ap-lang ap-lang-en

   The previous section computed flux between cells. Now consider the physical wall that also bounds a cut cell. The wall potential is given. To find the flux through the wall, estimate the electric field from how the potential changes on the solution side.

   The normal gradient measures how fast potential changes perpendicular to the wall. The orange square in the left diagram marks the prescribed value :math:`\phi^B`. Each dotted green line contains three blue cell centers for one-dimensional quadratic interpolation. The open intersections with the wall normal give :math:`\phi_1^I,\phi_2^I`. Fit a second quadratic through the wall value and the two interpolated values along the normal. The lower axis shows distances :math:`d_1,d_2` from the wall.

   Walking from the orange square toward the open circles is the inward direction, opposite to the outward normal :math:`\mathbf n`. The fit therefore first gives the inward slope :math:`a`, and the outward wall derivative is :math:`-a`; :math:`F_i^B` below is that outward component.

   In the actual construction, first select two usable grid-center lines, or planes in three dimensions, and intersect them with the normal. Geometry then determines :math:`d_1,d_2`.

   .. container:: l02-figure-pair l02-normal-pair

      .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/normal-gradient.svg
         :alt: Wall-normal intersections with two grid-center lines and their normal distances
         :align: center
         :width: 460px

         Quadratic reconstruction along the wall normal. The lower axis shows the two distances from the wall point. Independently drawn for this lesson, with Day et al. (1998), Fig. 9(b), as the sample construction reference. `[4, §2.3] <#l02-l2-ref-day98-en>`__

      .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/normal-gradient-example.svg
         :alt: Three by three Cartesian grid around the straight wall, with grid centers, normal intersections and distances
         :align: center
         :width: 460px

         A 3×3 Cartesian grid for the straight-wall example. The dark-green box is the cell from §2.1. Filled dots are grid centers; open blue circles are normal intersections with the two horizontal grid-center lines. The thick brown segment is this cell's EB.

   Fit a quadratic through the wall value and the two interpolated values. Its outward derivative at the wall is :math:`(\partial_n\phi)_B`, or :math:`F_i^B` `[1, §2.1, Eq. (8)] <#l02-l2-ref-schwartz06-en>`__:

   .. math::

      F_i^B=(\partial_n\phi)_B\approx\frac{1}{d_2-d_1}
      \left[\frac{d_2}{d_1}(\phi^B-\phi_1^I)
      -\frac{d_1}{d_2}(\phi^B-\phi_2^I)\right].

   The right-hand figure uses the straight-wall example and :math:`h=10\,\mathrm{mm}` grid of §2.1, with wall point :math:`B=(6,5)\,\mathrm{mm}`. The normal intersects the horizontal grid-center lines :math:`y=15\,\mathrm{mm}` and :math:`y=25\,\mathrm{mm}` at :math:`(1,15)\,\mathrm{mm}` and :math:`(-4,25)\,\mathrm{mm}`. Thus :math:`d_1=10\sqrt{1.25}\,\mathrm{mm}\approx11.18034\,\mathrm{mm}` and :math:`d_2=2d_1\approx22.36068\,\mathrm{mm}`.

   Prescribe :math:`\phi^B=1\,\mathrm V` at the wall. Evaluating the known field from §2.1 at the two intersections gives :math:`\phi_1^I\approx3.368034\,\mathrm V` and :math:`\phi_2^I\approx8.236068\,\mathrm V`. The EB length of the original cell remains :math:`|A_i^B|=11.1803\,\mathrm{mm}=0.0111803\,\mathrm m`. First evaluate the outward gradient, then multiply by length and change sign:

   .. math::

      \begin{aligned}
      F_i^B
      &\approx\frac{3(1\,\mathrm V)-4(3.368034\,\mathrm V)+8.236068\,\mathrm V}{2(0.01118034\,\mathrm m)}
      \approx-100\,\mathrm{V/m},\\
      F^{\mathrm E}_{i,B}&\approx-(0.0111803\,\mathrm m)(-100\,\mathrm{V/m})
      \approx1.11803\,\mathrm V.
      \end{aligned}

   **Interpolation points are locations for evaluating the gradient, not additional global potential unknowns.** Their values are linear combinations of the original grid potentials, so they can be collected into matrix coefficients.

   .. raw:: html

      <details class="supplement" id="l02-l2-normal-details-en"><summary>More: Derivation, the three-dimensional 18-point construction and fallback</summary><div class="supplement-body">
      <p><strong>1. Fix the constant term using the wall value.</strong> Set \(d=0\) at the wall, let positive \(d\) point into the solution, and require \(0&lt;d_1&lt;d_2\). The wall value \(\phi^B\) is known, leaving only \(a,c\) undetermined, with units \(\mathrm{V/m}\) and \(\mathrm{V/m^2}\):</p>
      <div class="equation">\[
      p(d)=\phi^B+a d+c d^2,\qquad p(0)=\phi^B.
      \]</div>
      <p><strong>2. Impose the two sampled potentials.</strong> The interpolated values require \(p(d_1)=\phi_1^I\) and \(p(d_2)=\phi_2^I\). Subtract the known constant \(\phi^B\) to obtain two equations for \(a,c\):</p>
      <div class="equation">\[
      \begin{aligned}
      a d_1+c d_1^2&amp;=\phi_1^I-\phi^B,\\
      a d_2+c d_2^2&amp;=\phi_2^I-\phi^B.
      \end{aligned}
      \]</div>
      <p><strong>3. Divide by the respective distances.</strong> Both distances are positive. Divide the first equation by \(d_1\) and the second by \(d_2\):</p>
      <div class="equation">\[
      \begin{aligned}
      a+c d_1&amp;=\frac{\phi_1^I-\phi^B}{d_1},\\
      a+c d_2&amp;=\frac{\phi_2^I-\phi^B}{d_2}.
      \end{aligned}
      \]</div>
      <p><strong>4. Eliminate the quadratic coefficient and solve for the wall slope.</strong> Multiply the first equation by \(d_2\) and the second by \(d_1\). Both equations now contain the same term \(c d_1d_2\):</p>
      <div class="equation">\[
      \begin{aligned}
      d_2a+c d_1d_2&amp;=\frac{d_2}{d_1}(\phi_1^I-\phi^B),\\
      d_1a+c d_1d_2&amp;=\frac{d_1}{d_2}(\phi_2^I-\phi^B).
      \end{aligned}
      \]</div>
      <p>Subtract the second equation from the first. The two \(c d_1d_2\) terms cancel:</p>
      <div class="equation">\[
      (d_2-d_1)a=
      \frac{d_2}{d_1}(\phi_1^I-\phi^B)
      -\frac{d_1}{d_2}(\phi_2^I-\phi^B).
      \]</div>
      <p>Divide by the nonzero difference \(d_2-d_1\) to obtain the inward slope:</p>
      <div class="equation">\[
      a=\frac{1}{d_2-d_1}
      \left[\frac{d_2}{d_1}(\phi_1^I-\phi^B)
      -\frac{d_1}{d_2}(\phi_2^I-\phi^B)\right].
      \]</div>
      <p><strong>5. Convert to the outward normal derivative.</strong> Differentiating gives \(p'(d)=a+2cd\), so \(p'(0)=a\). This derivative follows increasing \(d\), pointing inward. If \(\mathbf e_d\) is the unit vector in that direction, the outward normal is \(\mathbf n_i^B=-\mathbf e_d\). Hence:</p>
      <div class="equation">\[
      F_i^B=(\partial_n\phi)_B\approx-p'(0)=-a.
      \]</div>
      <p>Substitute the expression for \(a\) and move the minus sign into the bracket to recover the formula in the main text:</p>
      <div class="equation">\[
      \boxed{F_i^B\approx\frac{1}{d_2-d_1}
      \left[\frac{d_2}{d_1}(\phi^B-\phi_1^I)
      -\frac{d_1}{d_2}(\phi^B-\phi_2^I)\right].}
      \]</div>
      <p><strong>6. Where do the coefficients 3, −4, 1 come from?</strong> The illustrated geometry happens to give \(d_2=2d_1\). Substitute this into the general formula, use \(d_2-d_1=d_1\), and collect the coefficients:</p>
      <div class="equation">\[
      \begin{aligned}
      F_i^B&amp;\approx
      \frac{2(\phi^B-\phi_1^I)-\tfrac12(\phi^B-\phi_2^I)}{d_1}\\
      &amp;=\frac{\tfrac32\phi^B-2\phi_1^I+\tfrac12\phi_2^I}{d_1}\\
      &amp;=\frac{3\phi^B-4\phi_1^I+\phi_2^I}{2d_1}.
      \end{aligned}
      \]</div>
      <p>This is the three-point expression used in the numerical substitution above. General geometry does not require \(d_2=2d_1\); use the unsimplified formula for other distances. Both forms have units of \(\mathrm{V/m}\) and give zero when all three potentials are equal.</p>
      <p><strong>How does this gradient become a flux?</strong> The derived \(F_i^B\) is the outward normal potential gradient at the wall. To recover the two-dimensional integrated electric-field flux of Lesson 1, use \(\mathbf E=-\nabla\phi\) and multiply by the actual EB length:</p>
      <div class="equation">\[
      F^{\mathrm E}_{i,B}\approx-|A_i^B|F_i^B\qquad(\text{2D units: }\mathrm V).
      \]</div>
      <p><strong>How are the two interpolated potentials obtained in three dimensions?</strong> </p>
      <p>The three-dimensional construction selects two coordinate-aligned planes \(P_1,P_2\). Each uses \(3\times3\) center potentials for biquadratic interpolation, giving \(\phi_1^I,\phi_2^I\) at the normal-plane intersections. The two planes require 18 usable center values; a normal quadratic fit then includes the wall value:</p>
      <div class="plane-schematic"><div><strong>Plane \(P_1\)</strong><div aria-label="Nine centers on plane one" class="sample-grid">● ● ●<br/>● ● ●<br/>● ● ●</div><span>Interpolate \(\phi_1^I\)</span></div><span aria-hidden="true" class="plane-arrow">→</span><div><strong>Plane \(P_2\)</strong><div aria-label="Nine centers on plane two" class="sample-grid">● ● ●<br/>● ● ●<br/>● ● ●</div><span>Interpolate \(\phi_2^I\)</span></div></div>
      <p>The geometry-derived distances \(d_1,d_2\) need not equal \(h,2h\), nor must \(d_2=2d_1\). When center values are unavailable, Schwartz (2006), Eq. (10), uses linear least squares: at most seven nearby centers and one known wall point in three dimensions. The boundary-gradient approximation is then first order. The corresponding weights are derived in <a href="geometry_and_assembly.html#l02-slanted-weights-en">Lesson 1</a>.</p>
      </div></details>

   .. raw:: html

      <div class="self-check" id="l02-normal-check-en" data-check-id="normal" data-correct-answer="outward" data-feedback-correct="Correct. Moving into the solution is inward; the outward normal points in the opposite direction. Thus \(F_i^B=-100\,\mathrm{V/m}\). This question tests direction and sign." role="group" aria-labelledby="l02-normal-question-en"><p id="l02-normal-question-en"><strong>Check:</strong> Moving along the normal from the wall into the solution, the potential changes at \(+100\,\mathrm{V/m}\). What is the outward wall gradient \(F_i^B\)?</p><div class="check-options"><button type="button" data-answer="inward" data-feedback="This is the given inward rate of change. The outward normal points in the opposite direction, so change the sign.">+100 V/m</button><button type="button" data-answer="zero" data-feedback="The question gives a nonzero inward rate of \(+100\,\mathrm{V/m}\). Reversing direction changes its sign, while it remains nonzero.">0 V/m</button><button type="button" data-answer="outward">−100 V/m</button></div><p id="l02-normal-feedback-en" role="status" aria-live="polite"></p></div>


.. _l02-l2-moments:

2.4 Geometry and Moments
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   前两小节都用到了开口或壁面的位置和尺寸。直线算例里这些量可以直接手算。壁面弯起来之后，程序怎样从实际形状算出面积和质心？

   左图的一条曲线从同一格的下边进入，又从下边出去，并在格内拱起。四个粗格顶点都在气相，仅靠顶点符号会漏掉这个弯曲的固体。右图用虚线局部细分。分别计算子区的几何矩，统一参考点后相加，就能把曲线形状计入面积、质心和更高阶矩。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/moments.svg
      :alt: 同一曲线穿过背景格下边两次，右侧是用于积分的局部细分
      :align: center
      :width: 700px

      左图的曲线在一个粗格内形成弯曲结构，右图用虚线细分同一背景格。讲义自绘，局部细分思路参考 Schwartz 等（2015）图 3。 `[2, §3.1] <#l02-l2-ref-schwartz15>`__

   **几何矩（moment）就是给坐标乘上不同幂次后，在区域内积分。** 记为  :math:`m_v^{\mathbf p}` ：下标  :math:`v`  表示区域， :math:`\mathbf p`  记录各坐标的幂次。计算时以  :math:`(0,0)`  为原点、记保留区域为  :math:`V=V_i` ，其质心坐标为  :math:`(\bar x_i,\bar y_i)` ：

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

      <details class="supplement" id="l02-l2-higher-moments"><summary>展开：更高阶矩、曲面法向与 2.1 直线算例的手算值</summary><div class="supplement-body">
      <p>完整定义是 \(m_v^{\mathbf p}(\bar{\mathbf x})=\int_V(\mathbf x-\bar{\mathbf x})^{\mathbf p}\,\mathrm dV\)，其中 \(\mathbf x\) 是区域内的位置，\(\bar{\mathbf x}\) 是参考点；\(\mathbf z\) 表示零向量，所以 \(m_v^{\mathbf z}=|V|\)。二维用面积微元 \(\mathrm dA\) 代替体积微元 \(\mathrm dV\)，取 \(\bar{\mathbf x}=\mathbf0\)、\(\mathbf p=(p,q)\)，即坐标因子 \(x^py^q\)。</p>
      <p>2.1 直线算例给出 \(m_v^{(0,0)}=55\,\mathrm{mm^2}\)、\(m_v^{(1,0)}=233.3333\,\mathrm{mm^3}\)、\(m_v^{(0,1)}=388.3333\,\mathrm{mm^3}\)。几何矩的单位随幂次改变；质心作比后恢复为长度单位。</p>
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

   .. raw:: html

      <div class="self-check" id="l02-moments-check" data-check-id="moments" data-correct-answer="ratio" data-feedback-correct="正确。零阶矩给出面积，质心坐标为 \(\bar x_i=m_v^{(1,0)}/m_v^{(0,0)}\)、\(\bar y_i=m_v^{(0,1)}/m_v^{(0,0)}\)，即各方向的一阶矩分别除以面积。" role="group" aria-labelledby="l02-moments-question"><p id="l02-moments-question"><strong>自测：</strong>已知保留区域的面积和各方向的一阶几何矩，应怎样得到质心坐标？</p><div class="check-options"><button type="button" data-answer="ratio">各方向的一阶矩分别除以面积</button><button type="button" data-answer="moment" data-feedback="一阶矩是位置与面积的积分，还需除以总面积，才能得到质心坐标。">直接将一阶矩作为质心坐标</button><button type="button" data-answer="inverse" data-feedback="分子与分母取反了。应以一阶矩为分子、面积为分母，这样才能得到长度单位。">面积分别除以各方向的一阶矩</button></div><p id="l02-moments-feedback" role="status" aria-live="polite"></p></div>

.. container:: ap-lang ap-lang-en

   The previous two sections used the locations and sizes of openings and wall segments. In the straight-wall example, we can find these by hand. How can a program find areas and centroids from a curved shape?

   The left panel shows a curve that enters and leaves the same bottom edge and arches inside the cell. All four coarse vertices are in the gas, so corner signs alone miss the curved solid. The right panel adds a local subdivision. Compute the geometric moments in the subregions and sum them about a common origin to include the feature in the area, centroid and higher moments.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/moments.svg
      :alt: A curve intersects the same lower grid edge twice, with local subdivision in the right panel
      :align: center
      :width: 700px

      The left panel shows a curved feature in one coarse cell. Dashed lines subdivide the same cell in the right panel. Independently drawn for this lesson, with Schwartz et al. (2015), Fig. 3, as the subdivision reference. `[2, §3.1] <#l02-l2-ref-schwartz15-en>`__

   A **geometric moment** integrates a product of coordinate powers over a region. In :math:`m_v^{\mathbf p}`, subscript :math:`v` identifies the region and :math:`\mathbf p` records the coordinate powers. These moments use origin :math:`(0,0)` and retained region :math:`V=V_i`, whose centroid is :math:`(\bar x_i,\bar y_i)`:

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

      <details class="supplement" id="l02-l2-higher-moments-en"><summary>More: Higher moments, curved-wall normals and the §2.1 straight-wall values</summary><div class="supplement-body">
      <p>The full definition is \(m_v^{\mathbf p}(\bar{\mathbf x})=\int_V(\mathbf x-\bar{\mathbf x})^{\mathbf p}\,\mathrm dV\). Here \(\mathbf x\) is position, \(\bar{\mathbf x}\) a reference point, and \(\mathbf z\) the zero multi-index, giving \(m_v^{\mathbf z}=|V|\). In two dimensions replace \(\mathrm dV\) by \(\mathrm dA\). With \(\bar{\mathbf x}=\mathbf0\) and \(\mathbf p=(p,q)\), the coordinate factor is \(x^py^q\).</p>
      <p>The straight-wall example of §2.1 gives \(m_v^{(0,0)}=55\,\mathrm{mm^2}\), \(m_v^{(1,0)}=233.3333\,\mathrm{mm^3}\) and \(m_v^{(0,1)}=388.3333\,\mathrm{mm^3}\). Moment units depend on the powers; their ratios give centroid coordinates in length units.</p>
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

   .. raw:: html

      <div class="self-check" id="l02-moments-check-en" data-check-id="moments" data-correct-answer="ratio" data-feedback-correct="Correct. The zeroth moment gives area. The coordinates are \(\bar x_i=m_v^{(1,0)}/m_v^{(0,0)}\) and \(\bar y_i=m_v^{(0,1)}/m_v^{(0,0)}\): divide each first moment by area." role="group" aria-labelledby="l02-moments-question-en"><p id="l02-moments-question-en"><strong>Check:</strong> Given the retained-region area and first geometric moments in each direction, how do you obtain the centroid coordinates?</p><div class="check-options"><button type="button" data-answer="ratio">Divide each first moment by the area</button><button type="button" data-answer="moment" data-feedback="A first moment integrates position times area. Divide by the total area to obtain a centroid coordinate.">Use the first moments directly as coordinates</button><button type="button" data-answer="inverse" data-feedback="The numerator and denominator are reversed. A first moment divided by area has the required length units.">Divide the area by each first moment</button></div><p id="l02-moments-feedback-en" role="status" aria-live="polite"></p></div>

.. _l02-l2-wls:

2.5 Fourth-Order Reconstruction
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   .. note::

      **阅读提示**：前面 2.2–2.3 节已覆盖工程上最常用的二阶格心点值方法。本节介绍进阶的四阶高精度路线（未知量会从“格心点值”换成“单元平均值”）；第一次阅读如果想先贯通“装配 → 多重网格”全流程，可先跳过本节，直接看 2.6 节。

   有了切格的几何，通量仍取决于怎样用有限几个电势值描述附近的电势变化。若希望网格加密时空间误差降得更快，就要同时改进电势重建和通量积分。

   第一节的线性重建用于看清系数怎样产生。Schwartz 2006 给出了二阶方法的通量构造；Devendran 2017 则进一步用高阶多项式、加权最小二乘（WLS）与几何矩构造四阶离散  `[3, §2.2–2.3] <#l02-l2-ref-dev17>`__ 。

   三幅小图采用同一曲壁。橙线是 EB，浅橙是固体。粗线和菱形标记当前的目标面，虚线框给出搜索范围，其中较深的蓝色是可用气相。靠近曲壁或盒边时，候选范围内可用的格子会减少。用有气相的有效单元的平均值和几何矩构造 WLS，数量不足时按文献中的方法扩大搜索范围。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/reconstruction.svg
      :alt: 同一曲壁上三个目标面的候选框和可用气相范围
      :align: center
      :width: 840px

      完整网格面、部分开放面和 EB 壁段的三个重建邻域。框内较深的蓝色为候选范围内的气相。讲义自绘，邻域选取思路参考 Devendran 等（2017）图 3。 `[3, §2.3.3] <#l02-l2-ref-dev17>`__

   **数据定义也有变化。** 网格中心坐标为  :math:`\mathbf x_i` ，第一节的  :math:`\phi_i=\phi(\mathbf x_i)`  是该处电势点值；单元平均电势  :math:`\langle\phi\rangle_i`  则为：

   .. math::

      \langle\phi\rangle_i=\frac{1}{|V_i|}\int_{V_i}\phi(\mathbf x)\,\mathrm dA,
      \qquad \langle\phi\rangle_i\ \text{一般不同于}\ \phi(\mathbf x_i).

   2.1 直线算例中，同一电势场的中心点值为  :math:`1.04672\,\mathrm V` ，切格平均值为  :math:`1.36024\,\mathrm V` 。 :math:`C`  是待求多项式系数向量， :math:`\Phi`  是邻域单元平均电势组成的数据向量， :math:`M`  是由归一化几何矩构成的矩阵， :math:`W`  是控制各方程重要性的对角权重矩阵。 :math:`MC`  给出预测平均值，让预测偏差  :math:`MC-\Phi`  经  :math:`W`  加权后尽量小：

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
      <p>\(\dagger\) 表示伪逆；\(\langle F^d\rangle_f\) 是实际开放面的平均梯度分量；\(G\) 是面矩构成的行向量，将多项式系数变成积分通量。\(S\) 收集各个电势数据在通量表达式中的系数，称为通量模板；上标 \(\mathsf T\) 表示转置，使 \(S^\mathsf T\Phi\) 成为加权和。接回第一节的正坐标方向面时，取 \(F^{\mathrm E}_{i,f}=-S^\mathsf T\Phi\)；负方向面符号相反。曲面还需法向加权矩。见文献 [3] 式 (18)–(23) 与 §2.3.1–2.3.2。</p>
      </div></details>

   .. raw:: html

      <div class="self-check" id="l02-wls-check" data-check-id="wls" data-correct-answer="averages" data-feedback-correct="正确。该模板用 \(\Phi_j=\langle\phi\rangle_j\) 和归一化几何矩建立平均值方程。同一切格的中心点值与平均值一般不同，重建和通量积分都要使用配套定义。" role="group" aria-labelledby="l02-wls-question"><p id="l02-wls-question"><strong>自测：</strong>使用本节基于单元平均值的四阶 WLS 模板时，应怎样提供电势数据？</p><div class="check-options"><button type="button" data-answer="points" data-feedback="本例的中心点值约为 1.04672 V，切格平均值约为 1.36024 V。将两者混用会改变 WLS 方程的数据含义。">直接把中心点值当作单元平均值</button><button type="button" data-answer="averages">使用单元平均值及配套几何矩</button><button type="button" data-answer="tolerance" data-feedback="减小求解容差只能降低迭代误差，无法修正把点值当作平均值造成的数据定义错误。">沿用点值，只把线性求解容差调小</button></div><p id="l02-wls-feedback" role="status" aria-live="polite"></p></div>

.. container:: ap-lang ap-lang-en

   .. note::

      **Reading guide**: §2.2–2.3 already cover the standard second-order point-value method. This section introduces an advanced fourth-order path (switching unknowns from grid-center point values to cell averages). On a first pass, you can skip ahead to §2.6 to follow assembly and multigrid end-to-end.

   Even with the cut-cell geometry in hand, the flux depends on how we use a few potential values to describe the surrounding field. To make spatial error decrease faster as the mesh is refined, improve both the potential reconstruction and the flux integration.

   The linear reconstruction in Lesson 1 explains how coefficients arise. Schwartz (2006) constructs fluxes for a second-order method. Devendran (2017) combines higher-order polynomials, weighted least squares (WLS) and geometric moments for a fourth-order discretization `[3, §2.2–2.3] <#l02-l2-ref-dev17-en>`__.

   The three panels use the same curved wall. Orange marks the EB and light orange the solid. The thick segment and diamond mark each target face. The dashed window encloses the search region and darker blue shows the available gas within it. The wall and box boundary change the number of usable cells. The WLS reconstruction uses the averages and geometric moments of valid gas cells and expands the search when too few remain.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/reconstruction.svg
      :alt: Candidate windows and available gas regions for three target faces
      :align: center
      :width: 840px

      Reconstruction neighborhoods for a full grid face, a partially open face and an EB segment. The darker blue area in each window is the available gas region. Independently drawn for this lesson, with Devendran et al. (2017), Fig. 3, as the neighborhood reference. `[3, §2.3.3] <#l02-l2-ref-dev17-en>`__

   **The data representation also changes.** At grid-center coordinate :math:`\mathbf x_i`, Lesson 1 stores the point value :math:`\phi_i=\phi(\mathbf x_i)`. The cell-average potential is instead:

   .. math::

      \langle\phi\rangle_i=\frac{1}{|V_i|}\int_{V_i}\phi(\mathbf x)\,\mathrm dA,
      \qquad \langle\phi\rangle_i\ \text{generally differs from}\ \phi(\mathbf x_i).

   In the straight-wall example of §2.1, the same field has center value :math:`1.04672\,\mathrm V` and cut-cell average :math:`1.36024\,\mathrm V`. :math:`C` is the unknown polynomial-coefficient vector, :math:`\Phi` the neighboring cell-average data vector, :math:`M` the normalized-moment matrix and :math:`W` the diagonal equation-weight matrix. :math:`MC` predicts the averages. Minimize the deviation :math:`MC-\Phi` after weighting by :math:`W`:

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
      <p>The dagger \(\dagger\) denotes a pseudoinverse. \(\langle F^d\rangle_f\) is the average gradient component over the actual open face. The row vector \(G\), formed from face moments, converts polynomial coefficients into an integrated flux. \(S\) collects the coefficients multiplying the potential data and is called the flux stencil. Superscript \(\mathsf T\) denotes transpose, making \(S^\mathsf T\Phi\) a weighted sum. On the positive-coordinate face, Lesson 1 uses \(F^{\mathrm E}_{i,f}=-S^\mathsf T\Phi\); the negative-side sign is reversed. Curved surfaces also require normal-weighted moments. See [3], Eqs. (18)–(23), §2.3.1–2.3.2.</p>
      </div></details>

   .. raw:: html

      <div class="self-check" id="l02-wls-check-en" data-check-id="wls" data-correct-answer="averages" data-feedback-correct="Correct. This stencil uses \(\Phi_j=\langle\phi\rangle_j\) and normalized geometric moments to form average-value equations. A cut-cell center value generally differs from its average; reconstruction and flux integration need matching definitions." role="group" aria-labelledby="l02-wls-question-en"><p id="l02-wls-question-en"><strong>Check:</strong> What potential data should be supplied to the fourth-order WLS stencil based on cell averages in this section?</p><div class="check-options"><button type="button" data-answer="points" data-feedback="The example has center value about 1.04672 V and cut-cell average about 1.36024 V. Interchanging them changes the meaning of the WLS data.">Treat center point values as cell averages</button><button type="button" data-answer="averages">Use cell averages and matching geometric moments</button><button type="button" data-answer="tolerance" data-feedback="A tighter tolerance reduces iteration error; it cannot fix supplying point values to equations defined for cell averages.">Keep point values and tighten the solver tolerance</button></div><p id="l02-wls-feedback-en" role="status" aria-live="polite"></p></div>

.. _l02-l2-assembly:

2.6 Flux-to-Matrix Assembly
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   回到 2.1 的直线几何，仍按第一节的 **中心点值和低阶线性重建** 装配：取本格  :math:`i`  与邻格  :math:`j,k`  的中心电势  :math:`\phi_i,\phi_j,\phi_k` 。图左侧画出这三个中心点和壁面值  :math:`\phi^B` ，右侧列出这一块 EB 面对矩阵行与右端的增量。按第一节 1.3 节的三点线性最小二乘公式，仅凭这三个格心与壁面点的几何坐标就能先算出权重再乘以 :math:`-|A_i^B|`，直接得到本面电场通量的四个精确分数系数 :math:`c_i,c_j,c_k,c_B` （注意它们的和为零，保证常数电势下通量为零）；电势本身仍保留为未知量：

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/assembly.svg
      :alt: 放大查看面通量进入矩阵
      :align: center
      :width: 900px

      2.1 直线算例上的 EB 面通量装配图。

   .. math::

      F^{\mathrm E}_{i,B}=\underbrace{\tfrac3{68}}_{c_i}\phi_i
      +\underbrace{\tfrac{63}{68}}_{c_j}\phi_j
      +\underbrace{\tfrac12}_{c_k}\phi_k
      \underbrace{-\tfrac{25}{17}}_{c_B}\phi^B.

   :math:`A_{ij}`  表示第  :math:`i`  格方程中  :math:`\phi_j`  的系数， :math:`b_i`  是该行右端的已知量。未知电势的通量系数进入这一行，已知壁面项移到右端；其他面继续向相同位置累加。这里  :math:`c_i,c_j,c_k,c_B`  是三点线性重建得到的积分通量系数，与多项式系数  :math:`c_{\mathbf q}`  区分；2.5 的四阶 WLS 使用单元平均值和更高阶矩，会得到另一套模板：

   .. math::

      \begin{aligned}
      A_{ii}&\mathrel{+}=3/68,\qquad A_{ij}\mathrel{+}=63/68,\qquad A_{ik}\mathrel{+}=1/2,\\
      b_i&\mathrel{+}=-c_B\phi^B=(25/17)\phi^B.
      \end{aligned}

   **重建改变了面通量的系数，未知项入矩阵、已知项移到右端的原则一直相同。** 若采用 2.5 的平均值方法，矩阵列对应  :math:`\langle\phi\rangle_j` ，装配时需继续保持平均值的数据定义。

   .. raw:: html

      <div class="self-check" id="l02-assembly-check" data-check-id="assembly" data-correct-answer="rhs" data-feedback-correct="正确。\(\phi^B\) 已知，移项后在右端增加 \(+(25/17)\phi^B\)；未知电势前的系数进入矩阵。" role="group" aria-labelledby="l02-assembly-question"><p id="l02-assembly-question"><strong>自测：</strong>通量中的已知壁面项 \(-\tfrac{25}{17}\phi^B\) 应怎样处理？</p><div class="check-options"><button type="button" data-answer="matrix" data-feedback="\(\phi^B\) 是已知壁面电势，应移到右端，增加 \(+(25/17)\phi^B\)。矩阵列对应待求电势。">加入矩阵 A</button><button type="button" data-answer="rhs">移到右端 b</button></div><p id="l02-assembly-feedback" role="status" aria-live="polite"></p></div>

.. container:: ap-lang ap-lang-en

   Return to the straight geometry of §2.1 and assemble with the **center point values and low-order linear reconstruction** of Lesson 1. Use cell :math:`i` and neighboring potentials :math:`\phi_i,\phi_j,\phi_k`. The left side of the figure shows these three centers and the wall value :math:`\phi^B`; the right side lists the increments this EB face contributes to a matrix row and the right-hand side. Applying the three-point linear least-squares formula from Lesson 1 (§1.3) to these center and wall coordinates and scaling by :math:`-|A_i^B|` yields the four exact rational flux coefficients :math:`c_i,c_j,c_k,c_B` below (notice they sum to zero, so a constant potential gives zero flux). The potentials themselves remain unknown:

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/assembly.svg
      :alt: How face-flux coefficients enter a matrix row
      :align: center
      :width: 900px

      EB-face flux assembly for the straight-wall example of §2.1.

   .. math::

      F^{\mathrm E}_{i,B}=\underbrace{\tfrac3{68}}_{c_i}\phi_i
      +\underbrace{\tfrac{63}{68}}_{c_j}\phi_j
      +\underbrace{\tfrac12}_{c_k}\phi_k
      \underbrace{-\tfrac{25}{17}}_{c_B}\phi^B.

   :math:`A_{ij}` is the coefficient of :math:`\phi_j` in cell :math:`i`'s equation, and :math:`b_i` its known right-hand side. Add unknown-potential coefficients to that row and move the known wall term to the right. Other faces continue accumulating at the same entries. Here :math:`c_i,c_j,c_k,c_B` are integrated-flux coefficients from the three-point linear reconstruction, distinct from polynomial coefficients :math:`c_{\mathbf q}`; the fourth-order WLS of §2.5 uses cell averages and higher moments and produces a different stencil:

   .. math::

      \begin{aligned}
      A_{ii}&\mathrel{+}=3/68,\qquad A_{ij}\mathrel{+}=63/68,\qquad A_{ik}\mathrel{+}=1/2,\\
      b_i&\mathrel{+}=-c_B\phi^B=(25/17)\phi^B.
      \end{aligned}

   **Reconstruction changes the face-flux coefficients; unknown terms still enter the matrix and known terms the right-hand side.** If the average-value method of §2.5 is used, the columns correspond to :math:`\langle\phi\rangle_j` and assembly must preserve that data definition.

   .. raw:: html

      <div class="self-check" id="l02-assembly-check-en" data-check-id="assembly" data-correct-answer="rhs" data-feedback-correct="Correct. \(\phi^B\) is known. Moving its term to the right adds \(+(25/17)\phi^B\); coefficients of unknown potentials enter the matrix." role="group" aria-labelledby="l02-assembly-question-en"><p id="l02-assembly-question-en"><strong>Check:</strong> How should the known wall term \(-\tfrac{25}{17}\phi^B\) in the flux be handled?</p><div class="check-options"><button type="button" data-answer="matrix" data-feedback="\(\phi^B\) is a known wall potential. Move its term to the right, adding \(+(25/17)\phi^B\). Matrix columns correspond to unknown potentials.">Add to matrix A</button><button type="button" data-answer="rhs">Move to right-hand side b</button></div><p id="l02-assembly-feedback-en" role="status" aria-live="polite"></p></div>

.. _l02-l2-why-multigrid:

Why Multigrid?
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   把所有格子的方程放在一起，就得到 :math:`A\boldsymbol\phi=\mathbf b`。给每格一个初始电势，然后一轮轮用各格的方程更新电势，这就开始求解了。困难在于，一格的更新只看到附近的电势。即使每一格和邻居都差得很少，也可能还有一整片区域的电势偏低。仅靠局部更新，这种大范围的偏差消得很慢。

   **为什么有的误差消得快，有的慢？** 先看一排等距网格上的一维泊松方程。正确网格解减去当前电势就是迭代误差，正值表示电势还需往上调。用权重为 :math:`2/3` 的 Jacobi 方法更新一次，每个点的新误差恰好等于它和左右邻点旧误差的平均值。下面只看中间点，三个数依次是左、中、右的误差，单位为 V。

   * **一格高、一格低。** :math:`(-1,\,1,\,-1)` 的中间点从 :math:`1` 变为 :math:`-1/3`，误差的大小一下就小了很多。这种起伏叫高频误差。
   * **一大片一起偏低。** :math:`(0.98,\,1,\,0.98)` 的中间点从 :math:`1` 变为约 :math:`0.987`。邻点也偏低，取平均几乎原地踏步。这种缓慢变化叫低频误差。

   做几轮这样的局部更新会先压低短波起伏，这一步叫 **平滑**。剩下的大范围偏差可以交给更粗的网格。同样一段起伏，在格宽为 :math:`h` 时跨 16 格，在格宽为 :math:`2h` 时只跨 8 格。只要粗层还能表示这种变化，它就能用更少的未知量估计整片区域该往哪个方向、改多少。细层平滑和粗层修正配合起来，就是 **多重网格（Multigrid，MG）**。`规则网格上的平滑与粗层修正 <https://epubs.siam.org/doi/10.1137/1.9780898719505.ch3>`__

   **粗细网格之间怎样来回？** 实际上不知道正确电势，只能把当前值代入各行方程，算出离平衡还差多少，也就是 **残差**。想象沿楼梯下去再回来。先在细层平滑，把剩余残差汇集到下一粗层（**限制**），一路到最粗层求修正。再把修正逐层传回（**延拓**）并加到当前值上，每次回到较细一层时再平滑。这样的路线叫 **V 循环（V-cycle）**。**W 循环（W-cycle）** 在每个需要递归求修正的层上调用下一粗层两次。一次循环花的工作更多，值不值得要看达到同一残差要求的总时间。`V 循环与 W 循环 <https://mathweb.ucsd.edu/~njw/Teaching/Su24_170A/Borgers_Book/Borgers_Chap27.pdf>`__

   在普通方格纸上，可以拿一组小方格拼成大方格。回到 EB，薄墙可能把这个大方格切成互不相通的两块。如果直接把两边当成一个粗格的同一个未知量，传回的就是同一个修正。程序得先认清墙两侧各有哪些格子能真正相通。

.. container:: ap-lang ap-lang-en

   Putting the cell equations together gives :math:`A\boldsymbol\phi=\mathbf b`. Start with a guess for each potential, then use each cell's equation to update its value in repeated sweeps. A cell update only sees nearby potentials. Even if every cell is close to its neighbors, the potentials over a whole region may still be too low. Local updates are slow to remove this broad bias.

   **Why do some errors disappear faster than others?** Consider the one-dimensional Poisson equation on an evenly spaced grid. Iteration error is the correct grid solution minus the current potential, so a positive error means the potential needs to rise. After one Jacobi update with weight :math:`2/3`, a point's new error is the average of its old error and those of its two neighbors. Watch the middle point in each triplet of errors, given in V from left to right.

   * **High and low on alternating points.** For :math:`(-1,\,1,\,-1)`, the middle error goes from :math:`1` to :math:`-1/3`. Its magnitude drops sharply. This rapid variation is high-frequency error.
   * **Too low across a broad region.** For :math:`(0.98,\,1,\,0.98)`, the middle error goes from :math:`1` to about :math:`0.987`. Both neighbors are also too low, so averaging changes little. This slow variation is low-frequency error.

   A few local sweeps damp the short waves first. This step is called **smoothing**. A coarser grid can handle the remaining broad error. A wave spanning 16 cells at spacing :math:`h` spans only 8 cells at spacing :math:`2h`. As long as the coarse level still resolves the variation, it can estimate how much to correct the whole region and in which direction, using fewer unknowns. Combining fine-grid smoothing with coarse-grid correction gives **multigrid (MG)**. `Smoothing and coarse-grid correction on regular grids <https://epubs.siam.org/doi/10.1137/1.9780898719505.ch3>`__

   **What travels between grids?** The correct potential is unknown. Substitute the current values into the equations and measure how far each row is from balance. That difference is the **residual**. Picture a trip down and back up a staircase. Smooth on the fine level and pass the remaining residual down to the next coarser level (**restriction**). Continue to the coarsest level and solve for a correction. On the way back, transfer each correction (**prolongation**), add it, and smooth again at that finer level. This route is called a **V-cycle**. A **W-cycle** calls the next coarser level twice at each recursive correction step. It does more work per cycle, so compare the total time to reach the same residual target. `V- and W-cycles <https://mathweb.ucsd.edu/~njw/Teaching/Su24_170A/Borgers_Book/Borgers_Chap27.pdf>`__

   On regular grid paper, several small squares can be grouped into one large square. With an EB, a thin wall can divide that large square into two disconnected pieces. If the two sides share one coarse unknown, both get the same correction on the way back up. The program first needs to know which cells are actually connected on each side of the wall.

.. _l02-l2-graph-connectivity:

2.7 Cut-Cell Connectivity
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   先把方格纸变成一张通路图。每一块参与求解的区域是一个控制体，画成一个节点 :math:`v`，各有自己的电势未知量。两块区域共用开放面时，画一条图边 :math:`e`，表示这里可以交换通量。即使两块落在同一个背景格里，被固体隔开时也各占一个节点。这样得到连通图 :math:`\mathcal G=(\mathcal V,\mathcal E)`，其中 :math:`\mathcal V` 是节点集合，:math:`\mathcal E` 是边集合。粗化时就靠这些边判断哪些小块可以拼在一起。 `[4, §2.2] <#l02-l2-ref-day98>`__

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/eb-graph.svg
      :alt: 薄固体分开的细格气相分量与相应的开放面连通图
      :align: center
      :width: 850px

      左图为带薄固体的气相片段，右图将片段转为节点。虚线通往暂存在规则数组中的完整格 B、D。讲义自绘，图结构参考 Day 等（1998）图 7。 `[4, §2.2] <#l02-l2-ref-day98>`__

   对照左图， :math:`F,G`  位于同一个背景格， :math:`I,J`  也位于同一个背景格，但分别处在薄固体两侧，因此右图保留为不同节点。图边中有  :math:`F\!-\!I`  和  :math:`G\!-\!J` ，却没有穿过固体的  :math:`F\!-\!G`  或  :math:`I\!-\!J` 。远离 EB 的完整格仍可用规则数组存储，只在复杂连接处补充这种图结构。

   .. raw:: html

      <div class="self-check" id="l02-graph-check" data-check-id="graph" data-correct-answer="separate" data-feedback-correct="正确。每块独立控制体各有一个节点和电势未知量。图边表示开放面的通量连接，不能穿过隔开两块区域的固体。" role="group" aria-labelledby="l02-graph-question"><p id="l02-graph-question"><strong>自测：</strong>同一个背景格被薄固体切成两块互不连通的求解区域，图结构应怎样记录？</p><div class="check-options"><button type="button" data-answer="merge" data-feedback="两块区域互不连通，合并会让本来独立的电势被当作同一个未知量。背景格相同不足以成为合并依据。">合并为一个节点和一个电势</button><button type="button" data-answer="edge" data-feedback="保留两个节点是对的，但连边还需要开放面的实际连接。两块被固体隔开时，不能直接连边。">保留两个节点，并在它们之间连边</button><button type="button" data-answer="separate">保留两个节点，不跨固体连边</button></div><p id="l02-graph-feedback" role="status" aria-live="polite"></p></div>

.. container:: ap-lang ap-lang-en

   Turn the grid into a map of connections. Each piece of the solution region is a control volume. Draw it as a node :math:`v` with its own potential unknown. Draw an edge :math:`e` where two pieces share an open face and can exchange flux. Pieces separated by solid get separate nodes even if they lie in the same background cell. The resulting connectivity graph :math:`\mathcal G=(\mathcal V,\mathcal E)` has node set :math:`\mathcal V` and edge set :math:`\mathcal E`. Its edges tell us which fine pieces can be grouped during coarsening. `[4, §2.2] <#l02-l2-ref-day98-en>`__

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/eb-graph.svg
      :alt: Fine gas components on either side of a thin solid and the corresponding open-face graph
      :align: center
      :width: 850px

      Gas fragments around a thin solid appear on the left and their connectivity graph on the right. Dashed links lead to regular cells B and D, still held in the regular array. Independently drawn for this lesson, with Day et al. (1998), Fig. 7, as the graph reference. `[4, §2.2] <#l02-l2-ref-day98-en>`__

   In the left panel, :math:`F,G` share a background cell, as do :math:`I,J`, but lie on opposite sides of the thin solid. They remain separate nodes. Edges :math:`F\!-\!I` and :math:`G\!-\!J` exist, whereas :math:`F\!-\!G` and :math:`I\!-\!J` would cross solid and do not. Regular cells away from EB may still use regular arrays, supplemented by a graph only for complex connections.

   .. raw:: html

      <div class="self-check" id="l02-graph-check-en" data-check-id="graph" data-correct-answer="separate" data-feedback-correct="Correct. Each independent control volume has its own node and potential unknown. Graph edges represent open-face flux connections and cannot cross the separating solid." role="group" aria-labelledby="l02-graph-question-en"><p id="l02-graph-question-en"><strong>Check:</strong> A thin solid divides one background cell into two disconnected solution regions. How should the graph represent them?</p><div class="check-options"><button type="button" data-answer="merge" data-feedback="The regions are disconnected. Merging them would identify independent potentials as one unknown; sharing a background cell is insufficient.">One node and one potential</button><button type="button" data-answer="edge" data-feedback="Two nodes are appropriate, but an edge requires an actual open-face connection. The separating solid prevents a direct edge.">Two nodes with a direct edge between them</button><button type="button" data-answer="separate">Two nodes without an edge through the solid</button></div><p id="l02-graph-feedback-en" role="status" aria-live="polite"></p></div>

.. _l02-l2-coarsening:

.. _l02-l2-graph-coarsen:

2.8 Graph Coarsening
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   二维中，格宽加倍后，一个粗背景格覆盖 :math:`2\times2` 个细背景格。先圈出这四格，再沿上一节画出的开放面连接，把圈内彼此能走到的细格部分归为一组。每组成为一个粗节点，给这一组估计一个共同的修正。遇到薄墙时，一个粗背景格便可能有多个粗节点。下面用上一节相同的几何走完这一步。 `[4, §3.2] <#l02-l2-ref-day98>`__

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/coarsening.svg
      :alt: 按开放面连通把细格 A 至 J 合并为三个粗控制体
      :align: center
      :width: 850px

      上排补齐参与粗化的细格，下排按各粗格内的连通性分组。绿色的两段细开口汇成同一段粗开口。讲义自绘，粗化方法参考 Day 等（1998）图 10。 `[4, §3.2] <#l02-l2-ref-day98>`__

   #. **补齐参与合并的细格。** 完整格  :math:`B,D`  原本存在规则数组中；它们也属于本次粗格，所以暂时加入细层图，得到 (b)。
   #. **按粗格内部的连通分组。**  :math:`A,B,C,D`  合成节点 1； :math:`E,F,H,I`  合成节点 2； :math:`G,J`  合成节点 3。节点 2、3 虽落在同一个粗背景格内，仍被固体隔开，必须分别保留。
   #. **汇总外侧连接与几何量。** 细层的  :math:`C\!-\!E` 、 :math:`D\!-\!F`  合成粗层边  :math:`1\!-\!2` 。合并组内部的面不再是粗控制体边界；每个粗节点的实际体积、每条粗边的实际开放面积分别由所属细层部分相加得到。

   沿用前文的保留比例 :math:`\kappa` 与开放比例 :math:`\alpha`，在图结构中分别用节点 :math:`v` 和边 :math:`e` 作下标，记为 :math:`\kappa_v`、:math:`\alpha_e`。每个节点的比例对应它自身那块控制体；同一背景格内的多个节点分别记录。文献 [4] 的 :math:`\Lambda(v)`、:math:`\mathcal A(e)` 分别对应这里的 :math:`\kappa_v`、:math:`\alpha_e`。上标 :math:`f,c` 表示细层、粗层。二维粗化后，完整格面积变成 4 倍、完整边长变成 2 倍，因此：

   .. math::

      \kappa_{v^c}=\frac14\sum_{v^f\mapsto v^c}\kappa_{v^f},
      \qquad
      \alpha_{e^c}=\frac12\sum_{e^f\mapsto e^c}\alpha_{e^f}.

   求和只包含归并到这个粗节点或粗边的细层部分。连通关系决定“哪些可以合并”，体积与开放面积决定合并后的几何量；再用这些粗层数据构造该层的离散方程。静态几何的各层及粗细对应表可以预先生成，后续多次迭代共用。

   现在程序有了两样东西：每个粗节点该解的方程，以及修正应传回哪些细节点的对应表。下一小节用这两样东西做一次 V 循环。

   .. raw:: html

      <div class="self-check" id="l02-coarsen-check" data-check-id="coarsen" data-correct-answer="area" data-feedback-correct="正确。两块实际面积之和为 \(0.8h^2\)，完整粗格面积为 \((2h)^2=4h^2\)，因此 \(\kappa_{v^c}=(0.2+0.6)/4=0.2\)。求和只计入归并到该节点的部分。" role="group" aria-labelledby="l02-coarsen-question"><p id="l02-coarsen-question"><strong>自测：</strong>二维从 \(h\) 粗化到 \(2h\)，某粗节点只归并两块相连的细控制体，其保留比例为 0.2 和 0.6。这个粗节点的 \(\kappa_{v^c}\) 是多少？</p><div class="check-options"><button type="button" data-answer="mean" data-feedback="0.4 是两个细比例的平均值。粗比例需要除以完整粗格的面积基准 \(4h^2\)，而非按参与合并的块数取平均。">0.4</button><button type="button" data-answer="sum" data-feedback="0.8 是细比例之和；它对应面积 \(0.8h^2\)。粗节点的比例要再除以完整粗格面积 \(4h^2\)。">0.8</button><button type="button" data-answer="area">0.2</button></div><p id="l02-coarsen-feedback" role="status" aria-live="polite"></p></div>

.. container:: ap-lang ap-lang-en

   In two dimensions, doubling the spacing makes one coarse background cell cover :math:`2\times2` fine background cells. Draw a box around the four cells, then follow the open-face connections from the previous section. Group the fine pieces that can reach one another inside the box. Each group becomes a coarse node and gets one shared correction estimate. A thin wall can therefore leave several coarse nodes in one coarse background cell. The schematic below uses the same geometry as the previous section. `[4, §3.2] <#l02-l2-ref-day98-en>`__

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/lesson-02/coarsening.svg
      :alt: Fine cells A through J grouped into three coarse control volumes by open-face connectivity
      :align: center
      :width: 850px

      The top row includes the regular cells needed for coarsening. The bottom row groups fine regions by connectivity within each coarse cell. The two fine apertures in green form a single coarse opening. Independently drawn for this lesson, with Day et al. (1998), Fig. 10, as the coarsening reference. `[4, §3.2] <#l02-l2-ref-day98-en>`__

   #. **Add the fine cells that participate in merging.** Regular cells :math:`B,D` were stored in arrays but belong to this coarse cell. Temporarily add them to the fine graph, giving panel (b).
   #. **Group by connectivity within each coarse cell.** :math:`A,B,C,D` become node 1; :math:`E,F,H,I` become node 2; :math:`G,J` become node 3. Nodes 2 and 3 lie in the same coarse background cell but remain separated by solid.
   #. **Combine external connections and geometry.** Fine edges :math:`C\!-\!E` and :math:`D\!-\!F` become coarse edge :math:`1\!-\!2`. Faces internal to a merged group cease to be control-volume boundaries. Sum actual fine volumes and open areas to obtain each coarse node's volume and coarse edge's area.

   Keep the retained fraction :math:`\kappa` and open fraction :math:`\alpha` used above, now indexed by graph node :math:`v` and edge :math:`e` as :math:`\kappa_v` and :math:`\alpha_e`. Each node has the fraction of its own control volume; multiple nodes in one background cell are recorded separately. The paper notation :math:`\Lambda(v)` and :math:`\mathcal A(e)` corresponds to :math:`\kappa_v` and :math:`\alpha_e` here. Superscripts :math:`f,c` indicate fine and coarse levels. In two dimensions, a full coarse cell has four times the area and a full coarse edge twice the length:

   .. math::

      \kappa_{v^c}=\frac14\sum_{v^f\mapsto v^c}\kappa_{v^f},
      \qquad
      \alpha_{e^c}=\frac12\sum_{e^f\mapsto e^c}\alpha_{e^f}.

   Each sum includes only pieces mapped to that coarse node or edge. Connectivity determines which pieces can merge; volume and open area determine the merged geometry. Construct the discrete equations from these coarse data. For static geometry, levels and fine-to-coarse maps can be prepared once and reused.

   The program now has two things: the equations for the coarse nodes and a map showing where to send their corrections. The next section uses both to run a V-cycle.

   .. raw:: html

      <div class="self-check" id="l02-coarsen-check-en" data-check-id="coarsen" data-correct-answer="area" data-feedback-correct="Correct. Their actual areas sum to \(0.8h^2\); the full coarse-cell area is \((2h)^2=4h^2\). Thus \(\kappa_{v^c}=(0.2+0.6)/4=0.2\). Include only pieces mapped to this node." role="group" aria-labelledby="l02-coarsen-question-en"><p id="l02-coarsen-question-en"><strong>Check:</strong> In two dimensions, coarsen from \(h\) to \(2h\). One coarse node merges only two connected fine control volumes, with retained fractions 0.2 and 0.6. What is its \(\kappa_{v^c}\)?</p><div class="check-options"><button type="button" data-answer="mean" data-feedback="0.4 averages the two fine fractions. The coarse fraction uses the full coarse-cell reference area \(4h^2\), rather than the number of merged pieces.">0.4</button><button type="button" data-answer="sum" data-feedback="0.8 is the sum of fine fractions, corresponding to area \(0.8h^2\). Divide by full coarse-cell area \(4h^2\) to obtain the coarse fraction.">0.8</button><button type="button" data-answer="area">0.2</button></div><p id="l02-coarsen-feedback-en" role="status" aria-live="polite"></p></div>

.. _l02-l2-multigrid:

2.9 Multigrid Corrections
------------------------------------------------------------

.. _l02-l2-mg-correction:

Coarse-Grid Correction
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   粗网格上的方程右端填什么？从细层想起。假设已经有一组近似电势，把它们代回原方程，就知道每一行还欠多少。要找的修正应刚好补上这个差额。这个差额就是残差，也就是修正方程的右端。

   用层号 :math:`m` 表示网格层：:math:`m` 越大越细，:math:`m=0` 是最粗层。沿用本节电势记号，:math:`\phi^m` 表示该层的当前离散电势；:math:`L^m` 是该层离散算子，:math:`b^m` 是按相同通量符号和体积归一化装配的右端，包含源项与已知边界项。于是 :math:`L^m\phi^m=b^m` 与前文 :math:`A\boldsymbol\phi=\mathbf b` 使用同一组量的含义。残差 :math:`R^m` 是当前方程尚未平衡的量：

   .. math::

      R^m=b^m-L^m\phi^m,
      \qquad L^m e^m=R^m.

   这里  :math:`e^m`  是要加到当前电势上的修正，单位为  :math:`\mathrm V` 。因为  :math:`L^m`  是线性算子，将修正方程与当前电势的算子值相加，便有  :math:`L^m(\phi^m+e^m)=b^m` 。实际只近似求得修正，再重复迭代。若原壁面电势已固定，修正量在该壁面上取  :math:`e^B=0` ，使加回修正后仍满足给定电势。

   残差表示离散方程尚未平衡的量，迭代误差表示当前解与该离散方程精确解之间的差；精确修正时两者通过 :math:`R^m=L^m e^m` 联系。残差范数与电势误差范数之间的关系还依赖离散算子和方程的归一化。

.. container:: ap-lang ap-lang-en

   What goes on the right-hand side of the coarse-grid equations? Start on the fine level. Substitute the approximate potentials into the original equations to see how far each row is from balance. The correction should make up exactly that difference. This difference is the residual, which becomes the right-hand side of the correction equation.

   Let :math:`m` index the grid levels: larger :math:`m` means finer grids, with :math:`m=0` coarsest. Keeping the potential notation of this lesson, :math:`\phi^m` is the current discrete potential on that level. :math:`L^m` is its discrete operator, and :math:`b^m` is the assembled right-hand side, including source and known boundary terms, with matching flux signs and volume normalization. Thus :math:`L^m\phi^m=b^m` uses the same meanings as :math:`A\boldsymbol\phi=\mathbf b` above. Residual :math:`R^m` is the remaining equation imbalance:

   .. math::

      R^m=b^m-L^m\phi^m,
      \qquad L^m e^m=R^m.

   :math:`e^m` is the correction to add to the current potential, in :math:`\mathrm V`. Linearity gives :math:`L^m(\phi^m+e^m)=b^m` when the correction equation is solved exactly. In practice the correction is approximate and the cycle is repeated. At a wall with fixed original potential, impose :math:`e^B=0` so that adding the correction preserves the boundary value.

   The residual measures equation imbalance, whereas iteration error is the difference between the current potential and the exact solution of those discrete equations. For the exact correction they satisfy :math:`R^m=L^m e^m`. Relating residual norms to potential-error norms also depends on the discrete operator and equation normalization.

.. _l02-l2-error-types:

Iteration and Discretization Errors
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   固定最细网格、EB 几何、通量离散、边界条件与电势参考，最细格宽记为 :math:`h`。为了区分求解误差与空间近似误差，比较以下三个量：

   * :math:`\phi_h`：最细网格上的当前迭代电势，即前面的 :math:`\phi^{m_{\mathrm{hi}}}`；:math:`m_{\mathrm{hi}}` 为最细层号。
   * :math:`\phi_h^\star`：这套最细网格离散方程的精确解，即理想情况下把该系统充分求解后得到的目标。
   * :math:`\phi_{\mathrm{cont},h}`：连续问题的精确电势按同一数据定义表示到最细网格上的量。点值方法取对应点值，单元平均方法取对应保留区域的平均值。

   .. math::

      \phi_{\mathrm{cont},h}-\phi_h
      =\underbrace{\phi_{\mathrm{cont},h}-\phi_h^\star}_{\text{空间离散误差}}
      +\underbrace{\phi_h^\star-\phi_h}_{\text{迭代误差}}.

   * **迭代误差** :math:`\phi_h^\star-\phi_h` 是当前迭代尚未消除的代数误差。平滑、粗层修正和反复 V-cycle 直接针对这部分误差，使当前解靠近同一个离散系统的精确解。
   * **空间离散误差** :math:`\phi_{\mathrm{cont},h}-\phi_h^\star` 来自最细网格、EB 几何近似以及重建与通量积分等空间近似。减小这部分误差，需要改进最细网格、几何分辨率或离散构造，并检查空间收敛。

   监测残差可以判断当前离散方程解到了什么程度。要评估空间精度，可以把最细网格从 :math:`h` 加密到 :math:`h/2`，比较相同的物理量，也可以和解析解或制造解比较。MG 内部建立的 :math:`2h` 层只用来帮助求解 :math:`h` 层的方程。当迭代误差已经远小于空间离散误差时，继续做 V 循环对总体精度的影响通常很小。

.. container:: ap-lang ap-lang-en

   Fix the finest mesh, EB geometry, flux discretization, boundary data and potential reference, and denote the finest spacing by :math:`h`. To distinguish solver error from spatial approximation error, compare three quantities:

   * :math:`\phi_h`: the current iterate on the finest mesh, corresponding to :math:`\phi^{m_{\mathrm{hi}}}` above; :math:`m_{\mathrm{hi}}` is the finest-level index.
   * :math:`\phi_h^\star`: the exact solution of these finest-mesh discrete equations, which the algebraic solve ideally approaches.
   * :math:`\phi_{\mathrm{cont},h}`: the exact continuous potential represented on the finest mesh using the same data definition. A point-value method uses the corresponding point samples; a cell-average method uses averages over the corresponding retained regions.

   .. math::

      \phi_{\mathrm{cont},h}-\phi_h
      =\underbrace{\phi_{\mathrm{cont},h}-\phi_h^\star}_{\text{spatial discretization error}}
      +\underbrace{\phi_h^\star-\phi_h}_{\text{iteration error}}.

   * **Iteration error**, :math:`\phi_h^\star-\phi_h`, is the algebraic error that remains in the current iterate. Smoothing, coarse corrections and repeated V-cycles target this error, moving the iterate toward the exact solution of the same discrete system.
   * **Spatial discretization error**, :math:`\phi_{\mathrm{cont},h}-\phi_h^\star`, arises from the finest mesh, EB geometry approximation, reconstruction and flux integration. Reducing it requires improvements to the finest mesh, geometric resolution or discretization, together with a spatial convergence assessment.

   Monitor the residual to see how well the current discrete equations are satisfied. To assess spatial accuracy, refine the finest mesh from :math:`h` to :math:`h/2` and compare the same physical quantities, or compare with an analytic or manufactured solution. The :math:`2h` level inside MG only helps solve the equations on the :math:`h` level. Once iteration error is much smaller than spatial discretization error, more V-cycles usually have little effect on overall accuracy.

.. _l02-l2-mg-vcycle:

V-Cycle: Restriction and Prolongation
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   有了修正方程和 2.8 的粗细对应表，就可以照图走一趟 V 循环。沿左边下楼时，**Coarsen（限制）** 把各组细格的残差汇集到对应粗节点。沿右边上楼时，**Refine（延拓）** 把粗节点求得的修正传回那组细格。图中的 **Smooth** 表示每层做几轮局部更新。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/v-cycle.svg
      :alt: 放大查看三级多重网格 V-cycle 流程
      :align: center
      :width: 760px

      依据文献 [4] §3.1、算法 1 的三级 V-cycle。图中的 :math:`\varphi^m` 对应本文统一使用的 :math:`\phi^m`，图中的 :math:`\rho^m` 表示离散右端、在本文记作 :math:`b^m`；物理电荷密度仍记作 :math:`\rho_i`。最细层更新电势，粗层求修正 :math:`e^1,e^0`；左侧下传残差，右侧加回修正。

   .. math::

      L^{m-1}e^{m-1}\approx\operatorname{Coarsen}(R^m),
      \qquad
      \phi^m\leftarrow\phi^m+\operatorname{Refine}(e^{m-1}).

   Day 等采用体积加权的限制与分片常量的延拓：后者把一个粗节点的修正复制给它所对应的细节点。例如节点 2 的修正只传给  :math:`E,F,H,I` ，不会传给固体另一侧的  :math:`G,J` 。粗细对应表因此也决定误差修正该传到哪里。按前文积分方程存储的残差是通量总量的不平衡，可对所属细控制体相加；按单位体积存储时则需结合体积权重。论文的归一化定义见 §3.3。

   回到最细层后重新检查残差 :math:`R^{m_{\mathrm{hi}}}`；未达到收敛要求就再走一轮 V-cycle。残差的比较应采用一致的归一化与范数。这是在监测当前离散方程的求解进度；对连续问题的空间精度还需通过最细网格收敛检查或已知解来评估。

   .. raw:: html

      <div class="self-check" id="l02-multigrid-check" data-check-id="multigrid" data-correct-answer="iteration" data-feedback-correct="正确。MG 主要减小迭代误差 \(\phi_h^\star-\phi_h\)，使当前解靠近同一个细网格离散系统的精确解。改善这部分误差的收敛，是加速求解的机制。" role="group" aria-labelledby="l02-multigrid-question"><p id="l02-multigrid-question"><strong>自测：</strong>保持最细网格、EB 几何和通量离散不变时，MG 循环直接针对的主要误差是什么？</p><div class="check-options"><button type="button" data-answer="iteration">迭代误差</button><button type="button" data-answer="spatial" data-feedback="空间离散误差取决于最细网格、几何近似和离散构造。保持这些条件不变时，MG 仍以同一离散系统的解为目标。">空间离散误差</button><button type="button" data-answer="both" data-feedback="V-cycle 近似计算并加回迭代误差修正。即使离散方程被精确求解，其解与连续问题的精确解仍可能存在空间离散误差。">两类误差都会随 V-cycle 一起归零</button></div><p id="l02-multigrid-feedback" role="status" aria-live="polite"></p></div>

.. container:: ap-lang ap-lang-en

   With the correction equation and the fine-to-coarse map from §2.8, follow one V-cycle in the figure. On the way down the left side, **Coarsen (restriction)** gathers each group of fine residuals at its coarse node. On the way up the right side, **Refine (prolongation)** sends that node's correction back to its group of fine cells. **Smooth** marks a few local sweeps on that level.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/v-cycle.svg
      :alt: Three-level multigrid V-cycle
      :align: center
      :width: 760px

      Three-level V-cycle based on [4], §3.1, Algorithm 1. The figure label :math:`\varphi^m` corresponds to :math:`\phi^m` used throughout this lesson; its :math:`\rho^m` labels the algebraic right-hand side, written here as :math:`b^m`. Physical charge density remains :math:`\rho_i`. The finest level updates potential, while coarse levels solve corrections :math:`e^1,e^0`. Residuals travel down the left path and corrections return on the right.

   .. math::

      L^{m-1}e^{m-1}\approx\operatorname{Coarsen}(R^m),
      \qquad
      \phi^m\leftarrow\phi^m+\operatorname{Refine}(e^{m-1}).

   Day et al. use volume-weighted restriction and piecewise-constant prolongation. Prolongation copies each coarse-node correction to its mapped fine nodes: node 2 corrects :math:`E,F,H,I`, but not :math:`G,J` across the solid. Fine-to-coarse maps therefore determine where corrections propagate. A residual stored as an integrated flux imbalance can be summed over fine control volumes. A residual stored per unit volume requires volume weights. See the paper's normalization in §3.3.

   On returning to the finest level, check :math:`R^{m_{\mathrm{hi}}}` and repeat the V-cycle until the convergence criterion is met. Compare residuals using consistent normalization and norms. This monitors progress in solving the current discrete equations; spatial accuracy relative to the continuous problem is assessed using finest-mesh convergence or a known solution.

   .. raw:: html

      <div class="self-check" id="l02-multigrid-check-en" data-check-id="multigrid" data-correct-answer="iteration" data-feedback-correct="Correct. MG primarily reduces iteration error \(\phi_h^\star-\phi_h\), moving the iterate toward the exact solution of the same fine-grid discrete system. Improving this convergence is the mechanism behind faster solution." role="group" aria-labelledby="l02-multigrid-question-en"><p id="l02-multigrid-question-en"><strong>Check:</strong> With the finest mesh, EB geometry and flux discretization fixed, which error does MG primarily target?</p><div class="check-options"><button type="button" data-answer="iteration">Iteration error</button><button type="button" data-answer="spatial" data-feedback="Spatial error depends on the finest mesh, geometric approximation and discretization. With those fixed, MG still targets the same discrete solution.">Spatial discretization error</button><button type="button" data-answer="both" data-feedback="A V-cycle approximates and adds an iteration-error correction. Even an exact algebraic solution can differ from the exact continuous solution through spatial discretization error.">Both errors vanish through V-cycles</button></div><p id="l02-multigrid-feedback-en" role="status" aria-live="polite"></p></div>

Material Interfaces
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   界面两侧都需求解时，再展开下面的补充。

   .. raw:: html

      <details class="supplement" id="l02-l2-materials"><summary>壁面另一侧也是要求解的材料怎么办？——界面两侧耦合</summary><div class="supplement-body">
      <p>用 \(\pm\) 标记界面两侧材料，电势统一记为 \(\phi^\pm\)，各材料内部的常数系数记为 \(\beta^\pm\)。沿用前文 \(\mathbf F^\pm=\nabla\phi^\pm\) 表示电势梯度；另定义带材料系数的通量 \(\mathbf F_\beta^\pm=\beta^\pm\mathbf F^\pm\)，其界面值为 \(\mathbf F_\beta^{B,\pm}=\beta^\pm\nabla\phi^\pm|_B\)。静电问题中 \(\beta^\pm=\varepsilon^\pm\)，于是 \(\mathbf F_\beta^\pm\) 的单位为 \(\mathrm{C/m^2}\)，电位移 \(\mathbf D^\pm=-\mathbf F_\beta^\pm\) <a href="#l02-l2-ref-crockett11">[5, §1]</a>。</p>
      <figure><a href="../../../_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/materials.svg"><img alt="EB 方法配图，出处及读图说明见图注" src="../../../_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/materials.svg" style="width:560px"/></a><figcaption>两材料界面。图中的 \(\varphi^\pm\) 对应本文的 \(\phi^\pm\)。单位法向 \(\hat{\mathbf n}^B\) 从负侧指向正侧，两侧电势都参与求解，界面值由耦合条件确定。</figcaption></figure>
      <p>界面计算统一取 \(\hat{\mathbf n}^B\) 从负侧指向正侧；两侧各自的外法向分别为 \(\mathbf n^-=\hat{\mathbf n}^B\)、\(\mathbf n^+=-\hat{\mathbf n}^B\)。用 \([a]=a^+-a^-\) 表示跳跃，界面条件写为：</p>
      <div class="equation">\[
      [\phi^B]=g_D,\qquad [\mathbf F_\beta^B\cdot\hat{\mathbf n}^B]=g_N.
      \]</div>
      <p>这里 \(g_D,g_N\) 是<strong>两侧电势与带材料系数的法向通量的已知跳跃量</strong>；\(g_D\) 与第一节的单侧壁面电势 \(\phi_D\) 含义不同。普通理想介质界面且无自由面电荷时，二者均为零。在两侧分别重建梯度，再联立跳跃条件，就能得到两侧通量与矩阵耦合。</p>
      </div></details>

   .. raw:: html

      <div class="self-check" id="l02-materials-check" data-check-id="materials" data-correct-answer="weighted" data-feedback-correct="正确。此处 \(g_D=g_N=0\)，所以电势与带介电系数的法向梯度 \(\varepsilon\partial_n\phi\) 连续。介电常数不同时，未加权的 \(\partial_n\phi\) 可以跳跃。" role="group" aria-labelledby="l02-materials-question"><p id="l02-materials-question"><strong>自测（需先阅读展开内容）：</strong>普通理想介质界面没有自由面电荷，采用同一法向 \(\hat{\mathbf n}^B\) 比较两侧。哪些量连续？</p><p class="check-prerequisite"><a href="#l02-l2-materials" data-open-supplement="l02-l2-materials">查看“界面两侧耦合”展开内容</a></p><div class="check-options"><button type="button" data-answer="weighted">电势，以及 ε 加权的法向梯度</button><button type="button" data-answer="gradient" data-feedback="材料系数不能省略。界面约束的是 \(\varepsilon\partial_n\phi\)；两侧 \(\varepsilon\) 不同时，法向梯度本身可以不同。">电势，以及未加权的法向梯度</button><button type="button" data-answer="potential" data-feedback="还需要法向通量的跳跃条件。本题无自由面电荷，故带材料系数的法向梯度跳跃 \(g_N=0\)。">只有电势连续，通量不受约束</button></div><p id="l02-materials-feedback" role="status" aria-live="polite"></p></div>

.. container:: ap-lang ap-lang-en

   Expand the following supplement when both sides of an interface must be solved.

   .. raw:: html

      <details class="supplement" id="l02-l2-materials-en"><summary>What if the material on the other side must also be solved?</summary><div class="supplement-body">
      <p>Superscripts \(\pm\) identify the two materials. Keep \(\phi^\pm\) for their potentials and \(\beta^\pm\) for their constant material coefficients. As above, \(\mathbf F^\pm=\nabla\phi^\pm\) denotes the potential gradient. Define the distinct coefficient-weighted flux \(\mathbf F_\beta^\pm=\beta^\pm\mathbf F^\pm\), with interface value \(\mathbf F_\beta^{B,\pm}=\beta^\pm\nabla\phi^\pm|_B\). In electrostatics, \(\beta^\pm=\varepsilon^\pm\), so \(\mathbf F_\beta^\pm\) has units \(\mathrm{C/m^2}\), and electric displacement is \(\mathbf D^\pm=-\mathbf F_\beta^\pm\) <a href="#l02-l2-ref-crockett11-en">[5, §1]</a>.</p>
      <figure><a href="../../../_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/materials.svg"><img alt="Two-material interface; definitions and source are in the caption" src="../../../_static/L_Boundary/L02_embedded_boundary/figures/en/lesson-02/materials.svg" style="width:560px"/></a><figcaption>Two-material interface. The figure labels \(\varphi^\pm\) correspond to \(\phi^\pm\) in the text. The unit normal \(\hat{\mathbf n}^B\) points from the minus side to the plus side. Both potentials are unknown; coupling conditions determine the interface values.</figcaption></figure>
      <p>Use the common interface normal \(\hat{\mathbf n}^B\) from minus to plus. The two outward normals are \(\mathbf n^-=\hat{\mathbf n}^B\) and \(\mathbf n^+=-\hat{\mathbf n}^B\). With the jump convention \([a]=a^+-a^-\), the interface conditions are:</p>
      <div class="equation">\[
      [\phi^B]=g_D,\qquad [\mathbf F_\beta^B\cdot\hat{\mathbf n}^B]=g_N.
      \]</div>
      <p>The prescribed \(g_D,g_N\) are <strong>jumps in the solution and coefficient-weighted normal gradient flux</strong>. \(g_D\) differs from the one-sided wall potential \(\phi_D\) in Lesson 1. Both jumps vanish at an ordinary ideal dielectric interface without free surface charge. Reconstruct gradients on both sides and enforce the jump conditions to obtain interface fluxes and matrix coupling.</p>
      </div></details>

   .. raw:: html

      <div class="self-check" id="l02-materials-check-en" data-check-id="materials" data-correct-answer="weighted" data-feedback-correct="Correct. Here \(g_D=g_N=0\), so potential and the permittivity-weighted normal gradient \(\varepsilon\partial_n\phi\) are continuous. The unweighted \(\partial_n\phi\) can jump when permittivities differ." role="group" aria-labelledby="l02-materials-question-en"><p id="l02-materials-question-en"><strong>Check (read the supplement first):</strong> At an ordinary ideal dielectric interface without free surface charge, compare both sides using the same normal \(\hat{\mathbf n}^B\). Which quantities are continuous?</p><p class="check-prerequisite"><a href="#l02-l2-materials-en" data-open-supplement="l02-l2-materials-en">Open the interface-coupling supplement</a></p><div class="check-options"><button type="button" data-answer="weighted">Potential and the ε-weighted normal gradient</button><button type="button" data-answer="gradient" data-feedback="The material coefficient is required. The condition constrains \(\varepsilon\partial_n\phi\); different permittivities can produce different normal gradients.">Potential and the unweighted normal gradient</button><button type="button" data-answer="potential" data-feedback="A normal-flux jump condition is also required. Without free surface charge, the coefficient-weighted normal-gradient jump is \(g_N=0\).">Only potential; flux is unconstrained</button></div><p id="l02-materials-feedback-en" role="status" aria-live="polite"></p></div>

.. _l02-l2-references:

References
------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   .. raw:: html

      <ol>
      <li id="l02-l2-ref-schwartz06"><strong>开放面插值、三维法向梯度与低阶回退</strong><p>Schwartz, P.; Barad, M.; Colella, P.; Ligocki, T. (2006). <a href="https://doi.org/10.1016/j.jcp.2005.06.010" rel="noopener noreferrer" target="_blank">A Cartesian Grid Embedded Boundary Method for the Heat Equation and Poisson’s Equation in Three Dimensions</a>. <em>Journal of Computational Physics</em>, 211(2), 531–550.</p><p class="ref-scope">§2 式 (6)–(7) 对应 2.2；§2.1 式 (8)、(10) 对应 2.3。图中的二维数据是本页自定的手算案例。</p></li>
      <li id="l02-l2-ref-schwartz15"><strong>高精度几何矩生成</strong><p>Schwartz, P. et al. (2015). <a href="https://doi.org/10.2140/camcos.2015.10.83" rel="noopener noreferrer" target="_blank">High-accuracy embedded boundary grid generation using the divergence theorem</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 10(1), 83–96.</p><p class="ref-scope">§3 对应 2.4 的几何积分构造，§3.1–3.2 讨论未充分解析的几何与法向信息。</p></li>
      <li id="l02-l2-ref-dev17"><strong>单元平均值、WLS 与四阶通量离散</strong><p>Devendran, D.; Graves, D. T.; Johansen, H.; Ligocki, T. (2017). <a href="https://doi.org/10.2140/camcos.2017.12.51" rel="noopener noreferrer" target="_blank">A fourth-order Cartesian grid embedded boundary method for Poisson’s equation</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 12(1), 51–79.</p><p class="ref-scope">式 (4) 定义单元平均值，式 (18)–(23) 对应 \(M,C,\Phi,W,G,S\) 与通量模板；本页保留原文 \(\mathbf F=\nabla\phi\)，接回第一节时再转换为积分电场通量。</p></li>
      <li id="l02-l2-ref-day98"><strong>图结构、粗层几何与多重网格</strong><p>Day, M. S.; Colella, P.; Lijewski, M. J.; Rendleman, C. A.; Marcus, D. L. (1998). <a href="https://escholarship.org/uc/item/7xq402q1" rel="noopener noreferrer" target="_blank">Embedded Boundary Algorithms for Solving the Poisson Equation on Complex Domains</a>. LBNL-41811. <a href="https://ccse.lbl.gov/Publications/day/dclrm98/dclrm_abs.html" rel="noopener noreferrer" target="_blank">LBNL 作者稿入口</a>。</p><p class="ref-scope">图 7 对应切格图结构；图 10 及 §3.2 算法 2–4 对应连通合并；§3.1 算法 1 与 §3.3 对应 V-cycle、平滑和层间传递。本页 2.7、2.8 节的两幅配图依据论文图 7、图 10 重新绘制，并保留了原有字母与面板标签以便对照。</p></li>
      <li id="l02-l2-ref-crockett11"><strong>不连续系数与材料界面耦合</strong><p>Crockett, R. K.; Colella, P.; Graves, D. T. (2011). <a href="https://doi.org/10.1016/j.jcp.2010.12.017" rel="noopener noreferrer" target="_blank">A Cartesian grid embedded boundary method for solving the Poisson and heat equations with discontinuous coefficients in three dimensions</a>. <em>Journal of Computational Physics</em>, 230(7), 2451–2469.</p><p class="ref-scope">对应多材料选读框：界面两侧的解与通量由跳跃条件耦合。</p></li>
      </ol>

.. container:: ap-lang ap-lang-en

   .. raw:: html

      <ol>
      <li id="l02-l2-ref-schwartz06-en"><strong>Open-face interpolation, three-dimensional normal gradients and fallback</strong><p>Schwartz, P.; Barad, M.; Colella, P.; Ligocki, T. (2006). <a href="https://doi.org/10.1016/j.jcp.2005.06.010" rel="noopener noreferrer" target="_blank">A Cartesian Grid Embedded Boundary Method for the Heat Equation and Poisson’s Equation in Three Dimensions</a>. <em>Journal of Computational Physics</em>, 211(2), 531–550.</p><p class="ref-scope">Section 2, Eqs. (6)–(7), supports §2.2; §2.1, Eqs. (8) and (10), supports §2.3. The two-dimensional numerical data are authored hand-calculation examples.</p></li>
      <li id="l02-l2-ref-schwartz15-en"><strong>Accurate geometric moments</strong><p>Schwartz, P. et al. (2015). <a href="https://doi.org/10.2140/camcos.2015.10.83" rel="noopener noreferrer" target="_blank">High-accuracy embedded boundary grid generation using the divergence theorem</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 10(1), 83–96.</p><p class="ref-scope">Section 3 supports the geometric integrals in §2.4; §3.1–3.2 discuss under-resolved geometry and normal information.</p></li>
      <li id="l02-l2-ref-dev17-en"><strong>Cell averages, WLS and fourth-order flux discretization</strong><p>Devendran, D.; Graves, D. T.; Johansen, H.; Ligocki, T. (2017). <a href="https://doi.org/10.2140/camcos.2017.12.51" rel="noopener noreferrer" target="_blank">A fourth-order Cartesian grid embedded boundary method for Poisson’s equation</a>. <em>Communications in Applied Mathematics and Computational Science</em>, 12(1), 51–79.</p><p class="ref-scope">Equation (4) defines cell averages; Eqs. (18)–(23) define \(M,C,\Phi,W,G,S\) and the flux stencil. This lesson retains the paper convention \(\mathbf F=\nabla\phi\), converting to integrated electric-field flux when returning to Lesson 1.</p></li>
      <li id="l02-l2-ref-day98-en"><strong>Graphs, coarse geometry and multigrid</strong><p>Day, M. S.; Colella, P.; Lijewski, M. J.; Rendleman, C. A.; Marcus, D. L. (1998). <a href="https://escholarship.org/uc/item/7xq402q1" rel="noopener noreferrer" target="_blank">Embedded Boundary Algorithms for Solving the Poisson Equation on Complex Domains</a>. LBNL-41811. <a href="https://ccse.lbl.gov/Publications/day/dclrm98/dclrm_abs.html" rel="noopener noreferrer" target="_blank">LBNL author version</a>.</p><p class="ref-scope">Figure 7 explains cut-cell graphs; Figure 10 and §3.2, Algorithms 2–4, explain connectivity-based merging. Section 3.1, Algorithm 1, and §3.3 explain the V-cycle, smoothing and level transfer. The figures in §2.7 and §2.8 are redrawn from Figs. 7 and 10 of the paper, retaining its original letters and panel labels for cross-reference.</p></li>
      <li id="l02-l2-ref-crockett11-en"><strong>Discontinuous coefficients and material-interface coupling</strong><p>Crockett, R. K.; Colella, P.; Graves, D. T. (2011). <a href="https://doi.org/10.1016/j.jcp.2010.12.017" rel="noopener noreferrer" target="_blank">A Cartesian grid embedded boundary method for solving the Poisson and heat equations with discontinuous coefficients in three dimensions</a>. <em>Journal of Computational Physics</em>, 230(7), 2451–2469.</p><p class="ref-scope">Supports the material-interface supplement: solution and flux on the two sides are coupled through jump conditions.</p></li>
      </ol>

.. L02 contribution history (Git author dates; edit times include timezone).
   2026-10-26 12:19 +08:00 | Zhe Liu | git abf2349
   2026-11-02 12:19 +08:00 | Zhe Liu | git 89c20eb
   2026-11-02 13:08 +08:00 | Zhe Liu | git ddf84ee
   2026-11-02 13:52 +08:00 | Zhe Liu | git c5226f7
   2026-11-12 13:53 +08:00 | Zhe Liu | git b11c615
   2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
   2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

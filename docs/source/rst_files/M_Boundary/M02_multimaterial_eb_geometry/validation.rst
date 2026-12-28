Examples and Validation
=======================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 几何结果的验证方法

   在 :doc:`入门示例 <examples>` 的输出中，先核对物理格数，再分别核对材料体、面、关联和连通分量。两个图即使体数相同，也可能把错误的体连到一起。下面每个算例都提供一项可以独立判断的几何事实。

   .. rubric:: 1 · 单格球面

   对 :doc:`八分之一球 <overview>`，球只切三个过原点的格面。沿等离子体一侧数到 4 条关联，沿壁材一侧数到 7 条。**预期** 为 1 格、2 体、1 张 EB、10 张面、11 条关联。改变半径后，先看球是否触到新的格面，再决定是否还应得到相同计数。

   用 :doc:`单格矩程序 <examples>` 进一步核对半径 :math:`0.5` m 时的体积、面积、:math:`x^2` 的体平均、球面积分和梯度通量。:doc:`五个解析值 <moments>` 依次是 :math:`\pi/48`、:math:`\pi/8`、:math:`1/20`、:math:`\pi/96`、:math:`\pi/24`，均取 SI 单位。

   .. rubric:: 2 · 双端面切割

   对 :doc:`指数曲面 <analysis>`，上下端面和 x=0、y=0 两个侧面各分成两片。x=1、y=1 两面各保留一片。外边界共 :math:`4\times2+2=10` 片。加上内部 EB，**预期** 为 2 体、11 张面、12 条关联。切换 ``double-cap`` 模式即可复核。

   .. rubric:: 3 · 两格四材料

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/four.svg
      :align: center
      :width: 800px
      :alt: B1 和 B2 在右格通过 B6 连通。

      四材料例。左图的两块 B 分别对应右图的两条 B 连接。图中只显示开口，EB 可从同一 JSON 的 faces 逐项读取。

   按 :doc:`共享面上的抛物线 <topology>` 推算，左格有 5 个体，右格有 4 个。导出结果有 **9 个体、5 张开口、10 张 EB**。其中左格 B1、B2 在右格共同接到 B6。若只按材料名计数，会在左格漏掉一个体。

   .. rubric:: 4 · 霍尔推力器通道

   取 :math:`x,y\in[-70,70]` mm、:math:`z\in[0,70]` mm，令 :math:`r=\sqrt{x^2+y^2}`。内、外通道半径 b、a 分别为 35、50 mm，出口 c 为 25 mm，外壁径向区间的中点 R 为 75 mm。程序用米输入，负侧为等离子体，正侧为壁材。

   .. math::

      f=\left[\max\!\left(\left|z/c\right|,\left|r/b\right|\right)-1\right]\left[1-\max\!\left(\left|z/c\right|,\left|(r-R)/(R-a)\right|\right)\right].

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/hall.svg
      :align: center
      :width: 800px
      :alt: 霍尔通道的横截面和轴向剖面，蓝色为等离子体。

      按原方程绘制的解析截面。左图网格对应每轴 4 格。右图虚线为左图截面高度。出口上方整个截面都是等离子体。

   在出口下方，外壁一直延伸到 :math:`2R-a=100` mm，覆盖最远角点 :math:`70\sqrt2\approx99` mm。角点属于壁材，但粗角格仍可能包含真实通道。:math:`4^3` 的角格最近半径 :math:`35\sqrt2\approx49.50` mm，小于 50 mm。:math:`8^3` 时变为 :math:`52.5\sqrt2\approx74.25` mm，底部角格完全属于壁材。

   - :math:`4^3` 全图有 64 个等离子体 fragment、32 个壁材 fragment、188 张开口、32 张 EB。沿普通开口遍历，得到 1 个等离子体分量和 2 个壁材分量。
   - :math:`8^3` 的紧凑图有 640 个体、1560 张开口、128 张 EB、448 张外面，关联数 :math:`2(1560+128)+448=3824`。

   .. rubric:: 5 · 三层网格与一次粗化

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/levels.svg
      :align: center
      :width: 800px
      :alt: 出口红线上两侧的角度划分分别有四和十六个扇区。

      同一通道的整周网格。左图是物理截面，右图为展开示意。以两侧较细的扇区为单位核对接缝。

   在 :doc:`出口 <hierarchy>` 上，三段半径各分成 16 片。在 :math:`z=12.5` mm 的另一交界处也有 48 片。共 96 片。出口的 48 片直接连接 ML0 和 ML2，其中 32 片是 EB，另 16 片是普通开口。示例还输出粗图的三个材料体及原式求值次数 0。

   **继续核对物理矩。** 在同一层级上运行 ``bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh --moments``。对照 :doc:`霍尔解析公式与逐阶误差图 <cylindrical>`，检查 0–8 次的体矩、出口面积矩和壁面径向法向矩。27 项都要有限，且各项相对误差的绝对值不超过 :math:`5\times10^{-11}`。

   .. rubric:: 6 · 四球交集与并集

   在 :math:`[-1,1]^3` m 的盒内取四个球心 :math:`\mathbf c_i=(\pm1,\pm1,\pm1)/4` m，只选符号乘积为正的四组。点坐标用米的数值，令

   .. math::

      f_i(\mathbf x)=\|\mathbf x-\mathbf c_i\|^2-17/48.

   分别取 :math:`\max_i f_i<0` 与 :math:`\min_i f_i<0`。前者要求同时在四球内部，后者只需在任意一球内。

   .. plot:: images/M_Boundary/M02_multimaterial_eb_geometry/tetrahedral_sections.py
      :include-source: false
      :align: center
      :width: 765px
      :alt: Orthographic views of four intersecting spheres with separate scale bars.

      四个球面的解析正投影，每种颜色标示当前可见面片来自哪个球。两图比例不同，按各自标尺读图。颜色交界处可出现折痕，三片交会处有多个单侧方向。

   :math:`8^3` 回归检查交集得到 520 个体、8 张 EB，并集得到 808 个体、296 张 EB。继续把比较预算设为刚好够用和少一次，检查能否分别成功及报告额度不足。可在 :download:`回归源码 <../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/regular_cell_section_tests.cpp>` 中查找 ``intersecting_balls``。

   .. code-block:: bash

      cmake --build .build-m02 --parallel 2
      ctest --test-dir .build-m02 -j4 --no-tests=error \
          -R '^material_connectivity$' --output-on-failure

   :doc:`历史规模测试 <implementation>` 达到 :math:`2048^3`。原位交并逐格核对切割情况，整个图的连通分量检查到 :math:`128^3`，全域逐面遍历到 :math:`256^3`，从 :math:`512^3` 起另抽读 65,536 格。大网格建图成功只覆盖相应的输入、入口及验证项目。

   :doc:`运行默认和扩展回归 </tests/014_boundary/M02_multimaterial_eb_geometry/index>` · :doc:`C++ 接口速查 <reference>`。

   .. _m02-references-zh:

   .. rubric:: 参考文献

   - `M. S. Day, P. Colella, M. J. Lijewski, C. A. Rendleman & D. L. Marcus (1998), Embedded Boundary Algorithms for Solving the Poisson Equation on Complex Domains <https://escholarship.org/uc/item/7xq402q1>`__。:doc:`连通图 <graph>` 和 :doc:`粗化 <hierarchy>` 借鉴了用局部图记录切格及从细图合并粗体的思路。
   - `P. Schwartz et al. (2015), High-accuracy embedded boundary grid generation using the divergence theorem <https://doi.org/10.2140/camcos.2015.10.83>`__。:doc:`高阶矩计算 <integration>` 以文中的散度定理、矩递推和局部细分为起点。多材料面的共享方向和 :doc:`柱坐标物理矩 <cylindrical>` 采用 M02 的约定。
   - `Chombo 3.2 EBGraph <https://davis.lbl.gov/Manuals/CHOMBO-RELEASE-3.2/classEBGraph.html>`__。对照体、面、邻接和粗细对应的组织方式。M02 还按材料与实际几何范围区分开口、界面及低维接触。
   - `AMReX EB2 <https://amrex-codes.github.io/amrex/docs_html/EB.html>`__。参考隐函数组合、网格层级和几何数据组织。Chombo 和 AMReX 均为设计参考，可独立构建 M02。

   .. _m02-software-zh:

   .. rubric:: 计算库与致谢

   感谢下列项目的开发者与维护者。版本为 M02 已核对的构建组合，具体组件和来源见 :download:`THIRD_PARTY_NOTICES.md <../../../../../M_Boundary/M02_multimaterial_eb_geometry/notices/THIRD_PARTY_NOTICES.md>`。

   - `IBEX 2.9 <https://ibex-team.github.io/ibex-lib/interval.html>`__、GAOL 和 Ultim 提供区间运算环境。`MPFR <https://www.mpfr.org/>`__ 4.2.0 及以上版本提供定向舍入和 ``mpfr_sinpi`` 等函数。`GMP <https://gmplib.org/>`__ 支持高精度整数和有理数计算。
   - `CGAL Algebraic Kernel <https://doc.cgal.org/latest/Algebraic_kernel_d/index.html>`__、CGAL Core 和相关计算几何组件提供代数根、曲线、精确分区与布尔操作。参考构建使用 CGAL 5.6。构建过程在构建目录生成部分经过校验和调整的私有头文件，保留原安装与来源信息。
   - `Boost <https://www.boost.org/>`__ 为部分连通分量计算和基础工具提供支持。`nlohmann/json <https://json.nlohmann.me/>`__ 解析结构化输入。
   - `NumPy <https://numpy.org/>`__ 和 `Matplotlib <https://matplotlib.org/>`__ 用于数据处理和科学绘图。正文区分解析示意、C++ 输出与实测数据。

   本模块许可见 :download:`LICENSE <../../../../../M_Boundary/M02_multimaterial_eb_geometry/LICENSE>`。库的依赖和许可声明保留在随附说明中。图由本文方程、仓库示例及 :doc:`历史测试数据 <implementation>` 绘制。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Geometry validation methods

   Start with the physical cell count from :doc:`Getting started <examples>`. Check fragments, faces, incidences and connected components separately. Two graphs can have the same node count and different neighbors. Each example below supplies a geometric prediction.

   .. rubric:: 1 · A spherical octant

   The :doc:`octant <overview>` cuts only the three faces through the origin. Count four incidences from plasma and seven from the wall. **Expect** one cell, two fragments, one EB, ten faces and eleven incidences. After changing radius, first check whether the sphere reaches a new face.

   For a radius of :math:`0.5` m, the :doc:`single-cell moment example <examples>` checks the volume, area, volume mean of :math:`x^2`, surface integral and gradient flux. The :doc:`five analytical values <moments>` in SI units are :math:`\pi/48`, :math:`\pi/8`, :math:`1/20`, :math:`\pi/96` and :math:`\pi/24` respectively.

   .. rubric:: 2 · Curves on both end faces

   The :doc:`exponential surface <analysis>` splits the two caps and the sides x=0 and y=0 into two patches each. The other sides x=1 and y=1 remain whole. There are :math:`4\times2+2=10` exterior patches. With the internal EB **expect** two fragments, eleven faces and twelve incidences. Run ``double-cap`` to check.

   .. rubric:: 3 · Four materials in two cells

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/four.svg
      :align: center
      :width: 800px
      :alt: B1 and B2 connect through B6 on the right.

      Four-material example. Two B patches on the left explain two B links on the right. Only openings are drawn. The same JSON lists EB faces under faces.

   From the :doc:`parabola on the shared face <topology>`, predict five fragments on the left and four on the right. The export gives **nine fragments, five openings and ten EB faces**. Left B1 and B2 both reach B6 on the right. Counting distinct material labels alone misses one left fragment.

   .. rubric:: 4 · Hall thruster channel

   Use :math:`x,y\in[-70,70]` mm and :math:`z\in[0,70]` mm with :math:`r=\sqrt{x^2+y^2}`. The inner and outer channel radii b and a are 35 and 50 mm. The exit c is 25 mm and the midpoint R of the outer wall interval is 75 mm. Supply metres to the code. Negative indicates plasma and positive indicates wall.

   .. math::

      f=\left[\max\!\left(\left|z/c\right|,\left|r/b\right|\right)-1\right]\left[1-\max\!\left(\left|z/c\right|,\left|(r-R)/(R-a)\right|\right)\right].

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/hall.svg
      :align: center
      :width: 800px
      :alt: Transverse and axial Hall sections with plasma in blue.

      Analytical sections from the original equation. Left, four cells per axis. The dashed line on the right marks the section height. Above the exit the entire section is plasma.

   Below the exit the outer wall reaches :math:`2R-a=100` mm and covers the farthest corner at :math:`70\sqrt2\approx99` mm. The corner point is wall, yet a coarse corner cell can contain real channel plasma. Its nearest radius on :math:`4^3` is :math:`35\sqrt2\approx49.50` mm, below 50 mm. On :math:`8^3` this becomes :math:`52.5\sqrt2\approx74.25` mm and the bottom corner cell is all wall.

   - The :math:`4^3` full graph has 64 plasma and 32 wall fragments, 188 openings and 32 EB faces. Following ordinary openings yields one plasma component and two wall components.
   - The :math:`8^3` compact graph has 640 fragments, 1560 openings, 128 EB faces and 448 exterior faces, giving :math:`2(1560+128)+448=3824` incidences.

   .. rubric:: 5 · Three mesh levels and one coarsening step

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/levels.svg
      :align: center
      :width: 800px
      :alt: The red exit line meets four sectors above and sixteen below.

      Full-turn channel. Physical section at left, schematic unwrapped sectors at right. Check the seams in units of the finer sector width.

   At the :doc:`exit <hierarchy>` three radial bands each have 16 pieces. The other join at :math:`z=12.5` mm also contributes 48 pieces. Of the 96 total pieces, all 48 at the exit connect ML0 directly to ML2, with 32 EB pieces and 16 openings. The example also returns three coarse fragments with zero evaluations of the original function.

   **Check the physical moments.** Run ``bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh --moments`` on the same hierarchy. Compare the volume, outlet area and wall radial normal moments at degrees 0–8 with the :doc:`Hall integrals and error plot <cylindrical>`. All 27 results must be finite with absolute relative errors at most :math:`5\times10^{-11}`.

   .. rubric:: 6 · Intersection and union of four balls

   In a box :math:`[-1,1]^3` m take the four centres :math:`\mathbf c_i=(\pm1,\pm1,\pm1)/4` m whose sign products are positive. With coordinates in metres use

   .. math::

      f_i(\mathbf x)=\|\mathbf x-\mathbf c_i\|^2-17/48.

   Compare :math:`\max_i f_i<0` and :math:`\min_i f_i<0`. The former requires being inside all four balls. The latter requires being inside at least one.

   .. plot:: images/M_Boundary/M02_multimaterial_eb_geometry/tetrahedral_sections.py
      :include-source: false
      :align: center
      :width: 765px
      :alt: Orthographic views of four intersecting spheres with separate scale bars.

      Analytical orthographic views. Each color identifies the sphere contributing the visible patch. The two views have separate scale bars. Changes of color show possible creases. Three-way junctions have multiple one-sided directions.

   On :math:`8^3` the intersection regression gives 520 fragments and 8 EB faces. The union gives 808 fragments and 296 EB faces. The test also compares a sufficient comparison budget with one less, expecting success and a budget diagnostic respectively. Find ``intersecting_balls`` in the :download:`regression source <../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/regular_cell_section_tests.cpp>`.

   .. code-block:: bash

      cmake --build .build-m02 --parallel 2
      ctest --test-dir .build-m02 -j4 --no-tests=error \
          -R '^material_connectivity$' --output-on-failure

   :doc:`Historical scaling runs <implementation>` reached :math:`2048^3`. Original aligned cases checked cuts cell by cell. Global components were checked through :math:`128^3` and all faces traversed through :math:`256^3`. From :math:`512^3` upward an additional 65,536 cells were sampled. The results apply to the given inputs, builder and checks.

   :doc:`Run default and extended tests </tests/014_boundary/M02_multimaterial_eb_geometry/index>` · :doc:`C++ API quick reference <reference>`.

   .. _m02-references-en:

   .. rubric:: References

   - `M. S. Day, P. Colella, M. J. Lijewski, C. A. Rendleman & D. L. Marcus (1998), Embedded Boundary Algorithms for Solving the Poisson Equation on Complex Domains <https://escholarship.org/uc/item/7xq402q1>`__. The :doc:`graph <graph>` and :doc:`coarsening <hierarchy>` lessons draw on its representation of cut cells and aggregation from fine graphs.
   - `P. Schwartz et al. (2015), High-accuracy embedded boundary grid generation using the divergence theorem <https://doi.org/10.2140/camcos.2015.10.83>`__. The :doc:`integration lesson <integration>` draws on its divergence identities, moment recurrence and local subdivision. Shared material faces and :doc:`cylindrical moments <cylindrical>` use M02 conventions.
   - `Chombo 3.2 EBGraph <https://davis.lbl.gov/Manuals/CHOMBO-RELEASE-3.2/classEBGraph.html>`__. Compare volume, face, neighbor and coarsening relationships. M02 also identifies material sides, separate openings, interfaces and lower-dimensional contacts by their actual extent.
   - `AMReX EB2 <https://amrex-codes.github.io/amrex/docs_html/EB.html>`__. Reference for implicit function composition, mesh levels and the organization of geometry data. M02 builds independently of both Chombo and AMReX.

   .. _m02-software-en:

   .. rubric:: Software acknowledgments

   We thank the developers and maintainers of these projects. Versions refer to tested M02 configurations. See :download:`THIRD_PARTY_NOTICES.md <../../../../../M_Boundary/M02_multimaterial_eb_geometry/notices/THIRD_PARTY_NOTICES.md>` for components, modifications and attribution.

   - `IBEX 2.9 <https://ibex-team.github.io/ibex-lib/interval.html>`__, GAOL and Ultim supply interval computation. `MPFR <https://www.mpfr.org/>`__ 4.2.0 or later provides directed rounding and functions such as ``mpfr_sinpi``. `GMP <https://gmplib.org/>`__ provides multiprecision integer and rational arithmetic.
   - `CGAL Algebraic Kernel <https://doc.cgal.org/latest/Algebraic_kernel_d/index.html>`__, CGAL Core and associated geometry packages support algebraic roots, curves, exact partitions and Boolean operations. The reference build uses CGAL 5.6. It generates selected verified and modified private headers in the build tree, preserving installed files and provenance.
   - `Boost <https://www.boost.org/>`__ supplies utilities and some connected-component computations. `nlohmann/json <https://json.nlohmann.me/>`__ parses structured input.
   - `NumPy <https://numpy.org/>`__ and `Matplotlib <https://matplotlib.org/>`__ support data handling and scientific plots. Captions distinguish analytical sketches, C++ output and measurements.

   See the component :download:`LICENSE <../../../../../M_Boundary/M02_multimaterial_eb_geometry/LICENSE>` and accompanying dependency notices. Figures use equations in these lessons, repository examples and :doc:`historical measurements <implementation>`.

.. include:: contributors.inc

.. 2026-12-28 13:51 +0800 | Kunpeng Zhong | edit (Codex-assisted)

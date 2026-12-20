Material Sections
=================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 在背景网格中划分材料

   嵌入边界（EB）让曲面穿过已有的背景网格。一个网格单元可以同时包含等离子体和壁面材料。
   几何模块识别每种材料在格内占据的连通区域（fragment）以及它们共用的界面，
   使场和粒子计算可以沿用原网格，并区分各自作用的区域。

   .. rubric:: 一张曲面在两个高度的截面

   取长度 :math:`L=1\,\mathrm{m}`，考虑底面为 :math:`[0,L]^2`、高度为 :math:`L/8` 的一个网格单元。
   材料由以下无量纲水平集函数确定。

   .. math::

      f(x,y,z) = \frac{z}{L} + \exp\!\left(\frac{x^2+y^2}{L^2}\right) - \frac{5}{4}.

   :math:`f<0` 是等离子体（蓝色），:math:`f>0` 是壁面材料（沙色），:math:`f=0` 是两种材料之间的曲面。图中的深色线是曲面与截面的交线。
   左图是下端面，右图是上端面，两图使用相同的坐标和比例。沿 :math:`z` 升高时，
   零线向原点收缩，因此上端面上的等离子体面积较小。

   .. plot:: images/M_Boundary/M02_multimaterial_eb_geometry/material_sections.py
      :include-source: false
      :alt: 同一网格单元上下端面的材料分布。蓝色等离子体位于左下角，沙色壁面材料在外侧，深色四分之一圆弧为界面。
      :width: 680px

   :doc:`查看 M02 几何接口 </rst_files/M_Boundary/M02_multimaterial_eb_geometry>` ·
   :doc:`运行这个三维算例 </rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples>`

.. container:: ap-lang ap-lang-en

   .. rubric:: Partitioning materials on a background mesh

   An embedded boundary (EB) lets a curved surface pass through an existing mesh. One cell can contain both plasma and wall material.
   The geometry module identifies each connected material region (fragment) within the cell and the interface it shares with a neighbor.
   Field and particle calculations can then distinguish the regions while using the original mesh.

   .. rubric:: Two sections of one surface

   Let :math:`L=1\,\mathrm{m}`. Consider one cell with base :math:`[0,L]^2` and height :math:`L/8`.
   Define the materials with the dimensionless level set

   .. math::

      f(x,y,z) = \frac{z}{L} + \exp\!\left(\frac{x^2+y^2}{L^2}\right) - \frac{5}{4}.

   Plasma occupies :math:`f<0` (blue) and wall material occupies :math:`f>0` (sand).
   The dark curve is their interface, :math:`f=0`. The lower and upper faces are shown at the same scale.
   As :math:`z` increases, the zero contour shrinks toward the origin, so plasma occupies a smaller area on the upper face.

   .. plot:: images/M_Boundary/M02_multimaterial_eb_geometry/material_sections.py
      :include-source: false
      :alt: Material distributions on the lower and upper faces of one cell. A quarter-circle separates blue plasma at the lower left from the surrounding sand-colored wall.
      :width: 680px

   :doc:`M02 geometry interface </rst_files/M_Boundary/M02_multimaterial_eb_geometry>` ·
   :doc:`Run this 3D example </rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples>`

.. 2026-11-29 14:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-01 16:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

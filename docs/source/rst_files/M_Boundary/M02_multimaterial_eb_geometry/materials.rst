03. Implicit Geometry and Materials
===================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 隐函数的符号与材料

   v1 和 v2 是 M02 几何输入格式的两个版本。**新算例推荐使用 v2**。本章采用的 :doc:`v2 隐函数格式 <implicit-input>` 支持给多个函数命名，并根据它们的符号组合指定材料。M02 保留 :doc:`v1 仿射格式 <affine-v1>`，方便沿用已有输入和复现早期二维平面及轴对称分区的验证算例。

   给定网格中的一点，先求函数符号，再按规则选材料。上一章的球可以写成 ``x*x+y*y+z*z-0.25``。这个函数有长度平方的量纲，其数值大小不能当成到球面的距离。把式子乘以正数会保持符号，乘以负数则会交换两侧，使用它的规则和方向也要一起检查。

   在 **负侧为内部** 的约定下，两个区域的并集用 ``min(f,g)`` 表示，两者的交集用 ``max(f,g)`` 表示。保留 :math:`f<0` 并去掉 :math:`g\leq0` 时可以使用 ``max(f,-g)`` 的负侧。组合前应保证两个来源的量纲相容。``abs`` 可把关于原点对称的两条界限写在一起，例如 :math:`|z/c|-1<0` 表示 :math:`-c<z<c`，其中 :math:`c>0`。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/sets.svg
      :align: center
      :width: 800px
      :alt: 两个负侧圆盘的并集、交集与差集。

      两个相交球的过心截面示意。蓝色是组合后小于零的部分，粗线是保留下来的边界。右图挖掉 g 的内部后，凹弧的外法向指向 g 内部。

   .. rubric:: 两个隐函数与四种材料

   在单位立方体内取平面 p 和沿 z 方向延伸的曲面 q。坐标仍用米的数值。

   .. math::

      p=z-\tfrac12,\qquad q=x-\tfrac12+\tfrac14(y-\tfrac12)^2.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/signs.svg
      :align: center
      :width: 800px
      :alt: 三个固定 y 的 xz 截面，横线和竖线将各截面分成四区。

      解析截面，坐标单位为米。蓝线 p=0 的高度固定。绿线 q=0 在中间截面向右移动，三个黑点都在同一条抛物交线上。

   .. code-block:: cpp

      input.rules = {
          {{"mm"}, {"A"}, "p<0&&q<0"}, {{"mp"}, {"B"}, "p<0&&q>0"},
          {{"pm"}, {"C"}, "p>0&&q<0"}, {{"pp"}, {"D"}, "p>0&&q>0"}};

   从左下角的 A 区出发，向右穿过绿线会进入 B，向上穿过蓝线则会进入 C。A 和 D 只在黑点处相接。把各个截面连起来看，A 和 B 共用一片面，A 和 D 只共用一条曲线。

   程序同时检查所有规则。一个内部位置需要唯一的有效归属。若两个规则同时为真，会得到重叠诊断。若所有规则明确为假，会得到缺口诊断。某个来源恰好为零时，先保留边界候选，再核实它是否真的分隔两侧材料。被其他逻辑条件排除的零面可以完全位于同一种材料内。

   **自己试一试。** 把单格算例的 ``1/4`` 改为 ``9/100``，保留 ``f<0`` 与 ``f>0``。新半径为 :math:`0.3\,\mathrm{m}`。若把隐函数整体换号，要同时交换两条规则的不等号，才能保持球内仍是等离子体。改半径后别忘了同步改示例中的解析参考值。

   .. rubric:: 坐标和方向

   v2 使用米和弧度。用 ``xyz`` 声明 :math:`(x,y,z)`，用 ``r_phi_z`` 声明 :math:`(r,\phi,z)`。在 :math:`x=r\cos\phi` 下，``x-0.25`` 与 ``r*cos(phi)-0.25`` 描述同一个平面。宿主网格的方向和表达式的自变量可以不同，柱坐标入口另有适用条件。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/normals.svg
      :align: center
      :width: 800px
      :alt: 普通开口、斜界面和尖角的方向对比。

      方向示意。左图两个材料体的外法向相反。中图箭头从负侧指向正侧。右图的直角保留两个分支方向。

   普通格面以坐标增大的方向为参考。光滑 EB 在梯度非零处使用物理单位法向 :math:`\mathbf n=\nabla f/\|\nabla f\|`。在 :math:`r>0` 处，柱坐标的梯度分量为 :math:`(f_r,f_\phi/r,f_z)`。若多个来源共同支撑一张面，各片保留来源和方向换算。尖角可返回多个单侧方向，具体取舍由下游物理模型决定。

   :doc:`表达式、零值与定义域 <implicit-input>` · 下一步看 :doc:`如何确定整个区域的符号 <analysis>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Function signs and materials

   M02 has two versions of its geometry input format. **We recommend v2 for new cases.** The :doc:`v2 implicit format <implicit-input>` used in this chapter lets you name several functions and combine their signs in material rules. The :doc:`v1 affine format <affine-v1>` remains available for existing inputs and for reproducing early planar and axisymmetric validation cases.

   At a point, first evaluate signs, then apply material rules. Write the sphere as ``x*x+y*y+z*z-0.25``. Its value has dimensions of length squared, so its magnitude cannot measure distance to the sphere. Positive rescaling preserves signs. Negation exchanges sides and requires checking the rules and orientation.

   With **negative inside**, ``min(f,g)`` describes a union and ``max(f,g)`` an intersection. The negative side of ``max(f,-g)`` retains :math:`f<0` and removes :math:`g\leq0`. Use compatible units for the operands. The function ``abs`` combines symmetric bounds. For :math:`c>0`, :math:`|z/c|-1<0` selects :math:`-c<z<c`.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/sets.svg
      :align: center
      :width: 800px
      :alt: Union, intersection and difference of two disks with negative interiors.

      Schematic section through two sphere centres. Blue is the negative region of the combined function. The bold outline marks the surviving boundary. On the right the outward normal of the concave arc points into g.

   .. rubric:: Four materials from two functions

   In the unit cube, take a plane p and a surface q extending along z. Use numerical coordinates in metres.

   .. math::

      p=z-\tfrac12,\qquad q=x-\tfrac12+\tfrac14(y-\tfrac12)^2.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/signs.svg
      :align: center
      :width: 800px
      :alt: Three xz sections at fixed y with a horizontal and a vertical cut.

      Analytical sections in metres. The blue p=0 line stays level. The green q=0 line moves right in the middle section. All three dots lie on one parabolic intersection.

   .. code-block:: cpp

      input.rules = {
          {{"mm"}, {"A"}, "p<0&&q<0"}, {{"mp"}, {"B"}, "p<0&&q>0"},
          {{"pm"}, {"C"}, "p>0&&q<0"}, {{"pp"}, {"D"}, "p>0&&q>0"}};

   Start at A in the lower left. Moving right across the green line takes you to B. Moving up from A across the blue line takes you to C. A and D meet only at the black dot. In three dimensions A and B share a surface patch, while A and D meet along a curve.

   All rules participate. Interior points need a unique assignment. Two true rules signal overlap. All rules proven false signal a gap. An exact zero can mark a boundary candidate. Check whether the source actually separates the adjoining materials. Other conditions can mask a zero set entirely inside one material.

   **Try it.** Change ``1/4`` to ``9/100`` in the octant example and keep ``f<0`` and ``f>0``. The new radius is :math:`0.3\,\mathrm{m}`. If you negate the function, reverse both inequalities to keep plasma inside. Update the example's analytical reference values when changing the radius.

   .. rubric:: Coordinates and orientation

   Schema v2 uses metres and radians. Declare ``xyz`` for :math:`(x,y,z)` or ``r_phi_z`` for :math:`(r,\phi,z)`. Since :math:`x=r\cos\phi`, ``x-0.25`` and ``r*cos(phi)-0.25`` describe the same plane. Host mesh directions and expression variables can differ. Cylindrical builders have additional restrictions.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/normals.svg
      :align: center
      :width: 800px
      :alt: Orientations at an opening, a slanted interface and a corner.

      Directional sketches. The two fragments on the left have opposite outward normals. The middle arrow points from negative to positive. The corner keeps both branch directions.

   An ordinary grid face uses the increasing coordinate as reference. A smooth EB with nonzero gradient uses the physical unit normal :math:`\mathbf n=\nabla f/\|\nabla f\|`. At :math:`r>0` cylindrical gradient components are :math:`(f_r,f_\phi/r,f_z)`. A face supported by multiple sources retains a source and orientation conversion per piece. At a corner the caller can receive several one-sided directions and choose according to the physical model.

   :doc:`Expressions, zeros and domains <implicit-input>` · Next, :doc:`determine a sign over a whole region <analysis>`.

.. include:: contributors.inc

.. 2026-12-28 13:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)

05. Topology Construction
=========================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 格内连通性

   给定材料 m 的物理内部 :math:`\Omega_m` 和网格单元 K。把路径限制在格子内部 :math:`K^\circ`。只要两点之间存在一条连续路径，整条路径都位于 :math:`\Omega_m\cap K^\circ`，它们就属于同一 fragment。取所有这样的极大道路连通分支，即得格内材料体。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/paths.svg
      :align: center
      :width: 800px
      :alt: 绕行、两个开口和线接触的三个例子。

      把平面示意图沿垂直纸面的方向拉伸。竖线表示格面。左图虚线离开了左格，中图两段绿色开口被障碍分开，右图红点拉伸后变成接触线。

   先看左图。若已经知道整片蓝色材料连通，仍须在左格中保留 A₁、A₂ 两个体。否则下游会认为可在左格内直接穿过障碍。需要整个区域的连通分量时，再沿同材开口遍历局部图。

   中图左格的蓝色材料体 L 和右格的蓝色材料体 R 通过上下两处开口相连。合并后的一个面积数会丢失各自的位置。右图两个蓝色体只沿线接触，不能通过这条线建立普通通量面。

   .. rubric:: 共享面拼接

   1. **对齐位置。** 确认相邻格看到的是同一张物理格面，周期面先做配对。若辅助分片不同，在公共范围上对齐两侧分区。
   2. **合并格内区域。** 穿过辅助面时，检查两侧同种材料能否通过一片相对开放的区域相通。消去内部分析缝，保留真实的材料分隔。
   3. **确定每张面的两侧。** 根据面内连通性、相邻体和有效材料来源组织各片。格面上的材料分隔只记作 EB。面片只碰到一点时仍须分别判断。
   4. **核对后一致编号。** 普通开口和内部 EB 各自只发布一次，两侧体各有一条关联。外边界只关联域内的体。若共同范围或侧别无法确认，返回相关位置和原因。

   .. rubric:: 双格算例中的五个开口

   取边长为 1 m 的立方体，坐标用米的数值。沿 x 方向将它分为两格。两格的 :math:`y,z` 范围都是 :math:`[0,1]`。

   - 左格的范围为 :math:`x\in[0,15/32]`。
   - 右格的范围为 :math:`x\in[15/32,1]`。

   两个隐函数的完整表达式为

   .. math::

      \begin{aligned}
      p(x,y,z)&=z-\tfrac12,\\
      q(x,y,z)&=x-\tfrac12+\tfrac14(y-\tfrac12)^2+\tfrac18(z-\tfrac12).
      \end{aligned}

   这里给 :doc:`第三讲 <materials>` 中的 q 增加了最后一项，使曲面随 z 倾斜。按 :math:`(p,q)` 的符号顺序，A、B、C、D 分别对应 :math:`(-,-)`、:math:`(-,+)`、:math:`(+,-)`、:math:`(+,+)`。

   在共享面 :math:`x=15/32` 上，令两个函数分别为零，得到图中的水平线和抛物线。

   .. math::

      p=0\ \Longleftrightarrow\ z=\tfrac12,\qquad q=0\ \Longleftrightarrow\ z=\tfrac34-2(y-\tfrac12)^2.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/four.svg
      :align: center
      :width: 800px
      :alt: 共享面上 B 有两块，左格 B1 和 B2 分别接入右格 B6。

      左图用方程绘制真实交线。右图仅画 C++ 四材料示例导出的普通开口，字母后是体编号，连线旁是面编号。编号只用于本次对照。

   B 满足 :math:`p<0` 且 :math:`q>0`。它必须位于水平线下方、抛物线上方。中间处抛物线高达 0.75 m，没有 B 的空间。靠近两端时曲线降至 0.25 m，各出现一小片 B。于是 A、C、D 各占一个开口，B 占两个。右格向更大的 x 延伸，q 增大，B 可以在内部连成一块。

   下一步看 :doc:`这些关系在图中如何表示 <graph>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Connectivity within a cell

   Let :math:`\Omega_m` be the physical interior of material m. Restrict paths to the interior :math:`K^\circ` of cell K. Two points share a fragment if a continuous path joins them entirely inside :math:`\Omega_m\cap K^\circ`. Its maximal path-connected components are the cell's fragments.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/paths.svg
      :align: center
      :width: 800px
      :alt: A detour, two openings and a line contact.

      Extrude these sketches normal to the page. The vertical divider is the shared grid face. The dashed path leaves the left cell. Two green openings flank the obstacle. The red point becomes a line of contact.

   In the first diagram the blue material is globally connected. Still keep A₁ and A₂ separate in the left cell. Merging them would allow a false path through the obstacle. To obtain global components, traverse same-material openings later.

   In the middle diagram the left fragment L and the right fragment R share two openings, one above the obstacle and one below. A single area sum would lose their locations. On the right the two blue fragments touch along a line. This contact cannot carry an ordinary face flux.

   .. rubric:: Matching shared faces

   1. **Align positions.** Identify one physical face for the two cells, pairing periodic sides where applicable. If auxiliary partitions differ, refine them on their common extent.
   2. **Join regions inside a cell.** Across an auxiliary face, verify that the same material connects through a relatively open patch. Remove internal analysis seams and keep physical separators.
   3. **Resolve the sides.** Organize patches by in-face connectivity, adjacent fragments and effective sources. A material separator coincident with a grid face counts once as EB. Patches meeting at only one point still need separate consideration.
   4. **Check and number.** Publish each opening and each internal EB once with one incidence per side. A domain boundary has only its interior incidence. Unresolved extent or sidedness returns a location and cause.

   .. rubric:: Five openings between two cells

   Take a cube of side 1 m and use numerical coordinates in metres. Both cells span :math:`y,z\in[0,1]`. Split the cube along x.

   - The left cell spans :math:`x\in[0,15/32]`.
   - The right cell spans :math:`x\in[15/32,1]`.

   The two implicit functions are

   .. math::

      \begin{aligned}
      p(x,y,z)&=z-\tfrac12,\\
      q(x,y,z)&=x-\tfrac12+\tfrac14(y-\tfrac12)^2+\tfrac18(z-\tfrac12).
      \end{aligned}

   Compared with :doc:`the material rules <materials>`, q has an extra term that tilts the surface with z. In :math:`(p,q)` order, the sign pairs for A, B, C and D are :math:`(-,-)`, :math:`(-,+)`, :math:`(+,-)` and :math:`(+,+)`, respectively.

   On the shared face :math:`x=15/32`, setting each function to zero gives the horizontal line and parabola in the figure.

   .. math::

      p=0\ \Longleftrightarrow\ z=\tfrac12,\qquad q=0\ \Longleftrightarrow\ z=\tfrac34-2(y-\tfrac12)^2.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/four.svg
      :align: center
      :width: 800px
      :alt: Two B openings join left B1 and B2 to right B6.

      The equations give the curves on the left. The right shows only the ordinary openings exported by the C++ four-material case. Node labels give material and fragment number. Edge labels are face numbers for this run.

   B requires :math:`p<0` and :math:`q>0`. It lies below the horizontal line and above the parabola. At the centre the parabola rises to 0.75 m and leaves no space for B. Near either end it falls to 0.25 m, leaving two pockets. A, C and D each have one opening and B has two. In the right cell increasing x raises q, allowing B to connect inside that cell.

   Next, :doc:`represent these relations in a graph <graph>`.

.. include:: contributors.inc

.. 2026-12-28 13:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)

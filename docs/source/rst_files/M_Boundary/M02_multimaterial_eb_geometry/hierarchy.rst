06. Coordinates and Grid Hierarchies
====================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 周期接缝和轴线

   Cartesian 网格用三个直角方向。柱坐标网格沿半径、方位角和高度排列，角度 :math:`\phi` 从正 x 朝正 y 增大。半径为常数的格面本身可以是曲面。对整周均匀的 :math:`N_\phi` 个扇区，最后一个的正向邻居是第一个。轴上的所有角度对应同一物理位置。:math:`r=0` 没有有限面积的径向开口，不能借轴线把所有扇区直接连起来。

   例如给出四个扇区、径向和轴向各一格的单位圆柱。平面 :math:`x=0.25` 只切开正 x 一侧的两个扇区。故总计 :math:`2\times2+2=6` 个材料体。用 ``r*cos(phi)-0.25`` 重写平面，应得到相同的材料划分。

   .. rubric:: 局部细分、ML 加密与 MG 粗化

   - **局部细分用于识别几何。** 例如一条格边上有两个相距很近的交点，可临时分段，分别确定交点的位置。分析完成后，结果仍归到原来的物理格。
   - **ML（多层网格）用于提高局部分辨率。** 例如宿主可在通道出口附近放置更细的物理网格，以分辨变化较快的场。相邻层要声明整数加密比和覆盖范围，覆盖一个父格时须含齐它的直接子格。
   - **MG（多重网格）用于加速方程求解。** 求解器可以在更粗的网格上低成本地修正细网格上的长波误差。M02 在同一 ML 层内粗化连通图，保留粗体与粗面对应的细体和细面。物理网格保持不变。

   .. rubric:: 跨层邻接

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/levels.svg
      :align: center
      :width: 800px
      :alt: 霍尔出口下方为 ML2，上方为 ML0，红线表示两层相接的出口。

      三层霍尔 C++ 算例。左图按真实 r、z 尺度画材料，蓝色为等离子体。右图按层着色，展开展示整周扇区，行高仅供排版。红线是出口 z=25 mm。

   从最细层往回处理。粗层被覆盖的部分继承细图，未覆盖部分在本层分析。图中 ML1 覆盖 0–25 mm，ML2 又覆盖 12.5–25 mm。出口上方的活动体来自 ML0，下方来自 ML2。ML1 保留拼接来源。取出口通道 :math:`35<r<50` mm，四个粗扇区各对上四个细扇区，形成 16 片同材开口。内外两段壁面另有 32 片 EB。

   跨层的共用面片可能是开口，也可能是 EB。``interface_pieces()`` 用于读活动两侧。有关立即细层面和中间层的不同查询见 :doc:`层级接口 <reference>`。支持的覆盖布局随网格类型而异，不能从单层成功推断任意局部加密都可用。

   .. rubric:: 粗格内的同材分区

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/mg.svg
      :align: center
      :width: 800px
      :alt: 两层三列细格通过纵向同材开口合并为一个粗格中的三个体。

      粗化示意。只沿父格内部的同材开口合并。中间蓝色列隔开左右两块壁材，粗格仍有 W₁、P、W₂ 三个体。

   限制在每个目标父格内找连通分量。若两块壁材需要绕出父格才能相通，就保留两个体。细图已经识别出的内部封闭区域在粗化后也要保留。这沿用了 :doc:`Day 等的连通图粗化思想 <sources>`。

   三层霍尔示例把 ML0 的 :math:`3\times4\times2` 个网格粗化到一个 MG 格。程序在原式求值预算为零的条件下得到三个体。这个检查直接验证了粗化使用已有图的来源。

   下一步看 :doc:`建图工作花在哪里 <implementation>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Seam and axis

   A Cartesian mesh uses three rectangular directions. A cylindrical mesh orders radius, azimuth and height. Angle :math:`\phi` increases from positive x towards positive y. A constant-radius grid face can itself be curved. For :math:`N_\phi` uniform sectors over a full turn, the positive neighbor of the last sector is the first. All angles at the axis describe the same physical position. At :math:`r=0` there is no finite-area radial opening through which all sectors could connect.

   Consider a unit cylinder with one radial interval, one height interval and four sectors. The plane :math:`x=0.25` cuts just the two sectors on the positive x side. Count :math:`2\times2+2=6` fragments. Writing ``r*cos(phi)-0.25`` gives the same physical partition.

   .. rubric:: Local subdivision, ML refinement and MG coarsening

   - **Local subdivision resolves geometry.** For example, splitting an edge temporarily can isolate two nearby crossings. The results still belong to the original physical cell.
   - **ML (mesh levels) improves spatial resolution.** The host can place finer physical cells near a channel exit to resolve rapidly varying fields. Each adjacent pair declares integer refinement ratios and coverage. A covered parent must have all its immediate children.
   - **MG (multigrid) accelerates equation solves.** A solver can correct long-wavelength errors on a coarser grid at lower cost. M02 coarsens the graph within one ML level and keeps links from coarse fragments and faces to their fine sources. The physical mesh stays unchanged.

   .. rubric:: Neighbors across levels

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/levels.svg
      :align: center
      :width: 800px
      :alt: ML2 below and ML0 above the Hall exit meet along the red line.

      C++ Hall example. Left, physical r and z scales, with plasma in blue. Right, colors distinguish levels. Unwrapped sectors span a full turn. Row heights are schematic. Red marks z=25 mm.

   Work back from the finest level. Inherit the graph where a finer level covers the mesh and analyze the remaining region on its own level. ML1 covers 0–25 mm. ML2 covers 12.5–25 mm. At the exit the active regions come from ML0 above and ML2 below, with ML1 retained as provenance. In the channel :math:`35<r<50` mm, four coarse sectors each meet four fine sectors, giving 16 opening pieces. The two wall bands contribute another 32 EB pieces.

   A cross-level piece can be an opening or an EB. Read the active neighbors with ``interface_pieces()``. See the :doc:`hierarchy API <reference>` for immediate fine faces and intervening levels. Supported coverage layouts depend on the mesh type. Single-level success alone cannot establish arbitrary refinement support.

   .. rubric:: Separate regions of one material in a coarse cell

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/mg.svg
      :align: center
      :width: 800px
      :alt: Six fine cells in three columns merge into three fragments in one coarse cell.

      Coarsening sketch. Merge through same-material openings inside the parent. The central blue column separates two wall regions. W₁, P and W₂ survive.

   Find connected components inside each target parent. If the wall regions need to leave that parent to connect, keep both. Enclosed regions already represented on the fine graph survive coarsening. See the :doc:`graph coarsening approach of Day et al. <sources>`.

   The Hall example coarsens :math:`3\times4\times2` cells of ML0 into one MG cell. It obtains three fragments with an evaluation budget of zero for the original functions. This directly tests inheritance from the existing graph.

   Next, :doc:`where construction spends time <implementation>`.

.. 2026-12-21 10:51 +0800 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-21 13:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)

10. Grid Hierarchies
====================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 局部细分、ML 加密与 MG 粗化

   - **局部细分用于识别几何。** 例如一条格边上有两个相距很近的交点，可临时分段，分别确定交点的位置。分析完成后，结果仍归到原来的物理格。求积时的局部细分也不增加物理格。
   - **ML（多层网格）用于提高局部分辨率。** 例如宿主可在通道出口附近放置更细的物理网格，以分辨变化较快的场。相邻层要声明整数加密比和覆盖范围，覆盖一个父格时须含齐它的直接子格。
   - **MG（多重网格）用于加速方程求解。** 求解器可以在更粗的网格上低成本地修正细网格上的长波误差。M02 在同一 ML 层内粗化连通图，保留粗体与粗面对应的细体和细面。物理网格保持不变。

   .. rubric:: 跨层邻接

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/levels.svg
      :align: center
      :width: 800px
      :alt: 霍尔出口下方为 ML2，上方为 ML0，红线表示两层相接的出口。

      三层霍尔 C++ 算例。左图按真实 r、z 尺度画材料，蓝色为等离子体。右图按层着色，展开展示整周扇区，行高仅供排版。红线是出口 z=25 mm。

   从最细层往回处理。粗层被覆盖的部分继承细图，未覆盖部分在本层分析。图中 ML1 覆盖 0–25 mm，ML2 又覆盖 12.5–25 mm。出口上方的活动体来自 ML0，下方来自 ML2。ML1 保留拼接来源。取出口通道 :math:`35<r<50` mm，四个粗扇区各对上四个细扇区，形成 16 片同材开口。内外两段壁面另有 32 片 EB。

   跨层的共用面片可能是开口，也可能是 EB。``interface_pieces()`` 用于读活动两侧。有关立即细层面和中间层的不同查询见 :ref:`层级接口 <m02-levels-zh>`。支持的覆盖布局随网格类型而异，不能从单层成功推断任意局部加密都可用。

   .. rubric:: 粗格内的同材分区

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/mg.svg
      :align: center
      :width: 800px
      :alt: 两层三列细格通过纵向同材开口合并为一个粗格中的三个体。

      粗化示意。只沿父格内部的同材开口合并。中间蓝色列隔开左右两块壁材，粗格仍有 W₁、P、W₂ 三个体。

   限制在每个目标父格内找连通分量。若两块壁材需要绕出父格才能相通，就保留两个体。细图已经识别出的内部封闭区域在粗化后也要保留。这沿用了 :ref:`Day 等的连通图粗化思想 <m02-references-zh>`。

   三层霍尔示例把 ML0 的 :math:`3\times4\times2` 个网格粗化到一个 MG 格。程序在原式求值预算为零的条件下得到三个体。这个检查直接验证了粗化使用已有图的来源。

   .. rubric:: 粗细层之间的矩继承与汇总

   将一个父体 :math:`P` 的直接子体记为 :math:`j`，体积分别为 :math:`V_j`，横向展开中心为 :math:`c_j`。父体中心为 :math:`c_P`。零次矩可以直接相加，一阶矩还要补上各子体相对父中心的偏移。

   .. math::

      \begin{aligned}
      V_P &= \sum_j V_j,\\
      M_P^{100} &= \sum_j \left[M_j^{100}+(c_j-c_P)V_j\right].
      \end{aligned}

   更高次按 :doc:`二项式平移 <moments>`。合并外表面时还要统一法向，父体内部的两侧关联相消。被覆盖的父体从直接子体继承，未覆盖的体在本层计算。于是可以遍历全部活动体，也可以在包含全部继承量的粗图上求和，两种计数方式任选其一。

   .. container:: m02-level-lab

      霍尔算例有 132 个活动格，ML0、ML1、ML2 各贡献 12、24、96 格。一个 MG 格中的等离子体来自 52 格，内外壁各来自 40 格。

   按 ``hall_levels_example`` 的导出结果统计。切换层号查看各层仍在使用的格子，选择 MG 查看三个粗体各自的来源。图中数字是来源格数，物理体积还要读矩表。

   .. rubric:: 霍尔通道的跨层矩查询

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_moments.cpp
      :language: cpp
      :start-at: const auto ml =
      :end-at: const auto mg =
      :dedent: 4

   - ``ml.level(0)`` 给出已接收细层贡献的正式层。第二次调用把它合到相应的 MG 目标图。遍历粗图，按材料筛选等离子体，再查 ``mg.rz_volume(body.id)``。
   - 在 ``ml.topology().interface_pieces()`` 中选出出口的 16 个普通开口。用同一行号读取 ``ml.rz_interface_piece(i)``，得到出口面积矩。
   - 对等离子体与壁材的活动界面，查 ``ml.rz_active_face(face.origin)``。乘等离子体侧的 ``sigma`` 得到外向法向矩。三类结果都先移到共同原点再累加。

   **小测**　只看最细层能否得到全部等离子体体积？不能。出口以上由 ML0 直接提供，出口以下还包含未被 ML2 覆盖的 ML1 区域。

   下一步看 :doc:`边界变化后怎样更新几何 <level-set>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Local subdivision, ML refinement and MG coarsening

   - **Local subdivision resolves geometry.** For example, splitting an edge temporarily can isolate two nearby crossings. The results still belong to the original physical cell. Local subdivisions for quadrature also leave the physical mesh unchanged.
   - **ML (mesh levels) improves spatial resolution.** The host can place finer physical cells near a channel exit to resolve rapidly varying fields. Each adjacent pair declares integer refinement ratios and coverage. A covered parent must have all its immediate children.
   - **MG (multigrid) accelerates equation solves.** A solver can correct long-wavelength errors on a coarser grid at lower cost. M02 coarsens the graph within one ML level and keeps links from coarse fragments and faces to their fine sources. The physical mesh stays unchanged.

   .. rubric:: Neighbors across levels

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/levels.svg
      :align: center
      :width: 800px
      :alt: ML2 below and ML0 above the Hall exit meet along the red line.

      C++ Hall example. Left, physical r and z scales, with plasma in blue. Right, colors distinguish levels. Unwrapped sectors span a full turn. Row heights are schematic. Red marks z=25 mm.

   Work back from the finest level. Inherit the graph where a finer level covers the mesh and analyze the remaining region on its own level. ML1 covers 0–25 mm. ML2 covers 12.5–25 mm. At the exit the active regions come from ML0 above and ML2 below, with ML1 retained as provenance. In the channel :math:`35<r<50` mm, four coarse sectors each meet four fine sectors, giving 16 opening pieces. The two wall bands contribute another 32 EB pieces.

   A cross-level piece can be an opening or an EB. Read the active neighbors with ``interface_pieces()``. See the :ref:`hierarchy API <m02-levels-en>` for immediate fine faces and intervening levels. Supported coverage layouts depend on the mesh type. Single-level success alone cannot establish arbitrary refinement support.

   .. rubric:: Separate regions of one material in a coarse cell

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/mg.svg
      :align: center
      :width: 800px
      :alt: Six fine cells in three columns merge into three fragments in one coarse cell.

      Coarsening sketch. Merge through same-material openings inside the parent. The central blue column separates two wall regions. W₁, P and W₂ survive.

   Find connected components inside each target parent. If the wall regions need to leave that parent to connect, keep both. Enclosed regions already represented on the fine graph survive coarsening. See the :ref:`graph coarsening approach of Day et al. <m02-references-en>`.

   The Hall example coarsens :math:`3\times4\times2` cells of ML0 into one MG cell. It obtains three fragments with an evaluation budget of zero for the original functions. This directly tests inheritance from the existing graph.

   .. rubric:: Moment inheritance and aggregation across levels

   Let :math:`j` index the immediate children of a parent fragment :math:`P`. Write :math:`V_j` for their volumes, :math:`c_j` for their x centers and :math:`c_P` for the parent x center. Volumes add directly. First moments also require the displacement of each child center.

   .. math::

      \begin{aligned}
      V_P &= \sum_j V_j,\\
      M_P^{100} &= \sum_j \left[M_j^{100}+(c_j-c_P)V_j\right].
      \end{aligned}

   Use :doc:`binomial translation <moments>` for higher degrees. Align normal orientations when merging exterior faces. Incidences internal to a parent cancel. A covered fragment inherits from its immediate children. Uncovered fragments are computed locally. Sum either the active fragments or a coarse graph containing all inherited contributions. Use one accounting method throughout.

   .. container:: m02-level-lab

      The Hall example has 132 active cells, with 12, 24 and 96 from ML0, ML1 and ML2. The MG plasma fragment draws on 52 cells and each wall draws on 40.

   Counts come from ``hall_levels_example``. Select a level to see which cells remain active or choose MG to trace the three coarse fragments. These numbers count source cells. Read the moment rows for physical volumes.

   .. rubric:: Moment queries across the Hall channel hierarchy

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_moments.cpp
      :language: cpp
      :start-at: const auto ml =
      :end-at: const auto mg =
      :dedent: 4

   - ``ml.level(0)`` returns a formal level that includes contributions from finer levels. The second call aggregates it onto the matching MG target. Select plasma fragments on the coarse graph and read ``mg.rz_volume(body.id)``.
   - Select the 16 open outlet pieces in ``ml.topology().interface_pieces()``. Read ``ml.rz_interface_piece(i)`` at the same indices for outlet area moments.
   - For active plasma–wall interfaces read ``ml.rz_active_face(face.origin)``. Apply the plasma side's ``sigma`` to orient the normal moments outward. Translate all three families to a common origin before adding.

   **Quick quiz.** Does the finest level contain all the plasma? ML0 supplies the region above the outlet. Below it, part of ML1 also remains uncovered by ML2.

   Next, :doc:`update the geometry when a boundary changes <level-set>`.

.. include:: contributors.inc

.. 2026-12-28 13:52 +0800 | Kunpeng Zhong | edit (Codex-assisted)

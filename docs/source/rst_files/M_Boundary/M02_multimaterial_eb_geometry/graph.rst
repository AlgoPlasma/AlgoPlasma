06. Connectivity Graph
======================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 材料体与面的关联

   用一个节点代表一个 fragment。对每张物理面，记录它的角色、实际覆盖范围及相邻体。沿普通开口可以追踪同一材料，跨过 EB 就能查到另一侧材料。外边界的另一侧为空。查询“哪些区域相通”时只沿普通开口走。

   设 :math:`N_o`、:math:`N_e`、:math:`N_b` 分别为内部普通开口数、内部 EB 数和外边界面数。在这三类面覆盖全部面的图中，有

   .. math::

      \begin{aligned}
      N_\mathrm{face} &= N_o+N_e+N_b,\\
      N_\mathrm{incidence} &= 2(N_o+N_e)+N_b.
      \end{aligned}

   例如 :doc:`上一章 <topology>` 的图只画了五张普通开口。做上述检查时还要加上十张 EB 及所有外边界面。两种计数能检查部分遗漏，具体是哪两块材料相接还要核对每张面的两侧。

   .. container:: m02-graph-lab

      例如选右格的 B6。开口 13 连到 B1，开口 14 连到 B2。EB 面 3 和 9 分别连到 A5 和 D8。

   按 :doc:`两格四材料算例 <validation>` 导出的体、面编号绘制。选一个材料体，沿蓝线看能直接通过的开口，沿橙色虚线看接触的异材。这里只画选中体的格内界面和跨格开口，省略外边界。编号只对应本次建图。

   .. rubric:: 规则体与规则面

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/compact.svg
      :align: center
      :width: 800px
      :alt: 规则邻接由坐标恢复，切割格保留额外信息。

      存储原理示意。左图从一个规则格按索引找到邻居。中图红框内同时有 P₂ 和壁材。右图选出 P₂ 的两条关联，一张通往 P₁ 的开口和一张接触 W 的 EB。

   **规则体** 的整个格内只有一个连续材料区域。**规则面** 的范围、角色、方向和两侧都能由宿主网格和邻接规则恢复。两项需要分别判断。两个完整的格子也可能在共享格面恰好发生材料变化，此时要保留 EB 语义。

   .. rubric:: 紧凑图与完整快照

   M02 提供两种建图结果。选择入口时，先看需要查询哪些几何信息。

   - **紧凑图** 按网格索引和邻接规则现场给出规则格的邻居，在切割区保存重建材料体和面所需的数据。适合在大网格上遍历材料体和面，目前支持部分非周期、全域、单层的三维笛卡尔网格算例。
   - **完整快照** 显式保存材料体、面、边、点及它们的关联。需要逐条检查边和点的归属时，可从快照直接查询。

   两个入口支持的几何条件各有不同。选定入口后，请核对 :ref:`适用范围 <m02-support-zh>`。

   .. rubric:: 紧凑图查询

   - **找体**　``fragments_at(cell)`` 返回格内材料体。材料名可能重复，用本图中的地址区分。
   - **逐体找邻居**　``for_each_incident`` 给出面和当前侧编号。对侧为空时是外边界。需要向外方向时按侧别换号。
   - **逐面统计**　``for_each_face`` 对一张物理面访问一次。保留同一对体之间的不同开口。
   - **在点上查询**　``locate`` 查询给定格内命中的体闭包与有限面。在交线上可能同时命中多个体。不要只取第一个。

   这些是紧凑图的读法。地址随图生效，回调内的面引用只在回调期间使用。网格、规则或几何变化后，重新建图并绑定关联数据。

   .. rubric:: 单格算例中的面与关联计数

   对照 :doc:`单格示例 <examples>`，先逐面数出 1 张 EB，再逐体得到 4 和 7 条关联。``graph.statistics()`` 可以读取整图计数。

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp
      :language: cpp
      :start-at: std::size_t embedded = 0;
      :end-at: const auto& stats = graph.statistics();
      :dedent: 4

   **把图上的标识带到矩表。** 紧凑图用 ``volume(body.address)``、``face(face.key)``，完整快照用 ``volume(body.id)`` 和 ``face(face.id)``。同一次建图中，即使材料相同、邻居相同，也要逐个保留不同的体和面。每次查询都先检查返回结果。

   下一步看 :doc:`用一行矩求体积、质心和面积 <moments>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Fragments and incident faces

   Represent each fragment by a node. Each physical face has a role, a finite extent and adjoining regions. Follow ordinary openings to trace a material, or inspect the opposite side of an EB to identify its neighbor. A domain boundary has no opposite fragment. For same-material connectivity follow only the ordinary openings.

   Let :math:`N_o`, :math:`N_e` and :math:`N_b` count internal openings, internal EB faces and exterior faces. If these exhaust the faces, then

   .. math::

      \begin{aligned}
      N_\mathrm{face} &= N_o+N_e+N_b,\\
      N_\mathrm{incidence} &= 2(N_o+N_e)+N_b.
      \end{aligned}

   The :doc:`previous diagram <topology>` shows only five ordinary openings. Include the ten EB faces and all exterior faces before applying this check. Counts reveal some omissions. Verify the actual endpoints to detect incorrect pairings.

   .. container:: m02-graph-lab

      Selecting B6 on the right gives openings 13 and 14 to B1 and B2. EB faces 3 and 9 lead to A5 and D8.

   Fragment and face identifiers come from the :doc:`four-material example <validation>`. Select a fragment. Follow blue openings to reachable neighbors and dashed orange edges to other materials. Only openings and interfaces incident on the selection are shown. Exterior faces are omitted. The numbers belong to this graph.

   .. rubric:: Regular cells and faces

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/compact.svg
      :align: center
      :width: 800px
      :alt: Index-based adjacency and a cut cell with local records.

      Storage sketch. Left, apply index offsets on a regular grid. The outlined cell contains P₂ and wall material. Right, two selected incidences of P₂ show an opening to P₁ and an EB against W.

   A **regular volume** has one connected material throughout the cell interior. A **regular face** has extent, role, orientation and sides recoverable from mesh and adjacency rules. Check these separately. Even two full cells can meet exactly at a material interface, which must retain its EB role.

   .. rubric:: Compact graph and full snapshot

   Choose between two graph representations based on the geometry you need to query.

   - A **compact graph** derives regular neighbors from mesh indices and adjacency rules on demand. It keeps enough local data to recover fragments and faces in cut regions. This suits large traversals and currently covers selected nonperiodic, full-domain, single-level Cartesian3 cases.
   - A **full snapshot** explicitly stores fragments, faces, edges, vertices and their incidences. Use it to inspect individual edges and vertices and the entities that use them.

   Each builder has its own geometric requirements. Check the :ref:`supported cases <m02-support-en>` for the entry point you choose.

   .. rubric:: Compact graph queries

   - **Find fragments.** ``fragments_at(cell)`` lists regions in a cell. Material labels can repeat. Use addresses from the current graph.
   - **Visit neighbors.** ``for_each_incident`` supplies a face and current side index. An empty opposite side indicates an exterior face. Apply the side sign for outward orientation.
   - **Count faces.** ``for_each_face`` visits each physical face once. Preserve separate openings even if the endpoints coincide.
   - **Locate a point.** ``locate`` finds incident closures and finite faces in the given cell. Multiple closures can meet along an intersection. Inspect all hits.

   Addresses belong to their graph and callback face references last only for that callback. Rebuild the graph and rebind dependent data after changing the mesh, rules or geometry.

   .. rubric:: Face and incidence counts in one cell

   In the :doc:`single-cell example <examples>` the face loop finds one EB. The fragment loop finds four and seven incidences. Use ``graph.statistics()`` for graph-wide counts.

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp
      :language: cpp
      :start-at: std::size_t embedded = 0;
      :end-at: const auto& stats = graph.statistics();
      :dedent: 4

   **Carry graph identities into the table.** Use ``volume(body.address)`` and ``face(face.key)`` on a compact graph, or ``volume(body.id)`` and ``face(face.id)`` on a full snapshot. Keep distinct fragments and faces even when material names and neighbors coincide. Check each query result before using it.

   Next, :doc:`read volume, centroid and area from moments <moments>`.

.. include:: contributors.inc

.. 2026-12-28 13:52 +0800 | Kunpeng Zhong | edit (Codex-assisted)

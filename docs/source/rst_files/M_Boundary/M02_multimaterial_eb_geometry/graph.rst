05. Connectivity Graph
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

      N_\mathrm{face}=N_o+N_e+N_b,\qquad N_\mathrm{incidence}=2(N_o+N_e)+N_b.

   例如 :doc:`上一章 <topology>` 的图只画了五张普通开口。做上述检查时还要加上十张 EB 及所有外边界面。两种计数能检查部分遗漏，具体是哪两块材料相接还要核对每张面的两侧。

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

   两个入口支持的几何条件各有不同。选定入口后，请核对 :doc:`适用范围 <reference>`。

   .. rubric:: 紧凑图查询

   - **找体**　``fragments_at(cell)`` 返回格内材料体。材料名可能重复，用本图中的地址区分。
   - **逐体找邻居**　``for_each_incident`` 给出面和当前侧编号。对侧为空时是外边界。需要向外方向时按侧别换号。
   - **逐面统计**　``for_each_face`` 对一张物理面访问一次。保留同一对体之间的不同开口。
   - **在点上查询**　``locate`` 查询给定格内命中的体闭包与有限面。在交线上可能同时命中多个体。不要只取第一个。

   这些是紧凑图的读法。地址随图生效，回调内的面引用只在回调期间使用。网格、规则或几何变化后，重新建图并绑定关联数据。

   下一步看 :doc:`柱坐标和不同网格层如何相接 <hierarchy>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Fragments and incident faces

   Represent each fragment by a node. Each physical face has a role, a finite extent and adjoining regions. Follow ordinary openings to trace a material, or inspect the opposite side of an EB to identify its neighbor. A domain boundary has no opposite fragment. For same-material connectivity follow only the ordinary openings.

   Let :math:`N_o`, :math:`N_e` and :math:`N_b` count internal openings, internal EB faces and exterior faces. If these exhaust the faces, then

   .. math::

      N_\mathrm{face}=N_o+N_e+N_b,\qquad N_\mathrm{incidence}=2(N_o+N_e)+N_b.

   The :doc:`previous diagram <topology>` shows only five ordinary openings. Include the ten EB faces and all exterior faces before applying this check. Counts reveal some omissions. Verify the actual endpoints to detect incorrect pairings.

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

   Each builder has its own geometric requirements. Check the :doc:`supported cases <reference>` for the entry point you choose.

   .. rubric:: Compact graph queries

   - **Find fragments.** ``fragments_at(cell)`` lists regions in a cell. Material labels can repeat. Use addresses from the current graph.
   - **Visit neighbors.** ``for_each_incident`` supplies a face and current side index. An empty opposite side indicates an exterior face. Apply the side sign for outward orientation.
   - **Count faces.** ``for_each_face`` visits each physical face once. Preserve separate openings even if the endpoints coincide.
   - **Locate a point.** ``locate`` finds incident closures and finite faces in the given cell. Multiple closures can meet along an intersection. Inspect all hits.

   Addresses belong to their graph and callback face references last only for that callback. Rebuild the graph and rebind dependent data after changing the mesh, rules or geometry.

   Next, :doc:`cylindrical and multilevel grids <hierarchy>`.

.. 2026-12-21 10:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-21 13:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)

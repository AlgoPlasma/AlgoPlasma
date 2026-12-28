C++ API Quick Reference
=======================

.. toctree::
   :hidden:
   :maxdepth: 1
   :titlesonly:

   implicit-input
   affine-v1
   finite-geometry
   curve-view
   numeric-context
   parallel
   generated

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   从已有的材料规则、拓扑图或层级出发，按任务选择调用。完整的参数类型、返回类型和重载见 :doc:`C++ 声明 <generated>`。

   :ref:`选择建图入口 <m02-build-zh>` · :ref:`查询物理矩 <m02-query-zh>` · :ref:`多层与粗化 <m02-levels-zh>` · :ref:`适用范围 <m02-support-zh>` · :ref:`节点输入 <m02-nodes-zh>` · :ref:`诊断 <m02-status-zh>`

   .. _m02-build-zh:

   .. rubric:: 从输入到拓扑图

   以下接口位于 ``algoplasma::geometry::implicit``。对 :doc:`v2 材料规则 <implicit-input>` 调用 ``check(input)``，成功后取出 ``CheckedDefinition``，下文记为 ``def``。``req`` 是 ``MaterialTopologyRequest``，``options`` 是 ``MaterialTopologyOptions``。已有二维仿射输入沿用 :doc:`v1 接口 <affine-v1>`。

   - **查体和邻居。** 对单层、非周期的 Cartesian3 全域，调用 ``build_material_topology(def, req, ConnectivityOnly{})``。返回的 ``MaterialConnectivity`` 用 ``fragments_at(cell)`` 列出格内的体，用 ``for_each_incident(body.address, visit)`` 遍历某个体的面关联。
   - **查显式面、曲线和点。** 调用 ``build_material_topology(def, req)``。先检查返回值 ``built``，再确认 ``built.value->snapshot`` 有值。由快照读 ``cells()``、``fragments()``、``faces()``、``features()`` 和 ``incidences()``。部分单源分析还可单独调用 ``build_implicit_topology``。
   - **接入柱网格。** 调用 ``build_material_topology(def, grid, options)``，同样检查快照。十进制格边用 ``CylindricalGridView``，连续浮点数组用 ``CylindricalBinaryGridView``。整周均分可用 ``FullTurnUniformSectors``。调用期间保持宿主数据有效。见 :doc:`柱网格约定 <cylindrical>`。
   - **查询面上的点。** 用 :doc:`有限面与法向 <finite-geometry>` 判断点是否在实际面片内，用 :doc:`曲线与端点 <curve-view>` 区分参数缝和真实端点。

   :download:`单格程序 <../../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp>` 中的 ``sphere`` 和 ``double_cap`` 分别演示紧凑图和完整快照。见 :doc:`编译与运行 <examples>`。

   .. _m02-query-zh:

   .. rubric:: 从已有图查询体积、面积和高阶矩

   包含头文件 :download:`algoplasma/geometry/moments.hpp <../../../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/moments.hpp>`。在 ``graph`` 上准备一次物理矩，随后沿 ``geometry.topology()`` 遍历。下面的 ``body`` 和 ``face`` 来自同一张紧凑图。``checked`` 是 :download:`单格物理矩示例 <../../../../../examples/M02_multimaterial_eb_geometry/material_moments_getting_started.cpp>` 中检查并取出 ``Result`` 值的辅助函数。

   .. code-block:: cpp

      MomentRequest degrees;
      degrees.xyz = MomentDegrees{2, 2, 1};
      const auto geometry = checked(prepare_moments(graph, degrees));

      const auto v = checked(geometry.volume(body.address));
      const auto s = checked(geometry.face(face.key));
      const double volume = checked(v.at({}));
      const double area = checked(s.area({}));
      const double mxx = checked(v.at({2, 0, 0}));

   ``v.center()`` 和 ``s.center()`` 分别给出体和面的展开中心。``mxx`` 是 :math:`\int_V (x-c_x)^2\,dV`，其中 :math:`c_x` 来自 ``v.center()[0]``。``s.normal({})`` 返回沿面参考方向积分的法向量。查询时使用原图上的标识。换图后重新获取标识。

   .. list-table::
      :class: m02-identities
      :header-rows: 1

      * - 输入
        - 体行
        - 面行
      * - ``MaterialConnectivity``
        - ``volume(body.address)``
        - ``face(face.key)``
      * - ``ImplicitTopologySnapshot``
        - ``volume(body.id)``
        - ``face(face.id)``
      * - ``HierarchyLevel``
        - ``volume(body.id)``
        - ``face_at(row)``
      * - ML 活动连接
        - 由活动端所属层查询
        - ``interface_piece(i)``

   - **次数。** ``MomentDegrees`` 依次指定体、面积、法向矩的总次数上限，各取 0–8。:doc:`XYZ 矩 <moments>` 默认取 ``{3,3,2}``。在单图或正式层上用 ``request()`` 核对次数，用 ``report()`` 查看准备开销。
   - **轴对称。** 需要 :doc:`RZ 矩 <cylindrical>` 时设置 ``degrees.rz``，只取 RZ 时再调用 ``degrees.xyz.reset()``。使用 ``rz_volume`` 和 ``rz_face`` 查询，正式层的 ``rz_face`` 接收面行号。非轴对称构型使用 XYZ 矩。

   .. _m02-levels-zh:

   .. rubric:: 多层网格与粗化

   - **ML 层图。** ``build_ml_material_topology(def, grids, coverage, options)`` 按宿主层号递增接收网格，相邻两层之间给一份覆盖。为整套层图准备矩后，先用 ``level(ml)`` 取正式层，再按上表查询。
   - **ML 活动面。** 图上 ``interface_pieces()`` 的行号 ``i`` 对应 ``interface_piece(i)`` 或 ``rz_interface_piece(i)``。用 ``intermediate_sources(i)`` 查两侧之间被覆盖的层。柱网格上已索引的活动材料面还可用 ``active_face(face.origin)`` 或 ``rz_active_face(face.origin)`` 查询。
   - **MG 粗化。** 用 ``coarsen_material_topology`` 和整数粗化比生成目标图。支持 ``immediate_face_sources(row)`` 的粗图可查直接细面和覆盖范围。用 ``prepare_moments(prepared, target)`` 绑定 MG0 或向上粗化一级，目标图必须来自对应的源图。

   :doc:`多层网格教程 <hierarchy>` · :download:`三层霍尔通道程序 <../../../../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp>`

   .. _m02-support-zh:

   .. rubric:: 建图与积分的适用范围

   **紧凑图。** 支持可确认的同材块、部分可分离截面和满足条件的二次曲面。二次路径要求三个坐标方向都参与，零面两侧材料不同。可加二次式可逐轴检查极值。``min`` 或 ``max`` 包络要求分支共用同一正定二次部，并通过局部分区和辅助单形顶点的严格符号检查。交会处可查单侧方向，折痕上没有唯一法向。紧凑图不分配独立的曲线或点 ID。见 :download:`material_connectivity.hpp <../../../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/material_connectivity.hpp>`。

   **笛卡尔网格积分。** 支持规则箱、平面多边形、部分可分离二次曲面、共二次部包络、混合二次高度图、部分三次或谐波高度图，以及保留有效面片的分段结构。相交曲面需保留真实交线的有限范围和两侧归属。

   **柱网格积分。** 旋转母线可以是线段、二次图、圆弧或已分支的径向谐波。横向平面可以穿过端面。偏心旋转椭球要求周向均分为 1、2、4 或 8 个扇区，且分区角点不能落在曲面上。横向鞍面、三次或单谐波高度图另有各自的分片条件。轴上零面积接触不产生新面，整周接缝保留两次关联。

   .. _m02-nodes-zh:

   .. rubric:: 节点输入约定

   :doc:`更新快照 <level-set>` 时，``NodalLevelSet`` 用一个有限实数场区分两种材料，参考方向从负侧指向正侧。网格、层和版本须匹配。笛卡尔紧凑入口读取完整非周期基础网格的节点，k 最快，不含 halo。整周轴对称输入按 r、z 存储，z 最快。Geometry 作分片线性插值。用 ``project_level_set`` 投影受支持的单源双材料定义后，仍需检查新几何。

   .. _m02-status-zh:

   .. rubric:: 返回值与诊断

   1. ``Result`` 失败时读 ``diagnostics``，成功后才取 ``value``。输入阶段先核对重复定义、未定义符号与材料规则冲突。
   2. 完整快照入口若未给出 ``snapshot``，从 ``failures`` 查找失败阶段、格子和原因。区分不支持的结构、局部未能判定与预算耗尽。``maximum_local_depth`` 限制局部拓扑分析深度，节点、记录、求值和比较各有独立预算。
   3. 单独检查 ``prepare_moments`` 的结果。核对积分所需的有限面片和矩次数。矩积分的细分深度由 ``MomentRequest::maximum_depth`` 控制。

   :doc:`数值上下文 <numeric-context>` · :doc:`并行与预算 <parallel>` · :doc:`算例与验证 <validation>` · :doc:`测试指南 </tests/014_boundary/M02_multimaterial_eb_geometry/index>`

.. container:: ap-lang ap-lang-en m02-lesson

   Start with your material rules, graph or hierarchy and choose a call by task. See the :doc:`C++ declarations <generated>` for parameter types, return types and overloads.

   :ref:`Build a graph <m02-build-en>` · :ref:`Read moments <m02-query-en>` · :ref:`ML and MG <m02-levels-en>` · :ref:`Supported cases <m02-support-en>` · :ref:`Nodal input <m02-nodes-en>` · :ref:`Diagnostics <m02-status-en>`

   .. _m02-build-en:

   .. rubric:: From input to graph

   These calls use ``algoplasma::geometry::implicit``. For :doc:`v2 material rules <implicit-input>`, call ``check(input)`` and take the ``CheckedDefinition`` from a successful result. Below, ``def`` is that definition, ``req`` is a ``MaterialTopologyRequest`` and ``options`` holds the ``MaterialTopologyOptions``. Existing planar affine inputs use the :doc:`v1 API <affine-v1>`.

   - **Find fragments and neighbors.** For a single full, nonperiodic Cartesian3 domain, call ``build_material_topology(def, req, ConnectivityOnly{})``. The resulting ``MaterialConnectivity`` lists a cell's fragments with ``fragments_at(cell)`` and visits a fragment's face incidences with ``for_each_incident(body.address, visit)``.
   - **Access explicit faces, curves and points.** Call ``build_material_topology(def, req)``. Check the result ``built``, then check ``built.value->snapshot``. The snapshot exposes ``cells()``, ``fragments()``, ``faces()``, ``features()`` and ``incidences()``. Selected single-source analyses can also use ``build_implicit_topology``.
   - **Use a cylindrical mesh.** Call ``build_material_topology(def, grid, options)`` and check the snapshot as above. Use ``CylindricalGridView`` for decimal edges and ``CylindricalBinaryGridView`` for contiguous floating-point arrays. For uniform sectors over a full turn, use ``FullTurnUniformSectors``. Keep host data alive during the call. See :doc:`mesh conventions <cylindrical>`.
   - **Locate a point on a face.** See :doc:`finite faces and normals <finite-geometry>` for membership in a bounded patch and :doc:`curves and endpoints <curve-view>` to distinguish chart seams from physical endpoints.

   Compare ``sphere`` and ``double_cap`` in the :download:`one-cell program <../../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp>` for the compact graph and full snapshot. See :doc:`build and run instructions <examples>`.

   .. _m02-query-en:

   .. rubric:: Volume, area and higher moments on an existing graph

   Include :download:`algoplasma/geometry/moments.hpp <../../../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/moments.hpp>`. Prepare once on ``graph`` and traverse ``geometry.topology()``. Here ``body`` and ``face`` come from the same compact graph. The :download:`one-cell moment example <../../../../../examples/M02_multimaterial_eb_geometry/material_moments_getting_started.cpp>` defines ``checked``, a helper that checks a ``Result`` and extracts its value.

   .. code-block:: cpp

      MomentRequest degrees;
      degrees.xyz = MomentDegrees{2, 2, 1};
      const auto geometry = checked(prepare_moments(graph, degrees));

      const auto v = checked(geometry.volume(body.address));
      const auto s = checked(geometry.face(face.key));
      const double volume = checked(v.at({}));
      const double area = checked(s.area({}));
      const double mxx = checked(v.at({2, 0, 0}));

   ``v.center()`` and ``s.center()`` give the volume and face expansion centers. The second moment ``mxx`` is :math:`\int_V (x-c_x)^2\,dV` with :math:`c_x` from ``v.center()[0]``. The value of ``s.normal({})`` is the integral of the reference normal over the face. Use identifiers from the original graph and obtain fresh ones when the graph changes.

   .. list-table::
      :class: m02-identities
      :header-rows: 1

      * - Input
        - Volume row
        - Face row
      * - ``MaterialConnectivity``
        - ``volume(body.address)``
        - ``face(face.key)``
      * - ``ImplicitTopologySnapshot``
        - ``volume(body.id)``
        - ``face(face.id)``
      * - ``HierarchyLevel``
        - ``volume(body.id)``
        - ``face_at(row)``
      * - Active ML connection
        - Use the active endpoint's level
        - ``interface_piece(i)``

   - **Degrees.** ``MomentDegrees`` sets maximum total degrees for volume, area and normal moments, in that order. Each accepts 0–8. :doc:`XYZ moments <moments>` default to ``{3,3,2}``. On a single graph or formal level, check the degrees with ``request()`` and the preparation cost with ``report()``.
   - **Axial symmetry.** Set ``degrees.rz`` for :doc:`RZ moments <cylindrical>`. Call ``degrees.xyz.reset()`` for RZ alone. Use ``rz_volume`` and ``rz_face`` for lookup. On a formal level ``rz_face`` takes a face row. Use XYZ moments for non-axisymmetric geometry.

   .. _m02-levels-en:

   .. rubric:: Mesh levels and coarsening

   - **ML levels.** Pass grids to ``build_ml_material_topology(def, grids, coverage, options)`` in increasing host level order, with coverage for each adjacent pair. After preparing moments for the hierarchy, get the formal level with ``level(ml)`` and use the table above.
   - **Active ML faces.** Row ``i`` of the graph's ``interface_pieces()`` maps to ``interface_piece(i)`` or ``rz_interface_piece(i)``. Use ``intermediate_sources(i)`` to find covered levels between active sides. For indexed active material faces on cylindrical meshes, use ``active_face(face.origin)`` or ``rz_active_face(face.origin)``.
   - **MG coarsening.** Build a target with ``coarsen_material_topology`` and integer ratios. Where available, ``immediate_face_sources(row)`` returns the immediate fine faces and their extents. Use ``prepare_moments(prepared, target)`` to bind MG0 or coarsen one step. The target must derive from the corresponding source graph.

   :doc:`Hierarchy tutorial <hierarchy>` · :download:`Three-level Hall channel example <../../../../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp>`

   .. _m02-support-en:

   .. rubric:: Supported graphs and integration regions

   **Compact graph.** Supported cases include proven uniform blocks, selected separable sections and qualifying quadrics. Quadratic paths require all three axes and distinct materials on either side. Additive quadratics allow axis-by-axis extrema checks. A ``min`` or ``max`` envelope requires a common positive definite quadratic part, verified local partitions and strict signs at auxiliary simplex vertices. Junctions can expose one-sided directions. A crease has no unique normal. The compact graph assigns no separate curve or point IDs. See :download:`material_connectivity.hpp <../../../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/material_connectivity.hpp>`.

   **Cartesian integration.** Supported cases include boxes, planar polygons, selected separable quadrics, envelopes with a common quadratic part, mixed quadratic heights, selected cubic and harmonic heights and piecewise geometry with retained active patches. Intersecting surfaces need finite shared traces and known owners on both sides.

   **Cylindrical integration.** A generating curve can be a segment, a quadratic graph, a circular arc or a radial harmonic with certified branches. Transverse planes may cross the end caps. An off-axis spheroid requires 1, 2, 4 or 8 uniform sectors and excludes exact hits at partition corners. Transverse saddle, cubic and single-harmonic heights have separate subdivision conditions. Zero-area axis contacts introduce no face. Both incidences survive at a full-turn seam.

   .. _m02-nodes-en:

   .. rubric:: Nodal input conventions

   For a :doc:`new snapshot <level-set>`, ``NodalLevelSet`` uses one finite scalar field for two materials with reference direction from negative to positive. Match the grid, level and version. Use all nodes of the full nonperiodic base mesh for Cartesian compact input, k fastest, without halos. Full-turn axisymmetric input uses r, z order with z fastest. Geometry uses piecewise linear interpolation. Check the new geometry after projecting a supported single-source, two-material definition with ``project_level_set``.

   .. _m02-status-en:

   .. rubric:: Return values and diagnostics

   1. Read ``diagnostics`` on a failed ``Result``. Access ``value`` only on success. For input errors check duplicate declarations, undefined symbols and conflicting rules.
   2. If the full builder returns no ``snapshot``, inspect ``failures`` for the stage, cell and cause. Distinguish unsupported geometry, unresolved regions and exhausted budgets. ``maximum_local_depth`` limits local topology analysis. Nodes, records, evaluations and comparisons have separate budgets.
   3. Check the result of ``prepare_moments`` separately. Verify the finite patches and requested degrees. ``MomentRequest::maximum_depth`` controls subdivision depth during integration.

   :doc:`Numerical context <numeric-context>` · :doc:`Parallel work and budgets <parallel>` · :doc:`Examples and validation <validation>` · :doc:`Test guide </tests/014_boundary/M02_multimaterial_eb_geometry/index>`

.. include:: contributors.inc

.. 2026-12-28 13:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)

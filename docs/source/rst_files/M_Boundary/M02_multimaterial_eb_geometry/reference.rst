API Reference
=============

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

   .. rubric:: 几何入口选择

   以下 v2 接口位于 ``algoplasma::geometry::implicit``。先用 ``check`` 得到 ``CheckedDefinition``。连续函数能求值、局部几何可判定、整个图能成功交付，是三个需要分别检查的条件。

   - **读入表达式与规则**　使用 :doc:`Schema v2 <implicit-input>`。已有二维仿射输入看 :doc:`Schema v1 <affine-v1>`，只在旧接口中使用它的坐标和单位约定。
   - **单层非周期 Cartesian3 全域**　只需要材料体和邻接时，先核对 ``build_material_topology(def, req, ConnectivityOnly{})`` 的支持范围。包括可确认的同材块、部分可分离截面、受支持的二次曲面和凸分支组合。见 :doc:`单格程序 <examples>`。
   - **显式实体与低维关系**　``build_material_topology(def, req)`` 返回构建结果。检查 ``snapshot`` 后读取 ``cells()``、``fragments()``、``faces()``、``features()`` 和 ``incidences()``。指定的单源分析也可用 ``build_implicit_topology``。没有自动跨入口重试的约定。
   - **柱坐标网格**　``CylindricalGridView`` 接收十进制径向、轴向格边和 ``FullTurnUniformSectors``。连续浮点数组使用 ``CylindricalBinaryGridView``。视图借用宿主数据，调用期间保持有效。见 :doc:`网格约定 <hierarchy>`。
   - **几何查询**　用 :doc:`有限面与法向 <finite-geometry>` 判断点的归属，用 :doc:`曲线与端点 <curve-view>` 找完整支撑，区分参数缝与真实端点。

   .. rubric:: 紧凑图的适用范围

   二次曲面路径要求三个坐标方向都参与，零面的两侧是不同材料。可加的二次式可以逐轴检查极值。另一类是多个分支共用同一个正定二次部分的 ``min`` 或 ``max`` 包络。四个等半径球展开后都含有相同的平方项，比较两个分支时这些项抵消，只留下平面分界。程序还须在局部检查分支分区及辅助单形顶点上的严格符号，不能只看表达式的形式。

   紧凑图可以查到交会处的单侧方向，但不给折痕指定唯一法向，也不提供独立曲线 ID 或点 ID。公开条件见 :download:`material_connectivity.hpp <../../../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/material_connectivity.hpp>`。

   .. rubric:: 层级的数据归属

   ``build_ml_material_topology(def, grids, coverage, options)`` 按宿主层号递增接收只读网格，每对相邻层提供一份覆盖。``level(ml)`` 取正式层图，``interface_pieces()`` 返回活动面片。``intermediate_sources(i)`` 记录面片两侧之间被覆盖的层。

   ``coarsen_material_topology`` 从已有图和整数比构建 MG 粗图。对提供该查询的粗图，``immediate_face_sources(row)`` 返回一张粗面对应的直接细面及覆盖信息。弯曲开口用实际有限区域查询；只有确为直边时才适合读取多边形。可对照 :download:`三层完整调用 <../../../../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp>`。

   .. rubric:: 结果与诊断

   先看 ``Result`` 是否成功，再看该入口提供的完整性状态。输入阶段核对重复定义、未定义符号与规则冲突。构建阶段区分不支持的结构、无法确认的区域与工作量耗尽。``maximum_local_depth`` 约束局部分析深度。节点、记录、求值和比较次数分别受预算约束。增加某一项不能替代另一项。

   :doc:`数值上下文 <numeric-context>` · :doc:`并行与预算 <parallel>` · :doc:`C++ 声明索引 <generated>` · :doc:`验证程序 </tests/014_boundary/M02_multimaterial_eb_geometry/index>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Geometry entry points

   The v2 calls below use ``algoplasma::geometry::implicit``. First obtain a ``CheckedDefinition`` with ``check``. Continuous evaluation, local geometric evidence and publication of a whole graph are separate checks.

   - **Expressions and rules.** Start with :doc:`schema v2 <implicit-input>`. See :doc:`schema v1 <affine-v1>` for existing planar affine input and its distinct units and coordinates.
   - **Single nonperiodic Cartesian3 domain.** For fragments and neighbors, check ``build_material_topology(def, req, ConnectivityOnly{})`` first. Supported classes include proven uniform blocks, certain separable sections, supported quadrics and convex branch combinations. See the :doc:`one-cell program <examples>`.
   - **Explicit entities and lower-dimensional relations.** For ``build_material_topology(def, req)`` check ``snapshot`` before accessing ``cells()``, ``fragments()``, ``faces()``, ``features()`` and ``incidences()``. Selected single-source analyses can also use ``build_implicit_topology``. No automatic retry across APIs is promised.
   - **Cylindrical meshes.** ``CylindricalGridView`` takes decimal radial and axial edges and ``FullTurnUniformSectors``. Use ``CylindricalBinaryGridView`` for contiguous floating-point arrays. Keep borrowed host data alive during the call. See :doc:`mesh conventions <hierarchy>`.
   - **Geometric queries.** Use :doc:`finite faces and normals <finite-geometry>` to locate a point and :doc:`curves and endpoints <curve-view>` to distinguish chart seams from physical endpoints.

   .. rubric:: Supported compact geometries

   Quadratic paths require all three axes and distinct materials on either side. Additive quadratics permit axis-by-axis extrema checks. Another class comprises ``min`` or ``max`` envelopes with one common positive definite quadratic part. Expanding four equal-radius spheres gives identical quadratic terms. Subtract two branches and those terms cancel, leaving a plane to separate them. Local branch partitions and strict signs at auxiliary simplex vertices still require verification.

   Compact queries can expose one-sided directions at a junction. They assign no single normal to a crease and expose no curve or point IDs. See the public contract in :download:`material_connectivity.hpp <../../../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/material_connectivity.hpp>`.

   .. rubric:: Hierarchy ownership

   ``build_ml_material_topology(def, grids, coverage, options)`` takes read-only grids in increasing host level order with one coverage description per adjacent pair. ``level(ml)`` retrieves the formal graph. ``interface_pieces()`` lists active pieces. ``intermediate_sources(i)`` describes the covered levels between their active sides.

   ``coarsen_material_topology`` constructs an MG graph from an existing graph and integer ratios. Where exposed, ``immediate_face_sources(row)`` returns the immediate fine faces covering one coarse face and their extents. Query curved openings on their actual finite regions. Read polygons only for straight-sided patches. See the :download:`three-level call sequence <../../../../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp>`.

   .. rubric:: Results and diagnostics

   Check the outer ``Result``, then the entry point's completeness state. Look for duplicate declarations, undefined symbols and conflicting rules at input. During construction distinguish unsupported structure, unresolved regions and budget exhaustion. ``maximum_local_depth`` bounds local analysis depth. Separate counters bound nodes, records, evaluations and comparisons. Raising one limit cannot replace another.

   :doc:`Numerical context <numeric-context>` · :doc:`Parallel work and budgets <parallel>` · :doc:`C++ declarations <generated>` · :doc:`Test guide </tests/014_boundary/M02_multimaterial_eb_geometry/index>`.

.. 2026-12-01 15:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-01 16:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-20 14:38 +0800 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-21 10:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-21 11:10 +0800 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-21 13:20 +0800 | Kunpeng Zhong | edit (Codex-assisted)

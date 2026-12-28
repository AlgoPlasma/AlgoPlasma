M02 Multi-material Embedded Boundary Geometry
=============================================

.. toctree::
   :hidden:
   :maxdepth: 1
   :titlesonly:

   M02_multimaterial_eb_geometry/overview
   M02_multimaterial_eb_geometry/examples
   M02_multimaterial_eb_geometry/materials
   M02_multimaterial_eb_geometry/analysis
   M02_multimaterial_eb_geometry/topology
   M02_multimaterial_eb_geometry/graph
   M02_multimaterial_eb_geometry/moments
   M02_multimaterial_eb_geometry/integration
   M02_multimaterial_eb_geometry/cylindrical
   M02_multimaterial_eb_geometry/hierarchy
   M02_multimaterial_eb_geometry/level-set
   M02_multimaterial_eb_geometry/implementation
   M02_multimaterial_eb_geometry/validation
   M02_multimaterial_eb_geometry/reference

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 网格中的材料分区与物理矩

   想象一个格子里有两团等离子体，中间是一片弯曲的壁材。两团等离子体在格内相通吗？每一团占了多大体积，接触了多少壁面？M02 先用 **拓扑图** 记录材料体、面和它们的连接关系，再为图中的体和面准备 **物理矩**。体积和面积就是其中的零次矩。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/workflow.svg
      :align: center
      :width: 800px
      :alt: 从已有网格和材料定义到拓扑图，再沿图查询物理矩。

      调用流程示意。P 是等离子体，W 是壁材。只查邻接时，建图即可。需要积分时，把原图交给 ``prepare_moments``，继续使用图上的体和面标识。

   .. rubric:: 三个教学算例

   1. **一个格子里的球面。** :doc:`01 数体和面 <M02_multimaterial_eb_geometry/overview>`，再 :doc:`02 跑通 C++ 示例 <M02_multimaterial_eb_geometry/examples>`，用八分之一球的体积和面积检查输出。
   2. **两个格子里的四种材料。** :doc:`03 写材料规则 <M02_multimaterial_eb_geometry/materials>`，:doc:`04 找出格内的曲面 <M02_multimaterial_eb_geometry/analysis>`，:doc:`05 拼接共享面 <M02_multimaterial_eb_geometry/topology>`，再 :doc:`06 从任意一个体出发查邻居 <M02_multimaterial_eb_geometry/graph>`。
   3. **从球面到霍尔通道。** :doc:`07 用矩积分多项式 <M02_multimaterial_eb_geometry/moments>`，:doc:`08 从边界恢复体矩 <M02_multimaterial_eb_geometry/integration>`，:doc:`09 在柱坐标下核对八次矩 <M02_multimaterial_eb_geometry/cylindrical>`，:doc:`10 沿多层网格汇总 <M02_multimaterial_eb_geometry/hierarchy>`。

   .. rubric:: 算例接入与参考资料

   - 网格由宿主提供，M02 可独立于 M01 使用。换一份边界数据时，先看 :doc:`11 更新几何快照 <M02_multimaterial_eb_geometry/level-set>`。构建未完成或结果有疑问时，查 :doc:`12 精度、开销与诊断 <M02_multimaterial_eb_geometry/implementation>`。
   - :doc:`算例与验证 <M02_multimaterial_eb_geometry/validation>` 给出可复核的结果，页末列出 :ref:`参考文献与致谢 <m02-references-zh>`。
   - :doc:`C++ 接口速查 <M02_multimaterial_eb_geometry/reference>` 按任务列出建图入口、查询物理矩所需的标识和调用示例。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Material regions and physical moments

   A curved wall separates two pockets of plasma in a cell. Can they meet inside the cell? How much volume does each occupy, and how much wall does it touch? M02 records fragments, faces and their connections in a **topology graph**. It can then prepare **physical moments** for those entities. Volume and area are the zeroth moments.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/workflow.svg
      :align: center
      :width: 800px
      :alt: From a host mesh and material definitions to a graph and its physical moments.

      API flow. P denotes plasma and W denotes wall material. Stop at the graph for connectivity. For integrals, pass the graph to ``prepare_moments`` and keep using its fragment and face identifiers.

   .. rubric:: Three worked examples

   1. **A sphere in one cell.** :doc:`01 Count fragments and faces <M02_multimaterial_eb_geometry/overview>` and :doc:`02 run the C++ examples <M02_multimaterial_eb_geometry/examples>`. Compare the output with the volume and area of one octant.
   2. **Four materials in two cells.** :doc:`03 Write the material rules <M02_multimaterial_eb_geometry/materials>`, :doc:`04 find surfaces inside a cell <M02_multimaterial_eb_geometry/analysis>`, :doc:`05 match shared faces <M02_multimaterial_eb_geometry/topology>` and :doc:`06 visit the neighbors of a fragment <M02_multimaterial_eb_geometry/graph>`.
   3. **From the sphere to a Hall channel.** :doc:`07 Integrate a polynomial <M02_multimaterial_eb_geometry/moments>`, :doc:`08 recover volume moments from the boundary <M02_multimaterial_eb_geometry/integration>`, :doc:`09 check eighth-degree moments on a cylindrical mesh <M02_multimaterial_eb_geometry/cylindrical>` and :doc:`10 combine results across levels <M02_multimaterial_eb_geometry/hierarchy>`.

   .. rubric:: Mesh integration and reference material

   - The host supplies the mesh. M02 works independently of M01. See :doc:`11 Update a geometry snapshot <M02_multimaterial_eb_geometry/level-set>` when the boundary changes and :doc:`12 Accuracy, cost and diagnostics <M02_multimaterial_eb_geometry/implementation>` to investigate a result or an incomplete build.
   - :doc:`Examples and validation <M02_multimaterial_eb_geometry/validation>` gives expected results and ends with :ref:`references and acknowledgments <m02-references-en>`.
   - The :doc:`C++ API quick reference <M02_multimaterial_eb_geometry/reference>` groups graph builders, moment queries and examples by task.

.. include:: M02_multimaterial_eb_geometry/contributors.inc

.. 2026-12-28 13:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)

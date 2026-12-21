M02 Multi-material Embedded Boundary Geometry
=============================================

.. toctree::
   :hidden:
   :maxdepth: 1
   :titlesonly:

   M02_multimaterial_eb_geometry/overview
   M02_multimaterial_eb_geometry/materials
   M02_multimaterial_eb_geometry/analysis
   M02_multimaterial_eb_geometry/topology
   M02_multimaterial_eb_geometry/graph
   M02_multimaterial_eb_geometry/hierarchy
   M02_multimaterial_eb_geometry/implementation
   M02_multimaterial_eb_geometry/examples
   M02_multimaterial_eb_geometry/validation
   M02_multimaterial_eb_geometry/reference
   M02_multimaterial_eb_geometry/sources

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 从一张曲面到一张连通图

   一张壁面穿过背景网格时，相邻格中的等离子体能从哪里通过？同一格中的两块等离子体能否绕过壁面相遇？M02 接收已有网格、隐函数和材料规则，给出每格的连通区域、普通开口、材料界面及各面的两侧。它与 M01 独立。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/workflow.svg
      :align: center
      :width: 800px
      :alt: 从网格和材料规则到只读图的流程。

      中间三列展示可利用的几何信息。程序按入口和已确认的条件选取方法。建图后可查询相邻面，未决时报告原因。

   **第一次接触 EB**，从 :doc:`单格球面算例 <M02_multimaterial_eb_geometry/overview>` 开始。**已有网格**，直接 :doc:`运行 C++ 示例 <M02_multimaterial_eb_geometry/examples>`。**想核对结果**，查看 :doc:`六组算例 <M02_multimaterial_eb_geometry/validation>`。

   .. rubric:: 阅读路线

   1. :doc:`单格与总体框架 <M02_multimaterial_eb_geometry/overview>` · :doc:`隐函数与材料 <M02_multimaterial_eb_geometry/materials>`。从球面切割单格的例子入手，学习如何用函数符号区分材料。
   2. :doc:`几何分析 <M02_multimaterial_eb_geometry/analysis>` · :doc:`拓扑构建 <M02_multimaterial_eb_geometry/topology>` · :doc:`连通图 <M02_multimaterial_eb_geometry/graph>`。理解整块排除、精确求交和局部细分如何帮助确定真实邻接。
   3. :doc:`坐标与网格层级 <M02_multimaterial_eb_geometry/hierarchy>` · :doc:`实现与性能 <M02_multimaterial_eb_geometry/implementation>`。处理轴线、粗细层交接和大网格存储。
   4. :doc:`编译与调用 <M02_multimaterial_eb_geometry/examples>` · :doc:`算例与验证 <M02_multimaterial_eb_geometry/validation>`。用 C++ 查询，按可独立核对的几何关系检验结果。

   :doc:`接口参考 <M02_multimaterial_eb_geometry/reference>` 汇总入口、条件和诊断。:doc:`文献与致谢 <M02_multimaterial_eb_geometry/sources>` 列出方法和软件来源。

   本篇覆盖静态几何。网格由宿主提供，几何矩积分、场方程、粒子更新及表面演化另行处理。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: From a surface to a connectivity graph

   Where can plasma cross a cell face? Can two pockets of plasma in the same cell reach one another around a wall? Given an existing mesh, implicit functions and material rules, M02 identifies connected regions within cells, openings, material interfaces and the regions on either side. It works independently of M01.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/workflow.svg
      :align: center
      :width: 800px
      :alt: From a host grid and material rules to a read-only graph.

      The middle row shows different sources of geometric information. Available methods depend on the entry point and the conditions that can be established. An unresolved case reports a cause. A successful graph lets you start at a region and visit its incident faces.

   **Introduction.** Start with :doc:`a sphere in one cell <M02_multimaterial_eb_geometry/overview>`. **With an existing mesh.** :doc:`Run the C++ example <M02_multimaterial_eb_geometry/examples>`. **Validation.** Compare :doc:`six worked cases <M02_multimaterial_eb_geometry/validation>`.

   .. rubric:: Reading guide

   1. :doc:`One cell and the big picture <M02_multimaterial_eb_geometry/overview>` · :doc:`Implicit geometry and materials <M02_multimaterial_eb_geometry/materials>`. Read signs and count the pieces of a cell cut by a sphere.
   2. :doc:`Geometric analysis <M02_multimaterial_eb_geometry/analysis>` · :doc:`Topology construction <M02_multimaterial_eb_geometry/topology>` · :doc:`Connectivity graph <M02_multimaterial_eb_geometry/graph>`. See how range exclusion, exact intersections and local subdivision establish adjacency.
   3. :doc:`Coordinates and hierarchies <M02_multimaterial_eb_geometry/hierarchy>` · :doc:`Implementation and performance <M02_multimaterial_eb_geometry/implementation>`. Follow the axis, coarse–fine boundaries and large meshes.
   4. :doc:`Getting started <M02_multimaterial_eb_geometry/examples>` · :doc:`Examples and validation <M02_multimaterial_eb_geometry/validation>`. Query C++ results and check them against independently derived geometry.

   Use the :doc:`API reference <M02_multimaterial_eb_geometry/reference>` for contracts and diagnostics. See :doc:`references and acknowledgments <M02_multimaterial_eb_geometry/sources>` for methods and software.

   This guide covers static geometry on a host mesh. Moment integration, field equations, particle updates and surface evolution are separate tasks.

.. 2026-11-29 14:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-01 15:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-02 22:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-02 23:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 00:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 00:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 01:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 11:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 11:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 12:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 12:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 12:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 13:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 13:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 13:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 14:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 14:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 16:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 17:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 17:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 18:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 19:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 20:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 20:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 21:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 21:48 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 22:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 22:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 22:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 22:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 23:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 23:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 23:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 00:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 15:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 15:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 15:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 15:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 16:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 16:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 17:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 17:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 17:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 17:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 17:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 19:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-05 20:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-06 15:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-06 16:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-06 17:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-06 17:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-21 10:45 +0800 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-21 13:18 +0800 | Kunpeng Zhong | edit (Codex-assisted)

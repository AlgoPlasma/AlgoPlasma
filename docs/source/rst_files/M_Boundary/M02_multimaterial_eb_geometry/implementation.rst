07. Implementation and Performance
==================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 建图中的计算复用

   输入层检查表达式、单位、引用和材料规则，生成只读定义。几何层为特定范围提供符号、根、方向和裁剪依据。拓扑层利用这些信息判定局部连通性，核对共享面，生成图。物理量由使用图的模块保存。固定几何下，可重复查询已有图，数值工作区按线程独立持有。

   以 :doc:`规则区与切割区 <graph>` 为例。如果整个块都能确认为同一材料，紧凑入口可以用块范围和网格索引回答大量邻接查询。如果只在少数格子需要分区，就重点处理这些格子。对可分离结构，同一截面内可复用多项式展开，同时保留每个矩形的定义域和格边检查。

   .. rubric:: 三种测试构型

   下面的性能测试都在三维网格上建图。霍尔推力器的通道是内半径 35 mm、外半径 50 mm 的圆环。另两组算例把四个等半径球的球心放在正四面体的四个顶点。两组使用相同的球心和半径，一组取四球交集，另一组取四球并集。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/performance-cases.svg
      :align: center
      :width: 800px
      :alt: 霍尔通道截面为蓝色圆环。四球交集只占中央一小块，四球并集覆盖四个圆盘。

      按 :doc:`算例参数 <validation>` 绘制的水平截面。左图蓝色是出口下方的等离子体。中图蓝色区域同时位于四个球内，右图蓝色区域至少位于一个球内。深绿色实线是实际材料分界，虚线是其余球面截线。中、右两图比例相同。

   比较中图和右图。交集只保留靠近中心的几段圆弧，并集保留外围的长弧。即使背景网格相同，材料分界穿过的格子数也会相差很大。

   .. rubric:: 网格规模与建图成本

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/scaling.svg
      :align: center
      :width: 800px
      :alt: 四球交集和并集在五种网格上的建图时间和峰值内存。

      历史单次实测。横轴为每个方向的格数，相邻点翻倍。纵轴为对数刻度。实线表示交集，虚线表示并集。时间只含紧凑建图，不含遍历和独立验证。

   四球并集在 :math:`2048^3` 时建图约 1.53 s，建图峰值约 3546 MiB。同一批交集约 0.312 s、482 MiB。两者的格子数相同，切割格数分别约 1611 万和 105 万。规则邻接按需生成，因此不能用建图时间推算完整逐面遍历的时间。

   相同几何对网格的朝向也会改变工作量。在 :math:`128^3` 上，原位并集约 0.0128 s，旋转后约 21.6 s。旋转使部分曲面交会离开原来对齐的位置，需要更多局部分区判断。第九章给出 :doc:`四球定义与验证范围 <validation>`。

   .. rubric:: 线程数与加速比

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/workers.svg
      :align: center
      :width: 800px
      :alt: 霍尔、四球交集和并集在三个线程上限下的实测加速比。

      预热后交替运行，每档测三次，取建图时间中位数。加速比等于单线程中位数除以当前档中位数。深色标出三个实测档中最快的一档。横条使用同一线性尺度。

   可并发的格子或截面任务各自保存临时结果。共享面匹配要等待相关区域完成，部分精确代数运算及最终编号仍有串行工作。霍尔例的最快实测档是 16 个线程，四球两例是 64 个。应使用自己的几何测量。``worker_count`` 包含调用线程，表示上限。详见 :doc:`并行与资源 <parallel>`。

   **数据来源**　建图成本和线程加速比两张图取自 2026 年 M02 迁移前的三维静态 EB 测试，Slurm 作业 5236、5237，EPYC 9754 节点，单进程，分配 256 CPU、32 GiB、0 GPU。规模图上限 256 线程，使用显式大图预算。下载 :download:`CSV <../../../images/M_Boundary/M02_multimaterial_eb_geometry/benchmarks.csv>`，其中 ``trials=1`` 为单次计时，``trials=3`` 为中位数。``balls-max`` 和 ``balls-min`` 分别表示原位交集和并集，``rotate`` 表示旋转对照。

   .. rubric:: 建图失败诊断

   先读阶段、网格索引和首条具体诊断。输入冲突应修正规则，求值越界应查原函数的定义域，额度耗尽应看对应计数。若几何不满足当前方法的条件，增加线程或预算也未必有效。固定输入、版本和线程数，只改变一个因素后复查相同的材料与面计数。

   下一步 :doc:`编译并运行示例 <examples>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Reusing work during construction

   Input checking validates expressions, units, references and material rules and produces a read-only definition. Geometric analysis supplies signs, roots, directions and clipping information over a region. Topology resolves local connectivity, matches faces and publishes a graph. Consumers own physical fields. For fixed geometry, reuse the graph and give each thread its own numerical workspace.

   Consider :doc:`regular and cut regions <graph>`. A uniform block permits many adjacency queries from its bounds and grid indices. If only a few cells need partitioning, the compact builder can concentrate on them. In a separable section, rectangles can share a polynomial expansion while keeping individual domain and edge checks.

   .. rubric:: Benchmark geometries

   All timings measure graph construction on three-dimensional meshes. The annular Hall thruster channel has inner and outer radii of 35 and 50 mm. The other two cases place four equal balls at the vertices of a regular tetrahedron. Both use the same centres and radii. One takes the intersection of the four balls and the other takes their union.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/performance-cases.svg
      :align: center
      :width: 800px
      :alt: Blue marks the annular channel, the small common region and the union of all four disks.

      Horizontal sections from the :doc:`case definitions <validation>`. Blue denotes plasma below the exit on the left, points inside all four balls in the middle and points inside at least one ball on the right. Solid green curves mark material boundaries. Dashed arcs show the remaining sphere sections. Both four-ball views use the same scale.

   Compare the two four-ball sections. The intersection keeps short arcs near the centre. The union keeps the longer outer arcs. Even on the same mesh, the two boundaries can cut very different numbers of cells.

   .. rubric:: Mesh size and construction cost

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/scaling.svg
      :align: center
      :width: 800px
      :alt: Construction time and peak memory for four-ball intersection and union on five meshes.

      Historical single runs. The horizontal axis doubles cells per direction at each step. Vertical axes are logarithmic. Solid denotes intersection and dashed denotes union. Timing covers compact construction alone, excluding traversal and independent checks.

   At :math:`2048^3` the union took about 1.53 s and peaked at 3546 MiB during construction. The intersection used about 0.312 s and 482 MiB. The same grid had about 16.11 million and 1.05 million cut cells respectively. On-demand regular adjacency makes build time a poor predictor of full traversal time.

   Alignment matters too. On :math:`128^3` the original union took about 0.0128 s and the rotated union about 21.6 s. Rotation moved some intersections off aligned locations, requiring more local partitioning. See :doc:`four-ball geometry and verification scope <validation>`.

   .. rubric:: Thread count and speedup

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/workers.svg
      :align: center
      :width: 800px
      :alt: Speedup for Hall, intersection and union at three worker limits.

      Three interleaved runs per limit after warm-up. Divide the single-worker median build time by each median. Dark bars mark the fastest of the three measured settings.

   Concurrent cell or section tasks keep separate scratch results. Shared faces depend on adjacent regions. Some exact algebra and final numbering remain serial. The fastest measured setting was 16 workers for Hall and 64 for both four-ball cases. Measure your own geometry. ``worker_count`` limits workers including the caller. See :doc:`parallel execution and resources <parallel>`.

   **Data source.** The scaling and speedup plots use the 2026 static EB measurements before the M02 migration, Slurm jobs 5236 and 5237 on an EPYC 9754 node, one process allocated 256 CPUs, 32 GiB and no GPU. The scaling plot used a 256-worker limit and explicit large-graph budgets. Download the :download:`CSV <../../../images/M_Boundary/M02_multimaterial_eb_geometry/benchmarks.csv>`. Rows with ``trials=1`` are individual runs and ``trials=3`` are medians. ``balls-max`` and ``balls-min`` denote original intersection and union. ``rotate`` denotes the rotation comparison.

   .. rubric:: Diagnosing a failed build

   Read the stage, cell index and first specific diagnostic. Resolve conflicting input rules, check the original domain for invalid expressions and inspect the charged counter for exhausted budgets. Extra workers or budget may not address a geometric restriction. Hold input, version and worker count fixed, change one factor and check the same material and face counts again.

   Next, :doc:`build and run the examples <examples>`.

.. 2026-12-21 10:52 +0800 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-21 13:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)

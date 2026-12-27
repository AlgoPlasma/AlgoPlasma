.. rst-class:: ap-eb

M_Boundary
==========

.. toctree::
   :hidden:
   :maxdepth: 1
   :titlesonly:

   M_Boundary/M01_embedded_boundary
   M_Boundary/M02_multimaterial_eb_geometry

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   边界算法描述物理壁面怎样进入网格方程，以及边界附近需要保存和传递哪些几何信息。计算域内的真实壁面由嵌入边界（EB）描述，计算盒的外边界另行给定条件。

   .. list-table:: M01 文档入口
      :class: m01-api-table
      :header-rows: 1
      :widths: 34 66

      * - 页面
        - 内容
      * - :doc:`M01 嵌入边界 <M_Boundary/M01_embedded_boundary>`
        - 模块定位、程序说明与教学讲义。
      * - :doc:`M01 程序说明 <M_Boundary/M01_embedded_boundary/program_guide>`
        - 解析壁面、采样距离场、CEB 数据包和基础局部重构。
      * - :doc:`M01 高阶 CEB 与验证 <M_Boundary/M01_embedded_boundary/ceb_high_order_and_verification>`
        - 两套可选接口、量纲与装配、构建测试和宿主验证。
      * - :doc:`014_boundary 测试总览 </tests/014_boundary/index>`
        - M01 的 CTest 自动化回归清单、编译命令与通过判据。

   M01 为独立的 C++17 模块，静态库别名为 ``AlgoPlasma::M01_EB``。默认使用 MPI 和 OpenMP，启用 CEB 高阶接口时添加 Eigen。

   .. rubric:: M02 多材料嵌入边界几何

   一张弯曲的壁面可以穿过已有网格。M02 根据隐函数和材料规则划分每个格子，找出同种材料之间的开口、异种材料之间的界面，以及每张面的两侧。沿图还可以查询体积、面积、有向面积向量及高阶矩。M02 可以独立使用。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/paths.svg
      :align: center
      :width: 800px
      :alt: 同一材料绕过障碍、通过两处开口或仅沿一条线接触的三种截面。

      每幅图都是相邻两格的截面。中间的竖线是两格的共享面，蓝色是材料 A，浅黄色是障碍物。

   - **左图看每格有几块。** 左格的 A₁ 和 A₂ 被障碍物隔开，算两个区域。右格只有一个区域 A₃。沿虚线经过 A₃，就能从 A₁ 绕到 A₂。
   - **中图看两格之间有几处开口。** L、R 分别代表左格和右格的蓝色区域。它们可以从障碍物上方或下方相通，绿色的两段各代表一处开口。
   - **右图看接触范围。** 两块蓝色区域只在红点处相接。把截面沿垂直纸面的方向拉伸，红点变成一条线。线没有面积，所以这里没有开口。

   :doc:`M02 原理与流程 <M_Boundary/M02_multimaterial_eb_geometry>` ·
   :doc:`C++ 入门 <M_Boundary/M02_multimaterial_eb_geometry/examples>` ·
   :doc:`物理矩 <M_Boundary/M02_multimaterial_eb_geometry/moments>` ·
   :doc:`算例与验证 <M_Boundary/M02_multimaterial_eb_geometry/validation>`

.. container:: ap-lang ap-lang-en

   Boundary algorithms describe how physical walls enter grid equations and which geometric data must be stored or exchanged near them. An embedded boundary (EB) represents walls within the domain. The outside of the computational box has separate boundary conditions.

   .. list-table:: M01 documentation
      :class: m01-api-table
      :header-rows: 1
      :widths: 34 66

      * - Page
        - Contents
      * - :doc:`M01 Embedded Boundaries <M_Boundary/M01_embedded_boundary>`
        - Module scope, program documentation and numerical lessons.
      * - :doc:`M01 Program Guide <M_Boundary/M01_embedded_boundary/program_guide>`
        - Analytic walls, sampled distances, CEB packets and basic local reconstruction.
      * - :doc:`M01 High-Order CEB and Verification <M_Boundary/M01_embedded_boundary/ceb_high_order_and_verification>`
        - Two opt-in interfaces, units and assembly, build and tests, and host validation.
      * - :doc:`014_boundary test overview </tests/014_boundary/index>`
        - Registered CTest regression suite, build commands, and pass criteria for M01.

   M01 is a standalone C++17 module with the static library alias ``AlgoPlasma::M01_EB``. The base build uses MPI and OpenMP. Enabling the high-order CEB interfaces adds Eigen.

   .. rubric:: M02 Multi-material Embedded Boundary Geometry

   A curved wall can cross an existing mesh. M02 uses implicit functions and material rules to partition each cell, identify openings and interfaces, and record the regions on either side. Use the same graph to read volumes, areas, oriented area vectors and higher moments. M02 runs independently.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/paths.svg
      :align: center
      :width: 800px
      :alt: Three sections showing a detour, two openings and line contact.

      Each sketch shows two adjacent cells in section. The vertical divider marks their shared face. Blue denotes material A and sand denotes the obstacle.

   - **Left · Regions per cell.** The obstacle separates A₁ and A₂ in the left cell. The right cell has one region, A₃. The dashed path from A₁ to A₂ goes through A₃.
   - **Middle · Openings between cells.** L and R label the blue regions in the left and right cells. They connect above and below the obstacle. Each green segment marks one opening between the same pair.
   - **Right · Line contact.** The blue regions meet only at the red point. Extending the section normal to the page turns that point into a line. A line has zero area, so there is no opening.

   :doc:`M02 overview <M_Boundary/M02_multimaterial_eb_geometry>` ·
   :doc:`C++ guide <M_Boundary/M02_multimaterial_eb_geometry/examples>` ·
   :doc:`Physical moments <M_Boundary/M02_multimaterial_eb_geometry/moments>` ·
   :doc:`Examples and validation <M_Boundary/M02_multimaterial_eb_geometry/validation>`

.. M01 contribution history (Git author dates; edit times include timezone).
   2026-10-26 12:19 +08:00 | Zhe Liu | git abf2349
   2026-11-02 13:08 +08:00 | Zhe Liu | git ddf84ee
   2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
   2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
   2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

.. 2026-12-27 15:52 +0800 | Kunpeng Zhong | edit (Codex-assisted)

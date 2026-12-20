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

   .. rubric:: M02 多材料嵌入边界几何

   :doc:`M02 几何接口 <M_Boundary/M02_multimaterial_eb_geometry>` 通过隐函数和符号规则构造各材料的连通区域、开口与界面。
   :doc:`单格截面 <M_Boundary/M02_multimaterial_eb_geometry/overview>` 展示曲面如何切开网格。
   :doc:`调用示例 <M_Boundary/M02_multimaterial_eb_geometry/examples>` 包括笛卡尔网格、柱坐标分层和四材料分区。
   :doc:`M02 测试 </tests/014_boundary/M02_multimaterial_eb_geometry/index>` 给出可复现的计数。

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

.. container:: ap-lang ap-lang-en

   Boundary algorithms describe how physical walls enter grid equations and which geometric data must be stored or exchanged near them. An embedded boundary (EB) represents walls within the domain. The outside of the computational box has separate boundary conditions.

   .. rubric:: M02 Multi-material Embedded Boundary Geometry

   :doc:`M02 geometry <M_Boundary/M02_multimaterial_eb_geometry>` builds material fragments, openings and interfaces from implicit functions and sign rules.
   See :doc:`two sections of one cell <M_Boundary/M02_multimaterial_eb_geometry/overview>`,
   :doc:`Cartesian, cylindrical and four-material examples <M_Boundary/M02_multimaterial_eb_geometry/examples>`
   and :doc:`M02 regression checks </tests/014_boundary/M02_multimaterial_eb_geometry/index>`.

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

.. M01 contribution history (Git author dates; edit times include timezone).
   2026-10-26 12:19 +08:00 | Zhe Liu | git abf2349
   2026-11-02 13:08 +08:00 | Zhe Liu | git ddf84ee
   2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
   2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
   2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

.. 2026-12-20 17:35 +0800 | Kunpeng Zhong | edit (Codex-assisted)

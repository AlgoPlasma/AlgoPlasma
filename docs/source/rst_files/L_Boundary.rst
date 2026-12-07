.. rst-class:: ap-eb

L_Boundary
==========

.. toctree::
   :hidden:
   :maxdepth: 1
   :titlesonly:

   L_Boundary/L02_embedded_boundary

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   边界算法描述物理壁面怎样进入网格方程，以及边界附近需要保存和传递哪些几何信息。计算域内的真实壁面由嵌入边界（EB）描述，计算盒的外边界另行给定条件。

   .. list-table:: L02 文档入口
      :class: l02-api-table
      :header-rows: 1
      :widths: 34 66

      * - 页面
        - 内容
      * - :doc:`L02 嵌入边界 <L_Boundary/L02_embedded_boundary>`
        - 模块定位、程序说明与教学讲义。
      * - :doc:`L02 程序说明 <L_Boundary/L02_embedded_boundary/program_guide>`
        - 解析壁面、采样距离场、CEB 数据包和基础局部重构。
      * - :doc:`L02 高阶 CEB 与验证 <L_Boundary/L02_embedded_boundary/ceb_high_order_and_verification>`
        - 两套可选接口、量纲与装配、构建测试和宿主验证。
      * - :doc:`013_boundary 测试总览 </tests/013_boundary/index>`
        - L02 的 CTest 自动化回归清单、编译命令与通过判据。

   L02 为独立的 C++17 模块，静态库别名为 ``AlgoPlasma::L02_EB``。默认使用 MPI 和 OpenMP，启用 CEB 高阶接口时添加 Eigen。

.. container:: ap-lang ap-lang-en

   Boundary algorithms describe how physical walls enter grid equations and which geometric data must be stored or exchanged near them. An embedded boundary (EB) represents walls within the domain. The outside of the computational box has separate boundary conditions.

   .. list-table:: L02 documentation
      :class: l02-api-table
      :header-rows: 1
      :widths: 34 66

      * - Page
        - Contents
      * - :doc:`L02 Embedded Boundaries <L_Boundary/L02_embedded_boundary>`
        - Module scope, program documentation and numerical lessons.
      * - :doc:`L02 Program Guide <L_Boundary/L02_embedded_boundary/program_guide>`
        - Analytic walls, sampled distances, CEB packets and basic local reconstruction.
      * - :doc:`L02 High-Order CEB and Verification <L_Boundary/L02_embedded_boundary/ceb_high_order_and_verification>`
        - Two opt-in interfaces, units and assembly, build and tests, and host validation.
      * - :doc:`013_boundary test overview </tests/013_boundary/index>`
        - Registered CTest regression suite, build commands, and pass criteria for L02.

   L02 is a standalone C++17 module with the static library alias ``AlgoPlasma::L02_EB``. The base build uses MPI and OpenMP. Enabling the high-order CEB interfaces adds Eigen.

.. L02 contribution history (Git author dates; edit times include timezone).
   2026-10-26 12:19 +08:00 | Zhe Liu | git abf2349
   2026-11-02 13:08 +08:00 | Zhe Liu | git ddf84ee
   2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
   2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
   2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

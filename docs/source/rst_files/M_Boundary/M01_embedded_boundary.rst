.. rst-class:: ap-eb

.. _m01-embedded-boundary:

M01 Embedded Boundaries
================================================================================

.. toctree::
   :hidden:
   :maxdepth: 1
   :titlesonly:

   M01_embedded_boundary/program_guide
   M01_embedded_boundary/ceb_high_order_and_verification
   M01_embedded_boundary/geometry_and_assembly
   M01_embedded_boundary/flux_and_multigrid

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   嵌入边界（EB）在规则背景网格上保留真实壁面切出的气相区域，用实际体积、开放面和壁面通量建立离散方程，而不是把斜壁近似成锯齿状阶梯。以均匀介质中给定壁面电势的静电问题为例：

   .. math::

      -\nabla^2\phi=\rho/\varepsilon,\qquad \phi|_{\Gamma_{\mathrm{EB}}}=\phi_D.

   其中 :math:`\phi` 为电势，:math:`\rho` 为净电荷密度，:math:`\varepsilon` 为均匀介电率，:math:`\Gamma_{\mathrm{EB}}` 为真实壁面，:math:`\phi_D` 为给定壁面电势；计算盒外侧边界条件另行给定。

   C++17 模块位于 ``M_Boundary/M01_embedded_boundary``，CMake 链接目标为 ``AlgoPlasma::M01_EB`` （默认依赖 MPI 与 OpenMP）。**分工很明确：M01 只负责算切格几何与局部重构权重，宿主程序负责全局编号、矩阵装配和求解泊松方程。**

   M01 提供两条几何使用路线，按你的几何类型二选一即可：

   - **通用三维等距网格**：用解析函数或采样距离场文件（``EB_SDF_V1``）描述任意三维壁面。调用 ``build_local_geometry()`` 生成切格，再按需用 ``build_wall_stencils()`` 和 ``make_virtual_interpolation()`` 获取基础壁面导数与近壁插值权重。
   - **压缩拉伸几何（CEB）**：适用于“沿一个轴向横截面不变”的几何结构。调用 ``load_ceb_geometry()`` 读取 ``CARTEB01/02/03`` 压缩数据包，只存一份横截面并按层厚拉伸；如需高阶壁面通量或截面三次/轴向四次系数，可分别打开可选 CMake 开关 ``M01_EB_ENABLE_CEB_WALL_FLUX``、``M01_EB_ENABLE_CEB_HIGH_ORDER`` （开启时引入 Eigen）。

   .. admonition:: 不知道先看哪一页？按目标选入口

      - **想先把原理搞懂** （切格方程怎么列、斜壁通量怎么算、多重网格怎么解）：从下方的 **教学讲义** 第一节读起。
      - **想直接把 M01 接入自己的程序**：从 **程序说明** 读起，需要高阶 CEB 接口、完整编译开关或测试验证时再看 **高阶 CEB 与验证**。

   .. admonition:: 程序入口

      - :doc:`程序说明 · 几何接口、快速构建与基础重构 <M01_embedded_boundary/program_guide>`
      - :doc:`高阶 CEB 与验证 · 可选高阶系数、测试与宿主接入 <M01_embedded_boundary/ceb_high_order_and_verification>`
      - :doc:`自动化回归测试总览（014_boundary） </tests/014_boundary/index>` （当前仓库提供自动化测试和程序说明示例片段，暂无独立 ``examples/`` 目录算例）

   .. rubric:: 教学讲义

   - :doc:`第一节 · EB 几何与泊松方程装配 <M01_embedded_boundary/geometry_and_assembly>`
   - :doc:`第二节 · 边界通量与多重网格 <M01_embedded_boundary/flux_and_multigrid>`

   .. raw:: html

      <div class="ap-home-footer-band">
        <p><strong>贡献者</strong></p>
        <p class="ap-home-contact">刘哲</p>
      </div>

.. container:: ap-lang ap-lang-en

   An embedded boundary (EB) keeps the exact gas region left when a physical wall cuts a regular background grid, instead of approximating slanted walls with a staircase. Discrete equations use the actual cut-cell volume, open faces, and wall fluxes. As an electrostatic example with prescribed wall potential in a uniform medium:

   .. math::

      -\nabla^2\phi=\rho/\varepsilon,\qquad \phi|_{\Gamma_{\mathrm{EB}}}=\phi_D.

   Here :math:`\phi` is electric potential, :math:`\rho` is net charge density, :math:`\varepsilon` is uniform permittivity, :math:`\Gamma_{\mathrm{EB}}` is the physical wall, and :math:`\phi_D` is its prescribed potential. Outer-box boundary conditions are set separately.

   The C++17 module in ``M_Boundary/M01_embedded_boundary`` links as ``AlgoPlasma::M01_EB`` (base build requires MPI and OpenMP). **The split is simple: M01 supplies cut-cell geometry and local reconstruction weights, while the host numbers unknowns, assembles the matrix, and solves Poisson's equation.**

   Choose one of two geometry routes depending on your problem:

   - **General 3-D uniform grid**: describe any wall with an analytic function or a sampled signed-distance file (``EB_SDF_V1``). Call ``build_local_geometry()`` for cut cells, then optionally call ``build_wall_stencils()`` and ``make_virtual_interpolation()`` for basic wall-normal derivatives and near-wall interpolation weights.
   - **Compressed extruded geometry (CEB)**: suited for geometries whose cross-section stays the same along one extrusion axis. Call ``load_ceb_geometry()`` to read compact ``CARTEB01/02/03`` packets that store a single cross-section and extrude it by layer thickness. For optional high-order wall flux or cubic cross-section / quartic axial weights, enable ``M01_EB_ENABLE_CEB_WALL_FLUX`` or ``M01_EB_ENABLE_CEB_HIGH_ORDER`` (each off by default, adding Eigen when enabled).

   .. admonition:: Where to start?

      - **Learning the numerical method first** (how cut-cell rows are built, how fluxes are reconstructed, and how multigrid solves the system): start with **Lesson 1** below.
      - **Integrating M01 into a C++ solver right away**: start with the **Program guide**, then read **High-order CEB and verification** when you need optional high-order CEB stencils, extra CMake options, or test details.

   .. admonition:: Developer documentation

      - :doc:`Program guide · Geometry interfaces, quick build and basic reconstruction <M01_embedded_boundary/program_guide>`
      - :doc:`High-order CEB and verification · Optional high-order weights, tests and host integration <M01_embedded_boundary/ceb_high_order_and_verification>`
      - :doc:`Automated regression test overview (014_boundary) </tests/014_boundary/index>` (automated tests and program-guide snippets are provided; no standalone ``examples/`` case exists yet)

   .. rubric:: Numerical lessons

   - :doc:`Lesson 1 · Geometry and Poisson assembly <M01_embedded_boundary/geometry_and_assembly>`
   - :doc:`Lesson 2 · Boundary fluxes and multigrid <M01_embedded_boundary/flux_and_multigrid>`

   .. raw:: html

      <div class="ap-home-footer-band">
        <p><strong>Contributors</strong></p>
        <p class="ap-home-contact">Zhe LIU</p>
      </div>

.. M01 contribution history (Git author dates; edit times include timezone).
   2026-10-26 12:19 +08:00 | Zhe Liu | git abf2349
   2026-11-02 13:08 +08:00 | Zhe Liu | git ddf84ee
   2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
   2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
   2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

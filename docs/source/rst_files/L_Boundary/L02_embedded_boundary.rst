.. rst-class:: ap-eb

.. _l02-embedded-boundary:

L02 Embedded Boundaries
================================================================================

.. toctree::
   :hidden:
   :maxdepth: 2

   L02_embedded_boundary/program_guide
   L02_embedded_boundary/ceb_high_order_and_verification
   L02_embedded_boundary/geometry_and_assembly
   L02_embedded_boundary/flux_and_multigrid

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   嵌入边界（EB）在规则网格上保留真实壁面切出的气相，用实际体积、开放面和壁面通量建立离散方程。在均匀介质中，给定壁面电势的静电例子满足

   .. math::

      -\nabla^2\phi=\rho/\varepsilon,\qquad \phi|_{\Gamma_{\mathrm{EB}}}=\phi_D.

   其中 :math:`\phi` 为电势，:math:`\rho` 为净电荷密度，:math:`\varepsilon` 为均匀介电率，:math:`\Gamma_{\mathrm{EB}}` 为真实壁面，:math:`\phi_D` 为给定壁面电势。计算盒外侧另有边界条件。

   C++17 模块在 ``L_Boundary/L02_embedded_boundary``，用 ``AlgoPlasma::L02_EB`` 链接。**L02 提供几何与局部系数，宿主负责全局编号、装配和泊松求解。** 默认构建依赖 MPI 和 OpenMP。

   - ``build_local_geometry()`` 从解析函数或 ``EB_SDF_V1`` 文件构建等距切格。``build_wall_stencils()`` 和 ``make_virtual_interpolation()`` 提供基础局部权重。
   - ``load_ceb_geometry()`` 读取 ``CARTEB01/02/03`` 压缩包，按物理坐标查询截面、开放面及按轴向厚度拉伸后的几何。
   - ``L02_EB_ENABLE_CEB_WALL_FLUX`` 启用壁段平均外法向导数权重。``L02_EB_ENABLE_CEB_HIGH_ORDER`` 启用截面三次面通量、气相截面积分和轴向四次权重。两项均默认关闭，开启的接口使用 Eigen。

   .. admonition:: 程序入口

      - :doc:`程序说明 · 几何接口与局部重构 <L02_embedded_boundary/program_guide>`
      - :doc:`高阶 CEB 与验证 · 参数、构建与宿主接入 <L02_embedded_boundary/ceb_high_order_and_verification>`

   .. rubric:: 教学讲义

   - :doc:`第一节 · EB 几何与泊松方程装配 <L02_embedded_boundary/geometry_and_assembly>`
   - :doc:`第二节 · 边界通量与多重网格 <L02_embedded_boundary/flux_and_multigrid>`

.. container:: ap-lang ap-lang-en

   An embedded boundary (EB) represents the gas region left when a physical wall cuts a regular grid. The discrete equation uses the actual volume, open faces and wall fluxes. An electrostatic example with prescribed wall potential in a uniform medium satisfies

   .. math::

      -\nabla^2\phi=\rho/\varepsilon,\qquad \phi|_{\Gamma_{\mathrm{EB}}}=\phi_D.

   Here :math:`\phi` is electric potential, :math:`\rho` net charge density, :math:`\varepsilon` uniform permittivity, :math:`\Gamma_{\mathrm{EB}}` the physical wall, and :math:`\phi_D` its prescribed potential. The outer box has separate boundary conditions.

   The C++17 module in ``L_Boundary/L02_embedded_boundary`` links as ``AlgoPlasma::L02_EB``. **L02 supplies geometry and local weights. The host numbers unknowns, assembles the system, and solves Poisson's equation.** The base build uses MPI and OpenMP.

   - ``build_local_geometry()`` builds uniform cut cells from an analytic function or an ``EB_SDF_V1`` file. ``build_wall_stencils()`` and ``make_virtual_interpolation()`` provide basic local weights.
   - ``load_ceb_geometry()`` reads the compressed ``CARTEB01/02/03`` formats with physical axes for querying cross-sections, open faces and geometry extruded through an axial layer.
   - ``L02_EB_ENABLE_CEB_WALL_FLUX`` enables segment-averaged outward derivative weights. ``L02_EB_ENABLE_CEB_HIGH_ORDER`` enables cubic cross-section face and area weights and quartic axial weights. Each option is off by default and uses Eigen when enabled.

   .. admonition:: Developer documentation

      - :doc:`Program guide · Geometry interfaces and local reconstruction <L02_embedded_boundary/program_guide>`
      - :doc:`High-order CEB and verification · Parameters, build and host integration <L02_embedded_boundary/ceb_high_order_and_verification>`

   .. rubric:: Numerical lessons

   - :doc:`Lesson 1 · Geometry and Poisson assembly <L02_embedded_boundary/geometry_and_assembly>`
   - :doc:`Lesson 2 · Boundary fluxes and multigrid <L02_embedded_boundary/flux_and_multigrid>`

.. L02 contribution history (Git author dates; edit times include timezone).
   2026-10-26 12:19 +08:00 | Zhe Liu | git abf2349
   2026-11-02 13:08 +08:00 | Zhe Liu | git ddf84ee
   2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
   2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)

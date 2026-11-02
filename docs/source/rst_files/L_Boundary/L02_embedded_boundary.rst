.. rst-class:: ap-eb

.. _l02-embedded-boundary:

L02 Embedded Boundaries
================================================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   EB（Embedded Boundary，嵌入边界）在规则背景网格上保留真实壁面切出的几何区域，
   用实际体积、开放面和壁面通量建立离散方程。这里以均匀介质中的静电泊松问题为例，
   从一格的几何数据讲到整个线性系统，再说明复杂壁面上的通量重建与多重网格求解。

   .. math::

      -\nabla^2\phi=\rho/\varepsilon,
      \qquad \phi|_{\Gamma_{\mathrm{EB}}}=\phi_D.

   其中 :math:`\phi` 为电势，:math:`\rho` 为净电荷密度，:math:`\varepsilon` 为均匀介电常数，
   :math:`\Gamma_{\mathrm{EB}}` 为真实壁面，:math:`\phi_D` 为给定的壁面电势。
   内部 EB 与计算盒外边界分别给定条件；粒子碰壁、表面充电和浮置导体电势约束需由相应模型另行处理。

   文档沿用已整理的两节中文讲义，并接入 AlgoPlasma 的目录、公式、图片和下载机制。
   当前 L02 收录方法与程序设计说明，仓库尚未引入对应 EB 求解器源码。
   文中的 AMReX 代码用于说明几何初始化接口；四阶重建、图粗化和多重网格部分讲解相应论文的方法。

.. container:: ap-lang ap-lang-en

   An embedded boundary (EB) represents the physical wall cutting a regular background grid.
   The discrete equations use retained volume, open faces and wall fluxes. For electrostatic Poisson problems in a uniform medium,
   these lessons connect one cell's geometry to the global system, then explain complex-wall flux reconstruction and multigrid.

   .. math::

      -\nabla^2\phi=\rho/\varepsilon,
      \qquad \phi|_{\Gamma_{\mathrm{EB}}}=\phi_D.

   Here :math:`\phi` is electric potential, :math:`\rho` net charge density, and :math:`\varepsilon` uniform permittivity.
   :math:`\Gamma_{\mathrm{EB}}` is the physical wall and :math:`\phi_D` its prescribed potential.
   Internal EB and outer-box boundaries have separate conditions. Particle impacts, surface charging and floating-conductor potential constraints require their respective models.

   The two lessons are integrated into AlgoPlasma's navigation, equation, figure and download system, with corresponding Chinese and English text.
   L02 currently documents the numerical method and program design; the corresponding EB solver source has not yet been added to this repository.
   The AMReX snippets illustrate geometry initialization. Fourth-order reconstruction, graph coarsening and multigrid describe the methods in the cited papers.

.. toctree::
   :maxdepth: 2

   L02_embedded_boundary/geometry_and_assembly
   L02_embedded_boundary/flux_and_multigrid

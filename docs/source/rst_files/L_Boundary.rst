.. rst-class:: ap-eb

L_Boundary
==========

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   边界算法描述物理壁面怎样进入网格方程，以及边界附近需要保存和传递哪些几何信息。
   本组首先收录嵌入边界（Embedded Boundary，EB）的程序设计与方法说明。

.. container:: ap-lang ap-lang-en

   Boundary algorithms describe how physical walls enter grid equations and which geometric data must be stored and exchanged near those walls.
   This group starts with the program design and numerical methods for embedded boundaries (EB).

.. toctree::
   :maxdepth: 2

   L_Boundary/L02_embedded_boundary

.. container:: ap-lang ap-lang-zh

   .. list-table:: 文档入口
      :header-rows: 1
      :widths: 25 75

      * - 模块
        - 内容
      * - :doc:`L02 Embedded Boundaries <L_Boundary/L02_embedded_boundary>`
        - 切格几何、守恒通量、泊松矩阵装配、法向重建，以及图结构与多重网格。

   EB 处理计算域内部的真实壁面；计算盒外边界仍需单独给定边界条件。
   本组的 L02 目前为方法与程序设计文档，对应求解器源码尚未引入 AlgoPlasma。

.. container:: ap-lang ap-lang-en

   .. list-table:: Documentation
      :header-rows: 1
      :widths: 25 75

      * - Module
        - Contents
      * - :doc:`L02 Embedded Boundaries <L_Boundary/L02_embedded_boundary>`
        - Cut-cell geometry, conservative fluxes, Poisson matrix assembly, normal reconstruction, graph connectivity and multigrid.

   EB represents physical walls inside the computational domain. The outer boundary of the computational box still requires its own boundary conditions.
   L02 currently documents the method and program design; its EB solver source has not yet been added to AlgoPlasma.

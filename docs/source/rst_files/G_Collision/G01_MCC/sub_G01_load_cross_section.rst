sub_G01_load_cross_section.f90
------------------------------

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 直接用途

   ``sub_G01_load_cross_section`` 从文本文件载入能量-碰撞截面表，供 MCC 碰撞例程查询。

   .. rubric:: 参数表

   .. list-table::
      :header-rows: 1
      :widths: 18 10 24 48

      * - 参数
        - 方向
        - shape/范围
        - 含义与局部约定
      * - ``Nmax``
        - in
        - scalar or caller-provided array
        - 截面表最大点数。
      * - ``cross_section``
        - out
        - ``(1:2,1:Nmax)``
        - 截面表；第一行通常为能量，第二行为截面值。
      * - ``path``
        - in
        - scalar or caller-provided array
        - 截面数据文件路径。

   .. rubric:: 局部假设

   每行两列有限非负数，依次为能量和截面。能量严格递增，允许空行及 ``#`` 或 ``!`` 注释。

   .. rubric:: 实现逻辑

   有效行数为 2 至 ``Nmax``。短表按最后一段能量间距补齐，截面保持末行值。

   .. rubric:: 调用注意

   本页只说明该例程本身的调用边界和实现事实；完整接口声明和源码级 API 仍以英文侧的 generated API 为准。

.. container:: ap-lang ap-lang-en

   .. rubric:: Direct Purpose

   ``sub_G01_load_cross_section`` loads tabulated collision cross sections.

   .. rubric:: Parameter Table

   .. list-table::
      :header-rows: 1
      :widths: 18 10 24 48

      * - Parameter
        - Direction
        - Shape/range
        - Meaning and local convention
      * - ``Nmax``
        - in
        - scalar or caller-provided array
        - Maximum number of table rows to load.
      * - ``cross_section``
        - out
        - ``(1:2,1:Nmax)``
        - Table ``(1:2,1:Nmax)``. Row 1 stores energies and row 2 stores the corresponding
          cross sections.
      * - ``path``
        - in
        - scalar or caller-provided array
        - Path to the cross-section data file.

   .. rubric:: Local Assumptions

   Each data row contains two finite nonnegative values, energy and cross section. Energies increase strictly. Blank lines and comments starting with ``#`` or ``!`` are allowed.

   .. rubric:: Implementation Notes

   Supply 2 to ``Nmax`` data rows. Short tables repeat the final energy spacing and hold the last cross section constant.

   .. rubric:: Generated API

   .. doxygenfile:: sub_G01_load_cross_section.f90

.. 2026-12-16 21:44 +08:00 | Baisheng Wang (Codex-assisted)

.. 2026-12-17 11:05 +08:00 | Baisheng Wang (Codex-assisted)

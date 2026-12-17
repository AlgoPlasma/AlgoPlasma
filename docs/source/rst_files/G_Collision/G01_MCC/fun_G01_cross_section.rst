fun_G01_cross_section.f90
-------------------------

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 直接用途

   ``fun_G01_cross_section`` 在截面表上按能量做线性插值，并对表外能量使用边界值。

   .. rubric:: 参数表

   .. list-table::
      :header-rows: 1
      :widths: 18 10 24 48

      * - 参数
        - 方向
        - shape/范围
        - 含义与局部约定
      * - ``energy``
        - in
        - scalar or caller-provided array
        - 用于查询截面的粒子能量。
      * - ``Nmax``
        - in
        - scalar or caller-provided array
        - 截面表最大点数。
      * - ``cross_section``
        - in
        - ``(1:2,1:Nmax)``
        - 截面表；第一行通常为能量，第二行为截面值。

   .. rubric:: 返回值

   返回插值或端点截面值。

   .. rubric:: 局部假设

   能量节点至少两个，严格递增，间距可以不同。

   .. rubric:: 实现逻辑

   二分查找相邻能量节点后做线性插值，表外返回最近端点的截面值。

   .. rubric:: 调用注意

   本页只说明该例程本身的调用边界和实现事实；完整接口声明和源码级 API 仍以英文侧的 generated API 为准。

.. container:: ap-lang ap-lang-en

   .. rubric:: Direct Purpose

   ``fun_G01_cross_section`` interpolate a tabulated collision cross section.

   .. rubric:: Parameter Table

   .. list-table::
      :header-rows: 1
      :widths: 18 10 24 48

      * - Parameter
        - Direction
        - Shape/range
        - Meaning and local convention
      * - ``energy``
        - in
        - scalar or caller-provided array
        - Particle energy at which the cross section is evaluated.
      * - ``Nmax``
        - in
        - scalar or caller-provided array
        - Number of tabulated energy points.
      * - ``cross_section``
        - in
        - ``(1:2,1:Nmax)``
        - Tabulated data ``(1:2,1:Nmax)``. Row 1 stores energy values and row 2 stores
          cross-section values.

   .. rubric:: Return Value

   Interpolated or boundary-clamped cross-section value.

   .. rubric:: Local Assumptions

   Use at least two strictly increasing energy nodes. Spacing may vary.

   .. rubric:: Implementation Notes

   Binary search brackets the energy for linear interpolation. Outside the table, the nearest endpoint value is returned.

   .. rubric:: Generated API

   The generated Doxygen record for this Fortran function is represented by the source-backed parameter and return tables above. Rendering this function signature directly through Breathe currently emits a parser warning, so the warning-free page keeps the manual API table as the canonical rendered form.

.. 2026-12-16 21:44 +08:00 | Baisheng Wang (Codex-assisted)

.. 2026-12-17 11:05 +08:00 | Baisheng Wang (Codex-assisted)

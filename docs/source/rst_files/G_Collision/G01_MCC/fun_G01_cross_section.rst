fun_G01_cross_section.f90
-------------------------

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 直接用途

   ``fun_G01_cross_section`` 对截面表做线性插值，表外能量取最近端点的截面值。

   .. rubric:: 参数表

   .. list-table::
      :header-rows: 1
      :widths: 18 10 24 48

      * - 参数
        - 方向
        - 形状/范围
        - 含义与局部约定
      * - ``energy``
        - in
        - 标量
        - 用于查询截面的粒子能量。
      * - ``Nmax``
        - in
        - 标量
        - 截面表的能量节点数。
      * - ``cross_section``
        - in
        - ``(1:2,1:Nmax)``
        - 第一行为能量，第二行为对应的截面值。

   .. rubric:: 返回值

   返回插值或端点截面值。

   .. rubric:: 局部假设

   能量节点至少两个，严格递增，间距可以不同。

   .. rubric:: 实现逻辑

   二分查找相邻能量节点后做线性插值，表外返回最近端点的截面值。

.. container:: ap-lang ap-lang-en

   .. rubric:: Direct Purpose

   ``fun_G01_cross_section`` linearly interpolates the cross section and uses the nearest endpoint outside the table.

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
        - scalar
        - Particle energy at which the cross section is evaluated.
      * - ``Nmax``
        - in
        - scalar
        - Number of energy nodes in the cross-section table.
      * - ``cross_section``
        - in
        - ``(1:2,1:Nmax)``
        - Row 1 stores energies and row 2 the corresponding cross sections.

   .. rubric:: Return Value

   Interpolated or boundary-clamped cross-section value.

   .. rubric:: Local Assumptions

   Use at least two strictly increasing energy nodes. Spacing may vary.

   .. rubric:: Implementation Notes

   Binary search brackets the energy for linear interpolation. Outside the table, the nearest endpoint value is returned.

.. Contribution history
   2026-12-16 21:44 +08:00 | Baisheng Wang
   2026-12-17 11:05 +08:00 | Baisheng Wang
   2026-12-17 14:44 +08:00 | Baisheng Wang

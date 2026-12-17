sub_G01_electron.f90
--------------------

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 直接用途

   ``sub_G01_electron`` 更新弹性散射、激发或电离后的电子速度，并在电离时生成次级电子和离子。

   .. rubric:: 参数表

   .. list-table::
      :header-rows: 1
      :widths: 18 10 24 48

      * - 参数
        - 方向
        - 形状/范围
        - 含义与局部约定
      * - ``v``
        - in/out
        - ``(1:3)``
        - 电子碰撞前后的速度。
      * - ``me``
        - in
        - 标量
        - 电子质量。
      * - ``mn``
        - in
        - 标量
        - 中性粒子质量。
      * - ``e``
        - in
        - 标量
        - 基本电荷。
      * - ``energy_excitation``
        - in
        - 标量
        - 正值选用激发，数值为激发阈值。
      * - ``energy_ionization``
        - in
        - 标量
        - 正值选用电离，数值为电离阈值。
      * - ``x``
        - in
        - ``(1:3)``
        - 入射电子位置。
      * - ``par_e``
        - out
        - ``(1:6)``
        - 次级电子的位置和速度。
      * - ``par_i``
        - out
        - ``(1:6)``
        - 新生离子的位置和速度。
      * - ``vti``
        - in
        - 标量
        - 新生离子各速度分量的标准差。
      * - ``vd``
        - in
        - ``(1:3)``
        - 新生离子的漂移速度。
      * - ``eV``
        - in
        - 标量
        - 散射角抽样时的能量换算因子。
      * - ``accepted``
        - out
        - 标量
        - 可选，逻辑值，表示是否接受本次碰撞。

   .. rubric:: 局部假设

   两个阈值不能同时为正。两者均非正（``<= 0``）时选择弹性散射。只有接受电离事件时，``par_e`` 和 ``par_i`` 才返回新粒子，其余情况均清零。

   .. rubric:: 实现逻辑

   主电子按入射能量抽角，电离次级电子按平分后的剩余能量抽角。可选输出 ``accepted`` 表示事件是否接受。入射能量未严格超过所选阈值时，速度不变。

.. container:: ap-lang ap-lang-en

   .. rubric:: Direct Purpose

   ``sub_G01_electron`` updates the electron velocity after elastic scattering, excitation or ionization and creates a secondary electron and an ion on ionization.

   .. rubric:: Parameter Table

   .. list-table::
      :header-rows: 1
      :widths: 18 10 24 48

      * - Parameter
        - Direction
        - Shape/range
        - Meaning and local convention
      * - ``v``
        - in/out
        - ``(1:3)``
        - Electron velocity before and after the collision.
      * - ``me``
        - in
        - scalar
        - Electron mass.
      * - ``mn``
        - in
        - scalar
        - Neutral particle mass.
      * - ``e``
        - in
        - scalar
        - Elementary charge.
      * - ``energy_excitation``
        - in
        - scalar
        - A positive value selects excitation and sets its threshold.
      * - ``energy_ionization``
        - in
        - scalar
        - A positive value selects ionization and sets its threshold.
      * - ``x``
        - in
        - ``(1:3)``
        - Incident electron position.
      * - ``par_e``
        - out
        - ``(1:6)``
        - Position and velocity of the secondary electron.
      * - ``par_i``
        - out
        - ``(1:6)``
        - Position and velocity of the new ion.
      * - ``vti``
        - in
        - scalar
        - Standard deviation of each velocity component of the new ion.
      * - ``vd``
        - in
        - ``(1:3)``
        - Drift velocity of the new ion.
      * - ``eV``
        - in
        - scalar
        - Energy conversion factor for scattering angle sampling.
      * - ``accepted``
        - out
        - scalar
        - Optional logical flag indicating whether the collision was accepted.

   .. rubric:: Local Assumptions

   The two thresholds cannot both be positive. Two nonpositive thresholds (``<= 0``) select elastic scattering. Only accepted ionization events return new particles in ``par_e`` and ``par_i``. Otherwise both arrays are zero.

   .. rubric:: Implementation Notes

   The primary samples its angle using the incident energy and the secondary uses its share of the excess energy. Optional ``accepted`` reports acceptance. At or below the selected threshold the velocity stays unchanged.

   .. rubric:: Generated API

   .. doxygenfunction:: sub_g01_electron

.. Contribution history
   2026-12-16 21:44 +08:00 | Baisheng Wang
   2026-12-17 11:05 +08:00 | Baisheng Wang
   2026-12-17 14:44 +08:00 | Baisheng Wang

sub_G01_collision1.f90
----------------------

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 直接用途

   ``sub_G01_collision1`` 采用 Vahedi 和 Surendra 的 MCC 算法处理电子与中性粒子的弹性散射、激发和电离。

   .. rubric:: 参数表

   .. list-table::
      :header-rows: 1
      :widths: 18 10 24 48

      * - 参数
        - 方向
        - 形状/范围
        - 含义与局部约定
      * - ``np1``
        - in/out
        - 标量
        - 电子数。
      * - ``np2``
        - in/out
        - 标量
        - 离子数。
      * - ``npmax1``
        - in
        - 标量
        - 电子数组容量。
      * - ``npmax2``
        - in
        - 标量
        - 离子数组容量。
      * - ``par1``
        - in/out
        - ``(1:6,1:npmax1)``
        - 电子位置和速度。
      * - ``par2``
        - in/out
        - ``(1:6,1:npmax2)``
        - 离子位置和速度。
      * - ``dt``
        - in
        - 标量
        - 时间步长。
      * - ``e``
        - in
        - 标量
        - 基本电荷。
      * - ``m1``
        - in
        - 标量
        - 电子质量。
      * - ``m2``
        - in
        - 标量
        - 中性粒子质量。
      * - ``Nmax``
        - in
        - 标量
        - 截面表的能量节点数。
      * - ``Ntype``
        - in
        - 标量
        - 碰撞通道数。
      * - ``cross_section``
        - in
        - ``(1:2,1:Nmax,1:Ntype)``
        - 第一行为能量，第二行为对应的截面值。
      * - ``collision_type``
        - in
        - ``(1:Ntype)``
        - 碰撞通道编号。
      * - ``vti``
        - in
        - 标量
        - 新生离子各速度分量的标准差。
      * - ``vd``
        - in
        - ``(1:3)``
        - 新生离子的漂移速度。
      * - ``energy_excitation``
        - in
        - 标量
        - 激发能量阈值。
      * - ``energy_ionization``
        - in
        - 标量
        - 电离能量阈值。
      * - ``il``
        - in
        - ``(1:3)``
        - 本地有效网格单元的下界索引。
      * - ``iu``
        - in
        - ``(1:3)``
        - 本地有效网格单元的上界索引。
      * - ``den``
        - in
        - ``(il(1)-1:iu(1),il(2)-1:iu(2),il(3)-1:iu(3))``
        - 网格节点上的中性粒子数密度。
      * - ``S``
        - out
        - ``shape(den)``
        - 每次调用清零，累积各子步的节点加权电离计数。
      * - ``energy_min``
        - in
        - 标量
        - 计算碰撞频率上界的能量下限。
      * - ``energy_max``
        - in
        - 标量
        - 计算碰撞频率上界的能量上限。
      * - ``eV``
        - in
        - 标量
        - 散射角抽样时的能量换算因子。
      * - ``wei``
        - in
        - 标量
        - 粒子权重。
      * - ``nu_max``
        - in/out
        - 标量
        - 可选，总截面与速率乘积的上界，不含密度。
      * - ``event_channel``
        - out
        - ``(1:npmax1)``
        - 可选，每个粒子最后一次真实碰撞的通道编号，无碰撞时为 0。
      * - ``candidate_count``
        - out
        - 标量
        - 可选，各子步的候选粒子总数，包含空碰撞。
      * - ``max_tau``
        - in
        - 标量
        - 可选，全局频率上界与子步时长乘积的正上限。省略时只执行一步。
      * - ``rate_cache``
        - in/out
        - 标量
        - 可选，调用方持有的 ``g01_rate_cache`` 类型上界缓存。
      * - ``event_counts``
        - out
        - ``(1:3)``
        - 可选，本进程各通道在全部子步中发生的真实碰撞次数。

   省略 ``nu_max`` 或传入负值时自动计算上界。显式传零时，本进程跳过碰撞，仍参与 MPI 归约。只有未传入 ``rate_cache`` 时，正值才指定上界。
   自动算得的上界为零时，``nu_max`` 返回 ``-1.0``，下次调用仍按自动模式处理。

   .. rubric:: 局部假设

   碰撞例程假定粒子数组 ``par1`` 和 ``par2`` 中 ``1:3`` 是位置、``4:6`` 是速度。随机数来自 Fortran ``random_number``；能量、截面、密度和时间步单位必须由调用方保持自洽。这里不替调用方设置随机种子。

   .. rubric:: 实现逻辑

   例程按空碰撞法抽取候选粒子，再依据各通道的碰撞频率选择真实碰撞或空碰撞。
   激发和电离需严格超过相应阈值。电离前检查两种粒子容量，``sum(S)`` 为本进程电离次数乘 ``wei``。

.. container:: ap-lang ap-lang-en

   .. rubric:: Direct Purpose

   ``sub_G01_collision1`` uses the MCC algorithm of Vahedi and Surendra for electron-neutral elastic scattering, excitation and ionization.

   .. rubric:: Parameter Table

   .. list-table::
      :header-rows: 1
      :widths: 18 10 24 48

      * - Parameter
        - Direction
        - Shape/range
        - Meaning and local convention
      * - ``np1``
        - in/out
        - scalar
        - Number of electrons.
      * - ``np2``
        - in/out
        - scalar
        - Number of ions.
      * - ``npmax1``
        - in
        - scalar
        - Electron array capacity.
      * - ``npmax2``
        - in
        - scalar
        - Ion array capacity.
      * - ``par1``
        - in/out
        - ``(1:6,1:npmax1)``
        - Electron positions and velocities.
      * - ``par2``
        - in/out
        - ``(1:6,1:npmax2)``
        - Ion positions and velocities.
      * - ``dt``
        - in
        - scalar
        - Time step.
      * - ``e``
        - in
        - scalar
        - Elementary charge.
      * - ``m1``
        - in
        - scalar
        - Electron mass.
      * - ``m2``
        - in
        - scalar
        - Neutral particle mass.
      * - ``Nmax``
        - in
        - scalar
        - Number of energy nodes in the cross-section table.
      * - ``Ntype``
        - in
        - scalar
        - Number of collision channels.
      * - ``cross_section``
        - in
        - ``(1:2,1:Nmax,1:Ntype)``
        - Row 1 stores energies and row 2 the corresponding cross sections.
      * - ``collision_type``
        - in
        - ``(1:Ntype)``
        - Collision channel identifiers.
      * - ``vti``
        - in
        - scalar
        - Standard deviation of each velocity component of the new ion.
      * - ``vd``
        - in
        - ``(1:3)``
        - Drift velocity of the new ion.
      * - ``energy_excitation``
        - in
        - scalar
        - Excitation energy threshold.
      * - ``energy_ionization``
        - in
        - scalar
        - Ionization energy threshold.
      * - ``il``
        - in
        - ``(1:3)``
        - Lower indices of local active cells.
      * - ``iu``
        - in
        - ``(1:3)``
        - Upper indices of local active cells.
      * - ``den``
        - in
        - ``(il(1)-1:iu(1),il(2)-1:iu(2),il(3)-1:iu(3))``
        - Neutral number density at grid nodes.
      * - ``S``
        - out
        - ``shape(den)``
        - Weighted nodal ionization counts over all substeps, reset on entry.
      * - ``energy_min``
        - in
        - scalar
        - Lower energy limit for the collision frequency bound.
      * - ``energy_max``
        - in
        - scalar
        - Upper energy limit for the collision frequency bound.
      * - ``eV``
        - in
        - scalar
        - Energy conversion factor for scattering angle sampling.
      * - ``wei``
        - in
        - scalar
        - Particle weight.
      * - ``nu_max``
        - in/out
        - scalar
        - Optional upper bound on total cross section times speed, excluding density.
      * - ``event_channel``
        - out
        - ``(1:npmax1)``
        - Optional channel of the last real collision per particle, or 0 if none.
      * - ``candidate_count``
        - out
        - scalar
        - Optional total number of candidates over all substeps, including null collisions.
      * - ``max_tau``
        - in
        - scalar
        - Optional positive limit on the global frequency bound times the substep duration. The default is one step.
      * - ``rate_cache``
        - in/out
        - scalar
        - Optional caller-owned bound cache of type ``g01_rate_cache``.
      * - ``event_counts``
        - out
        - ``(1:3)``
        - Optional local counts of all real collisions per channel over all substeps.

   Omit ``nu_max`` or pass a negative value to compute the bound automatically. An explicit zero skips local collisions while the rank still participates in the MPI reduction. A positive value sets the bound only without ``rate_cache``.
   If the computed bound is zero, ``nu_max`` returns ``-1.0`` to keep automatic evaluation active on the next call.

   .. rubric:: Local Assumptions

   Collision routines assume ``par1`` and ``par2`` store position in ``1:3`` and velocity in ``4:6``. Random numbers come from Fortran ``random_number``. Units of energy, cross section, density, and time step must be kept self-consistent by the caller. These routines do not seed the RNG.

   .. rubric:: Implementation Notes

   The null-collision method samples candidates and uses the channel frequencies to select a real or null collision.
   Excitation and ionization require energy strictly above threshold. Ionization checks both capacities. The local ionization count times ``wei`` gives ``sum(S)``.

   .. rubric:: Generated API

   .. doxygenfile:: sub_G01_collision1.f90

.. Contribution history
   2026-12-16 21:46 +08:00 | Baisheng Wang
   2026-12-17 11:05 +08:00 | Baisheng Wang
   2026-12-17 14:44 +08:00 | Baisheng Wang

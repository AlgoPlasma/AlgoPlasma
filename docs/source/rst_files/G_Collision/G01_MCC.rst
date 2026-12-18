G01_MCC
=======

.. toctree::
    :maxdepth: 1
    :hidden:

    G01_MCC/mod_G01_collision
    G01_MCC/sub_G01_load_cross_section
    G01_MCC/fun_G01_cross_section
    G01_MCC/sub_G01_collision1
    G01_MCC/sub_G01_collision2
    G01_MCC/sub_G01_electron

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 模块定位

   ``G01_MCC`` 是采用空碰撞法的蒙特卡罗碰撞（MCC）模块。它读取碰撞截面表，
   用截面和粒子速度计算各类碰撞频率，随机选取本步需要测试的粒子，并按碰撞类型更新速度、
   生成电离二次粒子或累积电离源项。

   .. list-table:: 文件角色
      :header-rows: 1
      :widths: 34 66

      * - 文件
        - 角色
      * - :doc:`mod_G01_collision.f90 <G01_MCC/mod_G01_collision>`
        - 模块入口，引入 G01 的截面读取、插值、电子碰撞和离子碰撞例程。
      * - :doc:`sub_G01_load_cross_section.f90 <G01_MCC/sub_G01_load_cross_section>`
        - 从两列文本文件读取能量-截面表，并把短表补到 ``Nmax``。
      * - :doc:`fun_G01_cross_section.f90 <G01_MCC/fun_G01_cross_section>`
        - 对严格递增的能量表做线性插值，超出表范围时使用边界截面。
      * - :doc:`sub_G01_collision1.f90 <G01_MCC/sub_G01_collision1>`
        - 电子-中性粒子 MCC；支持弹性散射、激发和电离，并在电离时生成新电子/离子。
      * - :doc:`sub_G01_collision2.f90 <G01_MCC/sub_G01_collision2>`
        - 离子-中性粒子 MCC；支持电荷交换和离子-中性粒子弹性散射。
      * - :doc:`sub_G01_electron.f90 <G01_MCC/sub_G01_electron>`
        - 电子碰撞后的散射角、能量损失和二次粒子速度抽样。

   .. rubric:: 空碰撞流程

   当前 ``G01_MCC`` 的空碰撞选择流程、电子散射角抽样和散射角几何示意遵循
   Vahedi 和 Surendra 的 MCC 算法文献。

   为避免每个时间步对所有粒子逐个计算碰撞概率，MCC 先构造一个覆盖指定能区和各进程网格节点的频率上界
   ``nu_prime``：

   .. math::

      \nu' = \max_{x,E}\left(n_t(x)\,\sigma_T(E)\,v(E)\right)
           = \max_x n_t(x)\,\max_E\left(\sigma_T(E)v(E)\right)

   时间步 ``dt`` 内被抽中进入碰撞测试的最大概率为

   .. math::

      P_{\mathrm{null}} = 1 - \exp(-\nu' \Delta t)

   例程对 ``P_null * np`` 随机取整得到本步测试粒子数 ``Nc``，随机选取不重复粒子。对每个被选粒子，
   先根据当前位置插值得到中性粒子密度 ``n_t``，再对每个碰撞类型计算

   .. math::

      \nu_j(E_i) = n_t\,\sigma_j(E_i)\,v_i

   随机数 ``R`` 落入累积区间 ``sum(nu_1..nu_j) / nu_prime`` 时执行第 ``j`` 类真实碰撞；
   若没有落入任何真实碰撞区间，则本次测试为空碰撞，粒子状态保持不变。

   .. rubric:: 已实现的碰撞类型

   ``sub_G01_collision1`` 用 ``collision_type`` 区分电子碰撞：

   - ``1``：电子-中性粒子弹性散射。
   - ``2``：激发；电子损失 ``energy_excitation``。
   - ``3``：电离；电子损失 ``energy_ionization``，产生一个新电子和一个新离子，并把源项沉积到 ``S``。

   ``sub_G01_collision2`` 用 ``collision_type`` 区分离子碰撞：

   - ``1``：电荷交换，离子速度替换为抽样得到的中性粒子速度。
   - ``2``：等质量弹性散射，在质心系各向同性抽样。

   ``G01_MCC`` 尚未实现分子解离、解离电离和解离附着。

   .. rubric:: 电子散射角和能量损失

   电子碰撞核使用 Vahedi 风格的角度抽样。入射电子能量为 ``energy`` 时，散射角满足

   .. math::

      \cos\chi =
      \frac{2 + \epsilon - 2(1+\epsilon)^R}{\epsilon}

   其中 ``R`` 是 ``[0,1]`` 上的均匀随机数，``epsilon`` 是按例程参数 ``eV`` 缩放后的能量。
   方位角 ``phi = 2 pi R'`` 均匀抽样。弹性碰撞的能量损失按

   .. math::

      \Delta E = \frac{2m_e}{m_n}(1-\cos\chi)E

   激发直接扣除激发阈值，电离把剩余能量在保留电子和新电子之间平均分配。
   次级电子按分得的能量独立抽样散射角，能量趋于零时方向趋于各向同性。

   .. figure:: ../../images/G_Collision/G01_MCC_scatterangle.png
      :align: center
      :width: 50%
      :name: G01_MCC_scatterangle

      电子碰撞散射角几何关系；图示来自 Vahedi 和 Surendra (1995)。

   .. rubric:: 参考文献

   .. raw:: html

      <ul>
        <li>V. Vahedi and M. Surendra, <em>A Monte Carlo collision model for the particle-in-cell method: applications to argon and oxygen discharges</em>, <em>Computer Physics Communications</em> 87 (1995) 179-198. DOI: <a href="https://doi.org/10.1016/0010-4655(94)00171-W" target="_blank" rel="noopener noreferrer">10.1016/0010-4655(94)00171-W</a>.</li>
      </ul>

   .. rubric:: 调用注意

   - 显式传入 ``nu_max=0`` 时，本进程跳过碰撞，仍参加 MPI 归约。零值优先于缓存。自动算得的上界为零时，``nu_max`` 返回 ``-1.0``，以便下次继续自动计算。
   - 省略 ``nu_max`` 或传入负值时，自动计算总截面乘速率的上界，不含密度。复用正值时，换表或改变能区、质量、电荷后须重置，也可传 ``rate_cache`` 自动更新，此时忽略传入的正值。
   - 频率上界或它与时间步长的乘积溢出时，例程报错并终止。默认只抽样一次。可传正数 ``max_tau`` 限制频率上界与子步时长的乘积，上述抽样过程按子步执行。
   - ``den`` 和 ``S`` 使用 ``il(1)-1:iu(1)`` 等节点范围，粒子坐标需要落在可插值的网格单元内。
   - 位置使用网格索引坐标，各维范围为 ``[il-1,iu]``，上端点使用最后一个单元。
   - ``np1`` 和 ``np2`` 可能因电离增加；调用方需要保证 ``npmax1`` 和 ``npmax2`` 留有容量。
   - 截面表的能量单位、粒子质量、电荷常数和 ``eV`` 换算需要由调用方保持一致。

   .. raw:: html

      <div class="ap-home-footer-band">
        <p><strong>贡献者</strong></p>
        <p class="ap-home-contact">谢礼桓 (2025/12/18) · 哈尔滨工业大学</p>
        <p class="ap-home-contact">王佰胜 (2026/12/17) · 哈尔滨工业大学</p>
      </div>

.. container:: ap-lang ap-lang-en

   .. rubric:: Module Role

   ``G01_MCC`` implements a null-collision Monte Carlo Collision layer. It loads
   tabulated collision cross sections, evaluates collision frequencies from
   cross sections and particle speed, samples particles that need collision
   tests in the current step, and then updates velocities, creates ionization
   products, or accumulates ionization source terms.

   .. list-table:: File Roles
      :header-rows: 1
      :widths: 34 66

      * - File
        - Role
      * - :doc:`mod_G01_collision.f90 <G01_MCC/mod_G01_collision>`
        - Module wrapper including the G01 table loader, interpolation helper, electron collision routine, and ion collision routine.
      * - :doc:`sub_G01_load_cross_section.f90 <G01_MCC/sub_G01_load_cross_section>`
        - Load a two-column energy/cross-section table and extend short tables to ``Nmax``.
      * - :doc:`fun_G01_cross_section.f90 <G01_MCC/fun_G01_cross_section>`
        - Linearly interpolate a strictly increasing energy grid and clamp out-of-range energies to boundary values.
      * - :doc:`sub_G01_collision1.f90 <G01_MCC/sub_G01_collision1>`
        - Electron-neutral MCC for elastic scattering, excitation, and ionization, including secondary electron/ion creation.
      * - :doc:`sub_G01_collision2.f90 <G01_MCC/sub_G01_collision2>`
        - Ion-neutral MCC for charge exchange and ion-neutral elastic scattering.
      * - :doc:`sub_G01_electron.f90 <G01_MCC/sub_G01_electron>`
        - Sample electron scattering angles, energy loss, and secondary-particle velocities.

   .. rubric:: Null-Collision Workflow

   The current ``G01_MCC`` null-collision selection workflow, electron
   scattering-angle sampling, and scattering-angle geometry follow the MCC
   algorithm paper by Vahedi and Surendra.

   To avoid testing every particle against every physical reaction in every time
   step, MCC first constructs a frequency bound ``nu_prime`` over the specified
   energy interval and the grid nodes on all ranks:

   .. math::

      \nu' = \max_{x,E}\left(n_t(x)\,\sigma_T(E)\,v(E)\right)
           = \max_x n_t(x)\,\max_E\left(\sigma_T(E)v(E)\right)

   The maximum probability that a particle is selected for collision testing
   during one time step ``dt`` is

   .. math::

      P_{\mathrm{null}} = 1 - \exp(-\nu' \Delta t)

   The routines stochastically round ``P_null * np`` to obtain the number ``Nc`` of particles to
   test, then randomly select distinct particles. For each selected particle,
   the neutral density ``n_t`` is interpolated from the particle position, and
   each reaction frequency is evaluated as

   .. math::

      \nu_j(E_i) = n_t\,\sigma_j(E_i)\,v_i

   A random number ``R`` selects reaction ``j`` when it falls inside the
   cumulative interval ``sum(nu_1..nu_j) / nu_prime``. If no physical interval is
   selected, the event is a null collision and the particle state is unchanged.

   .. rubric:: Implemented Collision Types

   ``sub_G01_collision1`` uses ``collision_type`` for electron collisions:

   - ``1``: electron-neutral elastic scattering.
   - ``2``: excitation; the electron loses ``energy_excitation``.
   - ``3``: ionization; the electron loses ``energy_ionization``, a new electron and ion are created, and the source term is deposited into ``S``.

   ``sub_G01_collision2`` uses ``collision_type`` for ion collisions:

   - ``1``: charge exchange, replacing the ion velocity with a sampled neutral velocity.
   - ``2``: equal-mass elastic scattering with isotropic sampling in the center-of-mass frame.

   ``G01_MCC`` does not yet implement molecular dissociation, dissociative ionization or dissociative attachment.

   .. rubric:: Electron Scattering and Energy Loss

   The electron kernel uses Vahedi-style angular sampling. For an incident
   electron energy ``energy``, the scattering angle satisfies

   .. math::

      \cos\chi =
      \frac{2 + \epsilon - 2(1+\epsilon)^R}{\epsilon}

   where ``R`` is a uniform random number in ``[0,1]`` and ``epsilon`` is the
   energy scaled by the routine argument ``eV``. The azimuthal angle
   ``phi = 2 pi R'`` is sampled uniformly. Elastic energy loss is

   .. math::

      \Delta E = \frac{2m_e}{m_n}(1-\cos\chi)E

   Excitation subtracts the excitation threshold directly. Ionization splits the
   remaining energy equally between the retained electron and the new electron.
   The secondary samples its angle independently using its own energy. Its direction becomes isotropic in the zero-energy limit.

   .. figure:: ../../images/G_Collision/G01_MCC_scatterangle.png
      :align: center
      :width: 50%
      :name: G01_MCC_scatterangle_en

      Electron collision scattering-angle geometry; figure from Vahedi and Surendra (1995).

   .. rubric:: Reference

   .. raw:: html

      <ul>
        <li>V. Vahedi and M. Surendra, <em>A Monte Carlo collision model for the particle-in-cell method: applications to argon and oxygen discharges</em>, <em>Computer Physics Communications</em> 87 (1995) 179-198. DOI: <a href="https://doi.org/10.1016/0010-4655(94)00171-W" target="_blank" rel="noopener noreferrer">10.1016/0010-4655(94)00171-W</a>.</li>
      </ul>

   .. rubric:: Calling Notes

   - An explicit ``nu_max=0`` skips local collisions even with a cache. The rank still participates in the MPI reduction. If the computed bound is zero, ``nu_max`` returns ``-1.0`` so the next call stays in automatic mode.
   - Omit ``nu_max`` or pass a negative value to bound total cross section times speed before density. Reset a reused positive bound after changes to tables, limits, mass or charge, or pass ``rate_cache`` for automatic updates. With a cache, a positive input is ignored.
   - The routine aborts with a diagnostic if the frequency bound or its product with the time step overflows. The default is one step. A positive ``max_tau`` limits the frequency bound times substep duration. Sampling then repeats for each substep.
   - ``den`` and ``S`` use node ranges such as ``il(1)-1:iu(1)``. Particle positions must remain inside cells that can be interpolated from those nodes.
   - Use grid index coordinates in ``[il-1,iu]`` on each axis. The upper endpoint uses the last cell.
   - ``np1`` and ``np2`` may increase after ionization, so callers must leave capacity in ``npmax1`` and ``npmax2``.
   - Cross-section energy units, particle masses, charge constants, and the ``eV`` conversion factor must be kept consistent by the caller.

   .. raw:: html

      <div class="ap-home-footer-band">
        <p><strong>Contributors</strong></p>
        <p class="ap-home-contact">Lihuan XIE (2025/12/18) · Harbin Institute of Technology</p>
        <p class="ap-home-contact">Baisheng WANG (2026/12/17) · Harbin Institute of Technology</p>
      </div>

.. Contribution history
   2026-12-16 21:44 +08:00 | Baisheng Wang
   2026-12-17 11:05 +08:00 | Baisheng Wang
   2026-12-17 14:44 +08:00 | Baisheng Wang

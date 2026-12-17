G01_MCC Validation
==================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   ``tests/009_collision/G01_MCC`` 使用合成数据检查
   :doc:`G01_MCC </rst_files/G_Collision/G01_MCC>` 的截面读取、散射抽样和碰撞过程。
   测试不涉及特定气体截面数据的物理适用性。

   .. list-table:: 测试内容
      :header-rows: 1
      :widths: 30 70

      * - 输入文件或测试程序
        - 验证内容
      * - ``cross_section_exact_nmax.dat``
        - 恰好包含 ``Nmax`` 行；检查数值完整载入且文件结尾探测不越界。
      * - ``cross_section_too_many_rows.dat``
        - 包含 ``Nmax + 1`` 行；检查加载器输出诊断、以非零状态退出，并且
          AddressSanitizer 不报告数组越界。
      * - ``test_mcc.f90`` （可选）
        - 检查次级电子低能极限、单步和多子步电离概率、加权源项、离子散射及电荷交换。

   .. rubric:: 默认测试

   从仓库根目录运行。默认只需 Bash 和支持 AddressSanitizer 的 GNU Fortran。

   .. code-block:: bash

      bash tests/009_collision/G01_MCC/run.sh

   ``source_f90/main.f90`` 核对恰好装满数组的截面表。
   ``source_f90/test_too_many_rows.f90`` 故意读取超长表，因此会看到 ``ERROR: i > Nmax`` 和 ``STOP 1``。
   ``run.sh`` 检查错误信息、非零退出状态和 AddressSanitizer 输出。两项通过时可看到以下两行。

   .. code-block:: text

      PASS: exact-length cross-section table loaded.
      PASS: oversized cross-section table rejected without an out-of-bounds access.

   .. rubric:: 可选的 MCC 测试

   安装 ``mpifort`` 和 ``mpirun`` 后，以下命令会先运行默认测试，再编译并运行完整的 MPI 模块。

   .. code-block:: bash

      G01_MPI_TEST=1 bash tests/009_collision/G01_MCC/run.sh

   ``source_f90/test_mcc.f90`` 分别使用单精度和双精度，每种精度运行 1 个和 2 个 MPI 进程。
   ``real bytes`` 表示实数所占字节数，``ranks`` 表示进程数。默认测试的两条成功信息之后应出现以下五行。

   .. code-block:: text

      PASS: G01 MCC, real bytes=4, ranks=1
      PASS: G01 MCC, real bytes=4, ranks=2
      PASS: G01 MCC, real bytes=8, ranks=1
      PASS: G01 MCC, real bytes=8, ranks=2
      PASS: energy range, ionization capacity and overflow diagnostics.

   .. rubric:: 验证内容与通过判据

   - **截面与上界**　检查非等距插值、表外端点值和零速率能区。自动求零后直接复用 ``nu_max``。原位修改截面后，缓存上界应从 0 更新为 1。
     离子用例命中零值缓存后扩展能区，检查上界更新为 :math:`\sqrt{2}`。
     对速率系数 :math:`\sqrt{E}(1-E/2)`，检查区间 :math:`[0,1]` 内的最大值 :math:`(2/3)^{3/2}`。
   - **零值兼容性**　显式传零时电子和离子均不碰撞，省略上界时冷靶电荷交换使离子停止。另测双进程中仅一个进程禁用碰撞。
   - **次级电子散射**　四组能量各抽样 100000 次，检查次级电子能量及散射极角。
     七个余弦分界点的累计概率与解析值的绝对差均不得超过 0.01。
     第一组入射能量刚超过电离阈值，前向概率应接近 1/2。
   - **电离与源项**　阈值处不产生新粒子。超过阈值后，每次电离新增一个电子和一个离子。
     集中电离用例的粒子权重为 3，要求 ``sum(S)`` 与电离次数的 3 倍相对误差不超过 ``1e-6``。
   - **子步概率**　分别取 :math:`m=1` 和 :math:`m=100` 个子步。
     本例中频率上界乘总时长为 1，真实频率为上界的 1/10，电离后两个电子的能量均低于阈值。
     电离比例与离散期望 :math:`1-[1-(1-\exp(-1/m))/10]^m` 的绝对差不得超过 0.005。
   - **离子碰撞**　电荷交换后离子速度应等于冷靶漂移速度。弹性散射保持质心系相对速率。
     在靶静止系，碰后与碰前动能之比的一阶和二阶矩与 1/2、1/3 的绝对差各不得超过 0.01。
   - **MPI 归约**　双进程用例将最大密度放在无粒子的进程上，用全局频率上界核对候选数，并检查网格上端点的碰撞计数。

   单、双精度下，``outside_next`` 验证自动求零后的下一步仍能发现粒子能量越界。
   ``overflow_dt0`` 和 ``overflow_dt1`` 分别在时间步长为 0 和 1 时检查频率上界溢出。
   双精度另用 ``overflow_tau`` 检查频率上界与时间步长的乘积溢出，``outside`` 和 ``full`` 分别检查初次调用时能区不足和离子数组已满。
   只有收到预期诊断及非零退出状态，脚本才会输出最后一条 ``PASS``。全部通过时 ``run.sh`` 返回零。

   .. rubric:: 清理

   以下命令只删除本测试目录下的 ``build/``。

   .. code-block:: bash

      bash tests/009_collision/G01_MCC/clean.sh

   .. raw:: html

      <div class="ap-home-footer-band">
        <p><strong>贡献者</strong></p>
        <p class="ap-home-contact">赵隐剑 (2026/08/16) · 哈尔滨工业大学</p>
        <p class="ap-home-contact">王佰胜 (2026/12/17) · 哈尔滨工业大学</p>
      </div>

.. container:: ap-lang ap-lang-en

   ``tests/009_collision/G01_MCC`` uses synthetic inputs to check table loading,
   scattering and collisions in :doc:`G01_MCC </rst_files/G_Collision/G01_MCC>`.
   The tests do not assess the suitability of cross sections for a particular gas.

   .. list-table:: Test Cases
      :header-rows: 1
      :widths: 30 70

      * - Input file or test program
        - What it verifies
      * - ``cross_section_exact_nmax.dat``
        - Contains exactly ``Nmax`` rows; checks value preservation and a safe
          end-of-file probe.
      * - ``cross_section_too_many_rows.dat``
        - Contains ``Nmax + 1`` rows; checks for a diagnostic, a nonzero exit
          status, and no AddressSanitizer array-bound report.
      * - ``test_mcc.f90`` (optional)
        - Check the low-energy secondary limit, ionization probabilities with and without substeps, the weighted source, ion scattering and charge exchange.

   .. rubric:: Default tests

   Run from the repository root. The default tests require Bash and GNU Fortran with AddressSanitizer.

   .. code-block:: bash

      bash tests/009_collision/G01_MCC/run.sh

   ``source_f90/main.f90`` checks a table that exactly fills the array.
   ``source_f90/test_too_many_rows.f90`` deliberately reads an oversized table, so
   ``ERROR: i > Nmax`` and ``STOP 1`` are expected. ``run.sh`` checks the diagnostic,
   nonzero exit status and AddressSanitizer output. Look for both success messages.

   .. code-block:: text

      PASS: exact-length cross-section table loaded.
      PASS: oversized cross-section table rejected without an out-of-bounds access.

   .. rubric:: Optional MCC tests

   With ``mpifort`` and ``mpirun`` installed, this command runs the default tests first,
   then builds and tests the full MPI module.

   .. code-block:: bash

      G01_MPI_TEST=1 bash tests/009_collision/G01_MCC/run.sh

   ``source_f90/test_mcc.f90`` runs in single and double precision, each on one and two MPI ranks.
   ``real bytes`` gives the real storage size in bytes and ``ranks`` gives the process count.
   The two default success messages should be followed by five more lines.

   .. code-block:: text

      PASS: G01 MCC, real bytes=4, ranks=1
      PASS: G01 MCC, real bytes=4, ranks=2
      PASS: G01 MCC, real bytes=8, ranks=1
      PASS: G01 MCC, real bytes=8, ranks=2
      PASS: energy range, ionization capacity and overflow diagnostics.

   .. rubric:: Checks and acceptance criteria

   - **Cross sections and bounds.** Check nonuniform interpolation, endpoint clamping and a zero-rate interval.
     Reuse ``nu_max`` after an automatic zero. Editing the table in place must change the cached bound from 0 to 1.
     In the ion test, expanding the energy range after a zero cache hit must update the bound to :math:`\sqrt{2}`. For
     :math:`\sqrt{E}(1-E/2)`, the maximum on :math:`[0,1]` is :math:`(2/3)^{3/2}`.
   - **Zero override.** An explicit zero skips electron and ion collisions. Omitting the bound stops the ion by charge exchange with a cold stationary target. The two-rank test also disables collisions on just one rank.
   - **Secondary scattering.** Check secondary energy and polar angle with 100000 samples at each of four energies.
     The absolute probability error at each of seven cosine cutoffs must be at most 0.01.
     Just above threshold, the first case has a forward probability close to 1/2.
   - **Ionization and source.** No particles are created at threshold. Each ionization adds one electron and one ion.
     For events at a common position with particle weight 3, ``sum(S)`` must agree with three times the
     ionization count to within a relative error of ``1e-6``.
   - **Substep probability.** The test uses :math:`m=1` and :math:`m=100` substeps. The rate bound times
     the total duration is 1, the actual rate is one tenth of the bound, and both outgoing electrons are
     below threshold. The ionization fraction must agree with :math:`1-[1-(1-\exp(-1/m))/10]^m` within an absolute error of 0.005.
   - **Ion collisions.** Charge exchange must return the cold target drift velocity. Elastic scattering preserves
     the relative speed in the center-of-mass frame. In the target rest frame, the first two moments of the
     final-to-initial kinetic energy ratio must agree with 1/2 and 1/3 within 0.01 each.
   - **MPI reduction.** The two-rank test places the highest density on the empty rank. It checks candidate
     counts against the global frequency bound and collision counts at the upper grid node.

   In both precisions, ``outside_next`` checks energy coverage on the step after an automatic zero.
   ``overflow_dt0`` and ``overflow_dt1`` check frequency overflow at time steps of 0 and 1.
   In double precision, ``overflow_tau`` checks overflow of frequency times step length. ``outside`` and ``full`` check
   insufficient initial energy coverage and exhausted ion storage. All cases must exit with nonzero status and the expected diagnostic before the last ``PASS``.
   ``run.sh`` returns zero on success.

   .. rubric:: Cleanup

   This command removes only the local ``build/`` directory.

   .. code-block:: bash

      bash tests/009_collision/G01_MCC/clean.sh

   .. raw:: html

      <div class="ap-home-footer-band">
        <p><strong>Contributors</strong></p>
        <p class="ap-home-contact">Yinjian ZHAO (2026/08/16) · Harbin Institute of Technology</p>
        <p class="ap-home-contact">Baisheng WANG (2026/12/17) · Harbin Institute of Technology</p>
      </div>

.. Contribution history
   2026-08-16 19:36 +08:00 | Yinjian Zhao | git f5945e401ab8
   2026-12-16 22:25 +08:00 | Baisheng Wang
   2026-12-17 11:05 +08:00 | Baisheng Wang
   2026-12-17 14:44 +08:00 | Baisheng Wang

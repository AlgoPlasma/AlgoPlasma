009_collision Tests
===================

.. toctree::
   :maxdepth: 1

   G02_collision_box
   G02_MCC verification and performance </rst_files/G_Collision/G02_MCC_network/swarm_performance>
   G03_DSMC Validation <G03_DSMC>

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: G01 MCC 截面表加载器回归测试

   ``tests/009_collision/G01_MCC`` 检查
   :doc:`sub_G01_load_cross_section </rst_files/G_Collision/G01_MCC/sub_G01_load_cross_section>`
   的数组边界行为。测试数据是合成的两列数值，不表示真实碰撞截面，也不验证完整
   MCC 碰撞物理。

   .. list-table:: 测试内容
      :header-rows: 1
      :widths: 30 70

      * - 输入
        - 验证内容
      * - ``cross_section_exact_nmax.dat``
        - 恰好包含 ``Nmax`` 行；检查数值完整载入且文件结尾探测不越界。
      * - ``cross_section_too_many_rows.dat``
        - 包含 ``Nmax + 1`` 行；检查加载器输出诊断、以非零状态退出，并且
          AddressSanitizer 不报告数组越界。

   从仓库根目录运行：

   .. code-block:: bash

      bash tests/009_collision/G01_MCC/clean.sh
      bash tests/009_collision/G01_MCC/run.sh

   成功时会打印两条 ``PASS`` 信息。完成后运行：

   .. code-block:: bash

      bash tests/009_collision/G01_MCC/clean.sh

   清理命令只删除该测试目录下的 ``build/``。

   .. rubric:: G02 零维碰撞盒与回归测试

   :ref:`MCC 测试依据与文献 <g02-test-references-zh>` 对应 C01 概率检查、
   两体守恒和碰撞盒解析曲线，并区分物理模型验证与软件回归。

   库的 C++ 源码和头文件位于 ``G_Collision/G02_MCC_network/``。测试在运行时生成合成 CSV，不携带数据文件或空白表格。用户模型写法见 :doc:`CSV 数据格式 </rst_files/G_Collision/G02_MCC_network/csv_format>`。

   初学者先看 :ref:`碰撞盒教程 <g02-collision-box-zh>`：
   它观察热粒子与冷气体的碰撞，并解释“零维”、温度与整体运动，以及怎样读结果。
   下面的回归测试用于检查修改代码后原有功能是否仍正常。

   ``tests/009_collision/G02_MCC_network`` 独立构建 G02，验证模型包、插值、
   碰撞算法和 C++ 批量接口；启用 MPI/OpenMP 时还运行并行测试。
   :doc:`零维碰撞盒 <G02_collision_box>`
   使用合成等质量弹性模型，检查总动量与能量收支、随机碰撞次数、平均速度随时间的变化和末态分布，
   并包含零密度、零时间步等对照。检查失败时测试返回非零状态。

   从仓库根目录运行完整默认测试及手动算例：

   .. code-block:: bash

      bash tests/009_collision/G02_MCC_network/run.sh
      bash tests/009_collision/G02_MCC_network/examples/collision_box/run.sh

   默认测试需要 C++20 编译器和 CMake 3.20 或以上。
   CTest 是自动逐项运行测试的工具；默认脚本还检查内存越界等程序错误。
   完成时应看到 ``100% tests passed``；手动算例应打印 ``collision_box: PASS``。
   算例的 ``checks.csv`` 中 ``true`` 表示该项通过，``false`` 表示失败。

   算例将 CSV 和图片写入其已忽略的 ``results/`` 目录。数据仅供软件验证，
   不得用于科研结论；参数与判据见 :ref:`零维碰撞盒教程 <g02-collision-box-zh>`。

   .. rubric:: G03 DSMC 回归测试与碰撞弛豫

   ``tests/009_collision/G03_DSMC`` 按当前柱坐标接口执行八个核心检查组，
   并对三种模型与两种调度分别运行 200 微秒的弛豫回归，检查后期时间均值的相对平衡误差。
   :doc:`G03_DSMC Validation <G03_DSMC>` 展示代表性弛豫图，说明读图方法、通过条件与检查范围。
   :ref:`无 PIC 耦合的完整流程验证 <g03-xenon-a1>` 在同页对照文献中的等密度线、中径密度和轴向速度。
   默认将六组时间序列、汇总表、图片和日志保存在测试目录的 ``results/`` 中。

   .. code-block:: bash

      bash tests/009_collision/G03_DSMC/run.sh

.. container:: ap-lang ap-lang-en

   .. rubric:: G01 MCC Cross-Section Loader Regression Test

   ``tests/009_collision/G01_MCC`` checks the array-bound behavior of
   :doc:`sub_G01_load_cross_section </rst_files/G_Collision/G01_MCC/sub_G01_load_cross_section>`.
   The two-column inputs are synthetic: they are not physical cross sections,
   and this test does not validate the complete MCC collision model.

   .. list-table:: Test Cases
      :header-rows: 1
      :widths: 30 70

      * - Input
        - What it verifies
      * - ``cross_section_exact_nmax.dat``
        - Contains exactly ``Nmax`` rows; checks value preservation and a safe
          end-of-file probe.
      * - ``cross_section_too_many_rows.dat``
        - Contains ``Nmax + 1`` rows; checks for a diagnostic, a nonzero exit
          status, and no AddressSanitizer array-bound report.

   Run from the repository root:

   .. code-block:: bash

      bash tests/009_collision/G01_MCC/clean.sh
      bash tests/009_collision/G01_MCC/run.sh

   A successful run prints two ``PASS`` messages. Clean the generated executable
   files with:

   .. code-block:: bash

      bash tests/009_collision/G01_MCC/clean.sh

   The clean script removes only this test directory's ``build/`` directory.

   .. rubric:: G02 Collision-Box and Regression Tests

   :ref:`MCC verification references <g02-test-references-en>` map the C01 probability
   checks, binary conservation and analytic box curves to their bases, distinguishing
   model verification from software regression.

   Library C++ sources/headers are in ``G_Collision/G02_MCC_network/``. Tests generate synthetic CSV at runtime; no data files or blank tables are shipped. See :doc:`CSV format </rst_files/G_Collision/G02_MCC_network/csv_format>` for user input.

   Start with the :ref:`collision-box tutorial <g02-collision-box-en>` for hot particles in a cold gas,
   zero-dimensional modeling, temperature versus drift, and reading the output.
   Regression tests check that existing behavior still works after code changes.

   ``tests/009_collision/G02_MCC_network`` independently builds G02 and tests
   model packages, interpolation, collision algorithms and C++ batching and optional MPI/OpenMP paths. The zero-dimensional collision box
   in :doc:`G02_collision_box <G02_collision_box>` uses a
   synthetic equal-mass elastic model. It checks conservation, Poisson collision
   counts, the time evolution of mean velocities, and the final distribution, with zero-density
   and zero-time-step controls. A failed check returns a nonzero status.

   From the repository root, run the default suite and the manual example:

   .. code-block:: bash

      bash tests/009_collision/G02_MCC_network/run.sh
      bash tests/009_collision/G02_MCC_network/examples/collision_box/run.sh

   The default tests need a C++20 compiler and CMake 3.20 or newer.
   CTest runs each test automatically; the default script also checks memory errors.
   Look for ``100% tests passed`` and, for the manual example, ``collision_box: PASS``.
   In its ``checks.csv``, ``true`` means a check passed and ``false`` means it failed.

   The example writes CSV files and plots to its ignored ``results/`` directory.
   Its data are for software validation only, not scientific conclusions; see
   the :ref:`collision-box tutorial <g02-collision-box-en>` for parameters and pass criteria.

   .. rubric:: G03 DSMC Regression Tests and Collision Relaxation

   ``tests/009_collision/G03_DSMC`` runs eight core groups through the current cylindrical
   interface and six 200-microsecond relaxation checks covering three models and two schedules.
   The relaxation checks compare late-time means with equilibrium targets using a 1% relative tolerance.
   :doc:`G03_DSMC Validation <G03_DSMC>` shows measured plots and explains analytic
   references, statistical tolerances and CSV columns.
   :ref:`Full neutral-flow validation without PIC <g03-xenon-a1>` on the same validation page compares density contours and mid-radius profiles with published results.
   Time series, a summary,
   figures and the run log are saved in the test directory's ``results/`` folder.

   .. code-block:: bash

      bash tests/009_collision/G03_DSMC/run.sh

.. G02 contribution history (Git author dates; edit times include timezone).
   2026-08-16 19:36 +08:00 | Yinjian Zhao | git f5945e401ab8
   2026-09-30 10:10 +08:00 | Zhe Liu | git 37d5c58960b2
   2026-10-04 15:26 +08:00 | Zhe Liu | git 1fe22b59e443
   2026-10-06 14:45 +08:00 | Yinjian Zhao | git 99fec723da7a
   2026-11-01 14:31 +08:00 | Zhongping Zhao | git 7db6abe64093
   2026-11-25 11:54 +08:00 | Wushun Zhang | git 65cc283b8592
   2026-11-25 15:54 +08:00 | Wushun Zhang | edit (Codex-assisted)
   2026-11-25 20:26 +08:00 | Wushun Zhang | edit (Codex-assisted)

.. 2026-12-07 18:21 +08:00 | Zhongping Zhao | edit (Codex-assisted)

.. 2026-12-16 20:06 +08:00 | Yingjie Chen | Codex-assisted

.. 2026-12-16 20:54 +08:00 | Yingjie Chen | Codex-assisted
.. 2026-12-16 21:47 +08:00 | Yingjie Chen | Codex-assisted

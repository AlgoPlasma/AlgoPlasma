013_boundary Tests
===================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 测试范围与关联模块

   本页记录 ``tests/013_boundary/L02_embedded_boundary`` 中的 CMake/CTest 自动化回归测试，
   用于验证 :doc:`L_Boundary </rst_files/L_Boundary>` 下的
   :doc:`L02 嵌入边界模块 </rst_files/L_Boundary/L02_embedded_boundary>`。
   算法与接口说明见 :doc:`L02 程序说明 </rst_files/L_Boundary/L02_embedded_boundary/program_guide>`
   和 :doc:`L02 高阶 CEB 与验证 </rst_files/L_Boundary/L02_embedded_boundary/ceb_high_order_and_verification>`。
   本仓库目前以自动化回归测试与程序说明中的最小代码片段为主，暂未在 ``examples/`` 下单独设置完整端到端应用算例。

   .. rubric:: 编译与运行

   默认测试需要 CMake 3.20+、C++17 编译器、MPI、OpenMP 与 Python 3（用于生成合成 SDF 和 CEB 夹具）。
   可选高阶 CEB 测试另外需要 Eigen3。从仓库根目录执行：

   .. code-block:: bash

      # 基础回归套件（11 项 CTest）
      cmake -S tests/013_boundary/L02_embedded_boundary -B build-l02-eb-tests -DCMAKE_BUILD_TYPE=Release
      cmake --build build-l02-eb-tests -j
      ctest --test-dir build-l02-eb-tests --output-on-failure

      # 开启两套可选高阶 CEB 接口（13 项 CTest）
      cmake -S tests/013_boundary/L02_embedded_boundary -B build-l02-ceb-tests -DCMAKE_BUILD_TYPE=Release \
        -DL02_EB_ENABLE_CEB_WALL_FLUX=ON -DL02_EB_ENABLE_CEB_HIGH_ORDER=ON
      cmake --build build-l02-ceb-tests -j
      ctest --test-dir build-l02-ceb-tests --output-on-failure

   若系统未自动发现 ``Eigen3::Eigen``，可在配置命令后追加 ``-DL02_EB_EIGEN_INCLUDE_DIR=<含 Eigen/SVD 的目录>``。
   所有编译产物和自动生成的测试输入均位于外部构建目录，删除对应构建目录即可清理。

   .. rubric:: 注册的 CTest 用例

   .. list-table:: L02 自动化回归测试清单
      :header-rows: 1
      :widths: 26 24 50

      * - CTest 名称
        - 源文件 / 脚本
        - 核对内容
      * - ``L02_EB_sampled_sdf``
        - ``test_sampled_sdf.cpp``
        - ``EB_SDF_V1`` 文件头解析、三线性插值、采样盒覆盖范围与损坏文件拦截。
      * - ``L02_EB_virtual_interpolation``
        - ``test_virtual_interpolation.cpp``
        - 线性斜率与常斜率退化、变化壁面电势以及无效输入拦截。
      * - ``L02_EB_geometry_1`` / ``_2`` / ``_4``
        - ``test_eb_geometry.cpp``
        - 解析等距网格在 1、2、4 个 MPI 进程下的切格几何、分区与 halo 一致性。
      * - ``L02_EB_geometry_weighted_4``
        - ``test_eb_geometry.cpp``
        - 4 进程加权切格负载均衡分区。
      * - ``L02_EB_make_sphere_sdf``
        - ``make_sphere_sdf.py``
        - 生成合成球形测试夹具 ``sphere65.sdf``。
      * - ``L02_EB_sdf_geometry_1`` / ``_4``
        - ``test_eb_geometry.cpp``
        - 1、4 进程采样 SDF 切格几何构建与查询。
      * - ``L02_EB_make_ceb_fixture``
        - ``make_ceb_fixture.py``
        - 生成合成 ``CARTEB01/02/03`` 测试数据包。
      * - ``L02_EB_ceb``
        - ``test_ceb_geometry.cpp``
        - 三种 CEB 包版本、坏包校验与物理坐标单元/开放面查询。
      * - ``L02_EB_ceb_wall_flux`` （可选）
        - ``test_ceb_wall_flux.cpp``
        - 斜壁与对齐壁面的平均外法向导数权重、积分通量及非法样点拒收。
      * - ``L02_EB_ceb_high_order`` （可选）
        - ``test_ceb_high_order.cpp``
        - 共享面通量、斜壁、含孔多边形截面积分、微小平移多边形、不等距轴向与无效输入。
      * - ``L02_EB_ceb_real_packet`` （可选）
        - ``test_ceb_geometry.cpp``
        - 配置 ``-DL02_EB_REAL_CEB_PACKET=<路径>`` 时，对本地归档参考包执行只读回归校验。

   .. rubric:: 通过判据与扩展验证

   CTest 输出 ``100% tests passed`` 且退出码为 ``0`` 即为通过。上述本地回归检验几何量、插值/重构精度、符号约定、MPI 分区一致性与错误路径拦截。

   关于 L02 高阶 CEB 接口接入外部宿主求解器（如与 WarpX 原生 EB 在旋转方腔和斜口狭缝静电制造解上的近壁电场误差与耗时对比），详见
   :doc:`L02 高阶 CEB 与验证 </rst_files/L_Boundary/L02_embedded_boundary/ceb_high_order_and_verification>`
   中的“固定几何同阶验证”小节。

.. container:: ap-lang ap-lang-en

   .. rubric:: Scope and Related Modules

   This page documents the CMake/CTest automated regression suite in
   ``tests/013_boundary/L02_embedded_boundary`` for
   :doc:`L02 Embedded Boundaries </rst_files/L_Boundary/L02_embedded_boundary>` under
   :doc:`L_Boundary </rst_files/L_Boundary>`.
   For algorithm descriptions and API contracts, see the
   :doc:`L02 Program Guide </rst_files/L_Boundary/L02_embedded_boundary/program_guide>` and
   :doc:`L02 High-Order CEB and Verification </rst_files/L_Boundary/L02_embedded_boundary/ceb_high_order_and_verification>`.
   The current repository provides automated regression tests and minimal API snippets in the program guide, with no standalone end-to-end example under ``examples/`` yet.

   .. rubric:: Build and Execution

   The base test suite requires CMake 3.20+, a C++17 compiler, MPI, OpenMP, and Python 3 (for synthetic SDF and CEB fixture generation). Optional high-order CEB tests also require Eigen3. Run from the repository root:

   .. code-block:: bash

      # Base regression suite (11 CTest cases)
      cmake -S tests/013_boundary/L02_embedded_boundary -B build-l02-eb-tests -DCMAKE_BUILD_TYPE=Release
      cmake --build build-l02-eb-tests -j
      ctest --test-dir build-l02-eb-tests --output-on-failure

      # Full suite with both optional high-order CEB features (13 CTest cases)
      cmake -S tests/013_boundary/L02_embedded_boundary -B build-l02-ceb-tests -DCMAKE_BUILD_TYPE=Release \
        -DL02_EB_ENABLE_CEB_WALL_FLUX=ON -DL02_EB_ENABLE_CEB_HIGH_ORDER=ON
      cmake --build build-l02-ceb-tests -j
      ctest --test-dir build-l02-ceb-tests --output-on-failure

   If ``Eigen3::Eigen`` is not found automatically, append ``-DL02_EB_EIGEN_INCLUDE_DIR=<directory containing Eigen/SVD>`` to the configure command. All build artifacts and generated fixtures stay inside the out-of-source build directory and can be cleaned by removing that directory.

   .. rubric:: Registered CTest Cases

   .. list-table:: L02 automated regression suite
      :header-rows: 1
      :widths: 26 24 50

      * - CTest name
        - Source / script
        - Verification scope
      * - ``L02_EB_sampled_sdf``
        - ``test_sampled_sdf.cpp``
        - ``EB_SDF_V1`` header parsing, trilinear interpolation, coverage bounds, and invalid files.
      * - ``L02_EB_virtual_interpolation``
        - ``test_virtual_interpolation.cpp``
        - Linear and constant-slope fallback, changing wall potentials, and invalid-input rejection.
      * - ``L02_EB_geometry_1`` / ``_2`` / ``_4``
        - ``test_eb_geometry.cpp``
        - Analytic uniform-grid cut-cell geometry, MPI partitioning, and halo consistency on 1, 2, and 4 ranks.
      * - ``L02_EB_geometry_weighted_4``
        - ``test_eb_geometry.cpp``
        - Weighted cut-cell partitioning on 4 ranks.
      * - ``L02_EB_make_sphere_sdf``
        - ``make_sphere_sdf.py``
        - Fixture generator producing ``sphere65.sdf``.
      * - ``L02_EB_sdf_geometry_1`` / ``_4``
        - ``test_eb_geometry.cpp``
        - Sampled-SDF cut-cell geometry construction and queries on 1 and 4 ranks.
      * - ``L02_EB_make_ceb_fixture``
        - ``make_ceb_fixture.py``
        - Fixture generator producing synthetic ``CARTEB01/02/03`` packets.
      * - ``L02_EB_ceb``
        - ``test_ceb_geometry.cpp``
        - All three packet versions, corrupt-file checks, and physical cell/face queries.
      * - ``L02_EB_ceb_wall_flux`` (opt-in)
        - ``test_ceb_wall_flux.cpp``
        - Slanted and grid-aligned wall-normal derivative weights, integrated flux, and sample rejections.
      * - ``L02_EB_ceb_high_order`` (opt-in)
        - ``test_ceb_high_order.cpp``
        - Shared faces, slanted walls, polygon integrals with holes, tiny translated polygons, nonuniform axes, and invalid inputs.
      * - ``L02_EB_ceb_real_packet`` (optional)
        - ``test_ceb_geometry.cpp``
        - Read-only regression check against a local archived reference packet when ``-DL02_EB_REAL_CEB_PACKET=<path>`` is set.

   .. rubric:: Pass Criteria and External Host Benchmarks

   A run succeeds when CTest reports ``100% tests passed`` with exit code ``0``. The local suite verifies geometric measures, interpolation and reconstruction accuracy, flux signs, MPI partition consistency, and error-path handling.

   For external host solver benchmarks comparing L02 matched-degree CEB stencils against WarpX native EB on fixed-geometry electrostatic manufactured solutions (rotated cavity and slanted slit), see the “Matched-degree verification on fixed geometry” section of
   :doc:`L02 High-Order CEB and Verification </rst_files/L_Boundary/L02_embedded_boundary/ceb_high_order_and_verification>`.

.. L02 contribution history (Git author dates; edit times include timezone).
   2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

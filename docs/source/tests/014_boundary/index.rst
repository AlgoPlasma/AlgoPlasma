014_boundary Tests
===================

.. toctree::
   :hidden:
   :maxdepth: 1

   M02_multimaterial_eb_geometry/index

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: M02 多材料嵌入边界几何

   :doc:`M02 测试指南 <M02_multimaterial_eb_geometry/index>` 提供双端面切割和霍尔构型的独立验证命令。
   :doc:`M02 调用示例 </rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples>` 展示紧凑图、完整快照和跨层开口。

   .. rubric:: M01 测试范围与关联模块

   以下记录 ``tests/014_boundary/M01_embedded_boundary`` 中的 CMake/CTest 自动化回归测试，
   用于验证 :doc:`M_Boundary </rst_files/M_Boundary>` 下的
   :doc:`M01 嵌入边界模块 </rst_files/M_Boundary/M01_embedded_boundary>`。
   算法与接口说明见 :doc:`M01 程序说明 </rst_files/M_Boundary/M01_embedded_boundary/program_guide>`
   和 :doc:`M01 高阶 CEB 与验证 </rst_files/M_Boundary/M01_embedded_boundary/ceb_high_order_and_verification>`。
   M01 目前以自动化回归测试与程序说明中的最小代码片段为主，暂未在 ``examples/`` 下单独设置完整端到端应用算例。

   .. rubric:: 编译与运行

   默认测试需要 CMake 3.20+、C++17 编译器、MPI、OpenMP 与 Python 3（用于生成合成 SDF 和 CEB 夹具）。
   可选高阶 CEB 测试另外需要 Eigen3。从仓库根目录执行：

   .. code-block:: bash

      # 基础回归套件（11 项 CTest）
      cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-eb-tests -DCMAKE_BUILD_TYPE=Release
      cmake --build build-m01-eb-tests -j
      ctest --test-dir build-m01-eb-tests --output-on-failure

      # 开启两套可选高阶 CEB 接口（13 项 CTest）
      cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-ceb-tests -DCMAKE_BUILD_TYPE=Release \
        -DM01_EB_ENABLE_CEB_WALL_FLUX=ON -DM01_EB_ENABLE_CEB_HIGH_ORDER=ON
      cmake --build build-m01-ceb-tests -j
      ctest --test-dir build-m01-ceb-tests --output-on-failure

   若系统未自动发现 ``Eigen3::Eigen``，可在配置命令后追加 ``-DM01_EB_EIGEN_INCLUDE_DIR=<含 Eigen/SVD 的目录>``。
   所有编译产物和自动生成的测试输入均位于外部构建目录，删除对应构建目录即可清理。

   .. rubric:: 注册的 CTest 用例

   .. list-table:: M01 自动化回归测试清单
      :header-rows: 1
      :widths: 26 24 50

      * - CTest 名称
        - 源文件 / 脚本
        - 核对内容
      * - ``M01_EB_sampled_sdf``
        - ``test_sampled_sdf.cpp``
        - ``EB_SDF_V1`` 文件头解析、三线性插值、采样盒覆盖范围与损坏文件拦截。
      * - ``M01_EB_virtual_interpolation``
        - ``test_virtual_interpolation.cpp``
        - 线性斜率与常斜率退化、变化壁面电势以及无效输入拦截。
      * - ``M01_EB_geometry_1`` / ``_2`` / ``_4``
        - ``test_eb_geometry.cpp``
        - 解析等距网格在 1、2、4 个 MPI 进程下的切格几何、分区与 halo 一致性。
      * - ``M01_EB_geometry_weighted_4``
        - ``test_eb_geometry.cpp``
        - 4 进程加权切格负载均衡分区。
      * - ``M01_EB_make_sphere_sdf``
        - ``make_sphere_sdf.py``
        - 生成合成球形测试夹具 ``sphere65.sdf``。
      * - ``M01_EB_sdf_geometry_1`` / ``_4``
        - ``test_eb_geometry.cpp``
        - 1、4 进程采样 SDF 切格几何构建与查询。
      * - ``M01_EB_make_ceb_fixture``
        - ``make_ceb_fixture.py``
        - 生成合成 ``CARTEB01/02/03`` 测试数据包。
      * - ``M01_EB_ceb``
        - ``test_ceb_geometry.cpp``
        - 三种 CEB 包版本、坏包校验与物理坐标单元/开放面查询。
      * - ``M01_EB_ceb_wall_flux`` （可选）
        - ``test_ceb_wall_flux.cpp``
        - 斜壁与对齐壁面的平均外法向导数权重、积分通量及非法样点拒收。
      * - ``M01_EB_ceb_high_order`` （可选）
        - ``test_ceb_high_order.cpp``
        - 共享面通量、斜壁、含孔多边形截面积分、微小平移多边形、不等距轴向与无效输入。
      * - ``M01_EB_ceb_real_packet`` （可选）
        - ``test_ceb_geometry.cpp``
        - 配置 ``-DM01_EB_REAL_CEB_PACKET=<路径>`` 时，对本地归档参考包执行只读回归校验。

   .. rubric:: 通过判据与扩展验证

   CTest 输出 ``100% tests passed`` 且退出码为 ``0`` 即为通过。上述本地回归检验几何量、插值/重构精度、符号约定、MPI 分区一致性与错误路径拦截。

   关于 M01 高阶 CEB 接口接入外部宿主求解器（如与 WarpX 原生 EB 在旋转方腔和斜口狭缝静电制造解上的近壁电场误差与耗时对比），详见
   :doc:`M01 高阶 CEB 与验证 </rst_files/M_Boundary/M01_embedded_boundary/ceb_high_order_and_verification>`
   中的“固定几何同阶验证”小节。

.. container:: ap-lang ap-lang-en

   .. rubric:: M02 Multi-material Embedded Boundary Geometry

   The :doc:`M02 test guide <M02_multimaterial_eb_geometry/index>` checks a surface cutting both caps and a Hall channel.
   The :doc:`M02 examples </rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples>` cover compact connectivity, full snapshots and interlevel openings.

   .. rubric:: M01 Scope and Related Modules

   The following sections document the CMake/CTest automated regression suite in
   ``tests/014_boundary/M01_embedded_boundary`` for
   :doc:`M01 Embedded Boundaries </rst_files/M_Boundary/M01_embedded_boundary>` under
   :doc:`M_Boundary </rst_files/M_Boundary>`.
   For algorithm descriptions and API contracts, see the
   :doc:`M01 Program Guide </rst_files/M_Boundary/M01_embedded_boundary/program_guide>` and
   :doc:`M01 High-Order CEB and Verification </rst_files/M_Boundary/M01_embedded_boundary/ceb_high_order_and_verification>`.
   M01 provides automated regression tests and minimal API snippets in the program guide, with no standalone end-to-end example under ``examples/`` yet.

   .. rubric:: Build and Execution

   The base test suite requires CMake 3.20+, a C++17 compiler, MPI, OpenMP, and Python 3 (for synthetic SDF and CEB fixture generation). Optional high-order CEB tests also require Eigen3. Run from the repository root:

   .. code-block:: bash

      # Base regression suite (11 CTest cases)
      cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-eb-tests -DCMAKE_BUILD_TYPE=Release
      cmake --build build-m01-eb-tests -j
      ctest --test-dir build-m01-eb-tests --output-on-failure

      # Full suite with both optional high-order CEB features (13 CTest cases)
      cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-ceb-tests -DCMAKE_BUILD_TYPE=Release \
        -DM01_EB_ENABLE_CEB_WALL_FLUX=ON -DM01_EB_ENABLE_CEB_HIGH_ORDER=ON
      cmake --build build-m01-ceb-tests -j
      ctest --test-dir build-m01-ceb-tests --output-on-failure

   If ``Eigen3::Eigen`` is not found automatically, append ``-DM01_EB_EIGEN_INCLUDE_DIR=<directory containing Eigen/SVD>`` to the configure command. All build artifacts and generated fixtures stay inside the out-of-source build directory and can be cleaned by removing that directory.

   .. rubric:: Registered CTest Cases

   .. list-table:: M01 automated regression suite
      :header-rows: 1
      :widths: 26 24 50

      * - CTest name
        - Source / script
        - Verification scope
      * - ``M01_EB_sampled_sdf``
        - ``test_sampled_sdf.cpp``
        - ``EB_SDF_V1`` header parsing, trilinear interpolation, coverage bounds, and invalid files.
      * - ``M01_EB_virtual_interpolation``
        - ``test_virtual_interpolation.cpp``
        - Linear and constant-slope fallback, changing wall potentials, and invalid-input rejection.
      * - ``M01_EB_geometry_1`` / ``_2`` / ``_4``
        - ``test_eb_geometry.cpp``
        - Analytic uniform-grid cut-cell geometry, MPI partitioning, and halo consistency on 1, 2, and 4 ranks.
      * - ``M01_EB_geometry_weighted_4``
        - ``test_eb_geometry.cpp``
        - Weighted cut-cell partitioning on 4 ranks.
      * - ``M01_EB_make_sphere_sdf``
        - ``make_sphere_sdf.py``
        - Fixture generator producing ``sphere65.sdf``.
      * - ``M01_EB_sdf_geometry_1`` / ``_4``
        - ``test_eb_geometry.cpp``
        - Sampled-SDF cut-cell geometry construction and queries on 1 and 4 ranks.
      * - ``M01_EB_make_ceb_fixture``
        - ``make_ceb_fixture.py``
        - Fixture generator producing synthetic ``CARTEB01/02/03`` packets.
      * - ``M01_EB_ceb``
        - ``test_ceb_geometry.cpp``
        - All three packet versions, corrupt-file checks, and physical cell/face queries.
      * - ``M01_EB_ceb_wall_flux`` (opt-in)
        - ``test_ceb_wall_flux.cpp``
        - Slanted and grid-aligned wall-normal derivative weights, integrated flux, and sample rejections.
      * - ``M01_EB_ceb_high_order`` (opt-in)
        - ``test_ceb_high_order.cpp``
        - Shared faces, slanted walls, polygon integrals with holes, tiny translated polygons, nonuniform axes, and invalid inputs.
      * - ``M01_EB_ceb_real_packet`` (optional)
        - ``test_ceb_geometry.cpp``
        - Read-only regression check against a local archived reference packet when ``-DM01_EB_REAL_CEB_PACKET=<path>`` is set.

   .. rubric:: Pass Criteria and External Host Benchmarks

   A run succeeds when CTest reports ``100% tests passed`` with exit code ``0``. The local suite verifies geometric measures, interpolation and reconstruction accuracy, flux signs, MPI partition consistency, and error-path handling.

   For external host solver benchmarks comparing M01 matched-degree CEB stencils against WarpX native EB on fixed-geometry electrostatic manufactured solutions (rotated cavity and slanted slit), see the “Matched-degree verification on fixed geometry” section of
   :doc:`M01 High-Order CEB and Verification </rst_files/M_Boundary/M01_embedded_boundary/ceb_high_order_and_verification>`.

.. M01 contribution history (Git author dates; edit times include timezone).
   2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

.. 2026-12-20 17:35 +0800 | Kunpeng Zhong | edit (Codex-assisted)

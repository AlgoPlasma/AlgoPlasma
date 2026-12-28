02. Getting Started in C++
==========================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 单格算例

   准备 C++17、CMake ≥ 3.20、CGAL 5.6（含 Core）、Boost、GMP/GMPXX、MPFR ≥ 4.2.0、nlohmann JSON ≥ 3.11 和 IBEX 2.9.1（验证配置使用 GAOL）。构建会核对特定 CGAL 头文件。版本与散列要求见 :download:`模块说明 <../../../../../M_Boundary/M02_multimaterial_eb_geometry/README.zh-CN.md>` 和 :ref:`依赖说明 <m02-software-zh>`。

   从仓库根目录执行下面两条命令中的一条。依赖可直接发现时用第一条。若分开安装，先将 ``GEOMETRY_DEPS`` 指向包含 ``include`` 和 ``lib`` 的依赖前缀，``IBEX_PREFIX`` 指向 IBEX 的安装前缀，再用第二条。脚本同时需要 Python 3 标准库。

   .. code-block:: bash

      bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh

   .. code-block:: bash

      bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh \
          "-DCMAKE_PREFIX_PATH=$GEOMETRY_DEPS" \
          "-DIBEX_DIR=$IBEX_PREFIX/share/ibex/cmake"

   脚本配置 ``.build-m02``，运行双端面检查和霍尔核对。接着直接比较 :download:`单格 C++ 示例 <../../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp>` 的两种模式。

   .. code-block:: bash

      .build-m02/material_topology_getting_started
      .build-m02/material_topology_getting_started double-cap

   - 默认模式使用紧凑图。:doc:`八分之一球面 <overview>` 有 2 个体、1 张 EB、10 张面、11 条关联。
   - ``double-cap`` 通过完整快照处理 :doc:`双端面切割 <analysis>`。下、上端面都被切开，因此有 10 张外面片、1 张 EB、12 条关联。

   .. rubric:: 八分之一球的物理矩

   接着编译 :download:`单格物理矩示例 <../../../../../examples/M02_multimaterial_eb_geometry/material_moments_getting_started.cpp>`。以下命令沿用上一步配置好的单配置构建目录。

   .. code-block:: bash

      cmake --build .build-m02 --parallel 2 --target material_moments_getting_started
      .build-m02/material_moments_getting_started

   .. code-block:: text

      volume=0.0654498 area=0.392699 average_x2=0.05 trace_x2=0.0327249 gradient_flux=0.1309

   前两个数分别是等离子体体积 :math:`\pi/48\,\mathrm{m^3}` 和球面片面积 :math:`\pi/8\,\mathrm{m^2}`。后三个数都针对 :math:`x^2`，依次为体平均、球面上的积分、梯度穿过球面的外向通量。屏幕只显示有限位数，程序用未舍入的结果逐项核对，要求绝对误差小于 :math:`10^{-11}`。

   .. rubric:: 输入、建图与查询

   **第一步，检查定义并给出格边。** 以下摘录位于 ``algoplasma::geometry::implicit`` 命名空间的使用环境中。``caps`` 选择问题。格边是以米计的十进制字符串，三个方向各两个端点。

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp
      :language: cpp
      :start-at: Input input;
      :end-at: request.version =
      :dedent: 4

   **第二步，选择入口。** 示例随后设置深度和工作预算。默认分支只需要材料体和面。以下代码在 ``sphere`` 中执行，传入的 ``definition`` 已经通过检查。

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp
      :language: cpp
      :start-at: const auto built = build_material_topology(definition, request, ConnectivityOnly{});
      :end-at: const auto bodies =
      :dedent: 4

   **第三步，查询。** 对 ``bodies`` 中的每个地址调用 ``for_each_incident`` 可以得到各自的四条和七条关联。统计唯一面时用 ``for_each_face``。完整分支先检查外层结果，再检查 ``snapshot``。若快照为空，从 ``failures`` 读取阶段、物理格和诊断。两者的完整错误处理都在下载的源码内。

   **第四步，给已有的图配一张矩表。** 在第二个程序中，``checked`` 取出成功结果，失败时报告位置和原因。依次指定体矩、面积矩和法向矩的最高总次数，调用一次 ``prepare_moments``，随后按格内材料体的地址取行。

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/material_moments_getting_started.cpp
      :language: cpp
      :start-at: MomentRequest degrees;
      :end-at: const auto v = checked
      :dedent: 4

   对体行 ``v`` 调用 ``checked(v.at({}))`` 就得到体积。换到一张面，调用 ``checked(geometry.face(face.key))`` 取面行，再用 ``area({})`` 取面积。读懂这两个零次量就可以继续 :doc:`写自己的材料规则 <materials>`。其余三项在 :doc:`物理矩 <moments>` 中手算。

   .. rubric:: 霍尔通道的高阶矩

   运行下列命令生成表格和误差图。绘图需要 Python 3.10+ 和 Matplotlib 3.6+。运行的是 :download:`霍尔矩示例 <../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_moments.cpp>`。示例使用轴对称构型，令 ``degree = 8``，一次申请体、面积和法向三种 RZ 矩。

   .. code-block:: bash

      bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh --moments

   打开 ``hall_channel_results/hall_moments.png`` 查看 :doc:`柱坐标解析对照 <cylindrical>`。同目录下的 CSV 保留 SI 单位。只需表格时，可直接运行 ``.build-m02/hall_moments``。

   .. rubric:: 宿主接入与算例复现

   在定义了 ``my_solver`` 的宿主 CMake 项目里链接模块，路径以仓库根目录为基准。

   .. code-block:: cmake

      add_subdirectory(M_Boundary/M02_multimaterial_eb_geometry)
      target_link_libraries(my_solver PRIVATE AlgoPlasma::M02_EB_Geometry)

   下面三个例子都使用仓库中的配套头文件。可分别阅读 :download:`霍尔 <../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_channel_case.cpp>`、:download:`三层网格 <../../../../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp>` 和 :download:`四材料 <../../../../../examples/M02_multimaterial_eb_geometry/topology_gallery/four_materials.cpp>`。在完整仓库中运行下列命令。绘图需要 Python 3.10+、NumPy 和 Matplotlib 3.6+。

   .. code-block:: bash

      cmake --build .build-m02 --parallel 2 --target \
          hall_channel_case hall_levels_example four_materials_example
      .build-m02/hall_channel_case 8 8 8 --connectivity
      python3 examples/M02_multimaterial_eb_geometry/topology_gallery/plot.py \
          .build-m02 ../algoplasma-figures

   C++ 负责生成拓扑。Python 调用示例、读取 JSON 并作图。三个格数依次为 nx、ny、nz。``--connectivity`` 只输出紧凑图统计，去掉该选项可读取此算例的完整导出。

   :doc:`核对预期结果 <validation>` · :doc:`测试指南 </tests/014_boundary/M02_multimaterial_eb_geometry/index>` · :doc:`按任务选接口 <reference>`。

   下一步看 :doc:`怎样为每一侧指定材料 <materials>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Single-cell examples

   Use C++17, CMake ≥ 3.20, CGAL 5.6 with Core, Boost, GMP/GMPXX, MPFR ≥ 4.2.0, nlohmann JSON ≥ 3.11 and IBEX 2.9.1 (GAOL in the tested build). Configuration checks specific CGAL headers. See the :download:`module guide <../../../../../M_Boundary/M02_multimaterial_eb_geometry/README.md>` and :ref:`dependency notes <m02-software-en>` for versions and hash checks.

   From the repository root run one of these alternatives. If the packages are discoverable, use the first command. For separate installations set ``GEOMETRY_DEPS`` to the prefix containing ``include`` and ``lib`` and ``IBEX_PREFIX`` to the IBEX install prefix, then use the second command. The script also uses the Python 3 standard library.

   .. code-block:: bash

      bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh

   .. code-block:: bash

      bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh \
          "-DCMAKE_PREFIX_PATH=$GEOMETRY_DEPS" \
          "-DIBEX_DIR=$IBEX_PREFIX/share/ibex/cmake"

   The runner configures ``.build-m02`` and checks the two-cap case and Hall output. Compare both modes of the :download:`one-cell C++ example <../../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp>`.

   .. code-block:: bash

      .build-m02/material_topology_getting_started
      .build-m02/material_topology_getting_started double-cap

   - The default compact :doc:`octant <overview>` yields 2 fragments, 1 EB, 10 faces and 11 incidences.
   - ``double-cap`` uses a full snapshot for :doc:`both cut caps <analysis>`. Cuts on both end faces give 10 exterior patches, 1 EB and 12 incidences.

   .. rubric:: Physical moments of a spherical octant

   Build the :download:`single-cell moment example <../../../../../examples/M02_multimaterial_eb_geometry/material_moments_getting_started.cpp>` in the single-configuration build directory from the previous step.

   .. code-block:: bash

      cmake --build .build-m02 --parallel 2 --target material_moments_getting_started
      .build-m02/material_moments_getting_started

   .. code-block:: text

      volume=0.0654498 area=0.392699 average_x2=0.05 trace_x2=0.0327249 gradient_flux=0.1309

   The first two values give the plasma volume :math:`\pi/48\,\mathrm{m^3}` and spherical area :math:`\pi/8\,\mathrm{m^2}`. The last three give the volume mean of :math:`x^2`, its integral on the curved patch and the outward flux of its gradient through that patch. The program checks all five unrounded results with absolute errors below :math:`10^{-11}`.

   .. rubric:: Input, construction and queries

   **Check the definition and supply edges.** This excerpt uses the ``algoplasma::geometry::implicit`` namespace. ``caps`` selects the problem. Each direction has two decimal endpoints in metres.

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp
      :language: cpp
      :start-at: Input input;
      :end-at: request.version =
      :dedent: 4

   **Select an entry point.** The example then sets depth and work budgets. The default branch needs only fragments and faces. This excerpt runs inside ``sphere`` with a checked ``definition``.

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp
      :language: cpp
      :start-at: const auto built = build_material_topology(definition, request, ConnectivityOnly{});
      :end-at: const auto bodies =
      :dedent: 4

   **Query the result.** Call ``for_each_incident`` on each address in ``bodies`` to obtain four and seven incidences. Use ``for_each_face`` to count unique faces. In the full branch check the outer result and then ``snapshot``. An absent snapshot carries stage, cell and diagnostics in ``failures``. The complete source shows both error paths.

   **Prepare moments on the graph.** In the second program, ``checked`` extracts a successful result and reports the location and cause on failure. Set the maximum total degrees for volume, area and normal moments, call ``prepare_moments`` once and then use each fragment address to get its row.

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/material_moments_getting_started.cpp
      :language: cpp
      :start-at: MomentRequest degrees;
      :end-at: const auto v = checked
      :dedent: 4

   Read the volume with ``checked(v.at({}))``. For a face, obtain a row with ``checked(geometry.face(face.key))`` and read its area with ``area({})``. You can now :doc:`write your own material rules <materials>`. We work out the other three results in :doc:`Physical Moments <moments>`.

   .. rubric:: Higher moments in the Hall channel

   Run the command below to generate the table and error plot. Plotting uses Python 3.10+ and Matplotlib 3.6+. The :download:`Hall moment example <../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_moments.cpp>` requests RZ volume, area and normal moments with ``degree = 8`` for the axisymmetric channel.

   .. code-block:: bash

      bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh --moments

   Open ``hall_channel_results/hall_moments.png`` for the :doc:`cylindrical comparison <cylindrical>`. The adjacent CSV retains SI units. To print just the table, run ``.build-m02/hall_moments``.

   .. rubric:: Host integration and example runs

   Link the module from a host project that defines ``my_solver``. Paths here are relative to the repository root.

   .. code-block:: cmake

      add_subdirectory(M_Boundary/M02_multimaterial_eb_geometry)
      target_link_libraries(my_solver PRIVATE AlgoPlasma::M02_EB_Geometry)

   Read the :download:`Hall <../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_channel_case.cpp>`, :download:`three-level <../../../../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp>` and :download:`four-material <../../../../../examples/M02_multimaterial_eb_geometry/topology_gallery/four_materials.cpp>` examples. Run the following in the full checkout with their companion headers. Plotting uses Python 3.10+, NumPy and Matplotlib 3.6+.

   .. code-block:: bash

      cmake --build .build-m02 --parallel 2 --target \
          hall_channel_case hall_levels_example four_materials_example
      .build-m02/hall_channel_case 8 8 8 --connectivity
      python3 examples/M02_multimaterial_eb_geometry/topology_gallery/plot.py \
          .build-m02 ../algoplasma-figures

   C++ constructs the topology. Python runs the examples, reads JSON and draws the figures. Cell counts are nx, ny and nz in order. ``--connectivity`` prints only the compact counts. Omit it for this case's full export.

   :doc:`Check expected results <validation>` · :doc:`Test guide </tests/014_boundary/M02_multimaterial_eb_geometry/index>` · :doc:`Select an API <reference>`.

   Next, :doc:`assign materials on either side <materials>`.

.. include:: contributors.inc

.. 2026-12-28 13:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)

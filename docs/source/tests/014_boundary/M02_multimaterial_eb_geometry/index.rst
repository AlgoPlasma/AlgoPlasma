M02 Embedded Boundary Geometry
==============================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   这里的独立脚本检查双端面和霍尔算例。整组回归含 14 项默认检查和 25 项扩展检查。
   见 :download:`测试配置与运行命令 <../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/README.zh-CN.md>`。

   脚本还将三层柱坐标网格的 27 个霍尔积分与解析式逐项比较。每个值必须有限，相对误差不超过 :math:`5\times10^{-11}`。见 :doc:`霍尔矩与误差图 </rst_files/M_Boundary/M02_multimaterial_eb_geometry/cylindrical>`。

   .. rubric:: 双端切割

   在一个三维笛卡尔格 :math:`[0,1]^2 \times [0,1/8]` 中，以米计的坐标数值代入
   :math:`f=z+\exp(x^2+y^2)-5/4`。等离子体满足 :math:`f<0`，壁面材料满足
   :math:`f>0`。原曲面同时切开两个 z 端面，留下半径分别为
   :math:`\sqrt{\log(5/4)}` 和 :math:`\sqrt{\log(9/8)}` 米的四分之一圆弧。
   这两条弧和 :math:`x=0`、:math:`y=0` 侧面的两条原曲线围成一片嵌入边界面（EB）。

   .. rubric:: 独立运行

   脚本用 ``python3`` 标准库校验霍尔算例输出。安装 :doc:`M02 几何 </rst_files/M_Boundary/M02_multimaterial_eb_geometry>` 的构建依赖后，
   在仓库根目录运行以下命令。

   .. code-block:: bash

      bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh

   脚本默认使用仓库根目录下的 ``.build-m02``，可通过
   ``ALGOPLASMA_EB_BUILD_DIR`` 覆盖。额外参数传给 CMake 配置。脚本串行运行
   ``cell_regular_section_double_cap_graph`` 和 ``cell_regular_section_double_cap_controls``，
   再运行公开示例核对以下输出。

   .. code-block:: text

      physical_cells=1 fragments=2 eb_faces=1 faces=11 incidences=12

   10 个外面片各关联一个材料片，EB 面关联两个。两项 CTest 还核对两个公开入口、
   原曲线和方向，以及分析证据不足时的诊断。

   :doc:`嵌入边界模块 </rst_files/M_Boundary>` ·
   :download:`本地运行说明 <../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/README.zh-CN.md>`

.. container:: ap-lang ap-lang-en

   The standalone runner checks the double-cap and Hall cases. The full suite has
   14 default tests and 25 extended checks. See the :download:`build commands <../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/README.md>`.

   The runner also compares 27 integrals on the cylindrical Hall hierarchy to analytic values. Each must be finite with relative error at most :math:`5\times10^{-11}`. See the :doc:`Hall moment and error plot </rst_files/M_Boundary/M02_multimaterial_eb_geometry/cylindrical>`.

   .. rubric:: Double-cap cut

   In one Cartesian3 cell :math:`[0,1]^2 \times [0,1/8]`, evaluate
   :math:`f=z+\exp(x^2+y^2)-5/4` using the numerical coordinates in metres.
   Plasma occupies :math:`f<0` and the wall material occupies :math:`f>0`.
   The original surface cuts both z caps, leaving quarter-circle arcs of radii
   :math:`\sqrt{\log(5/4)}` and :math:`\sqrt{\log(9/8)}` metres. These arcs
   and two original curves on the :math:`x=0` and :math:`y=0` side faces bound
   one embedded-boundary (EB) face.

   .. rubric:: Run independently

   The script uses ``python3`` (standard library only) to check the Hall output.
   Install the build dependencies listed for
   :doc:`M02 Geometry </rst_files/M_Boundary/M02_multimaterial_eb_geometry>`, then run
   this command from the repository root.

   .. code-block:: bash

      bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh

   The script defaults to ``.build-m02`` at the repository root. Set
   ``ALGOPLASMA_EB_BUILD_DIR`` to choose another location. Additional arguments
   go to CMake configuration. The script runs
   ``cell_regular_section_double_cap_graph`` and ``cell_regular_section_double_cap_controls``
   serially, then checks the output of the public example.

   .. code-block:: text

      physical_cells=1 fragments=2 eb_faces=1 faces=11 incidences=12

   The ten exterior face pieces each have one fragment incidence. The EB face
   has two. The CTests also cover both public builders, original curves and
   orientation, and diagnostics for insufficient evidence.

   :doc:`Embedded boundary module </rst_files/M_Boundary>` ·
   :download:`Local runner guide <../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/README.md>`

.. include:: /rst_files/M_Boundary/M02_multimaterial_eb_geometry/contributors.inc

.. 2026-12-28 13:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)

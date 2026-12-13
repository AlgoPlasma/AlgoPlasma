.. rst-class:: ap-eb

.. _m01-ceb-high-order-and-verification:

M01 High-Order CEB and Verification
===================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   本页接续 :doc:`M01 程序说明 <program_guide>` （第 1–3 节），介绍可选的高阶 CEB 重构接口、完整 CMake 选项、测试索引与参考宿主验证。若只需基础等距网格或普通 CEB 几何查询，可先查看程序说明。下文均使用物理长度（m），壁面外法向 :math:`\boldsymbol n_{\rm out}` 从气体指向固体。

   .. rubric:: 4. 斜壁与狭缝的可选高阶系数

   斜壁两端可能有不同的电场，狭缝转角附近的变化也可能很快。用格心和壁面两点估计整段通量时，沿壁的变化只能靠局部近似反映。高阶方法从一组附近的格心重构电势，使沿壁变化的法向导数能进入积分。两套 CEB 接口都按需启用，基础构建保持只用 MPI 和 OpenMP。

   .. list-table:: 路线一与路线二怎么选？
      :class: m01-api-table
      :header-rows: 1
      :widths: 22 36 42

      * - 路线
        - 包含接口（对应 CMake 开关）
        - 适用场景
      * - **路线一（4.1 节）**
        - ``build_ceb_wall_flux_stencil()`` （``M01_EB_ENABLE_CEB_WALL_FLUX``）
        - 只想把 **壁面通量** 升级为高阶（其余开放面保持简单通量），或需要同时支持固定/浮置等势壁段。
      * - **路线二（4.2–4.4 节）**
        - ``build_ceb_cubic_face_flux()``、``build_ceb_cubic_cell_integral()``、``build_ceb_quartic_axis()`` （``M01_EB_ENABLE_CEB_HIGH_ORDER``）
        - 希望 **开放面通量、含孔截面积分和不等距轴向** 整体采用一致的高阶守恒装配。

   .. admonition:: 在装配前确认权重的含义！

      路线一返回 **平均导数**，路线二已完成 **截面线积分**。若 :math:`F_{i,\rm w}` 表示电位移朝气相外侧的积分通量，施加的几何因子如下。

      .. list-table::
         :class: m01-api-table
         :header-rows: 1
         :widths: 34 34 32

         * - 接口
           - 返回的权重
           - 宿主装配
         * - ``build_ceb_wall_flux_stencil()``
           - 格心项和壁面项，权重单位 :math:`1/L`。对应电势加权求和后得到壁段平均外法向导数。
           - 乘 :math:`-\epsilon A`，其中 :math:`A=\ell\Delta y` 是拉伸后的实际面积。
         * - ``build_ceb_cubic_face_flux()``
           - 无量纲的格心权重。乘格心电势求和得到截面上的 :math:`-\int \partial_{n_{\rm out}}\varphi\,\mathrm ds`。
           - 拉伸后乘 :math:`\epsilon\Delta y`。共享面用同一组系数，相邻控制体取相反符号。

   .. rubric:: 4.1 路线一 · 得到壁段平均外法向导数

   已知一段平壁的电势时，希望重构始终满足壁面值。取沿壁的坐标 :math:`s` 和朝气相的法距 :math:`d`，令 :math:`\varphi_h=\varphi_{\rm w}+dP_2(s,d)`，其中 :math:`P_2` 是二次多项式。壁上 :math:`d=0`，所以电势自动等于 :math:`\varphi_{\rm w}`。距离加权的矩修正模板用附近格心约束这个三次电势，再对壁上的导数取平均。

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/wall-fit-and-integral.svg
      :alt: 壁面局部坐标和气相样点，对照平均法向导数和整段积分
      :align: center
      :width: 810px

      （a）把局部壁段画平。空环为所属格 :math:`i` 的样点，其余点来自同层邻近气相，法距 :math:`d` 与外法向相反。（b）虚线是平均导数 :math:`\bar q`，蓝色面积是沿完整壁段的线积分 :math:`I`。装配时分别用前表的面积因子或厚度因子。

   ``eb/eb_ceb_wall_flux.hpp`` 在 ``eb::parallel`` 中声明 ``build_ceb_wall_flux_stencil()``，返回 ``std::optional<CebWallFluxStencil>``。宿主选取同层、连通气相中的 6 至 12 个样点，其中所属气相格的样点单独传入。成功时 ``cell_coefficients`` 按编号升序，``wall_coefficient`` 乘壁面电势。

   .. list-table:: build_ceb_wall_flux_stencil 入参
      :class: m01-api-table
      :header-rows: 1
      :widths: 15 24 25 16 20

      * - 参数
        - 类型
        - 含义
        - 单位或方向
        - 返回空值的条件
      * - ``wall``
        - ``const CebPhysicalSegment&``
        - 一段平壁，给出端点和法向。
        - 端点为 m，法向从气体指向固体。
        - 端点或法向非有限，段长无效，法向无效或与线段不垂直。
      * - ``h``
        - ``double``
        - 所属背景格尺度 :math:`\sqrt{\Delta x\Delta z}`。
        - m
        - 非有限或不为正。
      * - ``owner``
        - ``const WallSampleXZ&``
        - 壁段所属气相的样点，提供 ``id`` 和 ``position``。
        - 编号非负，截面坐标为 m。
        - 编号无效、坐标非有限或样点未严格落在气体侧。
      * - ``connected_samples``
        - ``const std::vector<WallSampleXZ>&``
        - 其余 5 至 11 个同层连通气相样点，按选取顺序传入。
        - 编号与坐标同 ``owner``。
        - 点数不符、重复编号（含 ``owner``）、无效编号、坐标非有限、样点偏离气体侧或六个矩条件欠秩。

   .. code-block:: cpp

      #include "eb/eb_ceb_wall_flux.hpp"

      using namespace eb::parallel;

      int main() {
        const CebPhysicalSegment wall{{0, 0}, {1, 0}, {0, -1}, 1};
        const WallSampleXZ owner{0, {0.25, 0.25}};
        std::vector<WallSampleXZ> neighbours;
        for (double z : {0.25, 0.50, 0.75})
          for (double x : {0.25, 0.50, 0.75})
            if (x != owner.position.x || z != owner.position.z)
              neighbours.push_back({1 + static_cast<std::int64_t>(neighbours.size()),
                                    {x, z}});
        const auto stencil = build_ceb_wall_flux_stencil(wall, 1.0, owner, neighbours);
        return stencil ? 0 : 1;
      }

   宿主按下式构造壁面通量。

   .. math::

      F_{i,\mathrm w}=-\epsilon A\left(\sum_j c_j\varphi_j+c_{\rm w}\varphi_{\rm w}\right).

   代入切格的通量平衡后，将 :math:`-\epsilon A c_j` 加到对应格心列。壁面电势已知时，将 :math:`+\epsilon A c_{\rm w}\varphi_{\rm w}` 加到右端。其中 :math:`c_j,c_{\rm w}` 分别来自格心和壁面系数。每段等势的固定或浮置壁面可共用模板，浮置电势由宿主方程确定。拟合或输出不可用时返回 ``std::nullopt``。宿主可在总样点上限内重选邻点，也可使用两点回退。

   .. raw:: html

      <details class="supplement" id="m01-wall-moments-zh">
      <summary>展开 · 距离衰减、六个矩条件和通量积分</summary>
      <div class="supplement-body">

   **矩修正** 指调整旧模板，让它对选定的多项式基函数给出精确的积分或导数。令 :math:`\hat s=s/h,\ \hat d=d/h`，矩阵 :math:`A` 的每行是某个样点上的六个基函数值 :math:`\hat d(1,\hat s,\hat d,\hat s^2,\hat s\hat d,\hat d^2)`。对角矩阵 :math:`D` 的对应项为 :math:`\exp(-0.16(\hat s^2+\hat d^2))`。远点的校正因此受到更强的抑制。

   先用所属点的两点通量构造种子 :math:`w_0`，再求满足 :math:`A^\mathsf{T}w=b` 的最小加权改动。:math:`b` 是目标导数或积分在基函数上的值，:math:`+` 表示广义逆。

   .. math::

      w = w_0 + D(A^\mathsf{T}D)^+(b-A^\mathsf{T}w_0).

   ``eb_ceb_wall_flux.cpp`` 通过 Eigen 的 JacobiSVD 解这个小系统。以壁段中点为 :math:`s=0` 时，一次项的壁段平均为零，二次项的平均为 :math:`\ell^2/12`。无量纲基函数中的目标项相应是 :math:`(\ell/h)^2/12`。实现最后恢复外法向的符号与 :math:`1/h` 尺度，得到返回的平均导数权重。

   .. raw:: html

      </div></details>

   .. rubric:: 4.2 路线二 · 保持共享面通量一致

   两个相邻切格通过同一开放面交换通量。对同一个线段只计算一次积分，再让两个格的外流取相反符号，可让内部交换在总和中相消。斜壁段也可以用同一个积分接口，宿主按局部的零电势平面构造三次重构空间。

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/ceb-shared-face.svg
      :alt: 一个共享开放面，两格方程使用反号的通量
      :align: center
      :width: 710px

      绿色是两格共用的开放截段。规定从 :math:`i` 流向 :math:`j` 为正时，:math:`i` 行加 :math:`F_f`，:math:`j` 行加 :math:`-F_f`。两行的内部交换相消。

   ``eb/eb_ceb_high_order.hpp`` 的 ``build_ceb_cubic_face_flux()`` 返回 ``std::optional<CebWeights>``，其中 ``CebWeights`` 是 ``std::vector<std::pair<std::int64_t, double>>``。积分的展开原点是面中点，返回编号升序。

   .. list-table:: build_ceb_cubic_face_flux 入参
      :class: m01-api-table
      :header-rows: 1
      :widths: 15 25 24 16 20

      * - 参数
        - 类型
        - 含义
        - 单位或方向
        - 返回空值的条件
      * - ``face``
        - ``const CebPhysicalSegment&``
        - 开放线段或物理壁段及其法向。
        - 端点为 m，法向朝待装配控制体外。
        - 非有限端点、零长度或无效、不垂直的法向。
      * - ``h``
        - ``double``
        - 缩放局部坐标和样点距离的长度。
        - m
        - 非有限或不为正。
      * - ``samples``
        - ``const std::vector<WallSampleXZ>&``
        - 宿主选择的连通气相格心。
        - 非负全局编号，截面坐标 m。
        - 样点不足、编号无效或重复、坐标非有限或矩条件欠秩。
      * - ``zero_walls``
        - ``const std::vector<CebWallPlane>&``
        - 0 至 3 个局部零电势平面。每条约束带一个法距因子。
        - 平面上一点为 m，法向朝气相外侧。
        - 平面数量超限、平面点非有限或法向不可归一化。
      * - ``initial``
        - ``const CebWeights&``
        - 宿主给的初始通量模板，可以传空。
        - 截面积分通量种子，无量纲。
        - 编号不在样点中或重复，系数非有限。

   .. code-block:: cpp

      #include "eb/eb_ceb_high_order.hpp"

      using namespace eb::parallel;

      int main() {
        std::vector<WallSampleXZ> samples;
        for (double z : {0.25, 0.50, 0.75})
          for (double x : {0.25, 0.50, 0.75})
            samples.push_back({static_cast<std::int64_t>(samples.size()), {x, z}});
        const std::vector<CebWallPlane> zero_walls{{{0, 0}, {0, -1}}};
        const CebPhysicalSegment face{{0, 0}, {1, 0}, {0, -1}, 1};
        const auto weights = build_ceb_cubic_face_flux(face, 1.0, samples, zero_walls, {});
        return weights ? 0 : 1;
      }

   .. rubric:: 4.3 路线二 · 积分气相截面

   切格留下的气体形状可能带孔。积分应沿真实的气相多边形进行。程序将外环分成带符号的三角形来积分，再减掉孔洞的积分，得到截面上的积分系数。宿主用这些系数表达待积分场量的面积积分。

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/ceb-polygon-integral.svg
      :alt: 气相多边形的外环和孔分别分成三角形，积分相减
      :align: center
      :width: 780px

      （a）蓝色为气相，橙色为其中的一个固体孔。（b）先对完整外环积分，再减去每个孔内的积分。虚线示意积分用的三角形分解。

   ``eb/eb_ceb_high_order.hpp`` 的 ``build_ceb_cubic_cell_integral()`` 返回 ``std::optional<CebWeights>``。每项权重单位是 :math:`\mathrm{m^2}`，乘场量后求和即为截面积分。局部原点改变的是多项式写法。

   .. list-table:: build_ceb_cubic_cell_integral 入参
      :class: m01-api-table
      :header-rows: 1
      :widths: 15 25 24 16 20

      * - 参数
        - 类型
        - 含义
        - 单位或方向
        - 返回空值的条件
      * - ``component``
        - ``const CebComponent&``
        - 气相分量，积分用 ``outer`` 和 ``holes``。
        - 环坐标为 m。
        - 任一环无效，扣孔后净面积非有限或不为正。
      * - ``origin``
        - ``CebVec2``
        - 多项式展开原点，可选气相质心。
        - 截面坐标 m。
        - 坐标非有限。
      * - ``h``
        - ``double``
        - 展开和距离缩放的长度。
        - m
        - 非有限或不为正。
      * - ``samples``
        - ``const std::vector<WallSampleXZ>&``
        - 宿主选择的连通气相样点。
        - 非负编号，截面坐标 m。
        - 样点不足、编号无效或重复、坐标非有限或矩条件欠秩。
      * - ``zero_walls``
        - ``const std::vector<CebWallPlane>&``
        - 0 至 3 个局部零电势平面。
        - 平面上一点为 m，法向朝气相外侧。
        - 平面数量超限、平面点非有限或法向不可归一化。
      * - ``initial``
        - ``const CebWeights&``
        - 初始积分模板，可以传空。
        - :math:`\mathrm{m^2}`。
        - 编号不在样点中或重复，系数非有限。

   .. code-block:: cpp

      #include "eb/eb_ceb_high_order.hpp"

      using namespace eb::parallel;

      int main() {
        std::vector<WallSampleXZ> samples;
        for (double z : {0.25, 0.50, 0.75})
          for (double x : {0.25, 0.50, 0.75})
            samples.push_back({static_cast<std::int64_t>(samples.size()), {x, z}});
        const std::vector<CebWallPlane> zero_walls{{{0, 0}, {0, -1}}};
        CebComponent cell;
        cell.outer = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        const auto weights = build_ceb_cubic_cell_integral(
            cell, {0.5, 0.5}, 1.0, samples, zero_walls, {});
        return weights ? 0 : 1;
      }

   .. raw:: html

      <details class="supplement" id="m01-ceb-general-moments-zh">
      <summary>展开 · 多面约束与样点数量</summary>
      <div class="supplement-body">

   ``eb_ceb_high_order.cpp`` 在局部坐标上沿用距离加权的矩修正。若选了 :math:`m` 个零电势平面，重构先乘这 :math:`m` 个平面的带符号法距，再乘总次数不超过 :math:`3-m` 的截面多项式。由此至少分别需要 10、6、3、1 个样点对应 :math:`m=0,1,2,3`。样点还需能给出独立的矩条件。每面使用五点 Gauss 积分，面积项对各有向三角形采用 Duffy 变换（将三角形映射到正方形做数值积分）求积。

   宿主决定哪些边界约束适合当前模板，以及样点是否跨越固体。几何、积分或权重结果非有限，以及矩系统欠秩，均返回 ``std::nullopt``。

   .. raw:: html

      </div></details>

   .. rubric:: 4.4 路线二 · 处理不等距轴向

   拉伸方向的层厚可变。程序在每个目标面或格中心附近选取五个样点，令一个四次多项式经过这五点。对这个多项式求导得到面上的导数，对它积分得到格内积分。样点的位置包括两端面和中间各格的中心。

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/axis-five-point.svg
      :alt: 不等距轴向上分别为一个面和一格选取五个最近样点
      :align: center
      :width: 830px

      方形表示两端点，圆点表示格心，实心表示该行选中的五个样点。（a）在 :math:`y_3` 求面导数。（b）以 :math:`[y_3,y_4]` 的格心为中心，重新选点并在橙色格区间积分。

   ``eb/eb_ceb_high_order.hpp`` 的 ``build_ceb_quartic_axis()`` 返回 ``std::optional<CebAxisStencils>``。有 :math:`n` 格时，列 ``0`` 与 ``n+1`` 是左右端点，列 ``1..n`` 是格心。``face_derivative`` 有 :math:`n+1` 行，给出沿正轴方向的导数，权重单位 :math:`1/L`。``cell_integral`` 有 :math:`n` 行，权重单位为长度。宿主取 ``face_derivative[j] - face_derivative[j+1]`` 形成该格的刚度项，并由宿主处理端值。

   .. list-table:: build_ceb_quartic_axis 入参
      :class: m01-api-table
      :header-rows: 1
      :widths: 15 24 25 16 20

      * - 参数
        - 类型
        - 含义
        - 单位或方向
        - 返回空值的条件
      * - ``faces``
        - ``const std::vector<double>&``
        - 沿正轴严格递增的物理格面坐标。
        - m
        - 少于四个面、非有限或非递增、构出的样点重合、导数系统欠秩或积分产生非有限权重。

   .. code-block:: cpp

      #include "eb/eb_ceb_high_order.hpp"

      int main() {
        const std::vector<double> faces{0.0, 0.25, 0.6, 1.0};
        const auto axis = eb::parallel::build_ceb_quartic_axis(faces);
        return axis && axis->face_derivative.size() == 4 &&
               axis->cell_integral.size() == 3 ? 0 : 1;
      }

   .. rubric:: 5. 构建、测试与宿主接入

   默认构建适合先验证几何和基础重构。需要上面的高阶系数时，打开相应的选项即可把对应源文件加进同一个静态库。两个模块共享 Eigen 的配置方式，宿主用导出的宏判断选项是否已启用。

   .. list-table:: CMake 开关速查
      :class: m01-api-table
      :header-rows: 1
      :widths: 32 28 40

      * - 选项
        - 默认及用途
        - 启用时导出的宏
      * - ``M01_EB_ENABLE_CEB_WALL_FLUX``
        - ``OFF``，平均壁面法向导数
        - ``ALGOPLASMA_M01_EB_HAVE_CEB_WALL_FLUX=1``
      * - ``M01_EB_ENABLE_CEB_HIGH_ORDER``
        - ``OFF``，截面三次与轴向四次
        - ``ALGOPLASMA_M01_EB_HAVE_CEB_HIGH_ORDER=1``
      * - ``M01_EB_EIGEN_INCLUDE_DIR``
        - 当任一选项启用且找不到 ``Eigen3::Eigen`` 时，给出含 ``Eigen/SVD`` 的目录。
        - 按启用的接口导出。

   从仓库根目录执行以下命令。需要 CMake 3.20、C++17、MPI 和 OpenMP。测试另外需要 Python 3。默认配置的历史 CTest 记录为 **11/11**，两项都打开时为 **13/13**。

   .. code-block:: bash

      cmake -S M_Boundary/M01_embedded_boundary -B build-m01-eb
      cmake --build build-m01-eb -j

      cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-eb-tests
      cmake --build build-m01-eb-tests -j
      ctest --test-dir build-m01-eb-tests --output-on-failure

      cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-ceb-tests \
        -DM01_EB_ENABLE_CEB_WALL_FLUX=ON -DM01_EB_ENABLE_CEB_HIGH_ORDER=ON
      cmake --build build-m01-ceb-tests -j
      ctest --test-dir build-m01-ceb-tests --output-on-failure

   若需手动指定 Eigen，在对应的配置命令加上 ``-DM01_EB_EIGEN_INCLUDE_DIR=<Eigen 头文件目录>``。宿主已有 CMake 目标时，在它的构建中用 ``add_subdirectory()`` 添加 M01，并用 ``target_link_libraries()`` 链接 ``AlgoPlasma::M01_EB``。

   .. rubric:: 用测试检查输入、符号和积分

   接口调用成功后，还要检查保留体积、通量符号和退化行为是否符合预期。测试用已知几何或可精确积分的函数核对这些量。文件位于 ``tests/014_boundary/M01_embedded_boundary/``，完整用例清单与运行方式见 :doc:`014_boundary 测试总览 </tests/014_boundary/index>`。配置和注册见 :download:`测试 CMakeLists.txt <../../../../../tests/014_boundary/M01_embedded_boundary/CMakeLists.txt>`。

   .. list-table:: 测试索引
      :class: m01-api-table
      :header-rows: 1
      :widths: 42 58

      * - 文件
        - 核对内容
      * - :download:`test_sampled_sdf.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_sampled_sdf.cpp>`
        - 采样格式、插值、覆盖与坏文件。
      * - :download:`test_eb_geometry.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_eb_geometry.cpp>`
        - 解析和 SDF 几何，MPI 分区与 halo。
      * - :download:`test_ceb_geometry.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_ceb_geometry.cpp>`
        - 三种包版本、坏包、公共几何查询和可选归档包。
      * - :download:`test_virtual_interpolation.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_virtual_interpolation.cpp>`
        - 常斜率与变斜率、变化的壁面值和无效数据。
      * - :download:`test_ceb_wall_flux.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_ceb_wall_flux.cpp>`
        - 参考斜壁与对齐壁面，积分通量和无效样点。
      * - :download:`test_ceb_high_order.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_ceb_high_order.cpp>`
        - 共享面、斜壁、含孔积分、微小平移多边形、不等距轴和无效输入。
      * - :download:`make_sphere_sdf.py <../../../../../tests/014_boundary/M01_embedded_boundary/make_sphere_sdf.py>`
        - 生成球形 EB_SDF_V1 测试输入。
      * - :download:`make_ceb_fixture.py <../../../../../tests/014_boundary/M01_embedded_boundary/make_ceb_fixture.py>`
        - 生成 CEB 几何测试数据包。

   若本地有真实归档 CEB 几何包，可配置 ``-DM01_EB_REAL_CEB_PACKET=<路径>``，额外注册核对项 ``M01_EB_ceb_real_packet``，用于按参考包的已知计数和几何量做回归验收。

   .. rubric:: 参考宿主接入方式（示例，M01 本身不依赖下列求解器）

   不同求解器的未知量存放位置不同，接入 M01 的方式也有差别。下面用两个典型宿主为例，说明 M01 输出的几何和系数如何被消费：

   **节点型宿主（以 WarpX 对照为例）。** 宿主的电荷和电势位于网格节点，而 M01 适配器使用切格内的格心未知量。C++ 对照程序在 ``LabFrameExplicitES::ComputeSpaceChargeField()`` 处切换原生 EB 或 M01：先把节点电荷积分成切格右端，求解格心电势，再把格心电势重构回宿主节点（这一步叫 **节点回填**），最后由 AMReX 的 EB 梯度算出电场。简言之，壁面重构决定方程怎么列，节点回填决定解怎么交回宿主。

   .. note::

      下文同阶基准试验中的通用高次接口 ``build_ceb_face_flux(..., degree)`` 以及三、四、五次节点回填代码位于外部 WarpX 对照分支，不属于当前仓库公开 API。当前仓库直接公开的高阶接口为横截面的 ``build_ceb_cubic_face_flux()``、``build_ceb_cubic_cell_integral()`` 与轴向的 ``build_ceb_quartic_axis()``。

   **格心型宿主（以 LumiPIC 接入为例）。** 格心路径在粒子位置直接用周围格心电势和相关壁面值求场，无需再回填到节点；另一种轻量接入方式只从 M01 获取切格几何和近壁虚拟插值，随后交由宿主自身的求解器（如模态/Schur 求解路径）完成全局求解。

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/host-node-recovery.svg
      :alt: WarpX 从节点电荷经过格心求解后回填节点，LumiPIC 直接在粒子位置取场
      :align: center
      :width: 840px

      方形为节点，蓝色气相格内的圆点为格心，菱形为粒子位置。WarpX 对照的 :math:`\rho_N` 是节点电荷密度，:math:`b_i` 是切格右端。LumiPIC 的局部梯度直接用格心电势 :math:`\varphi_i` 和壁面电势 :math:`\varphi_w` 在 :math:`\mathbf{x}_p` 取场。

   .. rubric:: 固定几何同阶验证

   **制造解** 是先给定精确电势，再据此构造电荷与边界值，用来测离散误差。下面是 2026 年 11 月 23 日的 WarpX 验证，固定几何、单层网格、静电制造解。每组同一单核做四轮。每组的嵌入壁面通量与横截面节点回填采用相同次数（三、四或五次），轴向回填用四次。**总体来看：M01 同阶高次方案在首次组装分解上耗时更高，但近壁电场相对误差比 WarpX 原生 EB 降低约 3 至 53 倍，且固定几何复用分解后，后续每步场求解速度快 2 倍以上。**

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/matched-mms.svg
      :alt: 旋转方腔和斜口狭缝的截面、近壁带及四组电场误差
      :align: center
      :width: 840px

      （a）旋转方腔截面。（b）斜口狭缝截面。橙色带表示截面上离可见壁面不超过两格的气相。（c）、（d）分别给出两例的三维近壁电场相对 RMS，纵轴为对数。EB 为 WarpX 原生，3、4、5 为 M01 同阶次数，菱形为各例中的最小值。

   .. list-table:: 近壁误差与首场、后续场耗时
      :class: m01-api-table
      :header-rows: 1
      :widths: 17 16 20 17 15 15

      * - 算例
        - 网格
        - 方法
        - 近壁 E 相对 RMS
        - 首场（ms）
        - 后续场（ms）
      * - 旋转方腔
        - 64 × 64 × 64
        - 原生 EB
        - 0.04842%
        - 109.7
        - 101.2
      * - 旋转方腔
        - 64 × 64 × 64
        - M01 同阶四次
        - 0.000910%
        - 1451.9
        - 47.3
      * - 斜口狭缝
        - 48 × 32 × 80
        - 原生 EB
        - 0.6376%
        - 98.4
        - 92.2
      * - 斜口狭缝
        - 48 × 32 × 80
        - M01 同阶五次
        - 0.1934%
        - 1247.7
        - 39.1

   误差为首场近壁电场相对 RMS，包含切割边和距壁约两格内的气相边。两种后端在同一算例使用同一误差口径。耗时单位是毫秒，首场从共同节点电荷就绪计到电势和电场可用，主要包含组装与逐模态分解。后续三次改变电荷右端并复用分解。耗时取中位数。表格摘自同阶试验归档的 ``summary.csv``，覆盖上述静电验证范围。曲面高阶重构和带粒子的耦合需另行验证。

.. container:: ap-lang ap-lang-en

   This page continues from the :doc:`M01 program guide <program_guide>` (§1–3) and covers optional high-order CEB weights, full CMake options, the test index, and reference host verification. If you only need uniform-grid geometry or basic CEB queries, start with the program guide. Physical lengths (m) are used below, and the wall's outward normal :math:`\boldsymbol n_{\rm out}` points from gas into solid.

   .. rubric:: 4. Optional high-order weights for slanted walls and slits

   The electric field can vary along a slanted wall and change rapidly near a slit corner. A two-point estimate from the wall and a cell center gives a local approximation to the flux over the segment. A higher-order reconstruction uses a group of nearby centers so that variation of the normal derivative along the wall contributes to the integral. Both CEB interfaces are opt-in. The base build uses MPI and OpenMP.

   .. list-table:: Choosing between Route 1 and Route 2
      :class: m01-api-table
      :header-rows: 1
      :widths: 22 36 42

      * - Route
        - Entry points (CMake option)
        - When to choose it
      * - **Route 1 (§4.1)**
        - ``build_ceb_wall_flux_stencil()`` (``M01_EB_ENABLE_CEB_WALL_FLUX``)
        - You only want higher-order **wall fluxes** (keeping simpler fluxes on open faces), or need shared stencils for fixed and floating equipotential wall segments.
      * - **Route 2 (§4.2–4.4)**
        - ``build_ceb_cubic_face_flux()``, ``build_ceb_cubic_cell_integral()``, ``build_ceb_quartic_axis()`` (``M01_EB_ENABLE_CEB_HIGH_ORDER``)
        - You want consistent high-order conservative assembly across **open faces, cross-section integrals with holes, and nonuniform axial layers**.

   .. admonition:: Check the meaning of the weights before assembly

      Route 1 returns a **mean derivative**. Route 2 has already performed the **cross-section line integral**. For the integrated outward electric-displacement flux :math:`F_{i,\rm w}`, apply the following geometric factors.

      .. list-table::
         :class: m01-api-table
         :header-rows: 1
         :widths: 34 34 32

         * - Interface
           - Returned weights
           - Host assembly
         * - ``build_ceb_wall_flux_stencil()``
           - Cell and wall weights with units :math:`1/L`. Their sum weighted by potential gives the mean outward normal derivative on the segment.
           - Multiply by :math:`-\epsilon A`, where :math:`A=\ell\Delta y` is the actual extruded area.
         * - ``build_ceb_cubic_face_flux()``
           - Dimensionless cell weights. Apply them to cell potentials to obtain :math:`-\int \partial_{n_{\rm out}}\varphi\,\mathrm ds` over the cross-section segment.
           - Multiply by :math:`\epsilon\Delta y` after extrusion. Adjacent volumes use opposite signs on a shared face.

   .. rubric:: 4.1 Route 1 · Average the outward derivative on the wall

   For a planar wall with a prescribed potential, the reconstruction should match that value along the whole wall. Let :math:`s` run along the wall and :math:`d` point into the gas. Write :math:`\varphi_h=\varphi_{\rm w}+dP_2(s,d)`, where :math:`P_2` is quadratic. At :math:`d=0` the potential equals :math:`\varphi_{\rm w}`. The distance-weighted moment-corrected stencil constrains this cubic reconstruction with nearby cell centers and averages the derivative over the wall.

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/wall-fit-and-integral.svg
      :alt: Wall-local coordinates and gas samples with the derivative mean and line integral
      :align: center
      :width: 810px

      **(a)** The wall is drawn in local coordinates. The open circle marks the owner sample :math:`i`, and the other samples come from connected gas on the same layer. Distance :math:`d` points against the outward normal. (b) The dashed line is the mean derivative :math:`\bar q` and the shaded area is the segment integral :math:`I`. Apply the area or thickness factor from the table above.

   ``build_ceb_wall_flux_stencil()`` is declared in ``eb/eb_ceb_wall_flux.hpp`` under ``eb::parallel`` and returns ``std::optional<CebWallFluxStencil>``. The host selects 6 to 12 samples in connected gas on the same layer, passing the owning sample separately. On success, ``cell_coefficients`` are sorted by ID and ``wall_coefficient`` multiplies the wall potential.

   .. list-table:: build_ceb_wall_flux_stencil parameters
      :class: m01-api-table
      :header-rows: 1
      :widths: 15 24 25 16 20

      * - Parameter
        - Type
        - Meaning
        - Units or direction
        - Empty result when
      * - ``wall``
        - ``const CebPhysicalSegment&``
        - Plane segment given by endpoints and normal.
        - Endpoints in m, normal from gas to solid.
        - Endpoints or normal are nonfinite, the length is zero, or the normal is invalid or not perpendicular.
      * - ``h``
        - ``double``
        - Owner's background-cell scale :math:`\sqrt{\Delta x\Delta z}`.
        - m
        - Nonfinite or nonpositive.
      * - ``owner``
        - ``const WallSampleXZ&``
        - Owning gas sample with ``id`` and ``position``.
        - Nonnegative ID and coordinates in m.
        - Invalid ID, nonfinite coordinates, or point not strictly in gas.
      * - ``connected_samples``
        - ``const std::vector<WallSampleXZ>&``
        - The other 5 to 11 connected samples in the same layer, in selection order.
        - Same as ``owner``.
        - Count out of range, invalid or duplicate IDs including the owner, nonfinite coordinates, points outside gas or rank-deficient moments.

   .. code-block:: cpp

      #include "eb/eb_ceb_wall_flux.hpp"

      using namespace eb::parallel;

      int main() {
        const CebPhysicalSegment wall{{0, 0}, {1, 0}, {0, -1}, 1};
        const WallSampleXZ owner{0, {0.25, 0.25}};
        std::vector<WallSampleXZ> neighbours;
        for (double z : {0.25, 0.50, 0.75})
          for (double x : {0.25, 0.50, 0.75})
            if (x != owner.position.x || z != owner.position.z)
              neighbours.push_back({1 + static_cast<std::int64_t>(neighbours.size()),
                                    {x, z}});
        const auto stencil = build_ceb_wall_flux_stencil(wall, 1.0, owner, neighbours);
        return stencil ? 0 : 1;
      }

   The host forms the wall flux as follows.

   .. math::

      F_{i,\mathrm w}=-\epsilon A\left(\sum_j c_j\varphi_j+c_{\rm w}\varphi_{\rm w}\right).

   Substitute it into the cut-cell balance and add :math:`-\epsilon A c_j` to each cell column. With a prescribed wall potential, add :math:`+\epsilon A c_{\rm w}\varphi_{\rm w}` to the right-hand side. Here :math:`c_j,c_{\rm w}` are the returned cell and wall coefficients. The same weights serve fixed or floating equipotential segments. The host determines a floating potential. An unusable fit or result produces ``std::nullopt``, so the host can reselect the samples within the allowed count or use a two-point fallback.

   .. raw:: html

      <details class="supplement" id="m01-wall-moments-en">
      <summary>More · Distance taper, the six moments and the flux integral</summary>
      <div class="supplement-body">

   A **moment correction** adjusts a seed stencil so it returns exact derivatives or integrals for the chosen basis functions. With :math:`\hat s=s/h,\ \hat d=d/h`, the rows of :math:`A` evaluate the six basis functions :math:`\hat d(1,\hat s,\hat d,\hat s^2,\hat s\hat d,\hat d^2)` at the samples. The diagonal entries of :math:`D` are :math:`\exp(-0.16(\hat s^2+\hat d^2))`, reducing the correction for distant points.

   Start from the owning sample's two-point flux seed :math:`w_0`. Find the smallest weighted change subject to :math:`A^\mathsf{T}w=b`. Here :math:`b` is the derivative or integral applied to each basis function and :math:`+` indicates a pseudoinverse.

   .. math::

      w = w_0 + D(A^\mathsf{T}D)^+(b-A^\mathsf{T}w_0).

   ``eb_ceb_wall_flux.cpp`` solves this small system with Eigen's JacobiSVD. With :math:`s=0` at the midpoint, the segment average of the linear term is zero and that of :math:`s^2` is :math:`\ell^2/12`. In the scaled basis the corresponding target entry is :math:`(\ell/h)^2/12`. The implementation then restores the outward sign and the :math:`1/h` scale to return mean derivative weights.

   .. raw:: html

      </div></details>

   .. rubric:: 4.2 Route 2 · Share an integrated face flux

   Adjacent cut cells exchange flux across the same open face. Compute the segment integral once and give it opposite outward signs in the two rows, so internal contributions cancel in the sum. The same integral applies to a slanted wall segment, with the host selecting zero-potential planes for the cubic reconstruction.

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/ceb-shared-face.svg
      :alt: One shared aperture with opposite flux signs in the two cell rows
      :align: center
      :width: 710px

      The green segment is the shared aperture. If :math:`F_f` is positive from :math:`i` to :math:`j`, row :math:`i` takes :math:`F_f` and row :math:`j` takes :math:`-F_f`. The internal exchange cancels in the sum.

   ``build_ceb_cubic_face_flux()`` in ``eb/eb_ceb_high_order.hpp`` returns ``std::optional<CebWeights>``. ``CebWeights`` is ``std::vector<std::pair<std::int64_t, double>>``. The expansion origin is the segment midpoint, and entries are returned in increasing sample ID order.

   .. list-table:: build_ceb_cubic_face_flux parameters
      :class: m01-api-table
      :header-rows: 1
      :widths: 15 25 24 16 20

      * - Parameter
        - Type
        - Meaning
        - Units or direction
        - Empty result when
      * - ``face``
        - ``const CebPhysicalSegment&``
        - Open or physical wall segment and its normal.
        - Endpoints in m, normal out of the volume being assembled.
        - Nonfinite endpoints, zero length, or an invalid or nonperpendicular normal.
      * - ``h``
        - ``double``
        - Length scale for local coordinates and distances.
        - m
        - Nonfinite or nonpositive.
      * - ``samples``
        - ``const std::vector<WallSampleXZ>&``
        - Connected gas cell centers chosen by the host.
        - Nonnegative global ID and coordinates in m.
        - Too few points, invalid or duplicate IDs, nonfinite coordinates or rank-deficient moments.
      * - ``zero_walls``
        - ``const std::vector<CebWallPlane>&``
        - 0 to 3 local zero-potential planes, each adding one distance factor.
        - Point on plane in m, outward normal.
        - Too many planes, nonfinite plane points or a normal that cannot be normalized.
      * - ``initial``
        - ``const CebWeights&``
        - Host's initial face stencil, possibly empty.
        - Dimensionless integrated-flux seed.
        - Duplicate or missing sample IDs or nonfinite coefficients.

   .. code-block:: cpp

      #include "eb/eb_ceb_high_order.hpp"

      using namespace eb::parallel;

      int main() {
        std::vector<WallSampleXZ> samples;
        for (double z : {0.25, 0.50, 0.75})
          for (double x : {0.25, 0.50, 0.75})
            samples.push_back({static_cast<std::int64_t>(samples.size()), {x, z}});
        const std::vector<CebWallPlane> zero_walls{{{0, 0}, {0, -1}}};
        const CebPhysicalSegment face{{0, 0}, {1, 0}, {0, -1}, 1};
        const auto weights = build_ceb_cubic_face_flux(face, 1.0, samples, zero_walls, {});
        return weights ? 0 : 1;
      }

   .. rubric:: 4.3 Route 2 · Integrate the gas cross-section

   A cut cell can contain a gas polygon with holes. Integrate over the actual gas region by integrating signed triangles in the outer ring and subtracting each hole. The host uses the resulting weights to express an area integral of the chosen field.

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/ceb-polygon-integral.svg
      :alt: Triangulation of the outer polygon and hole for subtractive area integration
      :align: center
      :width: 780px

      **(a)** Blue marks the gas cross-section and orange marks one solid hole. (b) Integrate the full outer polygon and subtract the integral for each hole. The dashed lines show the triangle decomposition.

   ``build_ceb_cubic_cell_integral()`` in ``eb/eb_ceb_high_order.hpp`` returns ``std::optional<CebWeights>``. Each coefficient has units of :math:`\mathrm{m^2}`. Multiply by the field samples and sum for the integral. The chosen origin sets the polynomial coordinates.

   .. list-table:: build_ceb_cubic_cell_integral parameters
      :class: m01-api-table
      :header-rows: 1
      :widths: 15 25 24 16 20

      * - Parameter
        - Type
        - Meaning
        - Units or direction
        - Empty result when
      * - ``component``
        - ``const CebComponent&``
        - Gas component supplying ``outer`` and ``holes``.
        - Ring coordinates in m.
        - An unusable ring, or net area after subtraction is nonfinite or nonpositive.
      * - ``origin``
        - ``CebVec2``
        - Local expansion origin, such as the gas centroid.
        - Cross-section coordinates in m.
        - Nonfinite coordinates.
      * - ``h``
        - ``double``
        - Length scale for expansion and distances.
        - m
        - Nonfinite or nonpositive.
      * - ``samples``
        - ``const std::vector<WallSampleXZ>&``
        - Connected gas samples chosen by the host.
        - Nonnegative ID and coordinates in m.
        - Too few points, invalid or duplicate IDs, nonfinite coordinates or rank-deficient moments.
      * - ``zero_walls``
        - ``const std::vector<CebWallPlane>&``
        - 0 to 3 local zero-potential planes.
        - Point on plane in m, outward normal.
        - Too many planes, nonfinite plane points or a normal that cannot be normalized.
      * - ``initial``
        - ``const CebWeights&``
        - Initial area stencil, possibly empty.
        - :math:`\mathrm{m^2}`.
        - Duplicate or missing sample IDs or nonfinite coefficients.

   .. code-block:: cpp

      #include "eb/eb_ceb_high_order.hpp"

      using namespace eb::parallel;

      int main() {
        std::vector<WallSampleXZ> samples;
        for (double z : {0.25, 0.50, 0.75})
          for (double x : {0.25, 0.50, 0.75})
            samples.push_back({static_cast<std::int64_t>(samples.size()), {x, z}});
        const std::vector<CebWallPlane> zero_walls{{{0, 0}, {0, -1}}};
        CebComponent cell;
        cell.outer = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        const auto weights = build_ceb_cubic_cell_integral(
            cell, {0.5, 0.5}, 1.0, samples, zero_walls, {});
        return weights ? 0 : 1;
      }

   .. raw:: html

      <details class="supplement" id="m01-ceb-general-moments-en">
      <summary>More · Multiple wall constraints and sample counts</summary>
      <div class="supplement-body">

   ``eb_ceb_high_order.cpp`` uses the same distance-weighted moment correction in local coordinates. For :math:`m` zero-potential planes, multiply the signed distances to the :math:`m` planes by a cross-section polynomial of degree at most :math:`3-m`. This needs at least 10, 6, 3 or 1 samples for :math:`m=0,1,2,3`, respectively. The samples must also give independent moment equations. Each face uses five-point Gauss quadrature. The area rule integrates oriented triangles through the Duffy transform (which maps each triangle onto a square for numerical quadrature).

   The host chooses which boundary planes fit the local stencil and keeps sample paths within the gas. A nonfinite geometry, integral or weight, or a rank-deficient system, yields ``std::nullopt``.

   .. raw:: html

      </div></details>

   .. rubric:: 4.4 Route 2 · Handle unequal axial spacing

   The layers along the extrusion can vary in thickness. Choose the five nearest samples to each target face or cell center and interpolate a quartic through them. Differentiate the quartic at a face and integrate it over a cell interval. The sample positions are the two end faces and the intervening cell centers.

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/axis-five-point.svg
      :alt: Five nearest samples selected separately for a face and a cell on a nonuniform axis
      :align: center
      :width: 830px

      Squares denote the ends and circles the cell centers. Filled markers denote the five samples selected for each row. (a) A face derivative at :math:`y_3`. (b) An integral over the orange interval :math:`[y_3,y_4]`, with samples selected around that cell center.

   ``build_ceb_quartic_axis()`` in ``eb/eb_ceb_high_order.hpp`` returns ``std::optional<CebAxisStencils>``. For :math:`n` cells, columns ``0`` and ``n+1`` denote the ends and ``1..n`` denote cell centers. ``face_derivative`` has :math:`n+1` rows for derivatives in the positive axial direction with weights in :math:`1/L`. ``cell_integral`` has :math:`n` rows with weights in length units. The host forms the cell's stiffness term from ``face_derivative[j] - face_derivative[j+1]`` and handles end values.

   .. list-table:: build_ceb_quartic_axis parameters
      :class: m01-api-table
      :header-rows: 1
      :widths: 15 24 25 16 20

      * - Parameter
        - Type
        - Meaning
        - Units or direction
        - Empty result when
      * - ``faces``
        - ``const std::vector<double>&``
        - Physical face coordinates strictly increasing along the positive axis.
        - m
        - Fewer than four faces, nonfinite or nonincreasing input, collapsed sample locations, a rank-deficient derivative system or nonfinite integral weights.

   .. code-block:: cpp

      #include "eb/eb_ceb_high_order.hpp"

      int main() {
        const std::vector<double> faces{0.0, 0.25, 0.6, 1.0};
        const auto axis = eb::parallel::build_ceb_quartic_axis(faces);
        return axis && axis->face_derivative.size() == 4 &&
               axis->cell_integral.size() == 3 ? 0 : 1;
      }

   .. rubric:: 5. Build, tests and host integration

   Use the default build to check geometry and basic reconstruction. For the high-order stencils above, enable the appropriate option to add its source to the same static library. Both options share the Eigen configuration, and consumers can check the exported feature macros.

   .. list-table:: CMake options
      :class: m01-api-table
      :header-rows: 1
      :widths: 32 28 40

      * - Option
        - Default and purpose
        - Macro exported when enabled
      * - ``M01_EB_ENABLE_CEB_WALL_FLUX``
        - ``OFF``, mean wall-normal derivative
        - ``ALGOPLASMA_M01_EB_HAVE_CEB_WALL_FLUX=1``
      * - ``M01_EB_ENABLE_CEB_HIGH_ORDER``
        - ``OFF``, cubic cross-section and quartic axial weights
        - ``ALGOPLASMA_M01_EB_HAVE_CEB_HIGH_ORDER=1``
      * - ``M01_EB_EIGEN_INCLUDE_DIR``
        - Directory containing ``Eigen/SVD`` when a feature is enabled and ``Eigen3::Eigen`` is unavailable.
        - Set by the chosen features.

   Run from the repository root. CMake 3.20, C++17, MPI and OpenMP are required, and the tests also use Python 3. Historical CTest runs passed **11/11** with defaults and **13/13** with both options enabled.

   .. code-block:: bash

      cmake -S M_Boundary/M01_embedded_boundary -B build-m01-eb
      cmake --build build-m01-eb -j

      cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-eb-tests
      cmake --build build-m01-eb-tests -j
      ctest --test-dir build-m01-eb-tests --output-on-failure

      cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-ceb-tests \
        -DM01_EB_ENABLE_CEB_WALL_FLUX=ON -DM01_EB_ENABLE_CEB_HIGH_ORDER=ON
      cmake --build build-m01-ceb-tests -j
      ctest --test-dir build-m01-ceb-tests --output-on-failure

   To supply Eigen manually, append ``-DM01_EB_EIGEN_INCLUDE_DIR=<Eigen include directory>`` to the corresponding configure command. A host with a CMake target can add M01 with ``add_subdirectory()`` and link ``AlgoPlasma::M01_EB`` through ``target_link_libraries()``.

   .. rubric:: Check inputs, signs and integrals with tests

   A successful call is followed by checks on retained volume, flux signs and fallback behavior. Tests use a known geometry or an exactly integrable function to check these values. Files live in ``tests/014_boundary/M01_embedded_boundary/``; see the :doc:`014_boundary test overview </tests/014_boundary/index>` for the full CTest list and run guide, and the :download:`test CMakeLists.txt <../../../../../tests/014_boundary/M01_embedded_boundary/CMakeLists.txt>` for configuration and registration.

   .. list-table:: Test index
      :class: m01-api-table
      :header-rows: 1
      :widths: 42 58

      * - File
        - Check
      * - :download:`test_sampled_sdf.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_sampled_sdf.cpp>`
        - Sample format, interpolation, coverage and invalid files.
      * - :download:`test_eb_geometry.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_eb_geometry.cpp>`
        - Analytic and sampled geometries, MPI partitions and halo.
      * - :download:`test_ceb_geometry.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_ceb_geometry.cpp>`
        - Three packet versions, corrupt files, common queries and the optional archived packet.
      * - :download:`test_virtual_interpolation.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_virtual_interpolation.cpp>`
        - Constant and varying slopes, changing wall values and invalid input.
      * - :download:`test_ceb_wall_flux.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_ceb_wall_flux.cpp>`
        - Reference slanted and aligned walls, integrated flux and sample rejections.
      * - :download:`test_ceb_high_order.cpp <../../../../../tests/014_boundary/M01_embedded_boundary/test_ceb_high_order.cpp>`
        - Shared faces, slanted walls, holes, a tiny translated polygon, nonuniform axes and rejected input.
      * - :download:`make_sphere_sdf.py <../../../../../tests/014_boundary/M01_embedded_boundary/make_sphere_sdf.py>`
        - Generate the spherical EB_SDF_V1 fixture.
      * - :download:`make_ceb_fixture.py <../../../../../tests/014_boundary/M01_embedded_boundary/make_ceb_fixture.py>`
        - Generate the CEB geometry test packets.

   When a local archived reference CEB packet is available, configure ``-DM01_EB_REAL_CEB_PACKET=<path>`` to additionally register ``M01_EB_ceb_real_packet``, which validates the reference packet's known counts and geometric values.

   .. rubric:: Reference host integration patterns (examples; M01 does not depend on these solvers)

   Different solvers store unknowns in different places. Two representative host patterns show how M01's geometry and weights are consumed:

   **Node-centered host (WarpX benchmark example).** Host charge and potential sit at mesh nodes, while the M01 adapter solves for cut-cell-centered unknowns. The C++ benchmark selects native EB or M01 in ``LabFrameExplicitES::ComputeSpaceChargeField()``: it integrates nodal charge to the cut-cell right-hand side, solves for cell-center potentials, reconstructs them back onto host nodes (**node recovery**), and uses AMReX EB gradients to obtain the field. In short, wall reconstruction sets the discrete equation and node recovery transfers the solution back to the host.

   .. note::

      The variable-degree ``build_ceb_face_flux(..., degree)`` helper and degree-three, four, or five node-recovery routines used in the benchmark below live in an external WarpX benchmark fork rather than this repository's public API. This working tree exports ``build_ceb_cubic_face_flux()`` and ``build_ceb_cubic_cell_integral()`` in the cross-section and ``build_ceb_quartic_axis()`` along the extrusion axis.

   **Cell-centered host (LumiPIC example).** A cell-centered path gathers the field directly at a particle position from nearby gas cell-center potentials and any relevant wall potential, with no node recovery step. In another lightweight mode, the host queries only cut-cell geometry and near-wall virtual interpolation from M01 and runs its own solver (such as a modal/Schur path).

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/host-node-recovery.svg
      :alt: WarpX node recovery after a cell-centered solve and LumiPIC field gathering at a particle
      :align: center
      :width: 840px

      Squares mark nodes, circles in the gas region mark cell centers, and the diamond marks a particle. In the WarpX benchmark, :math:`\rho_N` denotes nodal charge density and :math:`b_i` the cut-cell right-hand side. LumiPIC evaluates the local gradient at :math:`\mathbf{x}_p` directly from gas and wall potentials :math:`\varphi_i,\varphi_w`.

   .. rubric:: Matched-degree verification on fixed geometry

   A **manufactured solution** starts with an exact potential and derives the charge and boundary values from it to measure the discretization error. The WarpX comparison below was run on 23 November 2026 with fixed geometry, a single mesh level and electrostatic manufactured solutions. Each configuration ran four times on the same logical CPU. Each M01 configuration uses the same degree, three, four or five, for embedded-wall flux and transverse node recovery. Axial node recovery is quartic. **Overall takeaway: M01's matched high-order solver pays a higher one-time setup cost on the first solve, cuts near-wall electric-field error by roughly 3× to 53× compared with native WarpX EB, and runs more than 2× faster on subsequent solves once the factorization is reused.**

   .. figure:: /_static/M_Boundary/M01_embedded_boundary/figures/program/matched-mms.svg
      :alt: Cross-sections and near-wall bands of the rotated cavity and slanted slit, with measured field errors
      :align: center
      :width: 840px

      **(a)** Rotated cavity cross-section. (b) Slanted slit cross-section. Orange marks gas within two cells of the walls visible in the sections. (c) and (d) show the respective three-dimensional relative RMS errors on logarithmic axes. EB denotes native WarpX, and 3, 4 and 5 are the matched M01 degrees. Diamonds mark the smallest error in each case.

   .. list-table:: Near-wall error and first and later field times
      :class: m01-api-table
      :header-rows: 1
      :widths: 17 16 20 17 15 15

      * - Case
        - Mesh
        - Method
        - Near-wall E relative RMS
        - First (ms)
        - Later (ms)
      * - Rotated cavity
        - 64 × 64 × 64
        - Native EB
        - 0.04842%
        - 109.7
        - 101.2
      * - Rotated cavity
        - 64 × 64 × 64
        - M01 matched degree 4
        - 0.000910%
        - 1451.9
        - 47.3
      * - Slanted slit
        - 48 × 32 × 80
        - Native EB
        - 0.6376%
        - 98.4
        - 92.2
      * - Slanted slit
        - 48 × 32 × 80
        - M01 matched degree 5
        - 0.1934%
        - 1247.7
        - 39.1

   Errors are relative RMS in the first near-wall electric field, including cut edges and gas edges within approximately two cells of the wall. Both backends for a case use the same metric. First-call timing runs from shared nodal charge ready to potential and field ready and includes assembly and modal factorization. Three later calls change the charge and reuse the factors. Times are medians in milliseconds. The data are from the archived matched-degree ``summary.csv`` and cover the electrostatic validation above. High-order curved walls and PIC coupling require separate validation.

.. M01 contribution history (Git author dates; edit times include timezone).
   2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
   2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

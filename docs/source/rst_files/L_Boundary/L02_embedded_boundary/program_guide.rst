.. rst-class:: ap-eb

.. _l02-program-guide:

L02 Program Guide
=================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 1. 为什么需要 L02

   斜电极穿过笛卡尔网格时，同一格里可能既有气体又有固体。这样被真实壁面穿过的网格叫 **切格**。写泊松方程前，程序先要知道格内留下多少气体、哪部分网格面可以同邻格交换通量，以及真实壁面在哪里。

   L02 用壁面与背景网格的相交几何回答这些问题，再把局部求导或插值表达为可复用的权重。**L02 提供切格几何和局部权重，宿主选择边界条件、确定全局编号、装配矩阵并求解泊松方程。** 外法向取从被求解的气相指向壁面另一侧的方向。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/program/l02-program-flow.svg
      :alt: 几何输入进入 L02，局部几何和系数由宿主装配求解
      :align: center
      :width: 820px

      （a）解析壁面、采样距离或 CEB 数据包描述几何。（b）L02 给出气相体积、开放面、壁面和重构权重。（c）宿主把局部系数装入泊松方程，求得电势和电场。

   C++17 静态库目标为 ``algoplasma_l02_eb``，CMake 别名为 ``AlgoPlasma::L02_EB``。
   下表文件分别位于模块的 ``include/eb/`` 和 ``src/``。其中 **CEB（Compressed Embedded Boundary，压缩嵌入边界）** 是专为“沿一个轴向截面相同”的拉伸几何设计的紧凑格式。

   .. list-table:: 从需求定位到源码
      :class: l02-api-table
      :header-rows: 1
      :widths: 26 34 40

      * - 需求
        - 头文件与实现
        - 数据与入口
      * - 查询壁面切出的气相
        - ``eb_geometry.hpp`` / ``eb_geometry.cpp``
        - ``CaseDefinition``、``LocalGeometry``、``build_local_geometry()``
      * - 读取节点上的距离值并插值
        - ``sampled_sdf.hpp`` / ``sampled_sdf.cpp``
        - ``SampledSdf::open()``、``SampledSdf::level()``
      * - 读取可沿轴向拉伸的紧凑截面
        - ``eb_ceb.hpp`` / ``eb_ceb.cpp``
        - ``CebGeometry::load()``、``CebColumn``、``CebComponent``
      * - 在等距网格的切格行中加入壁面法向导数
        - ``eb_boundary.hpp`` / ``eb_boundary.cpp``
        - ``WallStencil``、``build_wall_stencils()``
      * - 估计选定壁面附近目标点的值
        - ``virtual_interpolation.hpp`` / ``virtual_interpolation.cpp``
        - ``VirtualInterpolation``、``make_virtual_interpolation()``、``apply()``
      * - 平均 CEB 壁段的法向导数
        - ``eb_ceb_wall_flux.hpp`` / ``eb_ceb_wall_flux.cpp``
        - ``CebWallFluxStencil``、``build_ceb_wall_flux_stencil()``
      * - 构造截面和轴向的高阶系数
        - ``eb_ceb_high_order.hpp`` / ``eb_ceb_high_order.cpp``
        - ``build_ceb_cubic_face_flux()``、``build_ceb_cubic_cell_integral()``、``build_ceb_quartic_axis()``

   .. admonition:: 快速构建与运行基础测试

      默认构建只需要 CMake 3.20、C++17、MPI 与 OpenMP（运行测试另需 Python 3）。从仓库根目录执行：

      .. code-block:: bash

         cmake -S L_Boundary/L02_embedded_boundary -B build-l02-eb
         cmake --build build-l02-eb -j
         cmake -S tests/013_boundary/L02_embedded_boundary -B build-l02-eb-tests
         cmake --build build-l02-eb-tests -j
         ctest --test-dir build-l02-eb-tests --output-on-failure

      在宿主 CMake 工程中，直接 ``add_subdirectory(L_Boundary/L02_embedded_boundary)`` 并链接 ``AlgoPlasma::L02_EB`` 即可。可选的高阶 CEB 开关和 Eigen 配置见 :doc:`高阶 CEB 与验证 <ceb_high_order_and_verification>`。

   .. rubric:: 2. 几何输入与查询

   **路径 A** 适合已有解析壁面函数或节点距离采样的等距网格。L02 约定 **正值表示气相（求解区域），负值表示固体，零点构成壁面**。L02 从顶点值和局部切割几何求气相体积与质心，开放面可再按索引查询。采样距离场（SDF）用三线性插值生成节点之间的函数值。

   .. admonition:: 注意正负号约定与讲义第一节的差别

      教学讲义 :doc:`第一节 1.4 节 <geometry_and_assembly>` 沿用常见几何库的习惯，写的是“电极内部为正、求解区域为负”。而 L02 的 C++ 接口采用 **气相为正、固体为负**。把讲义里的隐函数搬进 L02 代码时，整体取个负号即可。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/program/uniform-cut-cell.svg
      :alt: 等距网格内的斜壁、气相切格和四个顶点的距离符号
      :align: center
      :width: 780px

      （a）浅蓝区域是切格的气相截面，示意气相体积 :math:`V_i`。绿色线段示意开放面 :math:`A_f`。（b）顶点的距离符号给出气相和固体的位置，橙线是 :math:`\psi=0` 的壁面。

   接口位于 ``eb/eb_geometry.hpp`` 和 ``eb/sampled_sdf.hpp``。下面的程序默认生成斜壁，传入 SDF 路径时读取文件。示例选用略偏的截距，以避开切面恰好穿过网格顶点的情形。各 MPI rank（并行进程）需用相同网格、几何和 communicator 集体调用 ``build_local_geometry()``。

   .. code-block:: cpp

      #include "eb/eb_geometry.hpp"

      using namespace eb::parallel;

      LocalGeometry make_geometry(MPI_Comm comm, const char* sdf_path) {
        if (sdf_path) {
          const SampledSdfInput input{eb::SampledSdf::open(sdf_path)};
          return build_local_geometry(
              /*n=*/64, EBCase::SampledSdf, /*trim_covered=*/false, /*halo=*/4,
              comm, /*alignment=*/1, /*weighted_partition=*/false, &input);
        }
        CaseDefinition plane;
        plane.name = "slanted-wall";
        // 正值为气相、负值为固体、零等值面为壁面
        plane.level = [](const Vec3& p) { return p[2] - 0.17 * p[0] + 0.083137; };
        return build_local_geometry(
            /*n=*/64, EBCase::ExternalAnalytic, /*trim_covered=*/false, /*halo=*/4,
            comm, /*alignment=*/1, /*weighted_partition=*/false,
            /*sdf_input=*/nullptr, /*canonical_full_faces=*/false, &plane);
      }

      int main(int argc, char** argv) {
        MPI_Init(&argc, &argv);
        const auto geom = make_geometry(MPI_COMM_WORLD, argc > 1 ? argv[1] : nullptr);
        if (geom.partition.owns(0, 0, 0)) {
          if (const auto* cell = geom.cell_at(0, 0, 0)) {
            const auto face = geom.face_surface(0, 0, 0, 0);
            // 宿主用 cell->volume 乘体源 s_i 写入右端，用 face.area 组装共享面通量
            (void)cell->volume;
            (void)face.area;
          }
        }
        MPI_Finalize();
      }

   .. admonition:: 等距网格的原点、格宽和本地范围

      原点是 :math:`(-0.5,-0.5,-0.5)`，三轴格宽均为 :math:`h=1/n`，且 ``n >= 4``。``ExternalAnalytic`` 可用 ``domain_cells`` 截取各轴，单轴的 ``0`` 表示 ``n``，其余长度为 ``1`` 至 ``n``。回调应支持并发读取。

      ``halo`` 是本进程拥有块外附带的几层缓冲几何（供近边界重构读取邻格），必须非负。``cell_at()`` 用全局格索引查询本地块和 halo，范围外返回 ``nullptr``。分配矩阵行时用 ``geom.partition.owns(i,j,k)`` 判断拥有者。``face_surface(axis,q,t0_index,t1_index)`` 中 ``q`` 是法向面索引，两切向索引按 ``(axis+1)%3``、``(axis+2)%3`` 排列。面查询使用本地保存的顶点，等距路径由调用者保证面索引有效。

   .. raw:: html

      <details class="supplement" id="l02-program-sdf-zh">
      <summary>展开 EB_SDF_V1 与等距几何的可选参数</summary>
      <div class="supplement-body">

   四行以 LF 结束的 ASCII 文件头后紧接小端 IEEE 754 ``float32`` 距离数组。原点、间距与距离使用同一长度单位。x 索引变化最快，线性索引为 ``(k*ny+j)*nx+i``。

   .. code-block:: text

      EB_SDF_V1
      nx ny nz
      ox oy oz
      dx dy dz

   每轴至少有两个节点，间距必须有限且为正，采样盒应覆盖 :math:`[-0.5,0.5]^3`。壁面投影若会查询计算盒外，可多留一层采样。``open()`` 验证格式与长度并建立只读映射。``build_local_geometry()`` 在 SDF 分支由 rank 0 用 ``validate_values()`` 扫描 NaN 和无穷值，并集体确认输入。``level()`` 对越出采样盒的查询抛出 ``std::out_of_range``，边界舍入误差除外。

   ``alignment`` 是正的分区对齐格数。``weighted_partition`` 选择按估算切格工作量划分的路径。``trim_covered`` 通过内置 ``Capacitor`` 和 ``Paper`` 的外球半径缩小候选域。``canonical_full_faces`` 可为全开内部面采用规则面积和质心。``sdf_input`` 和 ``external_case`` 分别供 ``SampledSdf`` 和 ``ExternalAnalytic`` 分支使用。

   .. raw:: html

      </div></details>

   **路径 B** 适合已有 CEB 数据包的轴向拉伸几何。若每个 :math:`y` 层的 :math:`x\!-\!z` 截面相同，程序只需保存一份横截面。截面积乘当层厚度 :math:`\Delta y` 得体积，垂直壁段的长度乘 :math:`\Delta y` 得壁面面积。各轴直接使用包内的物理格面坐标，格宽可以变化。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/program/ceb-extrusion.svg
      :alt: CEB 气相截面沿 y 轴拉伸，标出截面积、壁段长与选中层厚
      :align: center
      :width: 780px

      （a） :math:`x\!-\!z` 截面中的气相面积 :math:`A_{xz}` 和壁段长度 :math:`\ell`。（b）沿 :math:`y` 重复这个截面，橙色四边形是厚度为 :math:`\Delta y_j` 的一层中所包含的那段壁面。

   用 ``eb/eb_geometry.hpp`` 中的 ``load_ceb_geometry(const std::string& path)`` 读取 ``CARTEB01/02/03``。详细结构在 ``eb/eb_ceb.hpp``。``CebGeometry`` 保存三轴与所有列，``CebColumn`` 记录一列的连通气相分量编号，``CebComponent`` 保存每块连通气相的面积、质心、外环、孔洞、开放区间和 ``eb`` 壁段。CARTEB02/03 的完整物理边界目录可用 ``physical_boundary()`` 查询，其中也包括与网格对齐的壁段。按段装配时使用分量与壁段数据，按格查总量时用 ``cell_geometry()``。

   .. code-block:: cpp

      #include "eb/eb_ceb.hpp"
      #include "eb/eb_geometry.hpp"

      using namespace eb::parallel;

      int main(int argc, char** argv) {
        if (argc != 2) return 2;
        const auto geom = load_ceb_geometry(argv[1]);
        const CebGeometry& ceb = *geom.ceb_geometry();
        const auto cell = geom.cell_geometry(0, 0, 0);
        const auto face = geom.face_surface(0, 0, 0, 0);
        for (const auto id : ceb.column(0, 0).component_ids) {
          const auto& component = ceb.component(id);
          (void)component.eb;
        }
        (void)cell.volume;
        (void)face.area;
      }

   .. list-table:: 等距网格与 CEB 的查询约定
      :class: l02-api-table
      :header-rows: 1
      :widths: 20 40 40

      * - 比较项
        - 等距网格
        - CEB 压缩几何
      * - 坐标与量纲
        - 固定原点和格宽 ``1/n``。面积、体积是坐标单位的平方和立方。
        - 以 ``ceb.axes()`` 为准。坐标为 m，面积为 :math:`\mathrm{m^2}`，体积为 :math:`\mathrm{m^3}`。``h`` 是占位值。
      * - 所有权
        - 几何在 ``comm`` 上集体构造。``box_lo/box_hi`` 包含 halo，``partition.owns()`` 标记拥有格。
        - 读包时无 MPI 调用。每次读取都得到全域视图，由宿主管理跨 rank 装配所有权。
      * - 格与中心
        - ``cell_at()`` 返回本地指针，``cell_geometry()`` 返回值。网格中心用 ``center()``，气相质心用 ``volume_centroid``。
        - ``cell_geometry()`` 返回聚合量，覆盖格气相体积为零。``center()`` 是背景格中心，分量质心查 ``CebComponent``。
      * - 开放面
        - ``face_surface()`` 根据本地顶点值计算开放面积和质心。
        - 同名函数返回物理面积。内部 :math:`x/z` 面取两侧开放区间的交集，外侧面取内侧区间，:math:`y` 面取气相截面积。
      * - 旧接口及越界
        - ``cell_at()`` 越出本地范围返回 ``nullptr``。``cell_geometry()`` 越界抛出 ``std::out_of_range``。
        - ``cell_index()``、``cell_at()``、``vertex_level()``、``level_at()`` 和 ``build_wall_stencils()`` 抛出 ``std::logic_error``。公共格或面查询越出全域则抛出 ``std::out_of_range``。

   .. rubric:: 3. 把壁面条件写进方程或近壁点

   **等距网格的法向模板。** 静电计算要估计电势沿外法向的变化率。程序从代表性壁点向气相作法线，在两个内侧平面上插值得到法线上的两个值，再与壁面值一起近似法向导数。样点不足时，在附近格心上做缩减的最小二乘拟合。

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/program/normal-and-virtual.svg
      :alt: 代表性壁点的两个法向插值点与虚拟镜像点
      :align: center
      :width: 810px

      （a）法线从壁点 :math:`B` 伸入气相，:math:`P_1,P_2` 位于两个格心插值面，蓝点是这些面上的格心样点。（b）后面代码里的镜像例子。格心到壁面、壁面到目标点各为 :math:`h/2`，因此 4 V 的格心值和 2 V 的壁面值给出 0 V 的目标值。

   ``eb/eb_boundary.hpp`` 的 ``build_wall_stencils(const LocalGeometry& geom)`` 对 **本 rank 拥有且有壁面的活动格** 返回 ``std::vector<WallStencil>``。列可引用 halo，编号为 ``(k*n+j)*n+i``。``cell_coefficients`` 和 ``wall_coefficient`` 的单位是 :math:`1/L`，乘对应电势后求和得到代表点的外法向导数。均匀介质中宿主用 :math:`-\varepsilon\,\mathtt{normal\_area}` 缩放这个表达式（其中 ``normal_area`` 是 ``boundary.area_vector`` 的模）：把格心项乘以 :math:`-\varepsilon\,\mathtt{normal\_area}` 累加到矩阵对应列，把已知壁面电势项乘以 :math:`+\varepsilon\,\mathtt{normal\_area}` 移到方程右端。

   .. code-block:: cpp

      #include "eb/eb_boundary.hpp"

      auto wall_rows(const eb::parallel::LocalGeometry& geom) {
        return eb::parallel::build_wall_stencils(geom);
      }

   .. admonition:: 已有几何可直接生成壁面行

      ``build_wall_stencils()`` 是本地操作。组装和求解所需的 halo 电势由宿主提供。``WallStencil::quadratic`` 标记两个法线采样点的模板。扩大邻域后仍无法确定导数时，函数抛出 ``std::runtime_error`` 并给出格索引。

   **近壁虚拟插值。** 宿主有时要估计贴墙的目标点，例如 ghost cell（辅助格）中的值。做法是从当前壁面值出发，用附近格心值估算法向上的变化。程序优先让法向斜率随位置线性变化。样点不足或拟合欠秩时退化为常斜率。欠秩指样点提供的独立关系不足以确定系数。

   ``eb/virtual_interpolation.hpp`` 的 ``make_virtual_interpolation()`` 使用 ``wall`` 的 ``point`` 和指向气相外侧的 ``area_vector``。``target`` 与 ``centers`` 分别给出目标点和格心的位置，``count`` 为实际使用的 ``1`` 至 ``8`` 个点，``h`` 为正的长度标尺。壁面、位置、尺度或常斜率拟合不可用时，结果的 ``valid()`` 为假。

   有效对象用 ``apply(const std::array<double, 8>& values, double wall_value) const`` 求值。电势值的顺序与格心相同，表达式为 :math:`\phi_w+\sum_j w_j(\phi_j-\phi_w)`。几何固定时可以复用权重，每次给出当时的壁面电势。对无效对象求值会抛出 ``std::logic_error``。

   .. code-block:: cpp

      #include "eb/virtual_interpolation.hpp"

      using namespace eb::parallel;

      int main() {
        Surface wall;
        wall.point = {0.0, 0.0, 0.0};
        wall.area_vector = {-1.0, 0.0, 0.0};
        const std::array<Vec3, 8> centers{Vec3{0.5, 0.0, 0.0}};
        const auto weights = make_virtual_interpolation(
            wall, Vec3{-0.5, 0.0, 0.0}, centers, 1, 1.0);
        if (!weights.valid()) return 1;
        const std::array<double, 8> values{4.0};
        return weights.apply(values, 2.0) == 0.0 ? 0 : 1;
      }

   例中气相在 :math:`x>0`。格心电势为 4 V、壁面为 2 V，镜像点得到 0 V。壁面相交时由宿主选择用于插值的局部壁面。继续阅读 :doc:`高阶 CEB 与验证 <ceb_high_order_and_verification>`。

.. container:: ap-lang ap-lang-en

   .. rubric:: 1. Why L02 is needed

   When a slanted electrode crosses a Cartesian mesh, a cell can contain both gas and solid. A cell crossed by the physical wall is a **cut cell**. Before writing its Poisson equation, the program needs the gas volume, the part of each grid face available for flux exchange, and the location of the physical wall.

   L02 calculates these quantities from the intersection of the wall and the background grid. It expresses local derivatives or interpolation as reusable weights. **L02 provides geometry and local weights. The host selects boundary conditions, numbers unknowns, assembles the matrix, and solves the Poisson equation.** The outward normal points from the gas into the material on the other side.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/program/l02-program-flow.svg
      :alt: Geometry enters L02, which supplies local geometry and weights for host assembly and solution
      :align: center
      :width: 820px

      **(a)** An analytic wall, sampled distances or a CEB packet describes the geometry. (b) L02 supplies gas volumes, open faces, walls and local weights. (c) The host assembles its Poisson system and obtains the potential and field.

   The C++17 static library target is ``algoplasma_l02_eb``, with the alias ``AlgoPlasma::L02_EB``. The headers and implementations below live in the module's ``include/eb/`` and ``src/`` directories. Here **CEB (Compressed Embedded Boundary)** is a compact format for extruded geometries whose cross-section stays the same along one axis.

   .. list-table:: Find the source by the problem it solves
      :class: l02-api-table
      :header-rows: 1
      :widths: 26 34 40

      * - Need
        - Header and implementation
        - Data and entry points
      * - Query the gas region left by the wall
        - ``eb_geometry.hpp`` / ``eb_geometry.cpp``
        - ``CaseDefinition``, ``LocalGeometry``, ``build_local_geometry()``
      * - Read nodal distances and interpolate
        - ``sampled_sdf.hpp`` / ``sampled_sdf.cpp``
        - ``SampledSdf::open()``, ``SampledSdf::level()``
      * - Read a compact extruded cross-section
        - ``eb_ceb.hpp`` / ``eb_ceb.cpp``
        - ``CebGeometry::load()``, ``CebColumn``, ``CebComponent``
      * - Insert the wall-normal derivative into a uniform-grid row
        - ``eb_boundary.hpp`` / ``eb_boundary.cpp``
        - ``WallStencil``, ``build_wall_stencils()``
      * - Estimate a value near a selected wall
        - ``virtual_interpolation.hpp`` / ``virtual_interpolation.cpp``
        - ``VirtualInterpolation``, ``make_virtual_interpolation()``, ``apply()``
      * - Average the normal derivative over a CEB segment
        - ``eb_ceb_wall_flux.hpp`` / ``eb_ceb_wall_flux.cpp``
        - ``CebWallFluxStencil``, ``build_ceb_wall_flux_stencil()``
      * - Construct high-order cross-section and axial weights
        - ``eb_ceb_high_order.hpp`` / ``eb_ceb_high_order.cpp``
        - ``build_ceb_cubic_face_flux()``, ``build_ceb_cubic_cell_integral()``, ``build_ceb_quartic_axis()``

   .. admonition:: Quick build and base tests

      The default build requires CMake 3.20, C++17, MPI and OpenMP (running the tests also uses Python 3). From the repository root:

      .. code-block:: bash

         cmake -S L_Boundary/L02_embedded_boundary -B build-l02-eb
         cmake --build build-l02-eb -j
         cmake -S tests/013_boundary/L02_embedded_boundary -B build-l02-eb-tests
         cmake --build build-l02-eb-tests -j
         ctest --test-dir build-l02-eb-tests --output-on-failure

      In a host CMake project, call ``add_subdirectory(L_Boundary/L02_embedded_boundary)`` and link ``AlgoPlasma::L02_EB``. See :doc:`high-order CEB and verification <ceb_high_order_and_verification>` for optional high-order CMake flags and Eigen configuration.

   .. rubric:: 2. Geometry input and queries

   **Route A** fits a uniform grid with an analytic wall function or nodal distance samples. In L02, **positive values mark gas (solution region), negative values mark solid, and zeros locate the wall**. L02 uses vertex values and local cut geometry to derive the gas volume and centroid. Open faces can be queried by index. A sampled signed-distance field (SDF) supplies values between nodes through trilinear interpolation.

   .. admonition:: Sign convention vs. Lesson 1

      :doc:`Lesson 1 (§1.4) <geometry_and_assembly>` follows the common geometry-library convention where solid is positive and the solution region is negative. L02's C++ API uses the opposite sign (**positive in gas, negative in solid**); negate an implicit function from Lesson 1 before passing it to L02.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/program/uniform-cut-cell.svg
      :alt: A slanted wall, the gas cut cell and signed distances at four corners
      :align: center
      :width: 780px

      **(a)** The shaded gas cross-section represents the retained volume :math:`V_i`. The green segment represents the open face :math:`A_f`. (b) The corner signs distinguish gas from solid. The orange line is the wall :math:`\psi=0`.

   The entry points are in ``eb/eb_geometry.hpp`` and ``eb/sampled_sdf.hpp``. The example creates a slanted wall by default and loads a sampled field when given a file path. The slanted wall is offset to avoid passing exactly through grid vertices. Every MPI rank (parallel process) calls ``build_local_geometry()`` collectively with the same grid, geometry and communicator.

   .. code-block:: cpp

      #include "eb/eb_geometry.hpp"

      using namespace eb::parallel;

      LocalGeometry make_geometry(MPI_Comm comm, const char* sdf_path) {
        if (sdf_path) {
          const SampledSdfInput input{eb::SampledSdf::open(sdf_path)};
          return build_local_geometry(
              /*n=*/64, EBCase::SampledSdf, /*trim_covered=*/false, /*halo=*/4,
              comm, /*alignment=*/1, /*weighted_partition=*/false, &input);
        }
        CaseDefinition plane;
        plane.name = "slanted-wall";
        // Positive in gas, negative in solid, zero on the embedded wall
        plane.level = [](const Vec3& p) { return p[2] - 0.17 * p[0] + 0.083137; };
        return build_local_geometry(
            /*n=*/64, EBCase::ExternalAnalytic, /*trim_covered=*/false, /*halo=*/4,
            comm, /*alignment=*/1, /*weighted_partition=*/false,
            /*sdf_input=*/nullptr, /*canonical_full_faces=*/false, &plane);
      }

      int main(int argc, char** argv) {
        MPI_Init(&argc, &argv);
        const auto geom = make_geometry(MPI_COMM_WORLD, argc > 1 ? argv[1] : nullptr);
        if (geom.partition.owns(0, 0, 0)) {
          if (const auto* cell = geom.cell_at(0, 0, 0)) {
            const auto face = geom.face_surface(0, 0, 0, 0);
            // Host multiplies cell->volume by source s_i for the RHS and uses face.area for open-face flux
            (void)cell->volume;
            (void)face.area;
          }
        }
        MPI_Finalize();
      }

   .. admonition:: Uniform-grid origin, spacing and local coverage

      The origin is :math:`(-0.5,-0.5,-0.5)` and all three axes use :math:`h=1/n` with ``n >= 4``. ``ExternalAnalytic`` can shorten the axes with ``domain_cells``. An entry of ``0`` means ``n``, and other entries are in ``[1,n]``. The callback must support concurrent reads.

      ``halo`` is the number of extra neighbor geometry layers cached around the owned block (so near-boundary reconstruction can read neighbors) and must be nonnegative. ``cell_at()`` takes global indices and returns ``nullptr`` outside the local box including halo. Use ``geom.partition.owns(i,j,k)`` to assign matrix rows. In ``face_surface(axis,q,t0_index,t1_index)``, ``q`` selects a face along the normal axis. The tangential indices follow ``(axis+1)%3`` and ``(axis+2)%3``. The uniform-grid caller supplies indices with vertices stored in the local box.

   .. raw:: html

      <details class="supplement" id="l02-program-sdf-en">
      <summary>EB_SDF_V1 and optional uniform-grid parameters</summary>
      <div class="supplement-body">

   Four LF-terminated ASCII header lines are followed immediately by little-endian IEEE 754 ``float32`` distances. The origin, spacing and distances use the same length unit. x is the fastest index in ``(k*ny+j)*nx+i``.

   .. code-block:: text

      EB_SDF_V1
      nx ny nz
      ox oy oz
      dx dy dz

   Each axis needs at least two nodes with finite positive spacing. The sample box must cover :math:`[-0.5,0.5]^3`. Add a sampling layer if wall projections may query beyond the box. ``open()`` validates the format and length and establishes a read-only mapping. In the SDF branch, ``build_local_geometry()`` runs ``validate_values()`` on rank 0 to check for NaN and infinity, then validates the input collectively. ``level()`` throws ``std::out_of_range`` for queries beyond the box, subject to boundary roundoff tolerance.

   ``alignment`` is a positive partition alignment in cells. ``weighted_partition`` selects partitioning by estimated cut-cell work. ``trim_covered`` uses the outer sphere radius to shrink the candidate box for the built-in ``Capacitor`` and ``Paper`` cases. ``canonical_full_faces`` can use regular area and centroid values on fully open interior faces. ``sdf_input`` and ``external_case`` supply the ``SampledSdf`` and ``ExternalAnalytic`` branches, respectively.

   .. raw:: html

      </div></details>

   **Route B** fits axially extruded geometry supplied as a CEB packet. When every :math:`y` layer has the same :math:`x\!-\!z` section, the program can store that section once. The gas area times the local thickness :math:`\Delta y` gives volume. The length of a vertical wall segment times :math:`\Delta y` gives wall area. The packet supplies physical face coordinates, which can have unequal spacing.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/program/ceb-extrusion.svg
      :alt: CEB cross-section extruded along y with area, segment length and layer thickness
      :align: center
      :width: 780px

      **(a)** Gas area :math:`A_{xz}` and wall length :math:`\ell` in the :math:`x\!-\!z` section. (b) The section repeats along :math:`y`. The orange quadrilateral is the wall patch in a layer of thickness :math:`\Delta y_j`.

   Call ``load_ceb_geometry(const std::string& path)`` from ``eb/eb_geometry.hpp`` to read ``CARTEB01/02/03``. The detailed types are in ``eb/eb_ceb.hpp``. ``CebGeometry`` owns the axes and columns, ``CebColumn`` holds the connected gas component IDs of a column, and ``CebComponent`` holds its region's area, centroid, outer ring, holes, open intervals and ``eb`` segments. For CARTEB02/03, ``physical_boundary()`` also exposes the complete physical boundary catalogue, including grid-aligned segments. Use the component and segment data for assembly and ``cell_geometry()`` for per-cell aggregates.

   .. code-block:: cpp

      #include "eb/eb_ceb.hpp"
      #include "eb/eb_geometry.hpp"

      using namespace eb::parallel;

      int main(int argc, char** argv) {
        if (argc != 2) return 2;
        const auto geom = load_ceb_geometry(argv[1]);
        const CebGeometry& ceb = *geom.ceb_geometry();
        const auto cell = geom.cell_geometry(0, 0, 0);
        const auto face = geom.face_surface(0, 0, 0, 0);
        for (const auto id : ceb.column(0, 0).component_ids) {
          const auto& component = ceb.component(id);
          (void)component.eb;
        }
        (void)cell.volume;
        (void)face.area;
      }

   .. list-table:: Uniform and CEB query conventions
      :class: l02-api-table
      :header-rows: 1
      :widths: 20 40 40

      * - Item
        - Uniform grid
        - Compressed CEB geometry
      * - Coordinates and units
        - Fixed origin and spacing ``1/n``. Areas and volumes use the square and cube of the coordinate unit.
        - Read ``ceb.axes()``. Coordinates are in m, areas in :math:`\mathrm{m^2}`, and volumes in :math:`\mathrm{m^3}`. ``h`` is a placeholder.
      * - Ownership
        - Geometry is built collectively on ``comm``. ``box_lo/box_hi`` include halo. ``partition.owns()`` identifies owned cells.
        - Packet loading makes no MPI calls. Each caller gets a whole-domain view and the host manages assembly ownership across ranks.
      * - Cells and centers
        - ``cell_at()`` returns a local pointer, ``cell_geometry()`` returns a value. ``center()`` is the background cell center and ``volume_centroid`` is the gas centroid.
        - ``cell_geometry()`` aggregates gas components and returns zero gas volume in a covered cell. ``center()`` gives the background center. See ``CebComponent`` for a gas-component centroid.
      * - Open faces
        - ``face_surface()`` calculates open area and centroid from local vertex values.
        - The same call returns physical areas. Interior :math:`x/z` faces use the intersection of both sides, box faces use the inside intervals, and :math:`y` faces use the gas section.
      * - Legacy and out-of-range queries
        - ``cell_at()`` returns ``nullptr`` outside the local box. ``cell_geometry()`` throws ``std::out_of_range`` for those indices.
        - ``cell_index()``, ``cell_at()``, ``vertex_level()``, ``level_at()`` and ``build_wall_stencils()`` throw ``std::logic_error``. Common cell or face queries beyond the domain throw ``std::out_of_range``.

   .. rubric:: 3. Insert wall conditions into a row or a point value

   **Uniform-grid normal stencil.** An electrostatic solve needs the rate at which potential changes along the outward normal. Starting at a representative wall point, the code traces a line into the gas. It interpolates cell-center values on two interior planes to get two points on the line, then uses them with the wall value to estimate the derivative. With too few usable samples for the planes, it fits a reduced neighborhood by least squares.

   .. figure:: /_static/L_Boundary/L02_embedded_boundary/figures/program/normal-and-virtual.svg
      :alt: Two samples on a wall-normal ray and a virtual mirror target
      :align: center
      :width: 810px

      **(a)** The ray goes into the gas from :math:`B`. Points :math:`P_1,P_2` are on two interpolation planes and the blue dots mark their cell-center samples. (b) The mirror example in the code below. The gas sample and target are each :math:`h/2` from the wall. A 4 V gas value and a 2 V wall value give 0 V at the target.

   ``build_wall_stencils(const LocalGeometry& geom)`` in ``eb/eb_boundary.hpp`` returns a ``std::vector<WallStencil>`` for **active, owned cells with a wall**. Columns may refer to halo cells and use ``(k*n+j)*n+i``. ``cell_coefficients`` and ``wall_coefficient`` have units :math:`1/L`. Their sum weighted by potentials yields the representative outward derivative. With uniform permittivity the host scales this expression by :math:`-\varepsilon\,\mathtt{normal\_area}` (where ``normal_area`` is the magnitude of ``boundary.area_vector``): add the scaled cell terms to the corresponding matrix columns and move ``wall_coefficient * wall_value`` (scaled by :math:`+\varepsilon\,\mathtt{normal\_area}`) to the right-hand side.

   .. code-block:: cpp

      #include "eb/eb_boundary.hpp"

      auto wall_rows(const eb::parallel::LocalGeometry& geom) {
        return eb::parallel::build_wall_stencils(geom);
      }

   .. admonition:: Build wall rows from an existing uniform geometry

      ``build_wall_stencils()`` operates locally. The host supplies the halo potentials needed for assembly and solution. ``WallStencil::quadratic`` indicates the two-point normal construction. If the expanded neighborhood still cannot determine the derivative, the function throws ``std::runtime_error`` with the cell indices.

   **Near-wall virtual interpolation.** A host may need a value at a near-wall target, such as a ghost cell. Start with the current wall potential and use nearby cell centers to estimate the change along the normal. The preferred fit allows the normal slope to vary linearly with position. When the sample set is too small or rank deficient, use a constant normal slope. Rank deficient means the samples provide too few independent equations to determine the fit.

   ``make_virtual_interpolation()`` in ``eb/virtual_interpolation.hpp`` uses ``point`` and the outward ``area_vector`` from the selected ``wall``. ``target`` and ``centers`` give the target and cell-center coordinates, ``count`` is the actual sample count from ``1`` to ``8``, and ``h`` is a positive length scale. Invalid wall geometry, coordinates or scale, or a failed constant-slope fit, gives a result whose ``valid()`` is false.

   Evaluate a valid object using ``apply(const std::array<double, 8>& values, double wall_value) const``. Values use the same order as the sample positions. The expression is :math:`\phi_w+\sum_j w_j(\phi_j-\phi_w)`. With fixed geometry, reuse the weights and pass the current wall potential at each call. Calling ``apply()`` on an invalid object throws ``std::logic_error``.

   .. code-block:: cpp

      #include "eb/virtual_interpolation.hpp"

      using namespace eb::parallel;

      int main() {
        Surface wall;
        wall.point = {0.0, 0.0, 0.0};
        wall.area_vector = {-1.0, 0.0, 0.0};
        const std::array<Vec3, 8> centers{Vec3{0.5, 0.0, 0.0}};
        const auto weights = make_virtual_interpolation(
            wall, Vec3{-0.5, 0.0, 0.0}, centers, 1, 1.0);
        if (!weights.valid()) return 1;
        const std::array<double, 8> values{4.0};
        return weights.apply(values, 2.0) == 0.0 ? 0 : 1;
      }

   Gas is on :math:`x>0`. With 4 V at the gas cell center and 2 V at the wall, the mirrored target gets 0 V. At a wall intersection the host chooses the local wall for the fit. Continue with :doc:`high-order CEB and verification <ceb_high_order_and_verification>`.

.. L02 contribution history (Git author dates; edit times include timezone).
   2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
   2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

M02_multimaterial_eb_geometry
=============================

.. toctree::
   :hidden:
   :maxdepth: 1

   M02_multimaterial_eb_geometry/overview
   M02_multimaterial_eb_geometry/examples
   M02_multimaterial_eb_geometry/reference

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 选择输入接口

   初次使用可先查看 :doc:`单个网格的材料截面 <M02_multimaterial_eb_geometry/overview>`。
   M02 与 M01 独立，界面两侧的材料由 M02 的符号规则指定。


   连续隐函数和材料符号规则使用 schema v2 的 ``geometry::implicit::Input``。
   Cartesian3 调用者可以用 ``build_implicit_topology`` 或 ``build_material_topology``
   取得有证据支撑的曲面与材料图。首次调用可直接阅读 :doc:`C++ 示例和调用选择 <M02_multimaterial_eb_geometry/examples>`。
   例如，在单位立方体内输入 ``p=z-.5`` 与 ``q=x-.5+(y-.5)*(y-.5)/4``，按两式正负组合指派四种材料。
   四张 EB 共享 z=0.5 m 上的真抛物线。对角的两种材料只沿这条曲线接触。
   给 ``q`` 加上 ``+(z-.5)/8`` 或 ``-(z-.5)/8`` 可使曲面向两边倾斜。三个方向都可接受非均匀格边。
   例如，取 x 格边 0、.25、.75、1 m，q 位于中间区间。在被 q 切开的 z=.375 m 格面上，A 和 B 各有一个同材开口。
   若 x 格边为 0、.46875、1 m，y、z 各一格，内部 x 格面穿过 q。正倾斜时，左格的两个 B 体通过两张独立开口接入右格的同一个 B 体。
   用 ``build_material_topology`` 运行此例时，将建图预算 ``maximum_nodes`` 设为 16384，``maximum_records`` 设为 1048576。
   若再将 y 格边设为 0、.5、1 m，并将 ``maximum_nodes`` 调至 32768，四格共有 16 个材料体、16 张 EB，以及 x 向 8 个、y 向 7 个同材开口。
   同一入口接受多条非均匀 y 格边。若取内部 y 格边 .25、.5、.75 m，八个宿主格共有 30 个材料体、28 张 EB 和 35 个同材开口。该例可将 ``maximum_nodes``、``maximum_records``、``maximum_comparisons`` 分别设为 65536、2097152、8192。
   将 z 格边设为 0、.5、1 m 时，原 p 面恰好与内部格面重合。取两个 y 区间时，八个宿主格得到八张 p 面、八张 q 面。每张 p 面能查到对应的格面及上下两个材料体，参考方向取原 p 梯度。
   改用 z 格边 0、.375、1 m，q 在该内部格面切出真抛物线，八个宿主格共有 24 个材料体、20 张 EB、8 个 z 向同材开口。若取 0、.375、.5、.625、1 m，则有 32 个材料体、24 张 EB、16 个 z 开口。两例的节点、记录和比较额度可分别取 65536、2097152、8192。
   若取 x 格边 0、.4375、.5、1 m，y 格边 0、.5、1 m 和一个 z 区间，q 会穿过两张内部 x 格面。每张格面有 6 个同材开口，整图有 20 个材料体和 16 张 EB。节点、记录和比较额度分别可取 32768、1048576、4096。
   使用柱坐标背景网格时，可以把已有 r、z 格边和整周等分数交给同一个材料建图入口，
   原式可写成 ``x-0.25`` 或 ``r*cos(phi)-0.25``。同轴壁可写成 ``r-0.5`` 或
   ``x*x+y*y-0.25``，轴向截面可写成 ``z-0.5``。
   高度严格位于同一轴向网格区间的曲面可写成 ``z-.25-.25*(x*x+y*y)``（抛物面）或 ``z-.5-.25*r*cos(phi)``（斜面）。
   轴对称抛物面可切开内部和物理 z 端面，包括无理交半径。斜面 ``z-.5-.25*(x+y)`` 跨过居中的 z=0.5 m 格面时，相邻面共享真实的直径交线。
   整周四扇区可以有多个内部高度，每个水平格面均沿正长度的偏心弦切开斜面，斜面须严格位于物理底顶之间。径向格边可从轴起步，也可围出中心孔。取径向格边 0、5/8、1 m、曲面 ``z-.5-x/4`` 和内部高度 9/16、11/16 m。外环一张 EB 面片连到两个不同高度的交弦。全图有 38 个体、14 张 EB 和 22 个轴向开口。
   四个物理象限中，抛物柱面 ``z-.25-.5*x*x`` 与 z=3/8、17/32 m 的格面分别交于 x=±1/2、±3/4 m。半径 1 m、径向一格、物理底顶为 0、1 m 时有 24 个材料体、12 张 EB 和 16 个轴向开口。两层交线之间的 EB 保留原曲率及其法向。格面取 z=1/2 m 时，x=±√(1/2) m，端点可按指定精度定位。若把物理底顶放在 3/8、17/32 m，实心圆盘上的 plasma 分成左右两支；每张端面片只关联域内一侧。
   柱坐标图发布后，多个线程可各用自己的查询预算，在同一张图上读取点归属、原式值及法向。单层柱坐标图由一个 worker 构建。
   两层静态 Cartesian 网格使用
   ``build_ml_material_topology``，由调用方指定覆盖关系。用 ``fine_inventory`` 可指定分离细块或带孔的细有效区。
   多层 Cartesian 宿主使用 ``build_ml_material_topology(definition, grids, coverage, options)`` 传入全部网格与相邻层的有效格清单。第一层细区占据粗网格一端并铺满两个切向方向。后续层可以完整覆盖上一细区，也可沿同轴向同端缩短。例如三层细区分别从 x=0.5、0.75、0.75 m 开始，0.5 m 处两侧为 ML0、ML1，0.75 m 处两侧为 ML1、ML3，并保留 ML2 的面来源。
   对每张实际子面，``interface_sources(i)`` 给出两端原始记录，``intermediate_sources(i)`` 按粗到细给出中间层证据。每片用 ``patch.geometry.query(point, budget)`` 查询真实范围。``step.geometry`` 对应中间层整张共同面，``step.scope`` 对应最终子片。用每一侧自己的 ``snapshot.incidence(occurrence)`` 查原有向记录及材料。
   Cartesian 粗细层之间，若一个原隐函数在每个格面矩形上给出正负两种材料的完整连通分区，且直接子格恰好铺满母矩形，即可保留真实曲边。多个嵌套细区在同一格面结束时逐层核对这一条件。例如在 x=0.5 m 的单位面上，``z-.25-.5*y*y`` 在 y=0.25 m 处的边界高度为 9/32 m。若用 ``z-.25-sin(y)/4``，则沿正弦曲线分区。直边开口可另取精确顶点和已有面积。例如四层沿 y 依次有 1、2、4、8 个格面矩形，该抛物线生成 16 张活动开口，每张有两个中间层来源。同一材料可以在一张面上有多个分离开口。例如 ``z-(1.25-4*(y-.5)*(y-.5))`` 在单位面上给出左右两个正号开口。两片各自保留母面与实际相邻体。
   在直接传入一对整周柱坐标网格的重载中，细区可以沿轴向贴住顶端或底端，也可以贯穿整个高度、沿径向贴住内径或外径；角向均为整周。支持全覆盖和空细区。霍尔出口处的细格可以横跨壁面半径，壁端盖与等离子体开口各自保留真实支撑。被覆盖的粗格继承细格拓扑，其余粗格按原式生成。
   霍尔出口贴合轴向格面时，径向粗细分界若贴住壁半径，下方为 EB、上方为等离子体开口。若位于通道内部，全高均为普通开口。
   两层或三层整周网格可沿同一径向或轴向选取任意互相嵌套的完整截面。每层均可有多个分离带，径向环带贯穿全高，轴向区间横跨所有半径，每个截面包含全部角扇区。最细层可为空。调用 ``build_ml_material_topology(definition, grids, coverage, options)``。
   三层还可换一次方向。例如 ML1 细化靠外径的一段，ML2 在该带内细化靠底部的一段。两次选择各自贴住有效区的一端，每层的活动区各有一个原窗。
   ``grids`` 按宿主层号递增，每对相邻层提供一份 ``coverage``。用 ``level(ml)`` 查各层拓扑，用 ``interface_pieces()`` 遍历实际跨层子面。
   用 ``active_sources(ml)`` 按半径或高度顺序取得该层活动原窗。已知空层返回空集合，快照可单独持有。
   对静态几何调用一次 ``build_active_material_interface_index``，随后用 ``select`` 按材料对和可选的原面标签反复查询真实 EB，包括跨层 EB。
   实际活动片由 ``interface_pieces()`` 给出两端。``intermediate_sources(i)`` 返回该片经过的中间层来源。相邻层之间为空。
   传入更多整周层时，各细区可沿同一轴逐层选取父有效区的一个贴端带，每带占满切向截面。各次细化可在同一位置或不同位置结束。例如沿半径依次使用 ML0、ML1、ML4 时，第一处接面没有中间来源，第二处依次返回 ML2、ML3。每张子面只交换一次通量。
   定义和宿主清单一起传入时，圆柱面也可写作 ``r*r-.390625`` 或 ``x*x+y*y-.390625``。切割半径为 5/8 m，原式在此处的径向导数为 5/4。
   正式粗面可用 ``immediate_face_sources(face_row)`` 逐片找到立即细层面及真实覆盖，并按返回符号转换参考法向。即使最细层另有分离细带，同面结束处仍只有原来的粗层连通开口。
   两层细区在同一半径或同一高度结束时，子面的两侧可直接属于 ML0 和 ML2。
   对同一原式已生成的两层整周柱坐标图，用 ``connect_cylindrical_ml_faces`` 传入整数加密比和有效细格清单。
   在符合支撑条件的霍尔出口，这个调用逐片给出壁端盖或等离子体开口，以及它实际连接的粗体和细体。
   对完整的笛卡尔或整周柱坐标材料图，
   用 ``make_mg_base`` 注册原层，再以 ``coarsen_material_topology`` 传入求解端需要的目标网格和整数比。
   每步继承前一层的有限面和材料体；整周合成一个扇区后，周期面仍保留两侧相反的外向。
   :doc:`接口参考 <M02_multimaterial_eb_geometry/reference>` 包含表达式、有限面的查询方法和构建参数。
   :doc:`M02 双端面测试 </tests/014_boundary/M02_multimaterial_eb_geometry/index>` 验证同一物理格的两个端面同时被切开。
   下文介绍用于二维和整周 RZ 的仿射 v1 接口。

   .. rubric:: v1 输入与共同几何

   组件位于 ``M_Boundary/M02_multimaterial_eb_geometry``，使用 C++17。
   文件输入与程序输入经过同一校验和归一化流程，发布只读的
   ``CheckedDefinition``；``prepare`` 建立可复用的 ``PreparedGeometry``。
   G.I 负责声明、单位、分区与标签一致性，G.B 负责几何求值、候选区域、法向、
   坐标度量和精确局部支撑。G.T 根据真实空间支撑确定连通性；
   G.B 在零集上返回的区域候选不构成邻接证明。

   .. list-table:: 调用者约定
      :header-rows: 1
      :widths: 27 73

      * - 对象或调用
        - 输入语义与责任
      * - ``DefinitionInput``
        - 显式坐标类型和单位；仿射原语及 min/max/neg 表达；完整的有作用域分区；材料、区域及界面选择标签。
      * - ``normalize_validate``
        - 小数、科学记数与有理数由字符串精确解析；先归一化到 SI，再发布不可变声明。错误带位置，失败不发布部分结果。
      * - ``evaluate`` / ``classify``
        - 点坐标是 SI 字符串。Cartesian 为二维或三维，RZ 为 ``(r,z)``；分类保留零集候选和分区来源。
      * - ``resolve_interface``
        - G.T 先证明两凸片真实相邻，再用 ``InterfaceSideEvidence`` 提供各自严格内部点和区域/材料。G.B 由真实叶路径解释共同分割，并作精确单侧判定以筛选有效来源、方向和标签；内部点本身不证明邻接。
      * - ``normal`` / ``grid_face_normal``
        - ``normal`` 返回源表达式在该点的候选分支法向；真实面的有效来源由 ``resolve_interface`` 结合邻接证据确认。普通面遵循坐标正向；RZ 横向向量要求实际 theta。
      * - ``metric``
        - 显式传入以米为单位的半径；返回映射的点值因子，不计算 fragment/face moments。
      * - ``independent_context``
        - 重建每个工作线程的后端上下文。复制只读句柄不等于复制 CGAL 惰性数状态。

   .. rubric:: 仿射 v1 表达范围与外部库边界

   v1 有 JSON 和程序化 ``DefinitionInput`` 两种入口，二者采用同一声明模型，
   都没有任意表达式字符串或 C++ 回调入口。下面是一条 ``sources`` 中的声明，
   不是完整输入文件；完整文件见后面的入门示例。

   .. code-block:: json

      {"id": "wall", "op": "affine", "a": ["1", "0"], "b": "-1/3"}

   它表示 :math:`\psi(x,y)=x-1/3`。``partition`` 将负侧、正侧分别绑定区域，
   ``regions`` 再绑定材料；多材料通过有作用域的分区树表达，不由几何库猜测。
   零集不强行归入某一侧。材料和界面标签不携带 ε、电势或 D/N/R 数据。

   .. list-table:: 已实现的来源表达
      :header-rows: 1
      :widths: 25 45 30

      * - 操作
        - 声明含义
        - 范围
      * - ``affine``
        - ``a.q+b``，数值为精确字符串
        - 直线/平面及常量分类
      * - ``min`` / ``max``
        - ``operands`` 引用至少两个来源 ID
        - 分段仿射组合，保留尖角
      * - ``neg``
        - ``operands`` 引用一个来源 ID
        - 交换正负侧并翻转方向
      * - ``x*x``、``sqrt``、``sin``、圆/球原语、任意回调
        - 需要扩展表达与几何求解能力
        - 仿射 v1 接口不提供

   例如负区域为单位正方形内部时，可写成
   :math:`\psi=\max(-x,x-1,-y,y-1)`，在当前 JSON 中需要四个 affine 来源和
   一个 max 来源，并不能直接填这个数学字符串。对于负集合，min 对应并、max
   对应交；若讨论正的固体集合则相反。AMReX 的 ``makeUnion`` 指固体集合的并，
   不应与负集合的命名混淆。RZ 的仿射是对 ``(r,z)`` 而言：直线旋转可以生成圆柱
   或圆锥面，因此“截面是线段”并不表示物理三维表面全部为平面。

   .. list-table:: 依赖职责
      :header-rows: 1
      :widths: 24 44 32

      * - 依赖
        - 当前实际用途
        - 仍由 AlgoPlasma 负责
      * - CGAL EPECK / ``Arrangement_2<Arr_segment_traits_2<...>>``
        - 精确数/谓词、线段求交、局部平面分区和关联支撑
        - 材料语义、合法通道、fragment/逻辑面、方向和父链
      * - Boost Graph
        - 对已经证明合法的连接求连通分量
        - 决定哪些连接存在、材料是否可连、查询范围
      * - GMP/MPFR、nlohmann JSON
        - 精确算术基础、JSON 解析
        - 几何能力及材料分区规则

   CGAL 是此版本的必需后端，不能关掉后继续构图。普通身份/关联接口不含 CGAL
   类型，但 ``exact_adapter.hpp`` 和 ``topology_support.hpp`` 显式暴露后端类型，
   G.B/G.T 的精确路径仍有实质耦合。内部凸片也不等于物理 fragment：同材料合法
   相邻的多个凸片可组成一个非凸或带孔的 fragment。

   当前的线段限制来自仿射来源、线段 traits、凸片及有理支撑这一整套实现，
   不要求用户输入多边形，也不是 CGAL 整体只支持多边形。CGAL 5.6 的
   `arrangement 文档 <https://doc.cgal.org/5.6/Arrangement_on_surface_2/index.html>`__
   还提供圆弧、圆锥曲线等 traits；曲线交点可能需要代数数。因此曲面扩展还涉及
   支撑表示、内部点/邻接证明和法向处理，不能只替换一个模板参数。

   `AMReX EB2 <https://amrex-codes.github.io/amrex/docs_html/EB.html>`__
   采用返回位置处标量的 C++ 隐函数对象；``ParserIF`` 还可包装
   `数学表达式解析器 <https://amrex-codes.github.io/amrex/docs_html/Basics.html#parser>`__，
   支持乘方、三角函数、min/max 等。这是合适的用户体验参考，但表达式可求值
   不等于其零集全部分支已被可靠识别。例如 cell 内的小闭合曲线可能不改变
   cell 顶点的符号；只查这些点无法证明它不存在。

   v2 分别检查表达式定义域、原零集的有限支撑和局部连接。给定预算内证据不足时，
   建图入口返回未决原因和实际停止位置。光滑性、角点符号与普通采样单独都不足以证明整个格的分区。

   .. rubric:: 柱坐标与边界情形

   柱坐标映射及物理梯度为

   .. math::

      (x,y,z)=(r\cos\theta,r\sin\theta,z),\qquad
      \nabla f=\mathbf e_r\partial_r f
        +\mathbf e_\theta\frac{\partial_\theta f}{r}
        +\mathbf e_z\partial_z f.

   真实体积测度为 :math:`r\,dr\,d\theta\,dz`；径向、角向和轴向面的测度因子
   分别为 :math:`r,1,r`。整周覆盖必须显式声明，角宽为 :math:`2\pi`；
   不能再额外重复乘 :math:`2\pi`。``r=0`` 的径向/角向方向单列为轴退化状态，
   不能凭空指定方向或用小半径替代。

   当前几何原语是仿射 level set；一般曲线、CAD、完整三维 topology、
   moments、WLS 和 Poisson 求解不由这些接口完成。具体能力由
   ``capabilities`` 查询；完整的批次范围以施工报告为准。

   .. rubric:: 局部拓扑与只读图

   ``build_topology`` 接收已准备几何和 ``BuildRequest``，其中网格边坐标
   为 SI 米的精确字符串，必须显式给出网格与拓扑版本。当前支持完整非周期
   Cartesian 二维网格，以及显式整周 RZ 截面，正式层为 ML0/MG0。
   未支持的周期、部分覆盖、halo、膜、三维或缺少 theta 侧面的扇区请求返回失败。

   CGAL 精确分区形成局部凸片，共用分类器解释材料；只有已证明存在正长度
   合法开口的同材料片才能连接。Boost 计算这些合法边的分量。
   一个 cell 内的 fragment 不借用其他 cell 的绕行路径合并。
   逻辑面按实际连通、侧别、方向和标签组织，可引用多个支撑片；同一对体的
   不连通开口保留不同 FaceId。尖角保留多支撑，RZ 的轴存为特征而非有限面积面。

   ``TopologySnapshot`` 拥有只读实体及精确支撑；记录不含物理场、求解编号或
   moments。``FaceRecord`` 的两侧关联是权威数据，``IncidenceRecord`` 是由此
   派生的逐体引用。``sigma`` 把规范方向转换为该体的外向。
   ``material_components`` 是按需查询：``nullopt`` 表示全视图，显式空 cell
   集合返回零个分量；限制区域内的道路不能出域绕行。

   .. rubric:: 服务积分的局部递分

   ``subdivide`` 用正整数比例限制一个既有 cell 或局部子块；至少一个方向的比例
   大于1。``expected_parent_version`` 用于核对来源，结果是
   ``LocalDecomposition``，不生成正式 ML/MG 层或场自由度。
   子体保存母/根 FragmentId；每个面支撑单独保存母/根 FaceId、支撑索引及方向链。
   人工接缝、继承接缝与正式物理面限制分别记录。
   ``ExistingEntity`` 表示子域以外、既有父图以内的体，不能当成新的物理域外。
   失败不发布部分结果，旧快照保持有效。

   构建时每个工作线程独立重建几何与精确网格坐标，合并和发布阶段顺序执行。
   后端精确支撑的借用查询遵守 ``topology_support.hpp`` 的串行访问约定；
   只读句柄不等于可并发执行所有 CGAL 惰性运算。

   .. rubric:: 最小可运行示例

   :download:`material_topology_getting_started.cpp <../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp>`
   演示一个三维格内的材料划分。先按组件 README 配置构建目录，再从仓库根目录运行。

   .. code-block:: bash

      cmake --build .build-m02 --target material_topology_getting_started --parallel 2
      .build-m02/material_topology_getting_started
      .build-m02/material_topology_getting_started double-cap

   默认模式下，半径 0.5 m 的球在单位立方体内留下八分之一球。``ConnectivityOnly{}``
   构建紧凑图，``fragments_at`` 读取两种材料，``for_each_incident`` 分别遍历 4 和 7 条关联。
   两侧共用同一张 EB，所以 ``for_each_face`` 只会访问 10 张面。

   ``double-cap`` 改用指数曲面和两参数的完整快照入口。先检查返回值，再检查
   ``outcome.snapshot``。获取完整边点记录时也使用这一入口。

.. container:: ap-lang ap-lang-en

   .. rubric:: Choosing an input interface

   Start with the :doc:`two cross-sections of a material interface <M02_multimaterial_eb_geometry/overview>`.
   M02 and M01 are independent. Use M02 sign rules to select the material on each side.


   Schema v2 accepts original continuous expressions and material sign rules through
   ``geometry::implicit::Input``. For certified Cartesian3 cells use
   ``build_implicit_topology`` or ``build_material_topology``. Start with the :doc:`C++ examples and interface guide <M02_multimaterial_eb_geometry/examples>`.
   On a cylindrical mesh, pass the simulation's radial and axial edges and its number of equal full-turn sectors to the material builder.
   The plane can be written as ``x-0.25`` or ``r*cos(phi)-0.25``. Write a coaxial wall as ``r-0.5`` or
   ``x*x+y*y-0.25``, and a horizontal section as ``z-0.5``.
   On a Cartesian unit cube, define ``p=z-.5`` and ``q=x-.5+(y-.5)*(y-.5)/4``. Assign A, B, C and D to the respective sign pairs ``--``, ``-+``, ``+-`` and ``++``.
   Four material faces share their true parabolic intersection at z=0.5 m. Diagonally opposite materials touch along the curve.
   Add ``+(z-.5)/8`` or ``-(z-.5)/8`` to ``q`` to tilt the surface. The mesh accepts nonuniform edges in all three directions.
   For example, with x edges at 0, 0.25, 0.75 and 1 m, q lies in the middle interval. Where q cuts a grid face at z=0.375 m, A and B each have a same-material opening.
   With x edges at 0, 0.46875 and 1 m and one interval each in y and z, the internal x face cuts q. For positive tilt, the two B fragments in the left cell have separate openings to the same B fragment in the right cell.
   For this ``build_material_topology`` example, set the construction budget fields ``maximum_nodes`` to 16384 and ``maximum_records`` to 1048576.
   To split y as well, use y edges at 0, 0.5 and 1 m and raise ``maximum_nodes`` to 32768. The four cells have 16 material fragments, 16 EB faces, eight x openings and seven y openings.
   The same call accepts multiple nonuniform y intervals. With interior y edges at 0.25, 0.5 and 0.75 m, the eight host cells contain 30 fragments, 28 EB faces and 35 same-material openings. For this example, set ``maximum_nodes``, ``maximum_records`` and ``maximum_comparisons`` to 65536, 2097152 and 8192, respectively.
   With z edges at 0, 0.5 and 1 m, p coincides with an interior grid face. For two y intervals the eight host cells contain eight p faces and eight q faces. Each p face carries its grid-face key and both adjacent fragments. Its reference normal follows the original p gradient.
   With z edges at 0, 0.375 and 1 m, q cuts the interior face along its original parabola. The grid has 24 fragments, 20 EB faces and eight ordinary z openings. With interior z edges at 0.375, 0.5 and 0.625 m, it has 32 fragments, 24 EB faces and 16 ordinary z openings. Node, record and comparison limits of 65536, 2097152 and 8192 cover both examples.
   With x edges at 0, 0.4375, 0.5 and 1 m, y edges at 0, 0.5 and 1 m and one z interval, q crosses two interior x faces. Each has six same-material openings. The grid contains 20 fragments and 16 EB faces. Node, record and comparison limits of 32768, 1048576 and 4096 cover this example.
   For a height surface strictly inside one axial interval, examples include the paraboloid ``z-.25-.25*(x*x+y*y)`` and the tilted plane ``z-.5-.25*r*cos(phi)``.
   An axisymmetric paraboloid can cut internal and physical end faces. For ``z-.25-.5*r*r``, a grid face at z=0.375 m is cut along r=0.5 m, and one at z=0.5 m along r²=0.5 m². The two patches on a physical end retain the outward normal of the domain.
   A tilted plane can cross a central axial grid face. For ``z-.5-.25*(x+y)`` and a grid face at z=0.5 m, the true diameter ``x+y=0`` crosses the interior of two sectors on a four-sector mesh and lies along two grid rays on an eight-sector mesh.
   With four equal sectors, several interior heights can cut a tilted plane along off-axis chords of positive length. The plane must remain strictly between the physical axial ends. Radial edges may start at the axis or bound an annular hole. With radial edges 0, 5/8 and 1 m, the plane ``z-.5-x/4`` crosses height faces 9/16 and 11/16 m. In the outer ring one EB patch connects the two distinct chords. The mesh has 38 fragments, 14 EB faces and 22 axial openings.
   In four physical quadrants, ``z-.25-.5*x*x`` meets the horizontal faces at z=3/8 and 17/32 m along x=±1/2 and ±3/4 m. On a unit disk with one radial cell and physical ends at 0 and 1 m, the graph has 24 fragments, 12 curved EB faces and 16 axial openings across both heights. The EB normal follows the original surface between the chords. At z=1/2 m, the two lines have x=±√(1/2) m. Vertex queries return physical bounds at the requested precision within the query budget. Placing the actual bottom and top at 3/8 and 17/32 m leaves two separate plasma regions on the solid disk. Each end patch has one material side.
   For a published cylindrical graph, separate threads may query point membership, source values and normals using their own query budgets. A single worker builds the graph.
   For two static Cartesian levels,
   ``build_ml_material_topology`` takes host-specified coverage. Use ``fine_inventory`` for separated fine patches or holes in the fine region.
   For a stack of Cartesian end bands, pass all grids and adjacent effective-cell inventories to ``build_ml_material_topology(definition, grids, coverage, options)``. The first band spans both tangential directions. Each subsequent band covers the previous band completely or occupies a shorter portion toward the same end of the same axis.
   For example, if ML1, ML2 and ML3 start at x = 0.5, 0.75 and 0.75 m, patches at 0.5 m connect ML0 and ML1 directly. Patches at 0.75 m connect ML1 and ML3 and retain one intermediate ML2 record. Both contacts use the same native geometry for the middle active band.
   A Cartesian patch retains its true curved boundary when one checked source supplies the complete connected regions of its two materials in each rectangle and the immediate child rectangles tile the parent. The same conditions apply at each step when several nested bands end on a common plane. For ``z-.25-.5*y*y`` on the unit face at x=0.5 m, the boundary height at y=0.25 m is 9/32 m. An example with a nonpolynomial trace is ``z-.25-sin(y)/4``. With four levels containing 1, 2, 4 and 8 face tiles along y, the parabola gives 16 active patches and two intermediate records per patch. A material may have several disconnected openings on one face. For example, ``z-(1.25-4*(y-.5)*(y-.5))`` gives two positive openings on the unit face. Each retains its own parent face and both original incident volumes.
   Each active patch has two original endpoint records in ``interface_sources(i)``. Its ``intermediate_sources(i)`` are ordered from coarse to fine. Query each patch with ``patch.geometry.query(point, budget)``. A certified straight-edged patch also supplies ``exact_polygon()`` and ``exact_polygon_area()``. On an intermediate record, ``step.geometry`` covers the complete host face and ``step.scope`` owns the final active patch. Resolve each original directed face with that side's ``snapshot.incidence(occurrence)``.
   With the two-view overload, a fine region may adjoin either axial end or run the full height and adjoin the inner or outer radius. It spans the full turn. Full and empty coverage are also supported. At a Hall outlet, a fine cell can straddle a wall radius. The wall cap and plasma opening retain their respective finite patches. Covered coarse cells inherit fine topology and the remaining coarse cells use the original source.
   With the Hall outlet fitted in z, a radial fine band ending at either wall has EB patches below the outlet and plasma openings above it. Moving the radial boundary into the channel gives ordinary openings throughout.
   With two or three full-turn grids, choose nested complete sections along one common radial or axial direction. Each level may contain several disjoint bands. Radial shells span the full height, axial slabs span all radii, and each section includes all sectors. The finest level may be empty. Call ``build_ml_material_topology(definition, grids, coverage, options)``.
   The direction may also change once on three levels. For example, select the outer radial band on ML1, then its lower axial end on ML2. Each band touches an end of its effective region and each active layer has one original window.
   Pass all grid views in increasing host level order and one coverage inventory per adjacent pair. Query a formal layer with ``level(ml)`` and traverse physical cross-level patches with ``interface_pieces()``.
   Use ``active_sources(ml)`` for the original active snapshots in increasing radius or height. An empty layer returns an empty list. Retained snapshots own their geometry.
   Call ``build_active_material_interface_index`` once per static geometry. Its ``select`` method accepts a material pair and an optional declared surface tag, including for cross-level EB faces.
   An active patch has two physical ends. Call ``intermediate_sources(i)`` for its covered intermediate levels. Adjacent levels return an empty list.
   For longer full-turn stacks, each fine region may occupy one end band of its parent's effective region along a common radial or axial direction. Each band spans the full tangential section. Bounds at successive levels may coincide or differ. If three successive rings use ML0, ML1 and ML4, the first contact has no intermediate source and the second returns ML2 and ML3 in order. Each patch contributes one face flux.
   With the definition and the host list, ``r*r-.390625`` and ``x*x+y*y-.390625`` give the same cylinder of radius 5/8 m. The original radial derivative there is 5/4. An interior cut radius must have an exact rational representation.
   Call ``immediate_face_sources(face_row)`` on a formal coarse layer for each immediately finer face row, its bounded coverage and reference orientation sign. A distant second band leaves the same local coarse opening when two refinement boundaries coincide.
   If two bands end at the same radius or height, an interface patch can connect ML0 directly to ML2.
   Given two full-turn cylindrical snapshots of the same checked source, pass the integer refinement ratios and effective fine-cell inventory to ``connect_cylindrical_ml_faces``.
   On a supported Hall outlet this identifies each wall cap or plasma opening and its two active fragments.
   Register a complete Cartesian or full-turn cylindrical graph
   with ``make_mg_base``, then pass the solver's target grid and integer ratios to ``coarsen_material_topology``.
   Each level inherits the preceding finite faces and fragments. A single full-turn sector retains both outward incidences of its periodic faces.
   The :doc:`interface reference <M02_multimaterial_eb_geometry/reference>` covers expression syntax, finite-face queries and construction settings.
   :doc:`M02 double-cap test </tests/014_boundary/M02_multimaterial_eb_geometry/index>` verifies both cut end faces of one physical cell.
   The following sections describe the affine schema v1 interface for 2D and full-revolution RZ.

   .. rubric:: v1 input and common geometry

   The C++17 component is located at ``M_Boundary/M02_multimaterial_eb_geometry``.
   File and programmatic inputs share validation and SI normalization, yielding
   an immutable ``CheckedDefinition``. ``prepare`` constructs reusable
   ``PreparedGeometry``. G.I owns declarations, units, partitions and labels;
   G.B owns evaluation, region candidates, normals, coordinate metrics and
   exact local supports. G.T proves connectivity from spatial supports.
   Candidates returned on zero sets are not proofs of adjacency.
   After G.T proves adjacency of two pieces, the exact adapter's
   ``resolve_interface`` consumes ``InterfaceSideEvidence`` with each piece's
   strict interior point and region/material. G.B identifies realized leaf paths
   and their common split. Exact one-sided value/slope comparisons toward the
   interior witnesses select the locally effective sources without choosing an
   epsilon. These sources determine orientation and labels. Interior witnesses
   establish paths, not adjacency; the older region-only overload conservatively
   returns ``Unresolved`` for ambiguous candidate paths or multiple pointwise
   candidates that need side evidence.

   .. rubric:: Calling conventions

   Coordinates passed to ``evaluate`` and ``classify`` are exact SI strings:
   Cartesian points have two or three entries; RZ points have ``(r,z)``.
   ``normal`` returns pointwise candidate branch normals, including min/max
   ties; a redundant expression can have several such candidates even on a
   smooth physical surface. Actual faces use the effective sources certified
   by ``resolve_interface`` with adjacent-piece evidence, directed from the
   negative side to the positive side. Ordinary grid faces use coordinate-positive
   normals. RZ transverse vectors require the actual theta; genuine corners
   retain their separate supports and directions.
   ``metric`` takes an explicit SI radius and returns pointwise mapping factors,
   not entity integrals. Use ``independent_context`` for each worker thread;
   copying a handle does not isolate CGAL lazy-number state.

   .. rubric:: Affine v1 expressions and dependency boundaries

   The v1 JSON and programmatic ``DefinitionInput`` share one declaration model.
   Neither currently accepts arbitrary expression strings or C++ callbacks.
   This is one entry in ``sources``, not a complete input file:

   .. code-block:: json

      {"id": "wall", "op": "affine", "a": ["1", "0"], "b": "-1/3"}

   It represents :math:`\psi(x,y)=x-1/3`. A scoped ``partition`` binds each sign
   to a region, and ``regions`` bind those regions to materials. The zero set
   is not arbitrarily assigned to either side. Material and surface tags carry
   no permittivity, potential or Dirichlet/Neumann/Robin data.

   .. list-table:: Implemented source expressions
      :header-rows: 1
      :widths: 25 45 30

      * - Operation
        - Declaration
        - Capability
      * - ``affine``
        - ``a.q+b`` with exact numeric strings
        - Lines/planes and constant classification
      * - ``min`` / ``max``
        - ``operands`` references at least two source IDs
        - Piecewise affine combinations, preserving corners
      * - ``neg``
        - ``operands`` references one source ID
        - Sign and orientation reversal
      * - ``x*x``, ``sqrt``, ``sin``, circle/sphere primitives, arbitrary callbacks
        - Require expression and geometry extensions
        - Outside the affine v1 interface

   For example, :math:`\psi=\max(-x,x-1,-y,y-1)` is negative inside the unit
   square. Current JSON needs four affine sources and one max source; it does
   not parse that mathematical string. For negative sets min means union and
   max means intersection; the meanings reverse for positive solid sets.
   AMReX's ``makeUnion`` refers to the union of solids. Affine RZ sources are
   affine in ``(r,z)``: revolving a straight section can produce a cylinder or
   cone, so segment supports do not imply exclusively planar physical 3D walls.

   .. list-table:: Dependency responsibilities
      :header-rows: 1
      :widths: 24 44 32

      * - Dependency
        - Current use
        - AlgoPlasma still owns
      * - CGAL EPECK / ``Arrangement_2<Arr_segment_traits_2<...>>``
        - Exact numbers/predicates, segment intersections, local arrangements and supports
        - Material semantics, valid channels, fragments/logical faces, directions and lineage
      * - Boost Graph
        - Components of already proven valid connections
        - Which connections exist, material compatibility and query scope
      * - GMP/MPFR, nlohmann JSON
        - Arithmetic foundations and JSON parsing
        - Geometry capabilities and material partition rules

   CGAL is mandatory in this implementation. Ordinary identity/incidence APIs
   do not expose CGAL types, but ``exact_adapter.hpp`` and
   ``topology_support.hpp`` explicitly do: G.B/G.T exact paths remain coupled
   to this backend. Internal convex pieces are not physical fragments; several
   validly connected same-material pieces may form a nonconvex fragment or one
   with a hole.

   The current segment restriction comes from affine sources, segment traits,
   convex-piece logic and rational supports together. Users do not supply
   polygon vertices, and CGAL itself is not polygon-only. Its
   `5.6 arrangement manual <https://doc.cgal.org/5.6/Arrangement_on_surface_2/index.html>`__
   describes circle and conic traits too; intersections can require algebraic
   numbers. Supporting curves therefore needs new support representations,
   interior/adjacency proofs and normal handling, not just a different template
   argument.

   `AMReX EB2 <https://amrex-codes.github.io/amrex/docs_html/EB.html>`__ uses C++
   implicit-function objects; ``ParserIF`` can also wrap its
   `expression parser <https://amrex-codes.github.io/amrex/docs_html/Basics.html#parser>`__,
   which supports powers, trigonometric functions and min/max. This is a useful
   input-interface model. However, evaluating an expression does not certify
   every zero-set component. A small closed curve inside a cell can leave all
   vertex signs unchanged; those samples alone cannot prove its absence.

   Schema v2 checks the expression domain, finite zero-set support and local
   connectivity separately. Incomplete evidence within the supplied budget produces
   a diagnostic. Smoothness and vertex signs alone cannot certify a complete partition.

   .. rubric:: Cylindrical conventions and limitations

   Physical volume is :math:`r\,dr\,d\theta\,dz`. Radial, angular and axial
   face factors are :math:`r,1,r`. Explicit full-revolution coverage has angular
   width :math:`2\pi`; do not apply a second normalization factor. Radial/angular
   directions at ``r=0`` are reported as axis degeneracy instead of assigning an
   arbitrary vector. Affine level sets are the supported primitive family.
   General curves, CAD, full 3D topology, moments, WLS and Poisson solution are
   separate capabilities. Query ``capabilities`` and consult the batch report.

   .. rubric:: Local topology and the immutable graph

   ``build_topology`` takes prepared geometry and a ``BuildRequest``. Grid edges
   are exact SI-metre strings; grid and topology versions must be explicit.
   This batch supports a complete nonperiodic Cartesian2 grid or an explicitly
   full-revolution RZ cross-section at formal ML0/MG0. Unsupported periodic,
   partial-coverage, halo, membrane, 3D and sector requests fail explicitly.

   CGAL constructs exact convex pieces and the common classifier determines
   their materials. Only proven positive-length, same-material openings enter
   the Boost connectivity graph. A fragment is local to its cell; external
   detours cannot merge it. Logical faces preserve connected components,
   ordered sides, direction and labels. Multiple supports can form one face,
   while disconnected openings remain distinct. Corners keep multiple
   supports; the RZ axis is a feature, not a finite-area face.

   ``TopologySnapshot`` owns read-only entities and exact supports, with no
   fields, solver numbering or moments. Face sides are authoritative;
   fragment incidences are derived from them. ``sigma`` converts canonical
   orientation to the incident body's outward direction. The request-based
   ``material_components`` query uses the entire view for ``nullopt`` and
   returns zero for an explicit empty cell set. Restricted paths never leave
   their requested cells.

   .. rubric:: Integration subdivisions and provenance

   ``subdivide`` restricts an existing cell or local block using positive
   integer ratios, at least one greater than one, and checks
   ``expected_parent_version``. The resulting ``LocalDecomposition`` creates
   neither a formal ML/MG layer nor field DOFs. Each child body records parent
   and root FragmentIds. Each face support records its parent/root FaceIds,
   support indices and orientation chain. New artificial seams, inherited
   seams and formal-face restrictions are distinct. ``ExistingEntity`` refers
   to a body outside the local block but inside the existing parent graph,
   rather than a new physical exterior. Failures publish no partial result and
   leave prior snapshots intact.

   Each construction worker rebuilds independent geometry and exact grid
   operands; assembly and publication are sequential. Borrowed backend
   supports follow the sequential-query convention in ``topology_support.hpp``.
   An immutable handle does not make all lazy CGAL operations concurrently safe.

   .. rubric:: Minimal runnable example

   :download:`material_topology_getting_started.cpp <../../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp>`
   divides one Cartesian cell into two materials. After following the build instructions
   in the component README, run these commands from the repository root.

   .. code-block:: bash

      cmake --build .build-m02 --target material_topology_getting_started --parallel 2
      .build-m02/material_topology_getting_started
      .build-m02/material_topology_getting_started double-cap

   The default case clips a sphere of radius 0.5 m to the unit cube. It builds a compact
   graph with ``ConnectivityOnly{}``. For the two materials returned by ``fragments_at``,
   ``for_each_incident`` visits 4 and 7 incidences. They share the same EB, so
   ``for_each_face`` visits 10 faces.

   ``double-cap`` uses an exponential surface and the two-argument full builder. Check
   the result and then ``outcome.snapshot``. This entry point also provides the complete
   edge and point records.

   .. rubric:: Generated API

   .. doxygennamespace:: algoplasma::geometry
      :project: AlgoPlasmaM02
      :members:
      :undoc-members:

.. 2026-11-29 14:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-01 15:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-02 22:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-02 23:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 00:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 00:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 01:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 11:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 11:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 12:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 12:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 12:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 13:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 13:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 13:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 14:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-03 14:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 16:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 17:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 17:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 18:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 19:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 20:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 20:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 21:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 21:48 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 22:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 22:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 22:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
.. 2026-12-04 22:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-04 23:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-04 23:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-04 23:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 00:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 15:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 15:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 15:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 15:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 16:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 16:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 17:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 17:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 17:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 17:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 17:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 19:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-05 20:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-06 15:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-06 16:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-06 17:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-06 17:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)

.. 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

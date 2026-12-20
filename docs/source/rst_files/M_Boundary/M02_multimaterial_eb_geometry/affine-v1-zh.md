# M02 Geometry — 仿射 G.I / G.B / G.T

<!-- SPDX-License-Identifier: GPL-3.0-only -->

本组件是独立 C++17 库，实现首批仿射 G.I/G.B/G.T 能力。严格 JSON 与程序化 `DefinitionInput` 共用验证、单位归一化和准备流程；准备结果拥有自身精确数据，可建立二维拓扑、连通关系和积分用途局部递分。矩、场算子与 Poisson 尚未实现。

## 构建与运行

v1、v2 共用构建与测试入口。依赖版本、两个安装前缀和 1 至 4 核的 CTest 命令见[构建步骤和示例命令](examples.rst)。下文使用构建目录 `.build-m02`，具体介绍仿射 v1 接口。Cartesian3 原隐函数与材料规则见[v2 输入说明](implicit-input.md)。

## 输入与单位

启用测试并配置好 M02 后，运行输入和拓扑两组检查。

```bash
cmake --build .build-m02 --target geometry_tests topology_tests --parallel 2
ctest --test-dir .build-m02 --no-tests=error --output-on-failure -R '^(geometry_input|topology_connectivity)$'
```

[normal.json](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/normal.json) 用 `psi=x-1/3` 将单位正方形分成流体和固体。六段外边界和一张材料界面构成七张面，两个体共有八条关联。

[输入与度量测试](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/geometry_tests.cpp) 检查文件校验和角点法向。[拓扑测试](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/topology_tests.cpp) 检查三材料分区、面方向和连通分支。

**仿射 v1 输入。** JSON 或程序化 `DefinitionInput` 都只接受 `affine/min/max/neg` 来源 DAG。`affine` 是 `a.q+b`；`min/max/neg` 通过来源 ID 组合，不是直接解析 `"max(x,y)"` 这样的表达式字符串。没有一般 C++ 函数回调、`x*x`、圆/球、`sin`、CAD 输入。用户不需要提供多边形顶点；当前二维零集由线段组成，是首批仿射后端的限制。

**外部库范围**：CGAL EPECK/线段 arrangement 是当前精确求交、分区、支撑的必需后端；Boost 只对本组件已判定合法的连接求分量；JSON 库负责文件解析，GMP/MPFR 支持精确算术。材料/作用域解释、合法通道、fragment/face 身份、方向和父子映射由 AlgoPlasma 自己负责。普通 `topology.hpp` 不暴露 CGAL 类型，但精确适配器和支撑类型仍与 CGAL 耦合，并非已完成任意后端替换。v2 接口支持连续表达式，在给定网格和预算内有充分证据时可生成原曲面拓扑。

[schema-v1.json](../../../../../M_Boundary/M02_multimaterial_eb_geometry/schemas/schema-v1.json) 描述结构。解析器会在对象重复键被覆盖前拒绝它，并拒绝未知字段和错误类型。`parse_json()` 检查结构；`normalize_validate()` 检查引用、数学能力和单位；`prepare()` 构造精确上下文。`load_geometry_file()` 与 `prepare_geometry()` 组合这些步骤。失败 `Result<T>` 无 value，包含代码、消息和位置；内存分配失败及非预期系统/后端异常仍按 C++ 异常传播。

| 声明 | 语义 |
| --- | --- |
| `Cartesian2` | 坐标 `(x,y)`，物理向量嵌入三维 Cartesian 空间 |
| `Cartesian3` | `(x,y,z)`，支持仿射求值、分类与范围，不代表三维 topology |
| `CylindricalRZ` | 轴对称来源坐标 `(r,z)`，`r>=0`，必须声明实际角域 |
| `length_unit` | `m/cm/mm`；查询点始终用 SI 米 |
| RZ `angle_unit` | `rad/deg`；物理 API 的 theta 参数和角域 getter 均用弧度 |
| RZ `angular_domain` | 显式 `full_circle` 和 `theta_start`；仅 `full_circle=false` 时要求 `theta_width` |

整周输入省略 `theta_width`，实际宽度为 `2*pi`。非整周宽度必须正、有限、不超过一周，转成 double 弧度后仍须为正；例如 `1e-400 rad` 明确失败。遗漏角域绝不会默认为整周。扇区只支持轴对称几何的物理度量，不代表已提供 theta 变化来源或含 theta 侧面的扇区拓扑。

仿射来源为 `psi(q)=a.q+b`：`a` 无量纲，`b` 使用声明的长度单位。归一化精确转换 `b` 为米，保持 `a` 不变。`CheckedDefinition::input()` 提供归一化声明；`declared_input()` 保留原单位与原字串。分区负/正子树按该表达式的符号解释。非零常量仿射来源可分类和求范围，没有正则直线/法向支撑；全零仿射来源拒绝。均匀材料允许 `sources=[]`，根直接为材料区域 leaf。

几何数值必须是字串：整数、十进制、科学记数或 `整数/整数`，构造精确数不经过 double。NaN/Inf、空白和畸形输入失败。数值预算为原串 8192 字符、十进制尾数 4096 位、指数绝对值 <=4096、规范分子/分母各 <=4096 位、规范串总长 <=8192。单位换算后再次检查规范数：`1e4095` 可安全重建，`1e4096` 或导致规范分母超限的单位转换返回 `EXACT_NUMBER`。计算产生的 `Exact` 可以更大；`exact_string()` 的结果不自动保证符合输入预算。

来源 DAG 支持 `affine/min/max/neg`，无环；`min/max` 至少两个操作数，`neg` 恰一个。点值相等候选全部保留其仿射来源和有效正负方向。最多 1024 个来源、4096 个分区节点，来源 DAG/分区树深度上限 256，JSON 嵌套上限 256。分区是完全可达的两分支树：leaf 指向区域；split-use 指向来源以及负、正子树。ID 是不同强类型的非空字串，允许 `|` 等字符，不作拼接分隔解释。区域指向已声明材料；SurfaceTag 选择器绑定 split-use，可同时约束负/正区域及材料。未声明、超出作用域或冲突的选择器明确失败。

## 分类、法向与度量

`evaluate()` 返回精确符号和点值活动仿射候选。`classify()` 只走实际适用的分区作用域，返回候选区域、逐项对应的根到叶使用路径和活动零集证据。零集候选不能充当“每侧非空邻域”的证明。同材料候选仍返回统一材料与 `UniformMaterialOnZeroSet`，辅助切面不生成孔洞。

`normal()` 要求查询点精确落在指定来源零集上，给出各点值候选分支按其有效正负号定向的单位 Cartesian 法向；取反翻转方向，min/max 角点保留各法向，不取平均。这些候选尚未获得面上实际暴露的证明。RZ 精确径向导数非零时必须传实际 theta，即便该分量转成 double 会下溢。轴上径向方向返回 `AxisRadialIndeterminate`；纯轴向方向不需要 theta。

`physical_point()` 将 `(r,z,theta)` 映射成 `(r*cos(theta),r*sin(theta),z)`。RZ 的 `physical_gradient()` 参数导数顺序为 `(df/dr,df/dtheta,df/dz)`，方位物理导数为 `(df/dtheta)/r`。轴上只接受纯轴向梯度，其他情况明确要求正则极限接口。维数、半径、输入/输出有限性均检查。映射 API 不另行限制查询 theta 落在声明角域内，调用方负责选择其实际物理位置。

`grid_face_normal()` 给普通网格面坐标正向：RZ 为 `e_r/e_theta/e_z`；径向、角向在 `r>0` 时需要实际 theta，轴上不虚构方向。`metric(radius_si)` 要求显式传半径。RZ 的点态体积、径向面、theta 面、轴向面因子依次为 `r,r,1,r`，Cartesian 均为 1；它们是坐标测度密度，不是分片积分矩。真实柱壳体积为 `delta_theta*(r1²-r0²)/2*delta_z`，没有 per-radian 模式。

## 精确交接与所有权

PreparedGeometry 不依赖调用方或 JSON 生命周期。复制 handle 会共享后端精确对象。**目前只保证顺序只读复用**；CGAL 精确数可能有惰性状态，`const` 不构成线程安全承诺。多线程使用前，在单线程内为各 worker 调用 `independent_context()`，然后各线程构造和拥有各自的精确查询数据。不要在线程间共享借出的支撑、Exact 点或惰性中间结果。G.B 查询测试和 `geometry_benchmark` 使用单线程；G.T 另行验证了独立 1/2/4 worker 建图，不构成共享精确上下文的并发访问认证。

`ExactAccess::affine_supports()` 借出同一准备结果的精确 SI 支撑，拥有者须保持存活。`classify(g, Point2)` 不经过 double/字串转换，共用材料/路径/零集证据。`affine_range()` 返回闭盒上的精确仿射极值。`intersect_line_box()` 对非恒定仿射直线和非退化二维闭盒精确返回空、点或线段，并保留来源及字典序端点；它们是 G.T 的基础操作，体分片、连通组织和邻接证明仍由 G.T 完成。

G.T 已证明面的两侧区域/材料和精确支撑后，以两个 `InterfaceSideEvidence` 调用共用 `resolve_interface()`；各证据含 `RegionSide` 及实际相邻凸片的精确内部点 q。G.T 证明凸片与面上的 p 相邻，使 `p+t(q-p)` 在足够小的正 t 下留在该侧。G.B 检查唯一严格分类、沿途无零分割、区域/材料一致、路径与 p 的闭包候选相容，并核对整条实际路径沿该射线的局部符号；只解释首次分叉的共同 split。严格内部点不能单独证明凸片邻接，完整邻接仍由 G.T 负责。错误严格/闭包见证返回 `SIDE_INTERIOR` 或 `SIDE_SCOPE`，局部射线符号不相容返回 `Unresolved`。

G.B 将射线上的每个仿射叶表示为精确二元组 `(p处值, 朝q的导数)`：`min/max` 按字典序比较，`neg` 同时翻转两项和分支方向，仅二元组完全相等才保留所有 tie。对有限仿射 DAG，这恰是足够小正 t 下的实际活动性，无需选择 epsilon。两侧最终活动来源取并集，再核对给定零支撑及两条射线上的负到正方向。因此 `min(x,max(x,-x))` 和 `min(x,max(x,2x))` 只发布 x，而 `min(x,2x)` 保留两个实际单侧来源；成比例来源和真实角点的相等活动分支仍保留。点值 `evaluate()/normal()` 继续返回保守候选，p 处相等本身不能证明有效面分支。这两条见证射线也不枚举任意奇点的所有方向。SurfaceTag 选择仍在同一 G.B 解释器中完成。

结果保留负正侧与 `first_is_negative`，调用方无需重读分区树或复制选择器逻辑。同材料返回 `OrdinarySameMaterial`；证据不足返回 `Unresolved`；多个匹配标签冲突则失败。同一 RegionTag 复用于不同 leaf 是合法输入。旧 `RegionSide` 重载作为保守兼容入口，要求每侧恰有一条候选路径，且首次分叉 split 的点值活动候选去重后仅有一个。由有限 DAG 的连续性，单一候选可证明局部仿射活动；多个点值候选或路径歧义返回 `Unresolved`。拓扑应使用真实内部点证据，避免空的重合分支引入标签或掩盖有效界面。不能从候选枚举直接取第一项冒充邻接。

用准备好的几何进行精确查询。下面代码以仓库根目录为工作目录。

```cpp
auto loaded = load_geometry_file("tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/normal.json");
if (!loaded) { /* 检查 loaded.diagnostics */ return; }
auto& g = *loaded.value;
auto one_third = exact_number("1/3");
if (!one_third) return;
Point2 p(*one_third.value, 0); // 不转 double
auto evidence = ExactAccess::classify(g, p);
// 此解析平面 x=1/3 的两侧已由 G.T 证实：
auto face = ExactAccess::resolve_interface(g, p, {SourceId{"wall"}},
    InterfaceSideEvidence{RegionSide{{"A"},{"fluid"}}, Point2(0,0)},
    InterfaceSideEvidence{RegionSide{{"B"},{"solid"}}, Point2(1,0)});
```

G.B 的 Capabilities 区分 Cartesian2 与显式整周 RZ 的提供层支撑，不替代 G.T 构图结果。一般曲面、任意回调、CAD、theta 变化几何、Cartesian3 topology 尚未实现；G.T 首批 RZ 图仅接受整周，GB 的扇区度量能力仍然有效。

## 验证与许可

默认回归覆盖两种输入途径、度量因子、角点法向、独立开口及局部细分。扩展回归还核对不同线程调度顺序的结果。

本新组件为 **GPL-3.0-only**，见 [LICENSE](../../../../../M_Boundary/M02_multimaterial_eb_geometry/LICENSE) 和 {download}`THIRD_PARTY_NOTICES.md <../../../../../M_Boundary/M02_multimaterial_eb_geometry/notices/THIRD_PARTY_NOTICES.md>`；仓库根许可未修改，仓库整体许可统一不属于本组件施工范围。

## G.T 精确拓扑与积分局部递分

`topology.hpp` 新增 `build_topology(PreparedGeometry, BuildRequest)`，返回只读 `TopologySnapshot`。`Grid2` 显式给出网格版本及严格递增的 SI 精确坐标字串。首版只接受完整非周期 Cartesian2 网格、显式整周 RZ 网格，正式层为 ML0/MG0。周期、halo/部分覆盖、缺少 theta 两侧面的非整周 RZ、Cartesian3 拓扑、膜和其他正式层均返回诊断。Moments、WLS、场方程和 ML/MG runtime 尚未实现。

后端将 cell 盒边和所有相交仿射原语交给 CGAL EPECK 线段 arrangement。每个有界区域核验为凸片；所有角点的等正权平均严格位于每条边的内侧，构成内部代表点证明。全原语分区使各片内部符号固定，材料/区域解释仍调用 G.B。仅有正长度公共边、两侧开放邻域和同材料时才建立体通道，Boost 对这些已证明的边求 cell 内分量。精确多边形行列式覆盖检查是内部解析不变量，不发布矩或冒充积分器。

共享网格支撑核对后才发布。`FaceRecord` 的两个有序 side 是权威；`IncidenceRecord` 和 fragment 访问索引从它派生。独立开口保留各自身份；条件、角色、方向一致且在完整 arrangement 中有规则连续性的尖角边段，可组成一张多支撑逻辑面，各支撑仍保留独立有效法向。合并键包括有序两侧和 sigma；分支接触、第三材料交会保留为顶点特征。材料界面落在网格面上只登记一次。普通面以网格坐标正向定向；材料界面用两侧严格内部见证调用 G.B 新证据入口，不另抄 selector 或分区树解释。RZ 的 r=0 保存为轴特征，不生成有限面积普通/外侧面。

身份记录只保存 ID、材料、区域来源及关联/支撑索引。精确凸多边形、内部点、线段、有效分支方向与特征位置单独存储，通过 `topology_support.hpp` 明确适配查询，生存期覆盖快照。精确支撑查询只承诺顺序使用；图身份与关联为只读。并行构建在派发前为各 worker 顺序创建 `independent_context()`，各线程再从只读输入字串独立构造网格数与 Box，线程之间不共享惰性 Exact 操作数。身份与语义序列化不含线程完成次序。调用方通过 `BuildRequest::threads` 管理已获 CPU 额度；库不启动 MPI/GPU 工作。

`material_components(view, material, std::nullopt)` 在已有视图全域查询。传入 cell 向量时，道路只允许经过指定集合；显式空 `std::vector<std::size_t>{}` 返回零分量。请求已有视图之外的 cell 返回 `NEED_SOURCE_DATA`。

`subdivide(formal, cell, SubdivisionRequest)` 与 `subdivide(local, block, SubdivisionRequest)` 返回独立的积分用途 `LocalDecomposition`。比例为正整数且至少一个方向变细，保留递归路径和正式根身份。服务用新 arrangement 限制完整母凸片，核验凸包含，独立证明子通道后才核查唯一母体/根体；沿人工通道重聚合必须恢复母分区。子域外缘限制已有母面，外侧指向已有实体或真实物理域外；人工接缝没有虚构正式 FaceId。每个物理面支撑保存母/根面及支撑索引、方向转换；祖先人工接缝也保留来源。局部子盒边缘不会成为新的物理域外。成功与失败均不修改正式快照。

启用 `ALGOPLASMA_EB_EXTENDED_TESTS=ON` 后，`topology_threads` 在 1、2、4 线程下对照正向与反向任务顺序。

```bash
ctest --test-dir .build-m02 -j4 --no-tests=error --output-on-failure -R '^topology_threads$'
```

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

<!-- 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

# M02 多材料嵌入边界几何

[English](README.md)

M02 为 AlgoPlasma 构建嵌入边界（EB）几何。拓扑构建成功后，快照描述原物理格、格内连通材料片（fragment），以及相应的面、边界特征和关联。快照保留点、面和法向查询所需的几何证据。

## 选择接口

在宿主 CMake 项目中接入 M02 时，将 `my_solver` 替换为实际目标。原有的 `AlgoPlasma::Geometry` 仍指向同一库。头文件路径及 `algoplasma::geometry` 命名空间保持不变。

```cmake
add_subdirectory(M_Boundary/M02_multimaterial_eb_geometry)
target_link_libraries(my_solver PRIVATE AlgoPlasma::M02_EB_Geometry)
```

| 输入 | 坐标与适用范围 | C++ 入口 |
| --- | --- | --- |
| Schema v2 隐函数表达式和材料规则 | 支持 `(x,y,z)` 或 `(r,phi,z)` 下的连续查询，在受支持的笛卡尔或显式柱坐标网格上生成材料图。 | `algoplasma::geometry::implicit::check` 校验 `Input`。`prepare` 和 `make_workspace()` 用于连续查询。`build_material_topology` 接受网格和 `MaterialTopologyOptions`，已有笛卡尔 `MaterialTopologyRequest` 调用也可使用。指定单个来源时，见 `build_implicit_topology` 和 `ImplicitTopologyRequest`。 |
| Schema v1 仿射来源和作用域分区 | 支持完整二维笛卡尔 `(x,y)` 或整周 RZ `(r,z)` 网格的 ML0/MG0 仿射拓扑。 | `algoplasma::geometry::load_geometry_file` 返回 `Result<PreparedGeometry>`。成功后取出几何对象，用 `build_topology` 构建拓扑图，用 `subdivide` 获得局部积分几何。 |

对于支持的单层、非周期 Cartesian3 几何，新增调用优先使用**紧凑图**。[单格示例](../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp) 读取材料、遍历面，无需展开完整边点数组。需要完整边点记录或几何仅由完整入口支持时，使用完整快照。柱坐标和多层网格沿用下文的专用入口。

`CartesianGrid3` 的数组位置 0、1、2 分别对应 x、y、z。`edges[a]` 保存严格递增、以米计的十进制坐标字符串，`CellKey::index[a]` 是以 `first_cell[a]` 为起点的整数格索引。v1 的 `Grid2` 用字段 `x` 和 `y` 按表中的顺序保存两个轴，因此在 RZ 中分别保存 r 和 z。网格边界坐标仍以米计。v1 几何声明本身接受 `m`、`cm` 或 `mm`，RZ 角度声明接受 `rad` 或 `deg`。拓扑图为下游算法提供几何与邻接关系。本组件的范围止于几何，矩、WLS、场求解和多层运行时由下游处理。

例如，在 Cartesian 单位立方体内输入 `p=z-.5` 和 `q=x-.5+(y-.5)*(y-.5)/4`，将 `--`、`-+`、`+-`、`++` 四组符号分别赋给 A、B、C、D。四张材料面在 z=0.5 m 的真抛物线上相交。A 与 D、B 与 C 都只沿交线接触。

给 `q` 加上 `+(z-.5)/8` 或 `-(z-.5)/8`，曲面会倾斜，与 `p` 的交线仍是同一条抛物线。三个方向均可接受非均匀格边。例如，取 x 格边 0、.25、.75、1 m，q 完全位于中间区间。在被 q 切开的 z=.375 m 格面上，A 和 B 各有一个通往相邻格的开口，其分界线取自 q 在该高度的实际位置。

让 q 穿过内部 x 格面时，取 x 格边 `{"0", ".46875", "1"}`、z 格边 `{"0", "1"}`。将 y 格边连同 0 和 1 m 两个端点写入 `request.grid.edges[1]`，一次调用 `build_material_topology(definition, request)`。表中 `request.budget` 的取值均已用本例的两种倾斜方向核对。

| 内部 y 格边（m） | 材料体 / EB 面 | x / y 普通开口 | `maximum_nodes / maximum_records / maximum_comparisons` |
| --- | ---: | ---: | ---: |
| 无 | 9 / 10 | 5 / 0 | 16384 / 1048576 / 4096 |
| 0.5 | 16 / 16 | 8 / 7 | 32768 / 1048576 / 4096 |
| 0.25、0.5、0.75 | 30 / 28 | 14 / 21 | 65536 / 2097152 / 8192 |

每个开口都可查到实际相接的两个材料体。两格例取正倾斜时，左格的两个 B 体各有一张开口，都通向右格的同一个 B 体。从早期整域分区版本升级四格算例时，使用新快照中的实体 ID 重建缓存。

取 y 格边 `{"0", ".5", "1"}` 时，z 格面的位置决定了哪些材料通过该格面相连。

| 内部 z 格面（m） | 材料体 / EB | x / y / z 同材开口 |
| --- | ---: | ---: |
| 0.5 | 16 / 16 | 8 / 7 / 0 |
| 0.375 | 24 / 20 | 12 / 10 / 8 |
| 0.375、0.5、0.625 | 32 / 24 | 16 / 13 / 16 |

在 z=0.5 m，每张 p 面保留实际格面键、两侧材料体及原式 p 的参考方向。在 z=0.375 m，q 在格面上切出一条抛物线，曲线两侧各自通过开口与邻格中的同种材料相连。后两行示例的节点、记录和比较额度分别取 65536、2097152 和 8192。

同一曲面可以穿过多张 x 格面。取 x 格边 0、.4375、.5、1 m，y 格边 0、.5、1 m，z 方向一格，可得到 20 个材料体和 16 张 EB。两张内部 x 格面各有 6 个同材开口。建图的节点、记录、比较额度分别可取 32768、1048576、4096。这种构造支持至多七张与 q 接触或相交的不同内部 x 格面。严格位于 q 范围之外的格面各自保留格面身份。七张格面算例中，部分开口的点查询会用尽默认记录额度，单独将查询的记录额度设为 16384 即可查到。

### 只读材料连通图

如果只需要材料、相邻体、开口和 EB，可使用 [material_connectivity.hpp](include/algoplasma/geometry/material_connectivity.hpp)。沿用已经检查的定义和 `MaterialTopologyRequest`。以下代码在 `algoplasma::geometry::implicit` 命名空间内使用。

```cpp
request.worker_count = 4;  // CPU thread limit, including the caller. The default is 1.
auto result = build_material_topology(definition, request, ConnectivityOnly{});
if (result) {
    const auto& graph = *result.value;
    auto cell = graph.fragments_at(request.grid.first_cell);
    for (std::size_t j = 0; j < cell.size(); ++j) {
        graph.for_each_incident(cell[j].address, [](const auto& face, unsigned side) {
            const auto& neighbor = face.sides[1 - side];
            const int sigma = side == 0 ? 1 : -1;
            // Use face.role, neighbor and sigma here.
        });
    }
}
```

`for_each_face` 对每个实际面调用一次，包括物理外边界。同一对体可以有多个开口。普通面方向为网格坐标正向，EB 按原隐函数从负到正，即使它恰好位于格面上。外部一侧没有 fragment。地址仅在原图内有效。面引用仅在回调期间有效，使用借用的标签和格内视图时需持有原图。

适用于无周期的单层 Cartesian3 全域，各方向格边可不等距。支持的输入包括以下几类。

- 能证明整个闭块严格同材的分区。
- 已证明可分离的截面，包括带域内轴向切面的霍尔通道，以及独立平面与曲面构成的四材料分区。
- 单个正则零面 `C + p(x) + q(y) + s(z) = 0`，两侧材料不同。三个单变量多项式各为一次或二次。例如 `z-5/32-x/2-y/8` 和 `(x-.5)^2+(y-.5)^2+(z-.5)^2-.0625`。

第三类会检查格内极值，即使八角同号也能识别内含球面。含 `x*y` 等交叉项或零面存在驻点的情况超出此证书的范围。原表达式须有定义。

用 `request.worker_count` 设置建图可用的 CPU 线程上限，包含调用线程。对可分离截面，各线程可以独立检查矩形，剩余的精确求交和按网格顺序拼接由调用线程完成。截面较小或预算紧张时，建图可以全程串行。同一次建图中，同一截面的矩形可以复用多项式展开。各矩形仍独立检查格边和原始除数，并按原完整证明计入预算。

可以用 `graph.locate(cell, point)` 查询精确物理点所在的各体闭包、命中的有限面及可用的参考方向。仅点接触不能算作开口。紧凑入口无法证明几何或额度不足时，查看 `result.diagnostics`。局部地址只属于当前图。

在仓库根目录编译霍尔示例后，可用下列命令只遍历并汇总，不输出逐面数据。该示例的此选项为每轴最多 256 格设置预算。

```bash
cmake --build .build-m02 --parallel 2 --target hall_channel_case
.build-m02/hall_channel_case 8 8 8 --connectivity
```

### 柱坐标背景网格

把模拟已有的径向和轴向格边及角向布局交给 M02。下面的 `r_edges`、`z_edges` 是已有的 SI 十进制格边数组，整个圆周等分为 `nphi` 个扇区。`definition` 是已检查的隐函数定义，`options` 提供构图版本和分析预算。

```cpp
CylindricalGridView grid{"pic-grid", "mesh-1", {}, r_edges, z_edges,
                         FullTurnUniformSectors{nphi}};
auto built = build_material_topology(definition, grid, options);
```

主程序已持有连续的 `float` 或 `double` 格边时，引入 `<algoplasma/geometry/cylindrical_grid.hpp>`，在同一调用中使用 `CylindricalBinaryGridView`。每个轴可以传向量或指针及长度，L 使用实际的二进制格边值。

对半径和高度各 1 m、径向和轴向各一格、周向四等分的实心圆柱，`x-0.25` 和 `r*cos(phi)-0.25` 描述相同的竖直平面。两种写法都得到 6 个材料片、25 张面和 32 条有向体面关联。

整周等分网格也支持单个同轴壁面（如 `r-0.5` 或 `x*x+y*y-0.25`）及轴向截面（`z-0.5`），切割半径或高度需可证明为精确有理数。宿主可以提供多段径向和轴向格边。壁面穿过格内时分出材料体，恰好落在已有格面上时复用该格面。在上述四格网格上运行这三个同轴或轴向例子时，设置 `options.budget.maximum_records = 32768`。遍历前检查返回结果是否含有快照。

曲面位于单个轴向格区间内时，高度可以是可认证的物理 x、y 二次多项式。例如，`z-.25-.25*(x*x+y*y)` 给出抛物面，`z-.5-.25*r*cos(phi)` 给出随周向变化的斜面。对径向格边 `{"0",".5","1"}`、周向四等分、轴向格边 `{"0","1"}` 的单位圆柱，设置 `options.budget.maximum_records = 65536`，两个算例各得到 16 个材料体和 8 张 EB。

轴对称抛物面还可以切过内部轴向格面和物理端面。用一个径向格覆盖半径 0–1 m 时，`z-.25-.5*r*r` 在 z=0.375 m 格面上的交圆半径为 0.5 m。每个扇区在这个格面上有两个普通开口，它们和相邻 EB 共用一条真圆弧。若格面改在 z=0.5 m，交圆满足 r²=0.5 m²，可以用精确物理点 (0.5,0.5,0.5) m 查询。若被切开的是物理端面，每张端面片都只有一个材料侧，外向遵循计算域的外法向。

周向斜面也能跨过居中的轴向格面。例如，将 `z-.5-.25*(x+y)` 放在 z=0.5 m 分层的两个轴向格内，真实交线为 `x+y=0`。周向四等分时，直径在扇区内部划开材料。八等分时，它与两条径向格边重合。相邻面可以查询同一条物理交线。

整周四个等角扇区中，斜面可以切开多个高度的水平格面。宿主可传入多个径向格，也可指定正的内半径。多高度构造要求斜面严格位于物理底顶之间，每个内部高度都在外圆盘上截出正长度的偏心弦。每条弦归属实际高度。其他高度是否形成顶点，取决于那里是否也有真实交会。在只有一个径向格和一个内部高度的实心圆盘上，弦端恰落在网格角点时返回定位诊断。

例如，单位圆柱取 `r_edges={0,0.625,1}`、`z_edges={0,0.71875,1}`、`p=z-.5-(x+y)/4`，令 p<0 为 plasma、p>0 为 wall。第一象限的外环格面上有两个独立的 wall 开口，它们从下层两个不同材料体通向上层的同一个材料体。整图有 29 个体、13 张 EB 和 13 个水平开口。本例两种坐标写法的建图额度可取 8192 个节点、131072 条记录、8192 次比较。

沿用这个径向网格，取 `p=z-.5-x/4`、轴向格边 `{0,.5625,.6875,1}`。外环同一张 EB 面片分别连到 x=1/4 m 和 x=3/4 m 的两条截线。全图有 38 个材料体、14 张 EB 和 22 个轴向开口。本例建图额度可取 16384 个节点、131072 条记录、8192 次比较。

周向四等分时，抛物柱面 `z-.25-.5*x*x` 在每个相交的水平格面上截出两条直线。取半径 1 m、径向一格、轴向格边 `{0,.375,.53125,1}`，交线分别位于 x=±0.5 m 和 ±0.75 m。全图有 24 个材料体、12 张有曲率的 EB 和 16 个轴向开口。此例的节点、记录、比较额度可取 16384、131072、8192。也可用 `r*cos(phi)` 代替 x。该构造支持以 x=0 或 y=0 为对称面的单变量二次高度和正负曲率。曲面可以穿过物理底面、顶面或两端。选择 z=0.5 m 的内部格面，会在 x=±√(1/2) m 截出两条弦。用 `locate_vertex` 可取无理端点的物理坐标包围。若把物理域截在 z∈[3/8,17/32] m，实心单位圆盘中 plasma 分为两支。加入半径 7/8 m 的内孔，wall 也分成两支。端面上每块材料片有一个域内侧及其物理外向。

### 静态 Cartesian 多层网格

引入 `<algoplasma/geometry/hierarchy_topology.hpp>`。宿主提供粗细网格、细格索引窗口、各轴整数加密比、被覆盖父格索引及其余直接粗块。索引使用全局编号，范围含下端、不含上端。每个已声明覆盖的父格都需要完整的有效子格。

```cpp
StaticMLLayoutView layout{coarse, fine, valid, ratios, covered, direct_blocks};
// For separated patches or holes, set layout.fine_inventory to the host's cell list.
auto ml = build_ml_material_topology(definition, layout, options);
if (ml) {
    const auto& active_faces = ml.value->interface_pieces();
    // mg1 is the solver's target Cartesian grid at the next MG index.
    auto mg = coarsen_material_topology(ml.value->coarse(), mg1, mg_options);
}
```

每张粗细共同片关联两侧活动材料体。用 `formal_face(piece, 0)` 取得它所属的粗面，用 `formal_face(piece, 1)` 取得细面。同一张网格面可以部分为 EB、部分为普通开口。每侧的 `sigma` 表示相对该片物理参考法向的外向号。`original_face` 与 `donor_grid_sigma` 分别给出供给它的原格面和相对网格正轴的外向号。

默认 `valid` 内所有细格都有效。也可以将宿主持有的 `std::vector<FineCellPresence>` 交给 `fine_inventory`，此时只有清单中标为 `effective=true` 的格有效，可描述分离细块和带孔的有效区。未列出的格和 ghost 均不计入覆盖。`maximum_cells` 仍约束完整宿主网格的格数。粗细开口位于网格面上，其材料轮廓可以是直线或曲线。每个连通片保留各自的有限几何支撑。求解端可给出下一张目标网格和整数比，对完整层继续做 MG。

Cartesian 调用按 ML 层号从粗到细传入宿主网格，每对相邻层给一份有效细格清单，每层沿用自己的格索引。两个宿主时，细区可以是内部块、相邻块、分离块，也可以覆盖整个粗域。每个被覆盖的父格须有全部子格。例如，在 3 × 3 × 1 的单材料粗网格中心按 (2, 2, 1) 加密，会得到 8 张粗细开口。若剩余活动格连通且组成非矩形区域，可直接处理分片仿射分区及当前能认证的单源曲面。例如把抛物面切过的中央格交给细层后，粗层的活动区域会留下一个孔。M02 只生成仍有活动格与之相邻的格面和格边。用 `active_sources(ml)` 可取得一层上所有直接建图的原窗。

三个及以上 Cartesian 宿主时，每个细层可占一个嵌套矩形块。细块可以完全位于父块内部，也可以同时贴着父块的几张面。多个细块在同一格面结束时，粗格可以与几层以外的细格直接相邻。`interface_sources(i)` 给出两个活动格的原面，`intermediate_sources(i)` 按从粗到细的顺序给出沿途各层的面及该开口在面上的范围。例如 ML0 与 ML3 直接相接时，会依次得到 ML1 和 ML2 的面。

矩形块也可在两个切向方向上铺满父层，形成细带。后续带可完整覆盖父层有效区，或在另一张完整父格面上结束。

```cpp
std::vector<CartesianGrid3> grids{ml0, ml1, ml2, ml3};
std::vector<CartesianMLCoverageView> coverage{
    {ratio01, cells1}, {ratio12, cells2}, {ratio23, cells3}};
auto result = build_ml_material_topology(definition, grids, coverage, options);
if (result) {
    const auto& h = *result.value;
    const ExactPhysicalPoint point{Coordinates::XYZ, {"1/2", "1/2", "7/16"}};
    for (std::size_t i = 0; i < h.interface_pieces().size(); ++i) {
        const auto& patch = h.interface_pieces()[i]; // One flux between patch.sides[0] and [1].
        auto location = patch.geometry.query(point, options.budget);
        auto steps = h.intermediate_sources(i);      // Covered levels between the active endpoints.
        if (steps && !steps.value->empty()) {
            const auto& side = steps.value->front().sides[1];
            auto original = side.snapshot.incidence(side.occurrence);
        }
    }
}
```

`patch.geometry.query(point, budget)` 判断点在这张有限开口的内部、边界还是外部。如果需要直边顶点或已有的多边形面积，可在 `geometry` 上调用 `exact_polygon()` 或 `exact_polygon_area()` 并检查返回的指针。曲边开口保留原曲线。例如，曲面 `z - 1/4 - y*y/2 = 0` 在 x 格面上的截线是曲线，在 y = 1/4 m 的格面上则沿 z = 9/32 m 直线分开两种材料。用 `interface_sources(i)` 找实际两端，在各自的 `side.snapshot` 中用 `incidence(side.occurrence)` 查原有向记录。中间层的 `step.geometry` 是本宿主的整张共同面，`step.scope` 持有最终活动子片的范围。即使释放输入网格和层级图，已持有的支撑仍可查询。

例如 ML1、ML2、ML3 都朝正 x 端细化，起点依次为 0.5、0.75、0.75 m。在 x = 0.5 m 处，实际相接的是 ML0 和 ML1，中间列表为空。在 x = 0.75 m 处，相接的是 ML1 和 ML3，列表中只有 ML2。两处查到的是中间带内同一批 ML1 原体。下游计算通量时，每张活动子面只遍历一次。

一个已检查的隐函数可以沿曲线切开 Cartesian 粗细层的共同格面。相邻两层、以及多个嵌套细区在同一格面结束时，都使用同一入口。逐层要求每个格面矩形有按原式生成的完整连通分区，正、负两侧对应不同材料，直接子格矩形恰好铺满母矩形。例如在 x = 0.5 m 的单位格面上，`z-.25-.5*y*y` 沿原抛物线切开两种材料，在 y = 0.25 m 处，边界高度为 9/32 m。在相同格面上，`z-.25-sin(y)/4` 的正弦分界也可用这个入口。例如四层在同一格面结束，沿 y 依次分成 1、2、4、8 格，这条抛物线给出 16 张活动开口。每张均可查到两个中间层的来源。同一符号可以在一张格面上分成多个独立开口。例如 `z-(1.25-4*(y-.5)*(y-.5))` 在该单位面上有左右两个正号开口。即使两张开口通向同一个材料体，仍可沿每张开口查到它自己的母面。

### 静态柱坐标多层网格

引入 `<algoplasma/geometry/cylindrical_ml.hpp>`，传入已检查的隐函数、宿主的两层整周网格、按 `(r, phi, z)` 排列的整数加密比及有效细格清单。两层细区可以沿轴向贴住顶端或底端，也可以贯穿整个高度、沿径向贴住内径或外径；角向均为整周。支持全覆盖和空细区。在霍尔通道出口，一个径向细格可以跨过壁面半径，其轴向细面分别给壁端盖和等离子体开口提供有限子片。每片都保留两侧活动材料体。每个覆盖父格从完整子格继承。

例如，将霍尔出口放在 z=25 mm 格面，两层分界在 r=35 mm 内壁或 r=50 mm 外壁。取两个粗径向格、四个扇区、两个轴向格在各方向二分时，出口以下有 16 张跨层 EB，以上有 16 张普通开口。若分界移到 r=42.5 mm 的通道内部，则有 32 张普通开口。此例可取 `maximum_nodes=65536`、`maximum_records=1048576`、`maximum_comparisons=65536`，其他分析额度采用默认值。

```cpp
auto ml = build_ml_material_topology(definition, coarse_grid, fine_grid,
                                     CylindricalMLCoverageView{ratios, fine_inventory}, options);
if (ml) {
    std::cout << ml.value->coarse().cells().size() << " coarse cells, "
              << ml.value->fine().cells().size() << " effective fine cells\n";
}
```

在布局构建结果中，`fine().faces()` 包含细层的连续开口。两层相接时，`connection()->interface_pieces()` 给出两侧原面实际交叠的有限子片及各自来源。一个连续开口可以包含多个子片。

如果两张整周图已经生成，可将同样的覆盖信息交给 `connect_cylindrical_ml_faces`。两个快照须来自同一份已检查的隐函数定义及相同版本，分别位于相邻的 ML 层。返回的共同片连接直接粗体和有效细体，支持跨周向周期缝。

```cpp
CylindricalMLCoverageView coverage{ratios, fine_inventory};
auto joined = connect_cylindrical_ml_faces(coarse, fine, coverage, options.budget);
if (joined) {
    for (const auto& piece : joined.value->interface_pieces()) {
        std::cout << piece.sides[0].fragment.ordinal() << " -> "
                  << piece.sides[1].fragment.ordinal() << '\n';
    }
}
```

在对齐的霍尔出口，缓存图入口能分别给出等离子体开口、壁端盖和两侧外法向。该入口要求每张共同片恰好由一张完整的原细片供给；遇到 `CYLINDRICAL_ML_FINE_CLIP_REQUIRED` 时，前述布局入口可以处理已支持的裁剪。二进制宿主格边与十进制原式阈值均按其真实位置计算。[柱坐标跨层接口](include/algoplasma/geometry/cylindrical_ml.hpp)

对于 `z-.25-.5*r*r` 这样的轴对称曲面，拼接入口可以直接使用两个快照中的有限开口。轴向格面上的交圆可以穿过格子内部，径向格面则按曲面的真实高度分开。两个材料开口各自保留原来的粗、细材料体。快照生成后，拼接时可将原函数求值预算设为零。

若倾斜材料壁在中间水平格面上的交线是一条直径，也可用缓存入口接合两个原图。令半径和高度各为 1 m，两层轴向格边均取 `{0,.5,1}` m，粗层四个扇区，细层八个。把一个粗径向格二分，取下半域为有效细区。对斜平面 `z-.5-(x+y)/8` 有 16 张开口，转为 `z-.5-(x+2*y)/8` 后有 20 张，两侧均可查回原图。同一组网格也可直接调用 `build_ml_material_topology(definition, grids, coverage, options)`。取下半域细化时，20 张开口的算例中粗层有 3 张原生壁面，细层有 10 张。单独粗化细区后，壁下方有 16 个原体，上方有 10 个。

粗细两层各取四个扇区时，缓存入口也可接合斜面的偏心截线和居中抛物柱面的双截线。以 `z=.5+(x+y)/4` 在 z=23/32 m 的截面为例，将粗层径向格边 `{0,.625,1}` m 中的每个区间二分，23 张细开口分别对应 13 张粗开口。外环同材的两张开口在一侧属于同一材料体，它们各有自己的面 ID。同一组网格也可直接传入 `build_ml_material_topology` 的网格列表或双宿主重载。对 `z=.25+x*x/2`，若只细化 z>17/32 m，上半细区单独粗化后，壁下材料仍有两支。将下半域纳入整域粗化后，两支经底部相连。

两个整周网格在轴向一端加密时，可直接传入宿主网格和覆盖清单，用同一轴对称高度函数建图。例如取四个粗扇区，径向格边 `{0,.5,1}` m、轴向格边 `{0,.375,1}` m，将底带在三方向各二分。`z-.25-.5*r*r` 生成 32 张粗细开口和 20 张活动曲面壁。将中间径向格边移到 .375 m 后，分别得到 40 张开口和 28 张壁。细区也可从内径或外径起贯穿全高。在半径 .5 m 的层界上，曲面的交高为 .375 m。沿用上述粗格边细化内区时有 32 张粗细开口；将中间轴向格边移到 .5 m 后有 40 张。

同一网格列表也可在半径和高度上同时加密一块矩形。例如径向粗格边取 `{0,.25,.75,1}` m，轴向取 `{0,.25,.5,1}` m，四个扇区。选取中间的径向和轴向区间，在三个方向各二分。对抛物面 `z-.25-.5*r*r`，径向和轴向各有 40 张粗细开口。单独粗化这个细块，曲面下方、上方各继承 24 个原体，块边开口仍可查到实际相邻的粗层体。

两层或三层整周网格可沿同一径向或轴向细化。径向选中的每个环带贯穿全高和整周，轴向选中的每段包含全部半径和角扇区。每层都可在父层有效域内选择多个互不相接的带。例如霍尔网格在 ML1 细化 0–17.5、25–50、60–70 mm，再在 ML2 细化 25–35、60–70 mm。每个被覆盖的父格都包含全部直接子格。若 ML2 覆盖 ML1 的所有有效格，ML1 仍有正式体和面，活动原窗列表为空。宿主按层号递增传入只读网格，每对相邻层提供一份覆盖清单。可传入没有有效格的最细层。

三层也支持逐层换一次加密方向。ML1 可在 r 或 z 上选一块贴端带，ML2 再沿另一方向选取该带的一端，每个活动层各有一个整周矩形原窗。例如在霍尔网格上先加密 r ≥ 35 mm，再在该带中加密 z ≤ 25 mm。单材网格同样可用。切换线穿过一张普通粗开口时，两侧都可查回该粗开口及各自覆盖的立即细面。

```cpp
std::vector<CylindricalBinaryGridView> grids{ml0, ml1, ml2};
std::vector<CylindricalMLCoverageView> coverage{cover01, cover12};
auto result = build_ml_material_topology(definition, grids, coverage, options);
if (result) {
    for (const auto& piece : result.value->interface_pieces()) {
        std::cout << piece.sides[0].active.layer.ml << " -> "
                  << piece.sides[1].active.layer.ml << '\n';
    }
}
```

两层调用传入 `grids{ml0, ml1}` 及 `coverage{cover01}`。用 `level(ml)` 按宿主层号查正式拓扑。若两层细区在同一半径或同一高度结束，该处子面的两个活动体可直接属于 ML0 和 ML2，其中间记录可追溯到用于确认接合的 ML1 原面。宿主释放格边和覆盖清单后仍可查询结果。十进制格边使用同一调用，网格向量的元素类型改为 `CylindricalGridView`。

两个整周宿主可在 r、z 同时局部加密，细块可以贴轴或接触物理端面。例如，在 `3 × 4 × 3` 单材网格的径向和轴向中央区间作 (2,2,2) 加密，会得到 64 张粗细开口。同一入口支持已能认证的径向和轴向材料壁。若圆柱壁位于该细块的内径端，64 张粗细片中有 16 张壁和 48 张普通开口，直接粗格中还有 8 张壁。`interface_pieces()` 可遍历粗细片，活动材料界面索引可查到全部 24 张壁。

三个整周宿主可以各自在父层的半径和高度范围内嵌套一个矩形细块。网格列表入口支持单材及可认证的径向、轴向材料面，包括穿过格子内部的圆柱壁。最细块位于角部时，可在两张面上与最粗层直接相接。用 `intermediate_sources(i)` 可以取得每张跨级开口经过的中间原面。最细块完全覆盖中间块时仍可查询。

轴对称高度曲面也可以穿过这种三层矩形细区。例如对 `z-.25-.5*r*r`，ML1 在半径和高度上细化 [0,.5] × [0,.375] m，ML2 细化 [.25,.5] × [.1875,.375] m。四个粗扇区、逐层二分时，ML0–ML1、ML0–ML2、ML1–ML2 分别有 16、64、64 张开口。每张 ML0–ML2 开口可查询一份 ML1 的有向来源。查询正式体时应使用对应覆盖布局给出的 ID。

用 `active_sources(ml)` 取得某宿主层实际活动的只读原图。单轴带沿带轴排列，围绕单材矩形块的原窗按半径、高度排列。正交多材料块可以用一张只含直接活动粗格的原图发布，每张同层材料面和两侧均可按 ID 查回。已知层若没有活动格，返回空列表。粒子或边界操作可为固定几何建立一次材料界面索引，反复按材料对查询，也可加上输入中声明的标签，如 `"outlet"`。材料对的顺序可以互换。

```cpp
// Include <algoplasma/geometry/active_material_interface_index.hpp>.
using algoplasma::geometry::MaterialId;
auto originals = hierarchy.active_sources(ml);
if (originals) std::cout << originals.value->size() << " active original windows\n";
auto walls = build_active_material_interface_index(hierarchy, options.budget);
if (walls) {
    const auto& index = *walls.value;
    for (auto row : index.select(MaterialId{"plasma"}, MaterialId{"wall"}, "outlet")) {
        const auto& face = index.faces()[row];
        std::cout << face.sides[0].active.layer.ml << " -> "
                  << face.sides[1].active.layer.ml << '\n';
    }
}
```

最细带也可以在中、粗两层活动区相接的位置结束，此处的活动子片直接连接 ML0 和 ML2。若要从一张**正式粗面**追到下一层，用 `immediate_face_sources(face_row)`。一个连通的粗开口可对应多项，每项给出 `source()->faces()` 中的实际行、有限交叠范围，以及将细面参考法向换算到粗面参考法向的符号。直接原面返回空集合。已有有限支撑由 `GeometricFaceRef` 表示，Cartesian 格面交叠也可由有序的精确物理顶点表示。保存行号时一并持有它所属的细层，返回的有限几何也可单独留存。改变宿主覆盖后，须从新层级重新取得行号及几何句柄。

```cpp
auto parts = coarse.immediate_face_sources(face_row);
if (parts) {
    for (const auto& part : *parts.value) {
        std::cout << "ML " << coarse.source()->layer().ml << ", face " << part.face_row
                  << ", sign " << part.source_to_face_sign << '\n';
    }
}
```

在一块**实际跨层片**上，`hierarchy.interface_pieces()[i].sides` 给出参与计算的两个活动体。用 `hierarchy.intermediate_sources(i)` 查询这块有限支撑经过的被覆盖层。相邻层返回空集合。在 ML0 直接连到 ML2 时，返回 ML1 的继承体及对应的两个有向面发生。Cartesian 层级使用同一调用查询各中间层。

传入更多整周柱坐标层时，选定径向或轴向。每个细区占用父层有效区的一段，从一端开始，覆盖整个切向截面。各层可在同一位置结束，也可在不同位置结束。例如三个连续环带依次使用 ML0、ML1、ML4。第一处接面查询中间来源为空，第二处依次得到 ML2、ML3。每张实际子面连接两个活动体，通量只算一次。

定义和宿主网格一起传入时，轴对称材料界面也可写为 `r*r-.390625` 或 `x*x+y*y-.390625`。两者都在半径 5/8 m 处划分材料，原梯度查询返回该式在壁面处的径向导数 5/4。窗内的正切割半径需有精确的有理数表示。

### 为 Poisson 粗化柱坐标几何

若已发布的快照有四个扇区，求解端可以保留径向、轴向格边，并指定 MG1 采用两个扇区。这里将原隐函数的求值预算设为零。

```cpp
MGCoarseningOptions step{{1, 2, 1}, "mg-1", options.budget, {}};
step.budget.maximum_evaluations = 0;
CylindricalGridView target{"poisson", "mesh-mg1", {0, 1}, r_edges, z_edges,
                           FullTurnUniformSectors{2}};
auto base = make_mg_base(snapshot, step.budget);
if (base) {
    auto mg1 = coarsen_material_topology(*base.value, target, step);
}
```

下一步传入上一步产生的层。整周只剩一个扇区时，每张周期面在同一材料体上仍有正、负两个外向关联。径向和轴向也支持非均匀格边上的精确整数嵌套，宿主可直接传原浮点数组。[层级接口](include/algoplasma/geometry/hierarchy_topology.hpp)

## 选择调用示例

在仓库根目录配置构建后，运行[单格 C++ 示例](../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp)。两种调用共用同一套材料规则。

```bash
cmake --build .build-m02 --target material_topology_getting_started --parallel 2
.build-m02/material_topology_getting_started
.build-m02/material_topology_getting_started double-cap
```

默认用紧凑图处理八分之一球。等离子体和壁面分别关联 4 张与 7 张面。两体共用的 EB 只计为一张面，因此共有 10 张面、11 条关联。`double-cap` 用完整快照处理同时穿过两个 z 端面的指数曲面，共 11 张面、12 条关联。

### 霍尔三级网格与四材料图例

[霍尔算例](../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp)将原隐函数和三层整周网格交给 M02。在 25 mm 出口处，ML0 与 ML2 通过 32 张壁端盖和 16 张等离子体开口相接。随后 MG 将整域粗化为一个网格，保留等离子体、内壁和外壁三个 fragment。[四材料算例](../../examples/M02_multimaterial_eb_geometry/topology_gallery/four_materials.cpp)用平面和曲面切开两个相邻的笛卡尔格。共享格面有五个独立开口，其中两个分别从左格不同的 B 材料片通到右格的同一个 B 材料片。

在仓库根目录，使用已配置的 M02 构建目录及装有 NumPy 和 Matplotlib 的 Python 环境运行。绘图脚本将六张图和三份 C++ 输出写入指定目录。笛卡尔霍尔图保留原方形截面，三级网格图展示半径 70 mm 的圆柱域。四材料截面的曲线由 M02 沿 65 条采样线求根后绘制。

```bash
cmake -S M_Boundary/M02_multimaterial_eb_geometry -B .build-m02
cmake --build .build-m02 --parallel 2 --target hall_channel_case hall_levels_example four_materials_example
python examples/M02_multimaterial_eb_geometry/topology_gallery/plot.py .build-m02 ../algoplasma-figures
```

### 霍尔推力器通道

[C++ 算例](../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_channel_case.cpp)在笛卡尔网格上构造材料拓扑。x、y 从 −70 到 70 mm，z 从 0 到 70 mm。令 `r = sqrt(x*x + y*y)`，隐函数为

```text
f = (max(abs(z/c), abs(r/b)) - 1)
  * (-max(abs(z/c), abs((r-R)/(R-a))) + 1)
```

[共用隐函数](../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_geometry.hpp)以米为单位输入。换算成毫米，`a = 50`、`b = 35`、`c = 25`、`R = 75`。`R` 是外壁的径向中点，外壁从 `a` 延伸到 `2R − a = 100 mm`，覆盖半径为 `70√2 ≈ 98.995 mm` 的四个网格角点。

负值为等离子体，正值为壁材，零值为 EB。在这个计算域内，出口下方只有 `35 < r < 50 mm` 的环形通道是等离子体。出口上方整个截面都是等离子体。

同一份已检查的 XYZ 原式也可以放到半径和高度均为 70 mm 的柱坐标网格上。下面的四扇区调用生成 12 个材料体和 8 张 EB 面。沿普通开口追踪，得到一个连通的等离子体区和两个彼此分离的壁材区。若径向格边取 `{"0",".035",".050",".070"}`、轴向取 `{"0",".025",".070"}`，两壁与出口恰好贴格，结果为 24 个材料体和 16 张 EB 面。

```cpp
const std::vector<std::string> r_edges{"0", ".070"}, z_edges{"0", ".070"};
CylindricalGridView grid{"channel", "mesh-1", {}, r_edges, z_edges, FullTurnUniformSectors{4}};
options.budget.maximum_nodes = 8192;
options.budget.maximum_records = 131072;
options.budget.maximum_comparisons = 8192;
auto built = build_material_topology(definition, grid, options);
```

安装 M02 构建依赖、NumPy 和 Matplotlib 后，在仓库根目录运行。前三个参数是网格数，还可以追加从 0 起算的单元索引，单独检查切割单元。网格边坐标以米为单位，循环小数舍入至最接近的 10⁻¹⁸ m。

```bash
bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh 4 4 4
bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh 4 4 4 3 3 0
```

第一条命令生成完整的 4³ 图，共 96 个 fragment、188 个普通开口和 32 张 EB 面。图中各节点按物理格索引排布，同格的多个节点略微错开。每条连线对应 C++ 给出的一张双侧面。材料截面横向采样 100 列。第二条命令显示底层角格，其最小半径约 49.50 mm，仍有一小片通道等离子体和一片壁材，两者共用一张 EB 面。8³ 网格的底层角格完全位于外壁内。

2³ 和 8³ 也可生成整图。若用一个物理格包住整个通道，当前会报告带多条边界环的面尚未判定。[运行脚本](../../examples/M02_multimaterial_eb_geometry/hall_channel/run.sh)把 JSON 和 PNG 写到调用目录的 `hall_channel_results/` 下，按网格和选定格分目录。可用 `ALGOPLASMA_EB_OUTPUT_DIR` 更改输出根目录。[Python 绘图脚本](../../examples/M02_multimaterial_eb_geometry/hall_channel/plot.py)

## Schema v2 输入

`read_json_file` 或 `parse_json` 返回 `Result<Input>`。成功后取出输入对象交给 `check` 校验。C++ 调用者也可以直接填充 `Input`。以下声明了双端切割算例的来源和材料，网格和分析额度在拓扑请求中单独传入。

```json
{
  "schema_version": 2,
  "coordinates": {"kind": "xyz", "length_unit": "m", "angle_unit": "rad"},
  "functions": [{"id": "f", "expression": "z+exp(x*x+y*y)-5/4"}],
  "materials": ["plasma", "wall"],
  "rules": [
    {"region": "inside", "material": "plasma", "expression": "f < 0"},
    {"region": "outside", "material": "wall", "expression": "f > 0"}
  ]
}
```

坐标采用 SI，长度以米计，角度以弧度计。新柱坐标声明为 `r_phi_z`，变量为 `r, phi, z`，要求 `r >= 0`。已有 `r_theta_z` 输入沿用原角变量 `theta` 及其中用户定义的 `phi`。柱坐标导数是输入坐标下的偏导数。为有量纲的系统建模时，长度尺度采用 SI，`exp` 等函数的自变量须无量纲。算例公式使用以米计的坐标数值。

表达式支持 `+ - * / ^`、括号、具名参数和函数，以及 `sin cos tan exp log sqrt abs min max pow`。参数值使用十进制字符串。材料规则用 `and`、`or`、`not` 组合严格符号条件。零值与两个严格符号分别处理，规则重叠时没有先匹配优先级。[完整表达式语法与定义域规则](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/implicit-input.md)

## 读取拓扑图

两参数完整图入口 `build_material_topology(definition, request)` 返回 `Result<ImplicitTopologyOutcome>`。应同时检查结果和 `outcome.snapshot`。当证据不足或额度耗尽时，结果保留失败诊断，快照为空。表达式能够求值、格角符号已知，仍不足以证明拓扑。

柱坐标图发布后，多个线程可各用自己的查询预算，在同一张图上读取点归属、原式值及法向。单层柱坐标图由一个 worker 构建。

快照发布后，可用 `cells()`、`fragments()`、`faces()`、`features()` 和 `incidences()` 遍历几何。`reference_normals` 接受面 ID 和 `ExactPhysicalPoint`。`outward_normals` 接受关联 ID，以应用正确一侧的符号 `sigma`。普通网格面的参考法向沿坐标轴正向。规则 EB 点上的原来源法向从 `f < 0` 指向 `f > 0`。需要时，用记录中的 `tau` 将其转换为面的参考方向，再用 `sigma` 将其转换为关联材料片的外向。棱线上可能存在多个相邻方向。[拓扑 API](include/algoplasma/geometry/implicit_topology.hpp) · [有限支撑与法向查询](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/finite-geometry.md)

## 独立构建与测试

使用 C++17 工具链、CMake 3.20 或更高版本、带 Core 的 CGAL 5.6、Boost、GMP/GMPXX、MPFR、nlohmann JSON 3.11 或更高版本，以及参考构建中采用 GAOL 的 IBEX 2.9.1。CMake 校验已审核的 CGAL 5.6 头文件。参考构建使用 GCC 13.3、CMake 3.28.3、Ubuntu 的 CGAL `5.6-1build3` 软件包、Boost 1.83、GMP 6.3、MPFR 4.2.1 和 nlohmann JSON 3.11.3。[依赖与许可证声明](notices/THIRD_PARTY_NOTICES.md)

在仓库根目录执行以下脚本，运行两项双端切割测试和公开示例。脚本用 `python3` 标准库校验霍尔算例输出。如果依赖安装在非默认路径，请将 `GEOMETRY_DEPS` 和 `IBEX_PREFIX` 分别设为原生依赖和 IBEX 的安装前缀。参考 IBEX 构建使用 `-DINTERVAL_LIB=gaol -DLP_LIB=none`。

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh
# 依赖安装在不同前缀时：
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh "-DCMAKE_PREFIX_PATH=$GEOMETRY_DEPS;$IBEX_PREFIX"
```

脚本在仓库根目录的 `.build-m02` 中最多用两个任务编译，串行执行双端面的两项检查，再核对霍尔示例的导出结果。**默认 21 项回归**覆盖两种输入格式、紧凑图、完整快照、面方向、层间传递、柱坐标和失败处理。CTest 按 `PROCESSORS` 给四线程测试预留资源，整组测试最多使用四核。

```bash
cmake --build .build-m02 --config Release --parallel 2
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1 NUMEXPR_NUM_THREADS=1
ctest --test-dir .build-m02 -C Release --parallel 4 --output-on-failure --no-tests=error
```

合并前可再启用 **33 项扩展回归**，检查精确判定、近根、低维接触、额度及线程一致性和较深的 ML/MG 组合。用 `cmake -S M_Boundary/M02_multimaterial_eb_geometry -B .build-m02 -DALGOPLASMA_EB_EXTENDED_TESTS=ON` 配置，然后重复编译和 CTest 命令，共 54 项。设回 `OFF` 即恢复默认集合。

[C++ 接口调用示例](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples.rst) · [独立算例与预期输出](../../tests/014_boundary/M02_multimaterial_eb_geometry/README.zh-CN.md) · [仿射 v1 指南](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/affine-v1-zh.md)

公开接口位于 `include/algoplasma/geometry/`。[源码清单](cmake/GeometrySources.cmake) 按职责列出实现文件。[回归清单](../../tests/014_boundary/M02_multimaterial_eb_geometry/Regression.cmake) 给出 CTest 名称、可执行程序与参数，[测试目标](../../tests/014_boundary/M02_multimaterial_eb_geometry/Targets.cmake) 列出构建依赖。

M02 采用 [GPL-3.0-only](LICENSE) 许可证。依赖归属见[第三方声明](notices/THIRD_PARTY_NOTICES.md)。[逐文件记录](notices/FILE_HISTORY.md)列出严格 JSON 及须保留原始字节的文件的贡献记录。

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-11-29 14:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 16:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 19:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 22:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 23:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 20:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 20:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 21:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 23:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 23:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 00:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 00:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 00:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 01:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 11:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 11:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 12:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 12:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 12:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 13:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 13:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 13:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 14:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 14:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 14:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 16:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 17:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 17:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 18:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 18:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 19:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 20:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 20:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
-->
2026-12-04 21:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 21:48 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 22:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 22:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 22:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 22:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-04 23:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-04 23:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-04 23:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 00:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 15:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 15:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 15:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 15:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 16:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 16:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 17:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 17:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 17:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 17:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 17:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 19:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 20:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-06 15:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-06 16:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

<!-- 2026-12-06 16:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-06 17:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-06 17:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-07 12:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-07 12:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-11 17:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-11 18:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-11 18:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 12:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 12:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 12:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

2026-12-13 13:24 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

<!-- 2026-12-13 13:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 14:04 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 14:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 14:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 14:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 15:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 15:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 15:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 15:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 16:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 16:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-17 11:17 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 14:00 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-17 16:00 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 16:37 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 17:27 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 17:29 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 17:45 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 18:14 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-20 14:38 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-20 17:41 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

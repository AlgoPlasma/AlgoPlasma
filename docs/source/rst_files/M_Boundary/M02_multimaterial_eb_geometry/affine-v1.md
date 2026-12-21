# Affine Geometry · Schema v1

<!-- SPDX-License-Identifier: GPL-3.0-only -->

```{raw} html
<div class="ap-language-switch" role="group" aria-label="Language">
  <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
  <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
</div>
```

````{container} ap-lang ap-lang-zh m02-lesson

此入口面向已有的仿射来源与作用域分区。使用 {download}`格式定义 <../../../../../M_Boundary/M02_multimaterial_eb_geometry/schemas/schema-v1.json>` 和 {download}`单格 JSON <../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/normal.json>`。三维隐函数建图见 [v2](implicit-input.md)。

```{rubric} 适用范围
```

- `Cartesian2` 使用 x、y。`CylindricalRZ` 使用非负 r 和 z。正式拓扑支持完整二维区域或整周 RZ 的 ML0/MG0。`Cartesian3` 可作仿射求值、分类与范围查询。
- v1 声明可用 `m`、`cm` 或 `mm`。RZ 显式给出角域及 `rad` 或 `deg`。查询一律使用米和弧度。`Grid2` 的 `x`、`y` 在 RZ 中依次装 r、z 格边。
- `affine` 定义线性项加常数。`min`、`max`、`neg` 通过来源 ID 组成无环依赖图。每条分区路径逐层确定所处区域。按来源表、作用域、两侧材料检查有效界面。

```{rubric} 从输入到拓扑
```

文件入口 `load_geometry_file` 的成功值是 `PreparedGeometry`。程序化 `DefinitionInput` 也经过单位归一化和语义检查。`parse_json` 检查结构、重复键、未知字段和类型。`normalize_validate` 处理单位和依赖。多个副本共享后端，复用同一准备对象时顺序查询。

单格例用 `x-1/3` 切开单位正方形。上下边各切成两段，另两边完整，故有 6 条外边、1 条界面和 8 条体面关联。CGAL 的精确线段分区提供几何依据。程序核对每片归属、界面两侧和允许合并的连接，再通过 `build_topology` 发布只读图。

`resolve_interface` 读取两侧内部点及来源方向。`material_components` 接受整个视图或所选格子作为范围。`subdivide` 可对正式格或已有局部分块继续递分。局部结果保持到父实体的映射，原图不变。按 [编译步骤](examples.rst) 构建后，用 `geometry_input` 和 `topology_connectivity` 检查。

````

````{container} ap-lang ap-lang-en m02-lesson

Use this entry point for affine sources and scoped partitions. Download the {download}`schema <../../../../../M_Boundary/M02_multimaterial_eb_geometry/schemas/schema-v1.json>` and {download}`one-cell JSON <../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/normal.json>`. For three-dimensional implicit topology see [v2](implicit-input.md).

```{rubric} Scope
```

- `Cartesian2` uses x and y. `CylindricalRZ` uses nonnegative r and z. Formal topology covers a full planar or full-turn RZ domain at ML0/MG0. `Cartesian3` supports affine evaluation, classification and ranges.
- v1 declarations accept `m`, `cm` or `mm`. RZ specifies the angular domain and `rad` or `deg`. Query with metres and radians. In RZ the `Grid2` fields `x` and `y` contain r and z edges respectively.
- `affine` gives a linear expression plus a constant. `min`, `max` and `neg` refer to source IDs in an acyclic dependency graph. Each partition path selects a region through nested scopes. Resolve effective interfaces with sources, scope and materials on both sides.

```{rubric} From input to topology
```

The successful value of `load_geometry_file` is `PreparedGeometry`. Programmatic `DefinitionInput` undergoes the same normalization and semantic checks. `parse_json` checks structure, duplicate keys, unknown fields and types. `normalize_validate` handles units and dependencies. Copies share the backend. Reuse a prepared object sequentially.

The example cuts the unit square at `x-1/3`. Top and bottom split into two segments each. The other sides remain intact. Count six exterior edges, one interface and eight incidences. CGAL exact segment arrangements supply the geometry. The builder checks ownership, sidedness and permitted joins before publishing the graph via `build_topology`.

`resolve_interface` uses interior points on both sides and oriented sources. `material_components` takes the entire view or a cell selection. `subdivide` accepts a formal cell or an existing local block and retains mappings to parent entities without changing the graph. After [building](examples.rst), check `geometry_input` and `topology_connectivity`.

````

<!-- Contribution history
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-21 10:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

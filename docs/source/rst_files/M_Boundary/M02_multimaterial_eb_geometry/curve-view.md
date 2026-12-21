# Curves and Endpoints

<!-- SPDX-License-Identifier: GPL-3.0-only -->

```{raw} html
<div class="ap-language-switch" role="group" aria-label="Language">
  <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
  <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
</div>
```

````{container} ap-lang ap-lang-zh m02-lesson

一条圆周不能沿一个坐标轴单值表示。程序可把它分成几个局部参数段（chart）。段与段的接缝仍可以是光滑曲线的内部点。用户输入完整方程，程序处理适用范围内的分段。

```{rubric} 曲线参数段查询
```

1. 引入 `algoplasma/geometry/curve_view.hpp` 和原实体的头文件。在 `FeatureGeometryRef`、`FiniteFeatureRef` 或 `BoundaryCurveRef` 上调用 `curve_view(budget)`。`Complete` 保证完整遍历且无重复。`Unavailable` 表示对象没有相应能力，`Unresolved` 表示未得到完整结论。
2. 在同一 `CurveView` 中用 `chart_count()` 和 `chart(i)` 遍历。每段的参数域按升序保存，方向 ±1 指明它与整条曲线遍历顺序的关系。方向与体外法向无关。
3. 必须区分局部段的上下限与整条曲线的端点。开曲线有两个正式端点记录，可以位于同一点。闭环没有正式端点。`rational_parameter()` 缺失时仍可用 `locate_end` 定位端点，避免把无理数近似成十进制再测试相等。
4. 成员归属、位置包围 `exact_bounds` 和位置精度 `target_reached` 分开检查。公共参数支持有限十进制，部分路径还支持规范有理数。跨视图不能混用局部下标，即使数值相同。

曲线、段和端点句柄持有各自所需的几何数据。重复查询时可以保留视图。某条边界只暴露局部记录时，不保证能恢复整条曲线。

````

````{container} ap-lang ap-lang-en m02-lesson

A circle cannot be a single-valued graph along one axis. The builder may use several local parameter segments (charts). Their seams can lie inside a smooth curve. Supply the entire equation and let supported builders manage the charts.

```{rubric} Querying curve segments
```

1. Include `algoplasma/geometry/curve_view.hpp` and the original feature header. Call `curve_view(budget)` on `FeatureGeometryRef`, `FiniteFeatureRef` or `BoundaryCurveRef`. `Complete` covers the entire curve once. `Unavailable` means the capability is absent. `Unresolved` lacks a complete conclusion.
2. Traverse one `CurveView` with `chart_count()` and `chart(i)`. Each domain is ascending. Direction ±1 relates its order to traversal of the whole curve. This orientation is independent of outward normals.
3. Distinguish local limits from whole-curve endpoints. An open curve has two end occurrences that may coincide geometrically. A loop has none. When `rational_parameter()` is absent, use `locate_end` directly to avoid comparing a decimal approximation with an irrational limit.
4. Check membership, position enclosure `exact_bounds` and accuracy `target_reached` separately. Finite decimal parameters are common to all supported paths. Some accept canonical rationals. Local indices from another view cannot be substituted even if equal.

Curve, chart and endpoint handles own the data they need. Keep the view for repeated queries. A local boundary occurrence alone may lack a complete curve.

````

<!-- Contribution history
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-21 10:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-21 13:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

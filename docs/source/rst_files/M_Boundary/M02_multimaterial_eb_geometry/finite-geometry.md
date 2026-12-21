# Finite Faces and Normals

<!-- SPDX-License-Identifier: GPL-3.0-only -->

```{raw} html
<div class="ap-language-switch" role="group" aria-label="Language">
  <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
  <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
</div>
```

````{container} ap-lang ap-lang-zh m02-lesson

用 `GeometricFaceRef::finite_support()` 查询一张有边界、可能被裁剪的物理面。`SourceSupportRef::query` 单独求原函数和导数。例如抛物柱面 z=x² 可延伸到格外，落在延伸面上的点仍可能不属于格内面片。

```cpp
auto support = face.geometry.finite_support();
auto hit = support.query(exact_point, budget);
auto direction = snapshot.finite_direction(face.id);
```

先检查外层 `Result` 和状态，再读取位置及法向。`Complete` 可确认 `Interior`、`Boundary` 或 `Outside`。`Unresolved` 表示无法确认。`Stopped` 表示工作停止。后两者都不能当作面外。`ExactPhysicalPoint` 保留精确有理坐标，例见扩展测试 `finite_geometry_exact` 的 (1/3, 0, 1/9) m。

```{rubric} 面片范围与方向
```

- `GridPatch`、`WholeZero`、`CellRoot` 只提供部分边界来源。空的环表不能证明面没有边界。`Piecewise` 和 `Shared` 保留各自已有的完整分片与来源。`piece(i)` 和 `source(i)` 使用当前视图的序号，来源可重复。
- 普通面使用网格正向。对于 EB，原来源从负侧指向正侧。逐片乘 `tau` 转入统一面参考方向，再乘关联的 `sigma` 得到体外法向。用 `reference_normals` 查参考方向，用 `outward_normals` 查具体关联的外向方向。
- 尖角保留多个有效单侧法向。`exact_ray` 可能为空。精度是否达标需另查 `target_reached`。若点不在有限面上，就没有该面的法向。真实边界曲线见 [曲线与端点](curve-view.md)。

````

````{container} ap-lang ap-lang-en m02-lesson

Use `GeometricFaceRef::finite_support()` for a bounded and possibly clipped physical face. `SourceSupportRef::query` evaluates the original function and derivatives separately. A point on the extension of z=x² beyond the cell can lie outside the finite patch.

```cpp
auto support = face.geometry.finite_support();
auto hit = support.query(exact_point, budget);
auto direction = snapshot.finite_direction(face.id);
```

Check the outer `Result` and state before reading locations or normals. `Complete` can establish `Interior`, `Boundary` or `Outside`. `Unresolved` lacks proof and `Stopped` interrupted the work. Neither implies outside. `ExactPhysicalPoint` retains rational coordinates. The extended `finite_geometry_exact` test uses (1/3, 0, 1/9) m.

```{rubric} Extent and orientation
```

- `GridPatch`, `WholeZero` and `CellRoot` expose partial boundary provenance. Empty cycle lists cannot establish an absent boundary. `Piecewise` and `Shared` retain their existing complete pieces and provenance. `piece(i)` and `source(i)` use local view indices and sources can repeat.
- Ordinary faces use the positive grid direction. For EB the original source points from negative to positive. Multiply by the piece's `tau` for the common reference direction and by the incidence's `sigma` for the outward direction. Use `reference_normals` for the reference and `outward_normals` for a specific incidence.
- Corners retain multiple one-sided normals. `exact_ray` is optional. Check `target_reached` separately for accuracy. Off-face points have no applicable face normal. See [curves and endpoints](curve-view.md).

````

<!-- Contribution history
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-21 10:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-21 13:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

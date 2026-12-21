# Parallel Execution and Budgets

<!-- SPDX-License-Identifier: GPL-3.0-only -->

```{raw} html
<div class="ap-language-switch" role="group" aria-label="Language">
  <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
  <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
</div>
```

````{container} ap-lang ap-lang-zh m02-lesson

`worker_count` 默认为 1，包含调用线程，不能为 0。按宿主的 CPU 配额设置。每一阶段最多使用其独立任务数。一个小截面可能全程串行。先用相同输入、预算和编译选项测量，见 [性能图](implementation.rst)。

```{rubric} 并行任务分配
```

- 对 `FaceAssemblyRequest`，格任务使用独立数值环境、工作区和结果槽。格任务完成后才开始依赖这些结果的面任务。最终编号和核对在汇合后进行。成功后可从 `execution_report` 查看 `cell_stage()` 与 `face_stage()` 的实际工作线程及任务数。`worker_tasks[0]` 表示调用线程。
- 紧凑图使用 `MaterialTopologyRequest`。可分离截面的矩形检查可以独立进行。部分求交、拼接和精确代数步骤仍有顺序要求。不要把面装配的执行报告当成所有入口共同的返回值。

```{rubric} 预算耗尽
```

硬性总额由任务共享，按实际需要预留，失败工作仍计费。线上的局部上限仍单独生效。任务完成顺序可能改变用量。对照不同线程数时，应核对材料体、开口、界面和方向，并单独报告资源失败。

默认 `material_connectivity` 覆盖四球交并。扩展 `topology_threads` 在 1、2、4 个线程下检查仿射分区的正反任务顺序。

````

````{container} ap-lang ap-lang-en m02-lesson

`worker_count` defaults to 1, includes the caller and rejects zero. Respect the host CPU allocation. A stage cannot use more workers than its independent tasks. A small section may run serially. Compare identical input, budgets and compiler settings. See [performance charts](implementation.rst).

```{rubric} Parallel task scheduling
```

- With `FaceAssemblyRequest`, cell tasks hold separate numerical contexts, workspaces and output slots. Face tasks start after the cells they depend on are ready. Final numbering and validation follow the join. On success inspect actual workers and task counts in `cell_stage()` and `face_stage()` of `execution_report`. Slot `worker_tasks[0]` is the caller.
- Compact construction uses `MaterialTopologyRequest`. Rectangles of a separable section can be checked independently. Some intersections, joins and exact algebra still require ordering. The face assembly report belongs to its own entry point.

```{rubric} Budget exhaustion
```

Tasks reserve hard shared resources as needed. Failed work remains charged. Local line limits still apply independently. Task ordering can affect work consumed. Compare fragments, openings, interfaces and orientation across worker counts and report resource failures separately.

Default `material_connectivity` covers four-ball intersection and union. Extended `topology_threads` tests the affine partition in both task orders with 1, 2 and 4 workers.

````

<!-- Contribution history
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-21 10:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-21 13:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

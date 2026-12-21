# Numerical Context

<!-- SPDX-License-Identifier: GPL-3.0-only -->

```{raw} html
<div class="ap-language-switch" role="group" aria-label="Language">
  <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
  <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
</div>
```

````{container} ap-lang ap-lang-zh m02-lesson

区间计算必须把真实值包在结果中。验证平台为 Linux x86_64/SSE2、GNU C++ 13.3、IBEX 2.9.1 和 GAOL 4.2.3，启用动态舍入，关闭 fast math。若环境不受支持，检查 `NUMERIC_ENVIRONMENT_UNSUPPORTED`；设置失败见 `NUMERIC_ENVIRONMENT_SETUP`。

```{rubric} 输入数值和可变状态
```

`decimal_point` 和 `decimal_box` 保留十进制输入的含义，例如 0.1 的二进制包围可以有宽度。`binary_point` 表示传入的二进制浮点数本身。MPFR 向外舍入生成包围。宽区间含零只能说明有可能为零。

`prepare` 的成功值共享只读定义和常数。每个线程单独调用 `make_workspace()`，同一工作区不可同时求值。数值调用期间保护浮点环境，并在返回时恢复调用者的舍入、精度、掩码及异常标志。调用者无须先修改舍入模式。

可用 `numeric_failures` 核对设置失败与恢复，扩展回归的 `numeric_propagation` 检查上层能否收到失败。连续求值的耗时不能直接代表整图构造成本。

````

````{container} ap-lang ap-lang-en m02-lesson

Interval computations must enclose the true value. The verified environment is Linux x86_64/SSE2, GNU C++ 13.3, IBEX 2.9.1 and GAOL 4.2.3, with dynamic rounding enabled and fast math disabled. Check `NUMERIC_ENVIRONMENT_UNSUPPORTED` for unsupported configurations and `NUMERIC_ENVIRONMENT_SETUP` for setup failure.

```{rubric} Values and mutable state
```

`decimal_point` and `decimal_box` retain decimal meaning. The enclosure of 0.1 may have nonzero binary width. `binary_point` denotes the supplied binary value itself. MPFR rounds outwards to obtain bounds. A wide interval containing zero establishes only possibility.

The returned value of `prepare` shares read-only definitions and constants. Give each thread its own `make_workspace()` result. Avoid concurrent evaluation on one workspace. Numerical calls guard the floating-point environment and restore the caller's rounding, precision, masks and exception flags on return. No caller rounding adjustment is needed.

Use `numeric_failures` to check setup failure and restoration. The extended `numeric_propagation` test checks propagation to the caller. Continuous evaluation timings alone cannot predict graph construction time.

````

<!-- Contribution history
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-21 10:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

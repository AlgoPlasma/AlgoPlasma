# Implicit Input · Schema v2

<!-- SPDX-License-Identifier: GPL-3.0-only -->

```{raw} html
<div class="ap-language-switch" role="group" aria-label="Language">
  <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
  <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
</div>
```

````{container} ap-lang ap-lang-zh m02-lesson

在 `algoplasma/geometry/implicit.hpp` 中使用 `implicit::Input`，或用 `parse_json` / `read_json_file` 读取输入。结构解析成功后再调用 `check`。参见 [完整的 C++ 调用](examples.rst) 和 {download}`三材料输入 <../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/implicit_three_materials.json>`。

```{rubric} 名称、单位和语法
```

- `schema_version` 为整数 2。`coordinates.kind` 选 `xyz` 或 `r_phi_z`。长度单位 `m`，角度单位 `rad`。兼容旧输入 `r_theta_z` 时保留原来的 `theta`。半径非负。表达式不会自动检查量纲。
- 参数值使用十进制字符串。非空的 `functions` 数组使用 `id` 和 `expression`。参数和函数共享名称空间，可以前向引用。重名、未定义符号、循环引用及覆盖坐标名、内置函数或 `pi` 均报错。
- 支持 `+ - * / ^`、一元正负号、括号、`sin cos tan exp log sqrt abs` 和二元 `min max pow`。幂右结合，`-x^2` 等于 `-(x^2)`。不接受任意脚本或回调。
- 负底数可使用可证明的常整数幂（−1024 至 1024）。正底数可走对数与指数求值。已定义的底数零次幂为 1，包括 `0^0`。`(1/x)^0` 在零点仍然非法。

```{rubric} 材料规则与零值
```

`materials` 声明材料。`rules` 每项包含 `region`、`material` 和 `expression`。条件比较具名函数与零，只能用 `<` 或 `>`。逻辑优先级从高到低为 `not`、`and`、`or`，等价写法为 `!`、`&&`、`||`。多个互不重叠的区域可用同一材料。

确认为零时，严格比较保持待定，取反后仍待定。假值与待定值作逻辑与可以确认是假。只有一条规则确认且竞争规则都被排除时才能给出内部归属。`surfaces` 中的 `tag` 和 `source` 可声明来源。若指定正负侧材料，须同时给出且彼此不同。最终界面由两侧实际区域确认。

```{rubric} 数值结果
```

`Domain::Valid` 表示整个查询区域有定义且获得有限包围。`Invalid` 表示已证非法，例如除数精确为零。`Unresolved` 表示未能证明，例如除数区间跨零。函数值有效也可能缺少有界导数，例如 `sqrt(x)` 在 [0, 1] 上。参见 [数值环境](numeric-context.md)。

`CheckedDefinition` 持有输入、表达式位置和依赖关系。节点身份在本定义内有效。修改参数后重新检查和准备。`Limits` 限制输入规模，例如 JSON 1 MiB、单表达式 16384 字节与 4096 个词法单元。

````

````{container} ap-lang ap-lang-en m02-lesson

Include `algoplasma/geometry/implicit.hpp` and use `implicit::Input`, or read with `parse_json` / `read_json_file`. Call `check` after parsing. See the [C++ walkthrough](examples.rst) and {download}`three-material input <../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/implicit_three_materials.json>`.

```{rubric} Names, units and syntax
```

- `schema_version` is integer 2. Use `xyz` or `r_phi_z` for `coordinates.kind` with `m` and `rad`. Legacy `r_theta_z` retains `theta`. Radius is nonnegative. Expressions have no automatic dimensional analysis.
- Parameters take decimal strings. Each item in the nonempty `functions` array has `id` and `expression`. Parameters and functions share names. Forward references are legal. Duplicate, undefined, cyclic or reserved names including coordinates, built-ins and `pi` fail.
- Use `+ - * / ^`, unary signs, parentheses, `sin cos tan exp log sqrt abs` and binary `min max pow`. Powers associate right. Read `-x^2` as `-(x^2)`. Scripts and arbitrary callbacks are unsupported.
- Negative bases accept proven constant integer powers from −1024 to 1024. Positive bases allow log/exp evaluation. A defined base to power zero gives 1 including `0^0`. The operand in `(1/x)^0` remains invalid at zero.

```{rubric} Material rules and zeros
```

Declare `materials`. Each `rules` entry has `region`, `material` and `expression`. Compare named functions to zero using only `<` or `>`. Precedence is `not`, `and`, `or` in descending order, equivalently `!`, `&&`, `||`. Disjoint regions may share a material.

At an established zero a strict comparison remains unknown even after negation. False AND unknown is false. Interior assignment requires one confirmed rule with all competitors excluded. Optional `surfaces` entries select `tag` and `source`. Give both side materials together and use distinct names. Actual neighborhoods establish the interface.

```{rubric} Numerical outcomes
```

`Domain::Valid` establishes a finite enclosure over the whole domain. `Invalid` establishes illegal input such as an exactly zero divisor. `Unresolved` lacks proof, for example a divisor range crossing zero. Valid values may lack bounded derivatives, as with `sqrt(x)` on [0, 1]. See [numerical context](numeric-context.md).

`CheckedDefinition` owns input, source locations and dependencies. Node identities belong to that definition. Check and prepare again after a parameter change. `Limits` bounds inputs, including 1 MiB JSON, 16384 bytes and 4096 tokens per expression.

````

<!-- Contribution history
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 20:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-21 10:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

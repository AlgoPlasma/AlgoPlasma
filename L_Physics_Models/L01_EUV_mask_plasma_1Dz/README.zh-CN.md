# L01 · EUV 脉冲下掩模附近的氢等离子体

[English](README.md) · [Python 算例](../../examples/L01_euv_mask_plasma/plot_column.py) · [回归基准](../../tests/013_l01_euv/reference/README.md)

本模块配套 Yinjian Zhao 与 Zhe Liu 的预印本 *An analytical fluid model and a semi-analytical extension for EUV-induced hydrogen plasma near a photoemitting mask*（2026 年 12 月 1 日）。[arXiv:2612.01003v1](https://arxiv.org/abs/2612.01003v1) · [DOI 10.48550/arXiv.2612.01003](https://doi.org/10.48550/arXiv.2612.01003)

AB 计算出生飞行时间及反应积分，TS 追踪鞘场加速的离子，并计算电子能谱和带电余辉。两者均从中性氢气开始，处理单次矩形 EUV 脉冲。材料输入对应 13.5 nm、300 K。

**L01 补充材料贡献者** · 赵隐剑（Yinjian Zhao）

```python
from L_Physics_Models.L01_EUV_mask_plasma_1Dz import ModelParams, solve_ab, solve_ts

p = ModelParams(pressure_pa=5.0, pulse_width_s=100e-9, pulse_energy_j=1e-3)
ab = solve_ab(p, [0.001335, 0.009842], [100e-9])
ts = solve_ts(p, [0.001335, 0.009842], [100e-9, 300e-9])
print(ts.fields["phi"][:, 0], ts.units["phi"])
print(ts.diagnostics)
```

在仓库或下载包根目录运行，需要 Python 3、NumPy 和 SciPy；绘图时再安装 Matplotlib。运行 `python examples/L01_euv_mask_plasma/plot_column.py --pressure-pa 7.5` 可单独改变气压。用 `python examples/L01_euv_mask_plasma/build_presets.py` 重新生成网页的全部预设。使用 OpenBLAS 批量求全周期时可设环境变量 `OPENBLAS_NUM_THREADS=1`。TS 需要轨迹求积和场反馈迭代，耗时较长。

独立前向算例及其回归检验需要 Python 3.10 或以上和 SciPy 1.12 或以上。从仓库或下载包根目录运行 `python -m unittest discover -s tests/013_l01_euv -v` 可执行 L01 测试。

| 物理量 | 单位和约定 |
| --- | --- |
| `pressure_pa, pulse_width_s, pulse_energy_j` | 分别为 Pa、s、J，均取正值；脉宽小于 20 µs 的脉冲周期。按输入重算反应率、出生粒子与切换条件。 |
| `z_m, t_s` | 标量或严格递增的一维采样，范围 0–20 mm、0–20 µs。时间等于脉宽时返回关光前一刻。 |
| `ne, ni, nHp, nH2, nH3` | 数密度（m⁻³），其中 `ni` 为三种正离子之和。 |
| `Ge, GHp, GH2, GH3`；`ue, uHp, uH2, uH3` | 法向净数通量（m⁻² s⁻¹）及漂移速度（m/s）。离开掩模为正。 |
| `Te, THp, TH2, TH3` | 标量温度（eV）。两种分子离子均缺少三维标量温度闭合。 |
| `phi, Ez` | 以 9.842 mm 为参考的势差（V）及法向场（V/m）。AB 的余辉没有负鞘势剖面闭合。 |

`result.fields` 和 `result.valid` 以“时间、高度”为轴。无定义的量或网格面上缺少独立采样的位置用 NaN 表示。`result.diagnostics` 记录模型适用性和求解诊断。TS 成熟正壁鞘阶段对电子密度和离子驱动场采用两种闭合。模型中气体光源延伸到 40 mm，PIC 在 20 mm 设接地实体壁。只有 5 Pa、100 ns、1 mJ 的论文基准有相应的 PIC 数据。

### 核验已发布的网页预设

在仓库或下载包根目录运行 `OPENBLAS_NUM_THREADS=1 python examples/L01_euv_mask_plasma/build_presets.py --check`。加上 `--case paper` 可单独核验论文工况。发布曲线保存七位有效数字，生成环境为 Ubuntu 24.04、Python 3.12.3、NumPy 1.26.4 和 SciPy 1.11.4。校验要求输入参数、采样坐标、PIC 数据、物理量名称、数组形状、缺测掩码、TS 收敛状态和迭代次数完全一致。

每个模型采样点允许的差值为「绝对容差 + 相对容差 × 该格点归档值的绝对值」。AB 采用 2×10⁻⁶ 的相对容差，绝对容差为零。TS 根据三组工况跨 NumPy/SciPy 版本复算的差异，采用下表的限值。这些容差用于检验计算的可复现性。模型与 PIC 的物理偏差另见对照检验。

| TS 输出 | 相对容差 | 绝对容差 |
| --- | ---: | --- |
| 密度 | 5×10⁻⁵ | 10⁻¹⁰ m⁻³ |
| 温度 | 5×10⁻⁵ | 10⁻⁸ eV |
| 电势、电场 | 5×10⁻⁵ | 分别为 10⁻⁶ V、10⁻³ V/m |
| 电子、离子漂移速度 | 5×10⁻⁵ | 电子为 5 m/s，离子为 0.05 m/s |
| 净粒子通量 | 10⁻⁴ | 该物种当地的归档密度乘以漂移速度的绝对容差，单位为 m⁻² s⁻¹ |
| 最大相对壁面电流残差 | 0 | 5×10⁻⁹，无量纲 |

由 `Γ = nu`，通量含有密度和漂移速度两项相对误差。相向运动的粒子流接近抵消时，净漂移可过零，通量的绝对容差随该格点的物种密度缩放。

50 ns 脉冲在 70 ns 的采样点处于离子冻结的余辉阶段。近壁电子净通量同时含有鞘层损失项和开光时遗留的电流，两项部分抵消。鞘势垒由积分壁面电荷得到。TS 对壁面电荷积分采用 10⁻¹⁰ 的相对容差、5×10⁻¹⁸ C/m² 的绝对容差，最大步长为离子响应时间的 1/800。该时刻加密积分所得的无量纲势垒为 4.040617334，回归测试要求偏差不超过 2×10⁻⁷。

只要一个采样时刻进入耦合余辉，TS 就在固定的离子和电场时间网格上迭代到 20 µs 周期末。单取一个反馈期时刻也需要整周期波形收敛。请求时刻只决定输出位置。例如在 200 ns 取值时，加取 199 ns，入壁离子计数的时间窗和电子通量使用的电场差分区间都保持一致。两个电场节点之间，电子通量取线性插值的离子通量，加上按该固定步长计算的位移电流项。在节点上取值时，电场差分取截至该节点的时间步。单向入壁通量的统计区间可从 `wall_time_s` 读取。

### 余辉体区的等温压强诊断

若体区准中性、电子等温，且电子惯性与摩擦可以忽略，AB 密度给出的相对电势为 `Te * log(ne/ne_ref)`。下面的示例要求观测点和参考点的 `z/lambda_D`、`omega_pe*(t-t_L)` 都达到 10。原推导给出渐近条件，具体数值门限由调用者选择。返回的电势以 V 计，法向场是相邻有效位置间的平均值，单位为 V/m。

```python
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab import bulk_pressure_diagnostic

p = bulk_pressure_diagnostic(None, [0, 0.004, 0.009842, 0.015], [300e-9],
                             minimum_scale_ratio=10)
print(p["phi_bulk_v"][0], p["Ez_interval_v_m"][0])
```

基准工况在 300 ns 时，金属壁处无定义，其他三个高度均通过筛选。可查看 `z_over_debye` 和 `omega_tau`，判断改变门限后有效区域怎样变化。

<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:01 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:16 +0800 -->
<!-- 2026-12-01 11:26 +0800 | 赵隐剑 / Yinjian Zhao (Codex-assisted) -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800 -->

<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:38 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800 -->
<!-- Contributor: Yinjian Zhao (赵隐剑), Codex-assisted 2026-12-03 16:17 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 19:41 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:02 +0800 -->

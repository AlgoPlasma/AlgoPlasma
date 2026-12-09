# 三级 HEMPT 推力器出口磁分界线优化

[English](README.md)

**原始算法与脚本** 田兆彦（Zhaoyan Tian）

**AlgoPlasma 入库整理与文档** 赵隐剑（Yinjian Zhao）

修削末级永磁环，能否使出口磁分界线更平坦，同时让末级主体区保持以轴向为主的磁场？本例用二维轴对称 FEMM 静磁场模型评价不同磁环形状，并在离散的几何参数网格上搜索可行解。

## 设计问题

| 构型 | 命令行参数顺序及含义（mm） | 未切削基准 |
| --- | --- | --- |
| 台阶型 | `Ls` 为出口端台阶的轴向长度，`ts` 为台阶处剩余的径向厚度 | `0 5` |
| 梯形型 | `t_up`、`t_exit` 为斜面起止处径向厚度，`s_start`、`s_end` 为相对磁环上游端的起止轴向位置 | `5 5 0 30` |

每组几何先经粗网格求解，定位出口附近的轴上磁零点，再局部加密，求得平滑磁场的轴上零点 `Bz(0,z0)=0`。从该点附近向径向外侧逐步追踪同一支零磁通曲线，直到通道半径。无法辨认唯一分支的候选会被标记为数值无效。将离轴曲线上各采样点与单独求得的轴点合并，其最大与最小轴向坐标之差就是目标量 `H`，单位为 mm。跨度越小，分界线越平坦。

约束 `J_body < 0.01` 限制主体区径向磁场分量平方的体积积分占比。分子和分母分别对 `r Br²` 和 `r (Br²+Bz²)` 作径向、轴向积分。主体区取径向 1 至 8 mm、轴向取末级磁环长度的中间 60%。磁镜比、壁面磁场及轴上磁零点位置均作为诊断量输出。

## 运行

在 Linux 或 WSL 中进入本目录，安装数值依赖并预检两种构型。几何预检无需 FEMM。

```sh
python3.12 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
python run.py step preview
python run.py trapezoid preview
```

台阶型应得到 151 种几何，梯形型应得到 19,537 种几何。求解磁场与优化还需要编译好的 FEMM 5 headless 程序，以及同一源码树的 TCP Python 绑定（`pyfemm-qt`）。原包记录的 FEMM 版本为 `v5.0.20261021`。请把首行路径换为本机已编译的 FEMM 源码目录。

几何预检也已在 NumPy 2.3.4、SciPy 1.16.3、Matplotlib 3.10.7 的环境中通过。[FEMM 对应版本源码及 Linux 构建说明](https://github.com/dcm3c/femm-qt/tree/v5.0.20261021)

```sh
FEMM5_SOURCE=/path/to/femm5-source
python -m pip install "$FEMM5_SOURCE/pyfemm"
export FEMM_DIR="$FEMM5_SOURCE/build/bin"
test -x "$FEMM_DIR/femm_headless"
python -c 'from femm import FemmSession; print(FemmSession.__name__)'
python run.py step solve --variables 0 5 --output output/step-baseline
python run.py trapezoid solve --variables 4 2 2 30 --output output/trapezoid-example
```

单次求解要为每次运行指定一个新输出目录。下例固定随机种子，只评价初始种群。将 `--max-generations` 设为正整数即可进行差分进化。两种构型都支持带约束的差分进化，梯形型还可用 `--method enumerate` 完整枚举离散网格。

```sh
python run.py step optimize --seed 42 --searches 1 --population 5 --max-generations 0 --workers 2
```

## 阅读结果

下表摘自所提供的 `hempt-source.zip` 中 README 的默认设置记录。梯形示例接近约束边界。比较候选时，可以减小 `--axis-mesh-mm` 和 `--body-step-mm`，在新目录重复单次求解，检查网格和积分步长对结论的影响。

| 构型及参数（mm） | H（mm） | J_body |
| --- | ---: | ---: |
| 未切削基准 | 1.057365 | 0.003430812 |
| 梯形 `4 2 2 30` | 0.449941 | 0.009910782 |

单次求解在 `separatrix_metrics.json` 的 `sampled_span_including_separate_axis_z0_mm` 字段记录跨度，在 `separatrix_points.csv` 记录离轴分支坐标。`diagnostics.json` 保存 `J_body`，`body_field_grid.csv` 提供复算积分所需的场采样。优化结果中，`evaluations.csv` 列出各候选的可行性与跨度，`summary.json` 的 `best_evaluated_feasible` 给出已评价可行候选中跨度最小者。若要确认整个离散网格的最小值，需要完整枚举，且每个候选均有确定的评价结果。

## 扩展示例

1. 修改 [台阶型](cases/step/geometry.py) 或 [梯形型](cases/trapezoid/geometry.py) 的几何模块，可调整变量、允许的离散网格及磁环形状。
2. 在 [field_analysis.py](common/field_analysis.py) 修改分界线提取、采样或主体场积分。更换优化目标时，同步更新对应构型 `optimizer.py` 中的取值与排序。
3. 在 [physics_constraints.py](common/physics_constraints.py) 修改物理阈值和约束残差。增加需要记录的指标时，在相应构型的 `results.py` 中补充结果列。

## 来源与引用

Zhaoyan Tian, Yinjian Zhao, Tongyu Li, and Daren Yu. *An Automated Framework for Magnetic-Circuit Optimization of HEMPT Based on Magnetic Separatrix Metrics and Differential Evolution* (2026). [arXiv:2612.12410](https://arxiv.org/abs/2612.12410)

HEMPT 实现和示例数值来自所提供的 `hempt-source.zip`。引用 AlgoPlasma 算法库时使用 Yinjian Zhao 等，*AlgoPlasma: Open algorithms for plasma modeling*，SoftwareX 36（2026），103176。[DOI](https://doi.org/10.1016/j.softx.2026.103176)

<!-- Contributor: Codex (supplement preparation), 2026-12-07 12:20 +0800 -->
<!-- Contributor: Codex (verified preview environment), 2026-12-07 12:25 +0800 -->
<!-- Contributor: Codex (supplement credits), 2026-12-07 12:44 +0800 -->

<!-- 2026-12-09 13:33 +08:00 | Yinjian Zhao (Codex-assisted) -->

<!-- 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted) -->

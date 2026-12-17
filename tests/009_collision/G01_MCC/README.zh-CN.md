# G01 MCC 截面表与碰撞测试

[English](README.md)

默认测试为 `G_Collision/G01_MCC/sub_G01_load_cross_section.f90` 提供一个聚焦的
回归测试，用于检查两列截面表加载器的数组边界行为。可选测试使用合成数据检查
电子和离子碰撞。测试数据不代表特定气体的实际截面。

## 测试内容

- `cross_section_exact_nmax.dat` 恰好包含 `Nmax` 行，用于验证加载结果，并确认
  读取文件结尾时不会访问 `cross_section(:, Nmax + 1)`。
- `cross_section_too_many_rows.dat` 包含 `Nmax + 1` 行，用于验证加载器会输出
  尺寸错误信息、以非零状态退出，并且不会触发 AddressSanitizer 越界报告。
- [`test_mcc.f90`](source_f90/test_mcc.f90) 是可选的碰撞回归测试。它检查非等距插值、
  零速率、截面更新、电离阈值和粒子数，核对电离源项，验证离子电荷交换与等质量弹性散射。

## 环境要求

- Bash
- 支持 AddressSanitizer 的 GNU Fortran
- 仅可选测试需要 MPI Fortran 编译器 `mpifort` 和 `mpirun`

Ubuntu/Debian 可用以下命令安装默认测试的依赖。

```bash
sudo apt update
sudo apt install -y gfortran
```

## 运行

从仓库根目录执行以下命令。

```bash
bash tests/009_collision/G01_MCC/clean.sh
bash tests/009_collision/G01_MCC/run.sh
```

超长表用例会按预期报告 `ERROR: i > Nmax`。两项测试通过时会输出以下信息。

```text
PASS: exact-length cross-section table loaded.
PASS: oversized cross-section table rejected without an out-of-bounds access.
```

测试可执行文件生成在 `build/` 下。

## 可选的碰撞回归测试

在 Ubuntu/Debian 上可用 `sudo apt install libopenmpi-dev openmpi-bin` 安装 MPI。
从仓库根目录执行以下命令，同时运行原有两项测试。

```bash
G01_MPI_TEST=1 bash tests/009_collision/G01_MCC/run.sh
```

完整模块分别以单、双精度运行，每种精度使用 1 个和 2 个 MPI 进程。双进程用例把最大密度放在
无粒子的进程上，检查全局频率上界。主要判据如下。

- 显式传入 `nu_max=0` 时，两种粒子均保持原状态。省略参数时，冷靶电荷交换使离子停止。
- 次级电子在四组能量下各抽样 100000 次。七个极角余弦分界点的概率与解析值相差不超过 0.01。
  第一组入射能量刚超过电离阈值，此时前向概率趋于 1/2。
- 单步和 100 个子步的电离比例与各自的离散期望相差不超过 0.005。
  集中电离时，`sum(S)` 与电离数乘粒子权重的相对误差不超过 `1e-6`。
- 冷靶系离子弹性碰撞前后的动能比（碰后除以碰前）的一阶、二阶矩与 1/2、1/3 各相差不超过 0.01。

成功时应有四条 `PASS: G01 MCC`。脚本还核对能区不足和电离容量不足时的非零退出状态及诊断信息。
全部通过后脚本返回零。

## 清理

```bash
bash tests/009_collision/G01_MCC/clean.sh
```

该命令删除本测试目录下的 `build/`。

<!-- 2026-12-16 16:56 +08:00 | Baisheng Wang (Codex-assisted) -->

<!-- 2026-12-16 19:04 +08:00 | Baisheng Wang (Codex-assisted) -->

<!-- 2026-12-16 20:35 +08:00 | Baisheng Wang (Codex-assisted) -->

<!-- 2026-12-16 21:06 +08:00 | Baisheng Wang (Codex-assisted) -->

<!-- 2026-12-16 21:43 +08:00 | Baisheng Wang (Codex-assisted) -->

<!-- 2026-12-16 22:02 +08:00 | Baisheng Wang (Codex-assisted) -->

<!-- 2026-12-16 22:14 +08:00 | Baisheng Wang (Codex-assisted) -->

<!-- 2026-12-17 11:05 +08:00 | Baisheng Wang (Codex-assisted) -->

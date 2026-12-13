# 三维均匀柱坐标静电 PIC

[English](README.md)

用同一套三维粒子模型，分别运行显式 Poisson 求势和 D08 静电有效势半隐格式。两种格式都推进电子和离子。旋转氙算例用给定的轴向静磁场。D08 每步用新沉积的密度更新响应系数并重建矩阵。

在本目录用 GNU Fortran、MPI 和双精度 HYPRE 编译。自定义的 HYPRE 安装目录由 `HYPRE_INC`、`HYPRE_LIB` 指定。

```bash
mkdir -p work
bash build.sh work/pic_3draz
```

## 电子等离子体振荡

分别用两个格式计算五个时间步长。分析和绘图需要 NumPy、SciPy 和 Matplotlib。

```bash
python3 run_study.py work/pic_3draz work/cold --case cold --ranks 4
python3 analyze.py work/cold --plots
```

## 旋转氙参考配对

使用原 `reflecting/rotating/input_fine` 目录，其中包含 `manifest.json` 和小端序 binary64 粒子分片。归档文件需另行提供。

```bash
python3 run_archived_pair.py work/pic_3draz /path/to/input_fine work/archive_results
```

脚本校验归档文件后，依次运行两个格式，每组用 4 个 MPI 进程。两组使用同一批归档粒子、24 × 96 × 4 均匀网格和 5 ps 时间步，各推进到 100 ns。每组输出目录写入 `input.nml`、`case.json`、`run.log`、`ecdi_patches.csv` 和 `ecdi_modes.csv`。两组沿用原宏粒子权重、镜面反射壁面和初速时间层，在 0、61.0156 V 径向电极边界下求总电势。

[示例说明](../../docs/source/examples/002_ep_3draz.rst)给出探针、诊断时间窗和实测结果。[D08 测试目录](../../tests/001_poisson/test08_ep_uniform/README.zh-CN.md)提供用程序生成的初始粒子做的短程自动回归。

<!-- 2026-12-07 00:16 +08:00 | Zhijun Zhou | edit (Codex-assisted) -->
<!-- 2026-12-07 10:01 +08:00 | Zhijun Zhou | edit (Codex-assisted) -->
<!-- 2026-12-07 10:39 +08:00 | Zhijun Zhou | edit (Codex-assisted) -->
<!-- 2026-12-07 11:33 +08:00 | Zhijun Zhou | edit (Codex-assisted) -->
<!-- 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit (Codex-assisted) -->

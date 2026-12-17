D08 particle tests
==================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh ap-d08-doc

   .. rubric:: 这两项测试分别看什么？

   **第一项看时间步长。** 把原本静止的电子沿轴向轻轻挪开，让它们来回振荡。用显式和半隐式各算五个时间步长，看电场会不会突然增大，再看测出的振荡频率离理论值有多远。

   **第二项看旋转氙等离子体中的波。** 两组计算从同一批粒子出发，网格、步长、外加磁场都相同，只换求电势的方法。观察同一个探针上的第 4 模，也就是在模拟扇区内沿周向重复四次的波形。比较它传播得多快、振幅增长了多少。

   .. rubric:: 粒子和电场怎样相互影响？

   程序先把粒子权重分配给附近的网格单元，再除以各单元的实际体积，得到数密度。求出电势后，用相邻单元的电势差算出电场，再把电场插值到粒子所在的位置。粒子在电场和外加静磁场作用下改变速度和位置。下一步，程序根据新位置重新统计密度。

   这里用 A01 的 Boris 算法更新速度。粒子碰到径向或轴向壁面时，垂直于壁面的速度分量反向。粒子穿过周向周期边界时，位置和速度一起旋转到扇区另一侧。

   显式格式用普通 Poisson 方程，固定的矩阵只建立一次。半隐格式每步从新密度计算系数，并重建矩阵与 HYPRE 多重网格层次。电子、离子的移动、沉积和取场在两种格式中共用。三维场由 MPI 沿轴向切分求解。测试用集合通信合并沉积和电势，各进程推进自己的一组粒子。短程验证见 :doc:`D08 回归测试 </tests/001_poisson/D08_ep_3Draz_uniform>`。

   .. rubric:: 电子等离子体振荡

   用半径 25–55 mm、轴长 30 mm、张角 0.35 rad 的环域。径向绝缘、轴端接地，周向周期。电子和移动质子初始静止，平衡密度各为 :math:`10^{16}\,\mathrm{m^{-3}}`。把电子从各自位置沿轴向挪动一个正弦波形的距离，振幅为轴长的 :math:`10^{-5}`。用 :math:`8\times24\times16` 网格、每格每物种 8 个宏粒子，从冷等离子体的连续振荡角频率 :math:`\omega_0` 设置五档时间步 :math:`\omega_0\Delta t \in \{0.2, 1, 1.8, 2.4, 4\}`。

   每步记录轴向电场的正弦模态，从时序拟合频率，并检查全场均方根相对初值的峰值。两种格式的目标终点约为 16 个连续理论周期。全场均方根超过初值十倍的工况提前结束，记录已跑步数和峰值。频率拟合的误差同时包含时间离散、网格差分和粒子线性插值的影响。

   .. list-table:: 冷振荡实测频率（连续理论频率为 1）
      :header-rows: 1

      * - :math:`\omega_0\Delta t`
        - 时间步 (ps)
        - 显式
        - EP
      * - 0.2
        - 35.44
        - 0.9953
        - 0.9759
      * - 1.0
        - 177.21
        - 1.0388
        - 0.7178
      * - 1.8
        - 318.98
        - 1.2156*
        - 0.4989
      * - 2.4
        - 425.31
        - 第 3 步停止
        - 0.3964
      * - 4.0
        - 708.84
        - 第 2 步停止
        - 0.2512

   星号表示单频拟合质量低。显式第 3 步和第 2 步停算时的峰值分别为初值的 19.51 和 92.56 倍。

   EP 五档都跑完，全场均方根峰值最多为初值的 1.056 倍。右图用水平虚线标明停止门槛，左图虚线表示均匀冷模型的跃蛙离散频率，空心点是单频拟合质量低的结果。电子等离子体频率的准确度随 EP 步长变大而下降。

   .. figure:: /images/tests/001_poisson/D08_ep_3Draz_uniform/cold_comparison.png
      :alt: 不同步长下的冷等离子体频率与全场峰值
      :align: center
      :width: 720px

      冷振荡测试。左图比较数值频率与线性模型，右图展示电场峰值和停算阈值。

   .. rubric:: 归档旋转氙等离子体的电子回旋漂移不稳定性（ECDI）

   用同一批粒子做两次计算。两组对应归档的 ``explicit_ref_5`` 和 ``ep_fine_5`` 输入，分别使用显式 Poisson 求势和 EP 求势（:math:`C_{\rm EP}=4`）。电子和氙离子各有 147456 个宏粒子，两组均读取归档的位置和速度，并使用归档算例对应的物种权重。在相同的 :math:`24\times96\times4` 均匀柱网格上，使用 5 ps 时间步推进 20000 步至 100 ns，每 0.2 ns 记录一次诊断。

   环域参考半径为 0.25 m，径宽为 2.88 mm，参考半径处的周向弧长为 5.625 mm，轴长为 0.256 mm。施加轴向静磁场 20 mT，径向内、外电极分别取 0 V 和 61.0156357981 V。周向周期，轴端电势的法向导数为零，粒子在径向和轴向壁面镜面反射。两组都从带符号的总电荷密度求总电势，求解容差为 :math:`10^{-7}`。

   在 5 号探针（半径 249.28–250.00 mm、轴向 128–192 µm）记录周向电场和离子密度的第 4 模。选取相同的 4–76 ns 时间窗，将信号变换到离子旋转参考系，做 1 ns 高斯滤波，再联合拟合频率与指数增长率。下表列出均匀柱网格上这两次运行的结果。

   .. list-table:: 第 4 模的联合拟合结果
      :header-rows: 1

      * - 物理量
        - 显式
        - EP
      * - 实验室系频率 (MHz)
        - 48.998
        - 47.384
      * - 离子系频率 (MHz)
        - 5.938
        - 4.323
      * - 拟合斜率 (:math:`10^7\,\mathrm{s}^{-1}`)
        - 2.987
        - 2.108
      * - 幅值增长 (e-fold)
        - 2.151
        - 1.517
      * - 增长判据
        - 通过
        - 未通过

   增长判据为

   .. math::

      \gamma\,\Delta t_{\mathrm{fit}} \ge 2,\qquad
      \Delta t_{\mathrm{fit}} = 72\,\mathrm{ns}.

   两组都通过独立的传播频率核验。该核验分别拟合两个复信号的实验室系频率，并检查重叠子窗的一致性。所得平均频率为显式 49.088 MHz、EP 48.463 MHz。增长拟合还要求振幅在窗口内至少放大 :math:`e^2` 倍。EP 拟合的幅值增长仅达到 :math:`e^{1.517}` 倍，故表中 EP 斜率只作为本次拟合记录。

   .. figure:: /images/tests/001_poisson/D08_ep_3Draz_uniform/ecdi_archive_pair.png
      :alt: 均匀柱网格上 5 ps 显式和 EP 归档粒子算例的第 4 模诊断
      :align: center
      :width: 720px

      旋转氙测试。5 号探针第 4 模在离子系中经 1 ns 高斯滤波后的振幅，时间窗为 4–76 ns。

   .. rubric:: 运行方式

   编译需要 GNU Fortran、MPI 和双精度 HYPRE。自定义安装目录用 ``HYPRE_INC`` 和 ``HYPRE_LIB`` 指定。冷振荡算例自带初始条件，分析与绘图需要 Python、NumPy、SciPy 和 Matplotlib。

   .. code-block:: bash

      cd tests/001_poisson/test08_ep_uniform/particle
      mkdir -p work
      bash build.sh work/pic_3draz
      python3 run_study.py work/pic_3draz work/study --case cold --ranks 4
      python3 analyze.py work/study --plots

   .. rubric:: 输出文件

   冷振荡测试在 ``work/study`` 下生成 ``cold_summary.csv``、``summary.json`` 和 ``cold_comparison.png``。旋转氙测试的绘图脚本从两组探针记录生成 ``archive_results/ecdi_archive_pair.png``。该图显示振幅，频率与增长率由独立的归档拟合流程给出。

   .. rubric:: 归档粒子测试

   运行归档 ECDI 算例还需要单独取得 ``reflecting/rotating/input_fine`` 归档目录。八个粒子文件（每物种四份）随外部归档提供。将下列路径换成包含 ``manifest.json`` 和 ``output_init_particles_bin`` 的目录。

   .. code-block:: bash

      python3 run_archived_pair.py work/pic_3draz /path/to/input_fine ./archive_results
      python3 plot_ecdi.py ./archive_results

   脚本先检查锁定的清单 SHA-256，再逐个核对清单内的输入文件，然后顺序运行显式和 EP 两个算例，每组四个 MPI 进程。两组输出分别写入 ``archive_results/explicit`` 和 ``archive_results/ep``。各目录的 ``ecdi_modes.csv`` 保存探针的复模态时序和局部等离子体量，``ecdi_patches.csv`` 保存探针几何和采样设置。表中参考运行使用的输入清单 SHA-256 为

   .. code-block:: text

      6e7e803836a25937f022648ab490f09a7c970e92fc5e379f190a32dccb2acf45

.. container:: ap-lang ap-lang-en ap-d08-doc

   .. rubric:: Test Role and Particle Advance

   These two tests check the D08 electrostatic solve coupled to particle motion. The test driver evolves three position and three velocity components per particle. Cell-centred linear weights deposit the particle weights onto a uniform cylindrical mesh. Dividing by each cell's volume gives the number densities. After each particle advance the code deposits both species, solves for the potential, and takes differences to reconstruct the three electric-field components. The same linear weights gather the field. The A01 Boris pusher uses this field and the prescribed static magnetic field. Radial and axial reflections reverse the normal velocity, and the angular seam rotates positions and velocities together.

   The explicit Poisson solve uses a fixed matrix. The semi-implicit effective-potential (EP) solve recomputes its coefficient from the new densities and rebuilds the matrix and HYPRE hierarchy at each step. The schemes share the same loading, deposition, gather and particle advance. MPI partitions the field solve axially. Each rank advances its particle subset, with collective communication for density and potential. See the :doc:`D08 tests </tests/001_poisson/D08_ep_3Draz_uniform>` for the short regression.

   .. rubric:: Electron plasma oscillations

   Use an annulus with radii 25–55 mm, axial length 30 mm and angular span 0.35 rad. Insulate the radial walls, ground the ends and use a periodic angular seam. Cold electrons and mobile protons start from rest, with equilibrium densities of :math:`10^{16}\,\mathrm{m^{-3}}`. Displace the electrons with an axial sine wave of amplitude :math:`10^{-5}` times the axial length. The :math:`8\times24\times16` mesh has eight particles per cell per species. The time steps are set by the continuous cold-plasma angular frequency :math:`\omega_0` at :math:`\omega_0\Delta t \in \{0.2, 1, 1.8, 2.4, 4\}`.

   Fit the frequency to the axial electric-field sine mode and measure the peak full-field RMS relative to its initial value. Each scheme targets about 16 continuum oscillation periods. A run stops early if the RMS exceeds ten times its initial value, and reports its last step and measured peak. Time integration, finite differences and particle interpolation all affect the fitted frequency.

   .. list-table:: Measured cold oscillation frequencies normalized to the continuum value
      :header-rows: 1

      * - :math:`\omega_0\Delta t`
        - Time step (ps)
        - Explicit
        - EP
      * - 0.2
        - 35.44
        - 0.9953
        - 0.9759
      * - 1.0
        - 177.21
        - 1.0388
        - 0.7178
      * - 1.8
        - 318.98
        - 1.2156*
        - 0.4989
      * - 2.4
        - 425.31
        - Stopped (step 3)
        - 0.3964
      * - 4.0
        - 708.84
        - Stopped (step 2)
        - 0.2512

   The asterisk marks a weak fit. The explicit runs stopped at steps 3 and 2 with peak ratios of 19.51 and 92.56, respectively.

   EP completed all five runs. The largest full-field RMS peak was 1.056 times its initial value. The horizontal dotted line on the right marks the stop threshold. The dashed curves on the left show the leapfrog frequencies of the uniform cold model. The open marker denotes a low-quality single-frequency fit. Frequency accuracy decreases at larger EP steps.

   .. figure:: /images/tests/001_poisson/D08_ep_3Draz_uniform/cold_comparison.png
      :alt: Cold-plasma frequencies and peak RMS electric fields across time steps
      :align: center
      :width: 720px

      Cold oscillations. The left panel compares frequencies with the linear model. The right panel shows peak fields and the stop threshold.

   .. rubric:: Electron cyclotron drift instability (ECDI) in the archived rotating xenon annulus

   Run the same particles twice. The inputs correspond to the archived ``explicit_ref_5`` and ``ep_fine_5`` cases, using explicit Poisson and EP (:math:`C_{\rm EP}=4`) field solves, respectively. Both read archived positions and velocities for 147456 electron macroparticles and 147456 xenon-ion macroparticles and use the corresponding species weights. Both use the same :math:`24\times96\times4` uniform cylindrical grid and take 20000 steps of 5 ps to reach 100 ns, recording diagnostics every 0.2 ns.

   The reference radius is 0.25 m, radial width 2.88 mm, arc length at that radius 5.625 mm and axial length 0.256 mm. Apply a 20 mT axial magnetic field and fix the inner and outer electrodes at 0 V and 61.0156357981 V. Use a periodic angular seam, zero normal potential derivative at the ends and specular radial and axial particle reflections. Both schemes solve for the total potential from the signed total charge density with solver tolerance :math:`10^{-7}`.

   Probe 5 covers radii 249.28–250.00 mm and axial positions 128–192 µm. Use the same 4–76 ns window of its fourth azimuthal mode for both runs. Demodulate the azimuthal electric field and ion density in the rotating ion frame, apply a 1 ns Gaussian filter and fit the two signals jointly for frequency and exponential growth. The table reports the observed uniform-grid runs.

   .. list-table:: Joint fits to mode 4
      :header-rows: 1

      * - Quantity
        - Explicit
        - EP
      * - Lab frequency (MHz)
        - 48.998
        - 47.384
      * - Ion-frame frequency (MHz)
        - 5.938
        - 4.323
      * - Fitted slope (:math:`10^7\,\mathrm{s}^{-1}`)
        - 2.987
        - 2.108
      * - Growth (e-folds)
        - 2.151
        - 1.517
      * - Growth criterion
        - Pass
        - Fail

   The growth criterion is

   .. math::

      \gamma\,\Delta t_{\mathrm{fit}} \ge 2,\qquad
      \Delta t_{\mathrm{fit}} = 72\,\mathrm{ns}.

   Both runs pass the independent propagation check, which fits the two complex signals separately in the lab frame and checks consistency across overlapping windows. The mean frequencies are 49.088 MHz for explicit and 48.463 MHz for EP. The growth fit also requires the amplitude to increase by a factor of at least :math:`e^2` over the window. The fitted EP amplitude grows by a factor of :math:`e^{1.517}`. Its slope is reported only as a fit to this record.

   .. figure:: /images/tests/001_poisson/D08_ep_3Draz_uniform/ecdi_archive_pair.png
      :alt: Mode 4 diagnostics for the 5 ps explicit and EP runs with archived particles on the uniform mesh
      :align: center
      :width: 720px

      Rotating xenon. Mode 4 amplitudes at probe 5 over 4–76 ns after Gaussian filtering in the ion frame with a 1 ns width.

   .. rubric:: How To Run

   Build with GNU Fortran, MPI and double-precision HYPRE. Set ``HYPRE_INC`` and ``HYPRE_LIB`` for a custom installation. The cold-oscillation runs generate their own initial conditions. Analysis and plotting use Python, NumPy, SciPy and Matplotlib.

   .. code-block:: bash

      cd tests/001_poisson/test08_ep_uniform/particle
      mkdir -p work
      bash build.sh work/pic_3draz
      python3 run_study.py work/pic_3draz work/study --case cold --ranks 4
      python3 analyze.py work/study --plots

   .. rubric:: Output Files

   The cold tests write ``cold_summary.csv``, ``summary.json`` and ``cold_comparison.png`` in ``work/study``. The xenon plotting script produces ``archive_results/ecdi_archive_pair.png`` from the two probe records. It plots amplitudes. The reported frequencies and growth rates come from the separate archive analysis.

   .. rubric:: Archived Particle Test

   The ECDI pair also requires a separately supplied ``reflecting/rotating/input_fine`` archive. Its eight particle shards (four per species) are distributed separately from this repository. Supply the directory containing ``manifest.json`` and ``output_init_particles_bin``.

   .. code-block:: bash

      python3 run_archived_pair.py work/pic_3draz /path/to/input_fine ./archive_results
      python3 plot_ecdi.py ./archive_results

   The runner verifies the pinned manifest SHA-256 and checks the digest of each listed input. It then runs explicit and EP sequentially on four MPI ranks each. The respective output directories are ``archive_results/explicit`` and ``archive_results/ep``. Each records the complex probe traces and local plasma quantities in ``ecdi_modes.csv``. The ``ecdi_patches.csv`` file records the probe geometry and sampling settings. The input manifest SHA-256 for the reported runs is

   .. code-block:: text

      6e7e803836a25937f022648ab490f09a7c970e92fc5e379f190a32dccb2acf45

.. 2026-12-07 00:18 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 00:21 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 00:26 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 10:06 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 10:39 +08:00 | Zhijun Zhou | edit

.. 2026-12-07 11:31 +08:00 | Zhijun Zhou | edit
.. 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 09:26 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
.. 2026-12-17 13:24 +08:00 | Zhijun Zhou
.. 2026-12-17 14:44 +08:00 | Zhijun Zhou

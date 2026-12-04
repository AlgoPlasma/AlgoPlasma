Python model guide
================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 从输入参数到一条曲线

   以下脚本实现 Zhao 和 Liu 在 `arXiv:2612.01003v1 <https://arxiv.org/abs/2612.01003v1>`__ 中用于首个光脉冲的 AB 和 TS 模型。

   下方下载包解压后，在根目录运行示例。使用 Python 3、NumPy、SciPy；画图另需 Matplotlib。压缩包包含模型源码、算例、基准数据、版本信息和自测用到的文档源文件。在解压后的根目录运行 ``python -m unittest discover -s tests/013_l01_euv`` 即可检验模型与文档。

   用 ``python examples/L01_euv_mask_plasma/build_presets.py --check`` 可从物理输入重算三个预设并核验网页数据。发布时使用 Python 3.12.3、NumPy 1.26.4 和 SciPy 1.11.4。采样坐标、缺测掩码和迭代次数须完全一致；模型输出按各自单位逐格检查。下载包模块中文 README 的「核验已发布的网页预设」表列出了各物理量的绝对和相对容差。

   .. raw:: html

      <a download href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/l01-python.zip">下载 Python 模型、数据与示例</a>

   .. code-block:: python

      import numpy as np
      from L_Physics_Models.L01_EUV_mask_plasma_1Dz import ModelParams, solve_ab, solve_ts

      with np.load("tests/013_l01_euv/reference/benchmarks.npz") as archive:
          z = archive["z_mm"] * 1e-3            # 64 paper cell centers, m
      p = ModelParams()                         # 5 Pa, 100 ns, 1 mJ
      ab = solve_ab(p, z, [p.pulse_width_s])
      ts = solve_ts(p, z, [p.pulse_width_s])
      import matplotlib.pyplot as plt
      for result in (ab, ts):
          plt.plot(z * 1e3, result.fields["ni"][0], label=result.model)
      plt.xlabel("Distance from mask (mm)")
      plt.ylabel("Total ion density (m⁻³)")
      plt.legend()
      plt.show()

   .. rubric:: 两个脚本分别做什么？

   **AB。** 由每个光电离通道的出生率和法向反冲速度求飞行时间。沿直线特征积分，加上分子离子的存活与转化概率，得到密度与带符号通量。对壁面电子用平面反鞘积分；余辉继承开光末态，求冷却及双极扩散。谱平均和鞘积分求逆需要数值求值。

   **TS。** 从同样的出生源出发，随时间推进带电离子的轨迹，由到达给定高度的权重计算密度与流速。电子能量分别考虑气相与壁面出生群。关光后按壁面电荷反转和离子响应分阶段处理；场反馈阶段需要检查迭代状态。

   输入的三个键为 ``pressure_pa``、``pulse_width_s`` 和 ``pulse_energy_j``。时间与高度可以是标量或严格递增的一维数组，范围分别为 0–20 µs 和 0–20 mm。结果矩阵首轴为时间，次轴为高度。``fields`` 返回数值，``units`` 返回单位，``valid`` 给出逐值有效区，``diagnostics`` 给出模型诊断。未闭合或无定义的位置保留 NaN。例如，空分布的速度及三维标量温度没有可解释的数值。

   只改气压时，沿用同一列格心、同一时刻及 1 mJ 光源。下例输出两个离子峰的位置；把它们与互动图的“改变气压”预设比较。需要重算整段余辉时，在仓库或下载包根目录运行 ``python examples/L01_euv_mask_plasma/build_presets.py --case pressure``。

   .. code-block:: python

      higher = solve_ts(ModelParams(pressure_pa=7.5), z, [p.pulse_width_s])
      for result in (ts, higher):
          print(z[np.argmax(result.fields["ni"][0])] * 1e3, "mm")

   开光阶段的离子加速场使用固定时间网格。一个脉冲至少分成 400 个等长区间，每步至多 0.25 ns；积分沿离子轨迹按需计算相邻节点的场。以 5 μs 脉冲为例，单独请求 1 ns，或同时请求 1 和 10 ns，在 1 ns 都得到相同的离子速度。若请求余辉，TS 先计算关光末态。余辉诊断中的 ``ion_response_delay_s`` 从关光时刻起算。要取离子开始响应时的剖面，可向 ``solve_ts`` 传入绝对时刻 ``p.pulse_width_s + ts.diagnostics["ion_response_delay_s"]``，其中 ``ts`` 为含余辉采样的结果。与该时刻相差不超过 1 fs 的采样按同一冻结离子末态处理。

   只要一个采样时刻进入耦合余辉，TS 就在固定的离子和电场时间网格上迭代到 20 µs 周期末。单取一个反馈期时刻也需要整周期波形收敛。请求时刻只决定输出位置。例如在 200 ns 取值时，加取 199 ns，入壁离子计数的时间窗和电子通量使用的电场差分区间都保持一致。两个电场节点之间，电子通量取线性插值的离子通量，加上按该固定步长计算的位移电流项。在节点上取值时，电场差分取截至该节点的时间步。单向入壁通量的统计区间可从 ``wall_time_s`` 读取。

   TS 在反馈期用 ``diagnostics["feedback_status"]`` 标为 ``converged``，同时返回 ``iterations`` 和 ``max_wall_current_relative``。只请求开光数据时，状态为 ``outside_feedback_interval``。无物理解或迭代未收敛时抛出 ``ArithmeticError``。

   如要单独重算 100 ns 的离子密度峰并逐步比较零场、分段冻结场与时变场，见 :doc:`前向计算与独立评分 <diagnostics>`。

   :doc:`所有字段与公式 <formulas>` · :doc:`基准数据与检验 </tests/013_l01_euv/index>`

.. container:: ap-lang ap-lang-en

   These scripts implement the first-pulse AB and TS models in Zhao and Liu, `arXiv:2612.01003v1 <https://arxiv.org/abs/2612.01003v1>`__.

   Extract the source bundle and run the example from its root. Use Python 3, NumPy and SciPy; plotting also requires Matplotlib. The download includes the model scripts, examples, reference data, version information and the documentation sources used by the tests. Run ``python -m unittest discover -s tests/013_l01_euv`` from the extracted root to check the model and documentation.

   Recompute and verify all three presets with ``python examples/L01_euv_mask_plasma/build_presets.py --check``. The published data used Python 3.12.3, NumPy 1.26.4 and SciPy 1.11.4. Coordinates, missing samples and iteration counts must match exactly. The module README in the download lists the absolute and relative tolerances for each physical quantity under “Verify the published web presets.”

   .. raw:: html

      <a download href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/l01-python.zip">Download Python model, data and examples</a>

   .. code-block:: python

      import numpy as np
      from L_Physics_Models.L01_EUV_mask_plasma_1Dz import ModelParams, solve_ab, solve_ts

      with np.load("tests/013_l01_euv/reference/benchmarks.npz") as archive:
          z = archive["z_mm"] * 1e-3            # 64 paper cell centers, m
      p = ModelParams()                         # 5 Pa, 100 ns, 1 mJ
      ab = solve_ab(p, z, [p.pulse_width_s])
      ts = solve_ts(p, z, [p.pulse_width_s])
      import matplotlib.pyplot as plt
      for result in (ab, ts):
          plt.plot(z * 1e3, result.fields["ni"][0], label=result.model)
      plt.xlabel("Distance from mask (mm)")
      plt.ylabel("Total ion density (m⁻³)")
      plt.legend()
      plt.show()

   **AB script.** Compute channel birth rates and ballistic travel times from the recoil spectra. Integrate along characteristics with survival and conversion probabilities for density and signed flux. Wall electrons enter through the planar inverse sheath integral. Carry the illuminated endpoint into the cooling and ambipolar spreading calculation in the afterglow. Spectral averaging and inversion require numerical evaluation.

   **TS script.** Advance the ions born from the same source in the evolving sheath. Accumulate weighted arrivals into density and flux. Compute electron energy moments separately for wall-born and gas-born populations. Charge reversal and ion response select the afterglow closures. Inspect iteration diagnostics during field feedback.

   The three input keys are ``pressure_pa``, ``pulse_width_s``, and ``pulse_energy_j``. Pass scalar or strictly increasing 1-D time and height samples within 0–20 µs and 0–20 mm. Each field has shape (time, height). Use ``fields`` for samples, ``units`` for units, ``valid`` for per-cell support, and ``diagnostics`` for model diagnostics. Undefined values are NaN; a zero particle density has no defined mean drift. Individual species and stages have different moment closures.

   Change only pressure. Keep the same column, time and 1 mJ pulse. The following comparison prints the ion-peak positions for the baseline and pressure presets. Rebuild the full changed-pressure dataset at the bundle or repository root with ``python examples/L01_euv_mask_plasma/build_presets.py --case pressure``.

   .. code-block:: python

      higher = solve_ts(ModelParams(pressure_pa=7.5), z, [p.pulse_width_s])
      for result in (ts, higher):
          print(z[np.argmax(result.fields["ni"][0])] * 1e3, "mm")

   During illumination the ion acceleration field uses a fixed time grid with at least 400 equal intervals per pulse and a step of at most 0.25 ns. The trajectory integrator evaluates neighboring grid nodes as needed. For a 5 μs pulse, sampling at 1 ns gives the same ion velocity whether that time is requested alone or together with 10 ns. An afterglow query first computes the state at switch-off. The afterglow diagnostic ``ion_response_delay_s`` measures time from switch-off. To sample the onset of ion response, pass the absolute time ``p.pulse_width_s + ts.diagnostics["ion_response_delay_s"]`` to ``solve_ts``, using a result ``ts`` that includes an afterglow sample. Samples within 1 fs of that time use the same frozen-ion endpoint.

   Once a requested time enters the coupled afterglow, TS iterates the waveform on the model’s fixed ion and field time grids through the end of the 20 µs period. A single feedback sample therefore requires the same full-period convergence as a time series. The requested times select outputs. At 200 ns, for example, adding a 199 ns sample preserves the ion-arrival counting interval and the electric-field difference used in the electron flux. Between two field nodes, the electron flux uses the linearly sampled ion flux plus the displacement-current contribution from that fixed field step. A value reported at a node uses the field difference over the step ending there. The reported one-way wall flux refers to the internal ion time grid in ``wall_time_s``.

   During field feedback the TS diagnostics report ``feedback_status="converged"``, ``iterations``, and ``max_wall_current_relative``. Illuminated-only calls return ``outside_feedback_interval``. A missing physical root or failed iteration raises ``ArithmeticError``.

   For the independent 100 ns endpoint calculation and the controlled force histories, see :doc:`Forward calculation and independent scoring <diagnostics>`.

   :doc:`Fields and equations <formulas>` · :doc:`Benchmarks and checks </tests/013_l01_euv/index>`

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:39 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:41 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 15:09 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
.. Contributor: Yinjian Zhao (赵隐剑), Codex-assisted 2026-12-03 16:17 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:17 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 19:35 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:02 +0800

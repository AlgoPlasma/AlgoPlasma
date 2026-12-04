Three-dimensional PIC reference
================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 三维模拟中，一条剖面取自哪里？

   以下模拟设置和采样区域对应 Zhao 和 Liu 的 `arXiv:2612.01003v1 <https://arxiv.org/abs/2612.01003v1>`__ 第二节。

   我们基于 AlgoPlasma 搭建了三维 PIC 模拟，采用静电粒子网格法和蒙特卡洛碰撞（PIC–MCC）。计算盒沿光束短轴、长轴、掩模法向的长度分别是 20、120、20 mm。网格为 96 × 384 × 64，法向从掩模旁的 0.0811 mm 逐步变粗。氢气初始为 5 Pa、300 K，初始电子与离子密度均为零。13.5 nm、1 mJ 的矩形脉冲从上壁向掩模传播，持续 100 ns；反射率 0.65，直接光发射产额 0.02，发射电子温度 3 eV。光斑沿短轴的高斯半高全宽为 10 mm，沿长轴的照射宽度为 110 mm。模拟追踪电子、三种正离子及中性 H，包含光电离、电子碰撞和分子离子转化。

   掩模是初始无净电荷的浮置金属，尺寸 17.5 × 117.5 mm，周边间隙 1.25 mm。上壁接地。周边间隙允许粒子逃逸，对电势施加零法向导数。撞击金属的离子中性化，电子按 Ru 总产额模型反射和二次发射。此算例关闭了体复合。理论比较段终点允许粒子进出，体源延伸至 40 mm；TS 余辉的外缘场条件与粒子边界要分别理解。

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/geometry.png
      :alt: PIC 三维坐标、接地壁及理论的扩展体源
      :width: 440px

   下图显示 10、100、200 ns 的中心切片。虚线标出诊断柱在每个切面上的横向范围。切片取跨越对称面的两层平均，论文剖面则在每个高度上对 7.917 < x < 12.083 mm、50 < y < 70 mm 的矩形按单元面积平均；离子平均速度为这一矩形的平均通量除以平均密度。

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/slices.png
      :alt: 九幅带诊断范围的密度及电势截面

   两个节点共用 64 个 MPI 进程，每个进程 12 个 OpenMP 线程。五周期运行覆盖 100 µs，耗时 28.17 h。三模型对照取从中性气体开始的第一个周期。全中央柱有 64 个非均匀高度、35 个采样时刻；粒子数不足时，速度和温度使用有效性掩码。

   **从速度矩取电子温度。** 主剖面先在中央截面合并粒子速度矩，再扣除整个截面的平均漂移，得到 :math:`T_{\rm col}`。补充检验先扣除每格的局部漂移，再按电子数平均，得到 :math:`T_{\rm cell}`。两者之差包含单元平均速度在横截面上的方差。论文的温度误差再沿高度按 PIC 电子密度乘以单元与窗口的重叠厚度加权。比较速度或温度要求每个采样单元内相应物种的有效粒子数至少为 10。

   **从粒子到达事件取壁面负荷。** 入壁数通量取 4.167 × 20 mm² 中央掩模区域内的入射粒子权重，除以面积和 50 ns 计数窗口。正号表示到达金属。网页剖面的法向通量以朝向气体为正。:doc:`入壁通量与局部漂移的对照 <diagnostics>`

   :doc:`数据校验与下载 </tests/013_l01_euv/index>`

.. container:: ap-lang ap-lang-en

   .. rubric:: From a three-dimensional box to one diagnostic column

   Simulation settings and sampling regions follow Section II of Zhao and Liu, `arXiv:2612.01003v1 <https://arxiv.org/abs/2612.01003v1>`__.

   We built the three-dimensional PIC simulation on AlgoPlasma, using the electrostatic particle-in-cell method with Monte Carlo collisions (PIC–MCC). The box spans 20 × 120 × 20 mm along the short beam axis, long beam axis and mask normal. The mesh has 96 × 384 × 64 cells, with a normal spacing of 0.0811 mm next to the mask. Hydrogen starts at 5 Pa and 300 K with zero charged-particle density. A rectangular 13.5 nm, 1 mJ pulse enters from the upper wall for 100 ns. The mask reflects a fraction 0.65 of the light and emits 0.02 electrons per incident photon at 3 eV. The beam has a Gaussian 10 mm full width at half maximum along its short axis and a 110 mm illuminated width along its long axis. Electron collisions, gas photoionization and molecular-ion conversion couple electrons, three positive ions and neutral H.

   An initially uncharged floating metal mask measures 17.5 × 117.5 mm with 1.25 mm perimeter gaps. The upper wall is grounded. The perimeter gap permits escape and imposes a zero normal potential gradient. Ions neutralize at solid surfaces. Incident electrons can reflect or generate secondaries according to the Ru yield model. Volume recombination is disabled. In the theory particles may cross the comparison height, with a volumetric source up to 40 mm. The TS afterglow outer electric-field condition is distinct from this particle boundary.

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/geometry.png
      :alt: PIC box axes, grounded wall and extended theoretical source
      :width: 440px

   The cuts below average the two layers bracketing each symmetry plane. Dashed lines indicate the transverse extent of the diagnostic column. At each height the paper averages over 7.917 < x < 12.083 mm and 50 < y < 70 mm using cell areas. Mean ion velocity is the ratio of the averaged flux to the averaged density.

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/slices.png
      :alt: Density and potential at three times with diagnostic intervals

   Two nodes ran 64 MPI ranks with 12 OpenMP threads per rank. Five periods covered 100 µs in 28.17 h; model comparisons use the first period from neutral initial conditions. The full column contains 64 stretched-grid heights and 35 sampled times. Particle-count masks apply to velocities and temperatures.

   **Temperature from velocity moments.** The main profile pools velocity moments over the central aperture before subtracting the mean drift to obtain :math:`T_{\rm col}`. The companion estimate :math:`T_{\rm cell}` removes each cell's drift before density-weighted averaging. Their difference includes the transverse variation of cell mean velocities. The reported temperature error along the column then weights by PIC electron density and the thickness of each cell inside the chosen window. Velocity and temperature comparisons require an effective species count of at least ten in each sampled cell.

   **Ion arrivals at the mask.** The incident count is the particle weight reaching the central 4.167 × 20 mm² aperture in each 50 ns window. Divide by area and duration for the one-way incident flux, positive into the metal. Profile fluxes on the interactive page are positive into the gas. :doc:`Compare incident flux and local drift <diagnostics>`

   :doc:`Reference data and checks </tests/013_l01_euv/index>`

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:37 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:47 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:29 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:41 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

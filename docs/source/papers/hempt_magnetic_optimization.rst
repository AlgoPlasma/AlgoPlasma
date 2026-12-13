.. _magnetic-design-with-python-and-femm-python-femm:

Magnetic design with Python and FEMM
====================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh"><span class="ap-lang-zh">中文</span><span class="ap-lang-en">Chinese</span></button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 用 Python 和 FEMM 自动优化磁路

   **对应论文**　Zhaoyan Tian, Yinjian Zhao, Tongyu Li, and Daren Yu. *An Automated Framework for Magnetic-Circuit Optimization of HEMPT Based on Magnetic Separatrix Metrics and Differential Evolution* (2026). `arXiv:2612.12410 <https://arxiv.org/abs/2612.12410>`__

   **原始算法与脚本** 田兆彦（Zhaoyan Tian）

   **AlgoPlasma 入库整理与文档** 赵隐剑（Yinjian Zhao）

   .. rubric:: 从一次磁场计算到自动寻优

   给定磁环尺寸，有限元软件 FEMM 可以算出磁场。如果希望磁场具有特定形状，又该怎样选尺寸？这套脚本用 Python 接管反复试算的过程。优化器给出一组尺寸，Python 通过 FEMM 5 的接口 ``pyfemm-qt`` 建模、求解并读取磁场，再把计算得到的指标返回给优化器，供它选择下一批尺寸。 `FEMM 的 Python 接口 <https://www.femm.info/doku/doku.php?id=pyfemm-qt>`__

   这里以高效率多级等离子体推力器（High-Efficiency Multistage Plasma Thruster，HEMPT）为例。这类电推力器在放电通道外布置磁化方向交替的永磁环，形成多级尖点磁场，帮助约束电子、促进推进剂电离。本例保留三级磁路，只改变最靠近出口的磁环轮廓，研究怎样使出口磁分界线更平坦，同时让末级通道主体区的磁场保持以轴向为主。 `HEMPT 磁路与工作原理 <https://doi.org/10.1002/ctpp.201900199>`__

.. container:: ap-lang ap-lang-en

   **Paper**　Zhaoyan Tian, Yinjian Zhao, Tongyu Li, and Daren Yu. *An Automated Framework for Magnetic-Circuit Optimization of HEMPT Based on Magnetic Separatrix Metrics and Differential Evolution* (2026). `arXiv:2612.12410 <https://arxiv.org/abs/2612.12410>`__

   **Original algorithm and scripts** Zhaoyan Tian

   **AlgoPlasma integration and documentation** Yinjian Zhao

   .. rubric:: From a field calculation to an automated design search

   Given a set of magnet dimensions, the finite-element program FEMM can compute the field. How should those dimensions be chosen to produce a desired field shape? Here the optimizer proposes dimensions, and Python uses the FEMM 5 interface, ``pyfemm-qt``, to build and solve each model and read out its field. Python returns a score and a constraint value to the optimizer, which then selects the next designs to evaluate. `FEMM Python interface <https://www.femm.info/doku/doku.php?id=pyfemm-qt>`__

   The example is a high-efficiency multistage plasma thruster (HEMPT). Permanent-magnet rings with alternating magnetization surround its discharge channel. The resulting magnetic cusps help confine electrons and promote propellant ionization. In this three-stage design, only the profile of the magnet nearest the exit varies. The aim is to flatten the exit magnetic separatrix while keeping the field predominantly axial in the body of the final stage. `HEMPT magnetic circuit and operating principle <https://doi.org/10.1002/ctpp.201900199>`__

.. image:: figures/hempt_terminal_magnet.png
   :alt: Dimensions of the stepped and trapezoidal terminal magnets in axial cross section
   :width: 100%

.. container:: ap-lang ap-lang-zh

   图 1（对应预印本图 4）。左图用台阶长度和剩余厚度描述出口端切口，右图用斜面两端的厚度和轴向位置描述梯形轮廓。虚线为未切削磁环的外缘。

   .. rubric:: 自动寻优的四个步骤

   #. **确定哪些尺寸可变。** 为图中的尺寸指定范围和步长，得到候选几何。先计算未切削磁环作为比较基准，再从允许的尺寸组合中选出一批初始构型。
   #. **对每个构型求磁场。** Python 将磁环轮廓、材料和边界条件送入 FEMM，求解二维轴对称静磁场。程序先用粗网格定位出口附近的轴上磁零点，再在该处加密网格重新求解，为追踪分界线提供起点。
   #. **把磁场变成评价指标。** 从轴上磁零点沿径向追踪同一条零磁通分支，直到通道半径。整条分界线（含轴点）的轴向跨度 :math:`H=\max z-\min z` 越小，分界线越平坦，即使弯曲出现在中段也能反映出来。程序同时计算末级主体区内径向磁场能量占比 :math:`J_{\rm body}`，要求它低于 1%。
   #. **根据评价产生下一代。** 差分进化利用当前种群中候选尺寸的差异，经变异和交叉产生新组合，再重复求场和评价。选择时优先保留满足约束的构型，在可行构型中比较 :math:`H`。搜索收敛或达到代数上限后，程序汇总已评价的可行构型，给出其中跨度最小者及其尺寸。

   同样的流程可以用于其他轴对称磁路。例如，设计一组产生均匀轴向磁场的线圈时，可把线圈间距和电流作为设计变量，把工作区内 :math:`B_z` 相对目标值的均方误差作为评价指标。相应地替换几何与激励、场采样和评分函数，就可以沿用 FEMM 求解和迭代搜索的思路。

.. container:: ap-lang ap-lang-en

   Figure 1 (see Fig. 4 of the preprint). The step is specified by its length and remaining thickness. The trapezoid is specified by the thicknesses and axial positions at the two ends of the slope. Dashed lines mark the outer edge of the uncut magnet.

   .. rubric:: Four steps in the optimization

   #. **Define the design variables.** Assign a range and an increment to each dimension in the figure. Evaluate the uncut magnet as a reference and draw an initial population from the admissible geometries.
   #. **Solve the field for each candidate.** Python passes the magnet profile, materials and boundary conditions to FEMM for a two-dimensional axisymmetric magnetostatic solve. A coarse mesh locates the on-axis magnetic null near the exit. A second solve refines the mesh around the null to locate the starting point for the trace.
   #. **Score the field.** Follow the same zero-flux branch radially from the null to the channel radius. Its axial span, :math:`H=\max z-\min z`, includes the axis point and captures a bend even if it occurs midway along the trace. A flatter separatrix gives a smaller span. The radial fraction of the magnetic energy in the body of the final stage, :math:`J_{\rm body}`, must also stay below 1%.
   #. **Generate the next population.** Differential evolution uses differences between candidate dimensions, then mutation and crossover, to propose new combinations. Repeat the field solve and scoring for each trial. Selection favors feasible candidates and compares their spans. At convergence or the generation limit, the program reports the smallest span among the feasible candidates evaluated and the dimensions that produced it.

   The same approach can be applied to other axisymmetric magnetic circuits. For example, to design coils for a uniform axial field, vary the coil spacing and current and score the mean squared deviation of :math:`B_z` from its target over a working region. Adapt the geometry, excitation, sampling region and scoring function, then use the same sequence of FEMM solves and search updates.

.. _hempt-separatrix-comparison:

.. container:: ap-lang ap-lang-zh

   .. rubric:: 优化前后的出口磁分界线

.. container:: ap-lang ap-lang-en

   .. rubric:: Exit separatrix before and after optimization

.. image:: figures/hempt_exit_separatrix_comparison.png
   :alt: Exit separatrices in the r–z plane for the uncut, stepped and trapezoidal magnets, with field maps above
   :width: 100%

.. container:: ap-lang ap-lang-zh

   **图 2** （对应预印本图 12）。上排对比未切削磁环 (a) 和优化梯形磁环 (b) 的磁场强度与磁力线。下图 (c) 放大出口附近的分界线，竖虚线标出通道出口（:math:`z=46` mm）。沿横轴看每条曲线所跨的宽度，就是分界线的轴向跨度 :math:`H`。

   灰色虚线是未切削基准（:math:`H=1.057365` mm）。蓝色实线对应台阶型（11、3.5 mm），跨度减至 0.607997 mm；红色点划线对应梯形（4、2、2、30 mm），跨度进一步减至 0.449941 mm。原稿中两个优化构型均满足 :math:`J_{\rm body}<0.01`，相对基准的跨度分别减少 42.50% 和 57.45%。

.. container:: ap-lang ap-lang-en

   **Figure 2** (see Fig. 12 of the preprint). Panels (a) and (b) compare the field magnitude and field lines for the uncut and optimized trapezoidal magnets. Panel (c) enlarges the exit region. The vertical dashed line marks the channel exit at :math:`z=46` mm. The horizontal extent of each curve is its axial span :math:`H`.

   The uncut baseline (gray dashed) spans 1.057365 mm. The stepped design (blue solid, 11 and 3.5 mm) spans 0.607997 mm, and the trapezoidal design (red dash-dot, 4, 2, 2 and 30 mm) spans 0.449941 mm. Both optimized designs satisfied :math:`J_{\rm body}<0.01` in the manuscript calculations, reducing the span by 42.50% and 57.45% relative to the baseline, respectively.

.. container:: ap-lang ap-lang-zh

   .. rubric:: 如何使用代码

   `下载源码与中英文 README <../_static/papers/hempt_magnetic_optimization.zip>`__ · :download:`查看入口脚本 run.py <../../../paper_supplements/hempt_magnetic_optimization/run.py>`

   解压后进入含 ``run.py`` 的目录。安装 ``requirements.txt`` 中的数值库即可运行 ``preview``，检查几何是否有效。``solve`` 和 ``optimize`` 还需要 Linux 或 WSL 下的 FEMM 5 headless 及配套的 Python 绑定，安装步骤见包内中文 README。

.. container:: ap-lang ap-lang-en

   .. rubric:: Using the code

   `Download the source and bilingual README <../_static/papers/hempt_magnetic_optimization.zip>`__ · :download:`View the entry script run.py <../../../paper_supplements/hempt_magnetic_optimization/run.py>`

   Unzip the package and enter the directory containing ``run.py``. Install the numerical libraries in ``requirements.txt`` to run the geometry check with ``preview``. For ``solve`` and ``optimize``, follow the bundled README to set up FEMM 5 headless and its matching Python binding on Linux or WSL.

.. code-block:: bash

   python run.py trapezoid preview
   python run.py trapezoid solve --variables 4 2 2 30 --output output/trapezoid-example
   python run.py trapezoid optimize --seed 42 --searches 1 --population 5 --max-generations 1 --workers 2

.. container:: ap-lang ap-lang-zh

   三条命令依次预检梯形构型、计算一个指定磁环、运行一代小规模搜索。第二条中的四个数对应图 1 中的 :math:`t_{\rm up}, t_{\rm exit}, s_{\rm start}, s_{\rm end}`，单位均为 mm。到指定的输出目录查看 ``separatrix_metrics.json`` 中的跨度和 ``diagnostics.json`` 中的 ``J_body``。第三条在本次运行的 ``summary.json`` 中记录最佳已评价可行构型，可增大 ``--max-generations`` 继续探索更多组合。

   **软件引用**　D. C. Meeker，*Finite Element Method Magnetics*，版本 5.0.20261021（2026）。 `FEMM 发布记录 <https://github.com/dcm3c/femm-qt/releases/tag/v5.0.20261021>`__

.. container:: ap-lang ap-lang-en

   These commands check the trapezoidal geometries, solve one specified magnet and run a small one-generation search. The four dimensions in the second command correspond to the labels in Fig. 1, :math:`t_{\rm up}, t_{\rm exit}, s_{\rm start}, s_{\rm end}`, in mm. In its output directory, read the span from ``separatrix_metrics.json`` and ``J_body`` from ``diagnostics.json``. The search records the best feasible candidate evaluated in ``summary.json``. Increase ``--max-generations`` for a longer search.

   **Software reference**　D. C. Meeker, *Finite Element Method Magnetics*, version 5.0.20261021 (2026). `FEMM release <https://github.com/dcm3c/femm-qt/releases/tag/v5.0.20261021>`__

.. Contributor: Codex (supplement preparation), 2026-12-07 12:22 +0800
.. Contributor: Codex (method overview and supplement credits), 2026-12-07 12:44 +0800
.. Contributor: Codex (FEMM software citation), 2026-12-07 12:52 +0800
.. Contributor: Codex (manuscript separatrix comparison), 2026-12-07 13:02 +0800

.. 2026-12-09 13:33 +08:00 | Yinjian Zhao (Codex-assisted)

.. 2026-12-09 13:52 +08:00 | Yinjian Zhao (Codex-assisted)

.. 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted)

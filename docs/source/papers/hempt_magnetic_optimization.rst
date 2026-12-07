HEMPT magnetic-circuit optimization · HEMPT 磁路优化
====================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-zh

   .. rubric:: 如何让出口磁分界线更平坦？

   改变三级 HEMPT 的末级磁环形状，用 FEMM 求轴对称静磁场。从出口附近的轴上磁零点向外追踪同一条零磁通分界线，以整条线（含轴点）的轴向跨度 :math:`H=\max z-\min z` 衡量平坦度。在主体区径向磁场能量占比 :math:`J_{\rm body}<0.01` 的构型中，搜索更小的 :math:`H`。

   `下载 Python 源码和使用说明 <../_static/papers/hempt_magnetic_optimization.zip>`__ · :download:`入口脚本 run.py <../../../paper_supplements/hempt_magnetic_optimization/run.py>`

.. container:: ap-lang ap-lang-en

   .. rubric:: How flat is the exit magnetic separatrix?

   Vary the terminal magnet of a three-stage HEMPT and solve the axisymmetric magnetostatic field with FEMM. Starting at the on-axis magnetic null near the exit, follow the same zero-flux branch out to the channel radius. Search for a smaller axial span :math:`H=\max z-\min z` (including the axis point) while keeping the radial fraction of the magnetic energy in the channel body below 0.01.

   `Download the Python source and guide <../_static/papers/hempt_magnetic_optimization.zip>`__ · :download:`Entry script run.py <../../../paper_supplements/hempt_magnetic_optimization/run.py>`

.. image:: figures/hempt_terminal_magnet.png
   :alt: Cross sections and dimensions of the step-shaped and trapezoidal terminal magnets
   :width: 100%

.. container:: ap-lang ap-lang-zh

   早期论文稿图 4。左图台阶型的输入顺序为 ``Ls ts``；右图梯形型为 ``t_up t_exit s_start s_end``，单位均为 mm。

   .. rubric:: 使用与拓展

   解压后进入含 ``run.py`` 的目录。按中文 README 安装数值依赖即可预检几何。后两条命令还需要 Linux 或 WSL 下的 FEMM 5 headless 和配套的 Python TCP 绑定。

.. container:: ap-lang ap-lang-en

   Figure 4 from the earlier manuscript. The step profile (left) takes ``Ls ts``; the trapezoid (right) takes ``t_up t_exit s_start s_end``, all in mm.

   .. rubric:: Run and extend

   Unzip the package and enter the directory containing ``run.py``. Install the numerical dependencies listed in the README to preview the geometry. The solve and optimization commands also require FEMM 5 headless and its matching Python TCP binding on Linux or WSL.

.. code-block:: bash

   python run.py step preview
   python run.py trapezoid solve --variables 4 2 2 30 --output output/trapezoid-example
   python run.py step optimize --seed 42 --searches 1 --population 5 --max-generations 1 --workers 2

.. container:: ap-lang ap-lang-zh

   第二条命令把分界线坐标和跨度写入 ``separatrix_points.csv`` 和 ``separatrix_metrics.json``，主体区约束值见 ``diagnostics.json``。第三条命令运行一代差分进化，最优已评价可行构型见本次运行的 ``summary.json``。更换磁环轮廓时改对应构型的 ``geometry.py``，调整主体区约束时改 ``common/physics_constraints.py``。包内 README 给出了基准构型和参考数值。

   **引用 AlgoPlasma**　Y. Zhao 等，*AlgoPlasma: Open algorithms for plasma modeling*，SoftwareX 36 (2026), 103176。`DOI <https://doi.org/10.1016/j.softx.2026.103176>`__

.. container:: ap-lang ap-lang-en

   The second command writes the separatrix coordinates and span to ``separatrix_points.csv`` and ``separatrix_metrics.json``, and the body-field metric to ``diagnostics.json``. The third runs one generation of differential evolution and reports the best evaluated feasible design in ``summary.json``. Edit the corresponding ``geometry.py`` to change the terminal profile, or ``common/physics_constraints.py`` to change the body-field constraint. The bundled README lists the baseline and reference values.

   **Cite AlgoPlasma**　Y. Zhao et al., *AlgoPlasma: Open algorithms for plasma modeling*, SoftwareX 36 (2026), 103176. `DOI <https://doi.org/10.1016/j.softx.2026.103176>`__

.. Contributor: Codex (supplement preparation), 2026-12-07 12:22 +0800

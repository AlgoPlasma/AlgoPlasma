:tocdepth: 1

.. _g03-acceptance-tests:

.. rst-class:: ap-g03

G03_DSMC Validation
============================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. raw:: html

   <style>
     .g03-sections {display:flex; flex-wrap:wrap; gap:.25rem 1.3rem; margin:0 0 1.25rem; border-bottom:1px solid #cad7da}
     .g03-sections a {padding:.55rem .1rem; border-bottom:3px solid transparent; text-decoration:none; font-weight:600}
     .g03-sections a[aria-current] {color:#095b68; border-color:#14818e}
     .ap-g03 details {margin:.65rem 0 1.15rem; border-left:3px solid #bfced5; padding:.2rem 0 .2rem .85rem}
     .ap-g03 summary {cursor:pointer; color:#115e72; font-weight:600; line-height:1.55}
     .ap-g03 summary {display:flex; align-items:baseline; gap:.45rem; list-style:none}
     .ap-g03 summary::before {content:"▸"; flex:none}
     .ap-g03 details[open] > summary::before {content:"▾"}
     .ap-g03 > section > h3 + p:has(.download), .ap-g03 p:has(> .download:only-child) {margin:0; font-size:.85em}
     .ap-g03 > section, .ap-g03 > section > span:first-child {scroll-margin-top:14rem}
     .ap-g03 details[open] > summary {margin-bottom:.85rem}
     @media screen {
       .ap-g03.g03-linked > section:not(.g03-current), .ap-g03.g03-linked > section > h2 {display:none}
     }
     @media print {.g03-sections {display:none}}
   </style>
   <nav class="g03-sections" aria-label="G03 validation">
     <a href="#modular-validation"><span class="ap-lang ap-lang-zh">模块化验证</span><span class="ap-lang ap-lang-en">Modular validation</span></a>
     <a href="#full-neutral-flow-validation-without-pic"><span class="ap-lang ap-lang-zh">无 PIC 完整流程验证</span><span class="ap-lang ap-lang-en">Full flow without PIC</span></a>
   </nav>
   <script>
     document.addEventListener("DOMContentLoaded", function () {
       const nav = document.querySelector(".g03-sections");
       const root = nav.closest(".ap-g03");
       const links = Array.from(nav.querySelectorAll("a"));
       const sections = links.map(link => document.getElementById(link.hash.slice(1)));
       if (!root || sections.includes(null)) return;
       // Keep the shared footer outside the two switchable sections.
       const credits = root.querySelector(".g03-contributors");
       if (credits) root.append(credits);
       function select() {
         const target = document.getElementById(location.hash.slice(1));
         const index = Math.max(0, sections.findIndex(section => section.contains(target)));
         sections.forEach((section, i) => {
           section.classList.toggle("g03-current", i === index);
           if (i === index) links[i].setAttribute("aria-current", "location");
           else links[i].removeAttribute("aria-current");
         });
         root.classList.add("g03-linked");
         if (!target || !sections[index].contains(target)) return;
         const details = target.closest("details");
         if (details) details.open = true;
         if (target === sections[index] || (target.parentElement === sections[index] && target.tagName === "SPAN")) {
           root.scrollIntoView();
         } else {
           target.scrollIntoView();
         }
       }
       window.addEventListener("hashchange", select);
       window.addEventListener("load", () => {
         if (location.hash) requestAnimationFrame(select);
       });
       select();
     });
   </script>

.. _g03-modular:

Modular validation
--------------------------------------------------------------

.. _g03-custom-runs:

.. container:: ap-lang ap-lang-zh

   **8 组独立检查，6 组弛豫回归。** 在仓库根目录运行默认的模块化验证，或在命令末尾加组名（如 ``models``）单独检查。

.. container:: ap-lang ap-lang-en

   **Eight component checks and six relaxation regressions.** Run the default modular checks from the repository root or append a group name such as ``models``.

.. code-block:: bash

   bash tests/009_collision/G03_DSMC/run.sh

.. container:: ap-lang ap-lang-zh

   依赖 Bash、C++20、Python 3、NumPy 和 Matplotlib 3.6+。输出见测试目录 ``results/``。
   模型推导见 :doc:`碰撞理论 </rst_files/G_Collision/G03_DSMC/fundamentals>`，接口见 :doc:`源码指南 </rst_files/G_Collision/G03_DSMC/implementation>`。

.. container:: ap-lang ap-lang-en

   Requires Bash, C++20, Python 3, NumPy and Matplotlib 3.6+. Outputs are in ``results/``.
   See :doc:`Theory </rst_files/G_Collision/G03_DSMC/fundamentals>` and :doc:`Source Guide </rst_files/G_Collision/G03_DSMC/implementation>`.

Verification Scope
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   前四组检查碰撞核、散射方向、柱坐标几何和随机抽样，后四组检查完整碰撞步中的守恒、事件率、复现和异常回滚。

.. container:: ap-lang ap-lang-en

   The first four groups cover kernels, scattering, cylindrical geometry and sampling. The next four check conservation, event rates, replay and rollback in a full collision step.

.. raw:: html

   <details><summary><span class="ap-lang ap-lang-zh">展开 8 组检查的公式与判据</span>
   <span class="ap-lang ap-lang-en">Equations and criteria for all eight groups</span></summary>

.. _g03-validation-fundamentals:

.. _g03-validation-rate:

.. _g03-validation-calibration:

.. _g03-validation-configuration:

.. _g03-validation-model:

.. rubric:: 1. models — collision kernels and property calibration

.. container:: ap-lang ap-lang-zh

   **测试目的：** 确认给定气体参数后，库计算的碰撞核和参考黏度符合 HS/VHS/VSS 的定义，
   为后续事件率计算提供正确物性。重点发现核的指数、归一化、参考质量或直径与黏度换算中的错误。

.. container:: ap-lang ap-lang-en

   **Purpose:** verify HS/VHS/VSS kernels and reference viscosity for given gas parameters.
   These checks target wrong exponents, normalization, reference mass and diameter–viscosity conversion.

.. container:: ap-lang ap-lang-zh

   **对应源码：** ``cpp/test_models.cpp`` 的 ``models()``。

.. container:: ap-lang ap-lang-en

   **Source:** ``models()`` in ``cpp/test_models.cpp``.

.. container:: ap-lang ap-lang-zh

   对 HS、VHS、VSS，在 :math:`g=10^{-3},30,500,5000\,\mathrm{m/s}`
   处按 Bird 截面公式独立计算 :math:`\sigma(g)g`，与模型返回值比较，相对容差为 :math:`3\times10^{-14}`。
   同时检查抽查值不超过区间上界、VHS 在 :math:`\omega=1/2` 时恢复 HS、
   :math:`\omega=1` 时碰撞核为常数，以及零相对速率分支。
   在两倍参考温度下，对 Maxwell 相对速率分布做 Simpson 积分，
   与解析热平均比较，相对容差为 :math:`2\times10^{-9}`。

.. container:: ap-lang ap-lang-en

   For HS, VHS and VSS, independently evaluate Bird's formula for :math:`\sigma(g)g` at
   :math:`g=10^{-3},30,500,5000\,\mathrm{m/s}` with relative tolerance :math:`3\times10^{-14}`.
   Check the interval majorant, the HS limit :math:`\omega=1/2`, the constant-kernel case :math:`\omega=1`, and zero relative speed.
   At twice the reference temperature, compare Simpson integration over a Maxwell relative-speed distribution with the analytic thermal mean, using relative tolerance :math:`2\times10^{-9}`.

.. container:: ap-lang ap-lang-zh

   标定部分检查直径与黏度的往返换算、直径加倍后黏度变为四分之一，
   并独立对照 HS 黏度闭式公式，避免往返换算共享同一错误。
   非法质量、权重、温度、指数、角参数和物种信息应抛出异常。

.. container:: ap-lang ap-lang-en

   Calibration checks diameter–viscosity round trips, the factor-of-four viscosity change when diameter doubles, and the independent HS viscosity formula.
   Invalid masses, weights, temperatures, exponents, angular parameters and species data must throw exceptions.

.. _g03-validation-scattering:

.. rubric:: 2. scattering — elastic angular sampling

.. container:: ap-lang ap-lang-zh

   **测试目的：** 确认一次已接受的碰撞保持相对速率，并按指定角分布产生碰后方向。
   角分布决定动量与能量在方向之间的转移，需要独立核对前后向偏向和方位对称性；
   只检查相对速率无法发现这些方向抽样错误。

.. container:: ap-lang ap-lang-en

   **Purpose:** verify that accepted collisions preserve relative speed and sample the specified outgoing angular distribution.
   Angular statistics independently check forward/backward bias and azimuthal symmetry.

.. container:: ap-lang ap-lang-zh

   **对应源码：** ``cpp/test_models.cpp`` 的 ``scattering()``。

.. container:: ap-lang ap-lang-en

   **Source:** ``scattering()`` in ``cpp/test_models.cpp``.

.. container:: ap-lang ap-lang-zh

   固定入射相对速度，对 :math:`\alpha=1,1.4,2.5` 各抽样 60000 次。
   逐次检查相对速率守恒；令 :math:`\chi` 为相对速度的散射偏转角、:math:`\xi=\cos\chi`，
   再将样本统计与解析目标比较：

.. container:: ap-lang ap-lang-en

   Fix the incoming relative velocity and sample 60000 events for each :math:`\alpha=1,1.4,2.5`.
   Check relative-speed conservation for every event. With deflection angle :math:`\chi` and :math:`\xi=\cos\chi`, compare against

.. math::

   \langle\xi\rangle=\frac{\alpha-1}{\alpha+1},\qquad
   \langle\xi^2\rangle=1-\frac{4\alpha}{(\alpha+1)(\alpha+2)},\qquad
   P(\xi\lt0)=2^{-\alpha}.

.. container:: ap-lang ap-lang-zh

   统计偏差须在六个理论标准误差内；横向分量的均值应接近零，检查方位对称性。
   另覆盖坐标轴附近的入射方向、零相对速度，以及 :math:`\alpha=1` 与各向同性散射的逐样本一致性。
   这组检查同时约束散射角的分布和方向基底的构造。

.. container:: ap-lang ap-lang-en

   Statistical deviations must lie within six theoretical standard errors. Transverse means check azimuthal symmetry.
   Other cases cover directions near coordinate axes, zero relative velocity, and sample-by-sample agreement with isotropic scattering at :math:`\alpha=1`.

.. _g03-validation-cells:

.. rubric:: 3. geometry — nonuniform cylindrical cells

.. container:: ap-lang ap-lang-zh

   **测试目的：** 确认参与配对的粒子属于正确单元，碰撞频率使用真实单元体积，
   相对速度在共同基底下计算。体积错误会改变事件率，归属或基底错误会使错误的粒子对或相对速率进入碰撞。

.. container:: ap-lang ap-lang-en

   **Purpose:** ensure the correct particles, physical cell volumes and common-frame relative velocities enter collision calculations.
   Wrong volumes change event rates; wrong locations or bases change the candidate pairs and speeds.

.. container:: ap-lang ap-lang-zh

   **对应源码：** ``cpp/test_geometry.cpp`` 的 ``geometry()``。

.. container:: ap-lang ap-lang-en

   **Source:** ``geometry()`` in ``cpp/test_geometry.cpp``.

.. container:: ap-lang ap-lang-zh

   构造 :math:`2\times3\times2` 个非均匀单元，逐个核对编号、中心点归属和积分体积

.. container:: ap-lang ap-lang-en

   Construct :math:`2\times3\times2` nonuniform cells and verify IDs, center locations and integrated volumes:

.. math::

   V_c=\frac{r_+^2-r_-^2}{2}(\theta_+-\theta_-)(z_+-z_-).

.. container:: ap-lang ap-lang-zh

   所有体积求和须等于整个圆柱体积。另检查内部面归属、径向与轴向上边界、
   角向周期接缝、多圈绕回、非周期扇区，以及轴线上保留给定方位角的约定。
   局部速度转到全局后再转回，应恢复原向量；不同方位角处的相同径向分量
   应得到相应的全局相对速度。这能发现直接相减不同局部基底分量的接入错误。

.. container:: ap-lang ap-lang-en

   The volumes must sum to the full cylindrical volume. Check internal faces, radial/axial upper boundaries,
   periodic angular seams, multiple revolutions, nonperiodic sectors and the specified azimuth convention on the axis.
   Local-to-global-to-local conversion must recover the velocity. Equal radial components at different azimuths must produce the correct global relative velocity.

.. _g03-validation-random:

.. rubric:: 4. random — stream keys, sampling endpoints and index frequencies

.. container:: ap-lang ap-lang-zh

   **测试目的：** 检查随机键组合能区分字段与用途，再确认实数端点和整数索引的抽样约定及索引的等概率性。
   索引偏差会使部分粒子更频繁地被选中；端点错误可能引起越界或对数等待时间计算异常。

.. container:: ap-lang ap-lang-en

   **Purpose:** check that key composition distinguishes fields and purposes, then verify real-number endpoints and equal-probability integer indices.
   These checks constrain selection bias, out-of-range indexing and logarithmic waiting-time errors.

.. container:: ap-lang ap-lang-zh

   **对应源码：** ``cpp/test_geometry.cpp`` 的 ``random_sampling()``。

.. container:: ap-lang ap-lang-en

   **Source:** ``random_sampling()`` in ``cpp/test_geometry.cpp``.

.. container:: ap-lang ap-lang-zh

   抽查 200000 次，确认两种实数抽样分别落在 :math:`[0,1)` 与 :math:`(0,1)`。
   对 :math:`n=1,3,7,17,1000` 各抽取 200000 个索引，
   检查范围 :math:`[0,n)`，并按二项分布的理论方差检验每个索引的频数。
   非二次幂的范围用于检查整数映射的偏差。
   相同随机键还须逐次复现，并覆盖大整数范围和空范围异常。
   键组合回归比较交换 ``seed`` 与 ``step``、不同运行中各自令 ``seed=step``、
   逐一修改单个字段以及更换抽样用途后的序列，要求这些指定组合产生不同序列，防止字段混合退化为重复随机流。

.. container:: ap-lang ap-lang-en

   Check 200000 draws in each of :math:`[0,1)` and :math:`(0,1)`.
   For each :math:`n=1,3,7,17,1000`, draw 200000 indices in :math:`[0,n)` and compare frequencies using binomial variance.
   Non-power-of-two ranges test integer mapping. Also check identical random-key replay, large integer ranges and empty-range exceptions.
   Key-composition regressions compare sequences after swapping ``seed`` and ``step``, using different runs with ``seed=step``,
   changing each field separately and changing sampling purposes. These specified combinations must produce different sequences,
   guarding against key mixing that collapses distinct tasks onto repeated streams.

.. _g03-validation-implementation:

.. rubric:: 5. conservation — multicell conservation and reports

.. container:: ap-lang ap-lang-zh

   **测试目的：** 确认单次弹性碰撞的守恒性质在经过坐标变换、多单元调度和多步写回后仍成立。
   它检查完整调用链是否引入动量或能量漂移，并核对事件报告中的计数和守恒量。

.. container:: ap-lang ap-lang-en

   **Purpose:** verify that coordinate transforms, multicell scheduling and repeated velocity commits retain elastic momentum and energy conservation,
   and that event reports agree with the actual evolution.

.. container:: ap-lang ap-lang-zh

   **对应源码：** ``cpp/test_stepper.cpp`` 的 ``conservation()``。

.. container:: ap-lang ap-lang-en

   **Source:** ``conservation()`` in ``cpp/test_stepper.cpp``.

.. container:: ap-lang ap-lang-zh

   对三种模型与两种调度，分别让 128 个粒子在八个非均匀单元内碰撞 48 步。
   初态叠加 :math:`10^6\,\mathrm{m/s}` 的共同漂移，热速度分量的标准差为 :math:`250\,\mathrm{m/s}`。
   总残差以扣除固定漂移后的热运动尺度归一化，容差为 :math:`2\times10^{-8}`；
   这样可避免很大的整体动能掩盖热运动误差。

.. container:: ap-lang ap-lang-en

   For all three models and both schedules, evolve 128 particles in eight nonuniform cells for 48 steps.
   The initial state combines a common drift of :math:`10^6\,\mathrm{m/s}` and thermal standard deviation :math:`250\,\mathrm{m/s}`.
   Normalize residuals by the thermal scale after subtracting the fixed drift; tolerance :math:`2\times10^{-8}` prevents bulk kinetic energy from hiding thermal errors.

.. container:: ap-lang ap-lang-zh

   逐事件另核对二体动量、动能，确认两个粒子不同，并检查连续时钟的时刻顺序；
   逐单元计数之和须与整步报告一致。粒子 ID、物种、位置和原数组顺序保持原值。

.. container:: ap-lang ap-lang-en

   Per-event checks cover two-body invariants, distinct partners and ordered continuous-clock times.
   Per-cell counts must sum to the step report. IDs, species, positions and original array order remain unchanged.

.. _g03-validation-algorithm:

.. rubric:: 6. schedules — counts, pairs and acceptance rates

.. container:: ap-lang ap-lang-zh

   **测试目的：** 确认物理碰撞率被正确转换为事件数量、等待时间和选对概率。
   碰撞次数过多或过少仍可能满足动量与能量守恒，因此这里直接检查是否出现多碰、少碰或带偏选对。

.. container:: ap-lang ap-lang-en

   **Purpose:** verify that physical collision rates become correct candidate counts, waiting times and pair probabilities.
   Conservation alone cannot detect too many or too few collision events.

.. container:: ap-lang ap-lang-zh

   **对应源码：** ``cpp/test_stepper.cpp`` 的 ``schedules()``。

.. container:: ap-lang ap-lang-en

   **Source:** ``schedules()`` in ``cpp/test_stepper.cpp``.

.. container:: ap-lang ap-lang-zh

   先用八个粒子和 :math:`\omega=1` 的常数碰撞核，使所有候选都被接受。
   分别令期望候选数 :math:`A=0.2,3.7`，各重复 20000 个种子，检查

.. container:: ap-lang ap-lang-en

   Use eight particles and a constant kernel (:math:`\omega=1`) so every candidate is accepted.
   For expected counts :math:`A=0.2,3.7`, repeat 20000 seeds and check

.. math::

   \begin{aligned}
   \mathbb E[N_c]&=A,\qquad f=A-\lfloor A\rfloor,\\
   \operatorname{Var}(N_c)&=
   \begin{cases}
   f(1-f),&\text{rounded NTC},\\
   A,&\text{continuous clock},
   \end{cases}.
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   NTC 的计数只应落在 :math:`\lfloor A\rfloor` 和 :math:`\lceil A\rceil`。
   连续时钟还检查前半步没有候选的概率 :math:`e^{-A/2}`。
   28 个无序粒子对的抽中频数应均匀，以核对选对过程。

.. container:: ap-lang ap-lang-en

   NTC counts must be :math:`\lfloor A\rfloor` or :math:`\lceil A\rceil`.
   For the continuous clock, also check probability :math:`e^{-A/2}` of no candidate in the first half-step.
   The 28 unordered pairs must be selected uniformly.

.. container:: ap-lang ap-lang-zh

   随后对三种模型各取四粒子初态，将候选数限制到零或一次，使接受前的速度保持初值。
   将实际接受频率与独立求和的精确期望比较：

.. container:: ap-lang ap-lang-en

   For each model, use a four-particle initial state and limit candidate counts to zero or one, so velocities before acceptance remain at their initial values.
   Compare the observed acceptance rate with the independently summed exact expectation:

.. math::

   \mathbb E[N_{\mathrm{accepted}}]
   =\frac{W\Delta t}{V}\sum_{i\lt j}K(g_{ij}).

.. container:: ap-lang ap-lang-zh

   这一步同时检查权重、体积、相对速率与接受概率是否正确进入碰撞频率。

.. container:: ap-lang ap-lang-en

   This simultaneously checks weight, volume, relative speed and acceptance probability in the physical collision rate.

.. _g03-validation-particles:

.. rubric:: 7. replay — reordering and commit range

.. container:: ap-lang ap-lang-zh

   **测试目的：** 确认同一物理初态与随机键在粒子重排或日志限长后得到相同结果，
   并保证只修改传入子区间的粒子。可发现随机流误绑数组下标、日志分支扰动随机序列或速度写回位置错误。

.. container:: ap-lang ap-lang-en

   **Purpose:** verify identical physical results under storage reordering or bounded logging, and restrict writes to the supplied subrange.
   These checks detect random streams bound to array indices, logging-dependent random draws and incorrect write-back indices.

.. container:: ap-lang ap-lang-zh

   **对应源码：** ``cpp/test_stepper.cpp`` 的 ``replay()``。

.. container:: ap-lang ap-lang-en

   **Source:** ``replay()`` in ``cpp/test_stepper.cpp``.

.. container:: ap-lang ap-lang-zh

   在相同随机键下打乱 96 个粒子的存储顺序，计算后按 ID 对齐，速度须逐位相同，
   候选数与接受数也须一致。将事件日志限为一条后，物理结果应保持相同。
   另外检查空数组、单粒子、零时间步、零候选及带符号零分量。
   传入 ``span`` 子区间时，只有该区间参与计算与写回，前后保护粒子保持原值。

.. container:: ap-lang ap-lang-en

   Shuffle 96 particles under the same random key, then align by ID: velocities must be bitwise identical and counts must match.
   Limit the event log to one record and require unchanged physical results.
   Also cover empty arrays, one particle, zero time step, zero candidates and signed-zero components.
   For a ``span`` subrange, guard particles before and after the range retain their original values.

.. rubric:: 8. errors — exceptions and whole-step rollback

.. container:: ap-lang ap-lang-zh

   **测试目的：** 确认非法输入或计算中途失败时，调用程序得到明确异常且保有完整原状态。
   特别检查后续单元失败时，前面单元的计算结果也不会留下部分更新，以便调用程序安全处理失败。

.. container:: ap-lang ap-lang-en

   **Purpose:** report invalid inputs or mid-step failures clearly while preserving the complete original state.
   A later-cell failure must also roll back earlier cells.

.. container:: ap-lang ap-lang-zh

   **对应源码：** ``cpp/test_stepper.cpp`` 的 ``errors()``。

.. container:: ap-lang ap-lang-en

   **Source:** ``errors()`` in ``cpp/test_stepper.cpp``.

.. container:: ap-lang ap-lang-zh

   分别注入重复 ID、未知物种、域外位置、非有限速度、非法时间步和非法选项，
   要求抛出异常且粒子状态逐位保持原值。
   再构造两个单元：第一单元已经发生碰撞，第二单元触发单元或整步候选预算上限。
   失败后两个单元的原始粒子都应保持原值；同一工作区随后仍须能执行合法步骤。

.. container:: ap-lang ap-lang-en

   Inject duplicate IDs, unknown species, out-of-domain positions, nonfinite velocities, invalid time steps and invalid options.
   Require exceptions and bitwise unchanged particle state. Then allow a first cell to collide before a second cell exceeds a cell or step candidate budget.
   Both original cells must remain unchanged after failure, and the same workspace must subsequently execute a valid step.

.. raw:: html

   </details>

.. _g03-relaxation-example:

Relaxation Results
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   **弛豫测试。** HS、VHS、VSS 分别采用随机舍入 NTC 和碰撞时钟法。初始粒子沿同一轴反向运动。
   下图展示 VSS 的方向能量份额趋近 1/3、轴向峰度趋近 3 的过程。后 100 µs 的时间均值相对误差均须在 1% 以内。

.. container:: ap-lang ap-lang-en

   **Relaxation.** Test HS, VHS and VSS with randomized-rounding NTC and the collision clock. Two beams start along opposite directions.
   For VSS below, directional energy fractions approach 1/3 and x kurtosis approaches 3. Both late means over the final 100 µs must be within 1% of their targets.

.. figure:: /images/tests/009_collision/G03_DSMC/relaxation.png
   :width: 100%
   :alt: VSS relaxation with NTC over 200 microseconds: directional energy fractions above, x-component kurtosis below. The shaded region marks the averaging interval from 100 to 200 microseconds.

.. raw:: html

   <details><summary><span class="ap-lang ap-lang-zh">弛豫初值、统计量和回归条件</span>
   <span class="ap-lang ap-lang-en">Initial state, observables and regression criteria</span></summary>

.. _g03-current-examples:

.. rubric:: 1. Initial conditions and parameters

.. container:: ap-lang ap-lang-zh

   **测试目的：** 将物性、候选调度、散射和写回连成多步计算，检查各向异性初态的
   二阶与四阶统计量是否趋向 Maxwell 平衡目标，同时保持总动量与总能量。

.. container:: ap-lang ap-lang-en

   **Purpose:** combine properties, scheduling, scattering and commit over many steps, checking second- and fourth-order relaxation toward Maxwell equilibrium while conserving momentum and energy.

.. container:: ap-lang ap-lang-zh

   **对应源码：** ``examples/relaxation.cpp``；``--check`` 同时执行全程守恒和后期均值检查。

.. container:: ap-lang ap-lang-en

   **Source:** ``examples/relaxation.cpp``; ``--check`` verifies both full-trajectory conservation and late-time means.

.. container:: ap-lang ap-lang-zh

   粒子位置固定在单个柱坐标单元内，只演化速度。
   初始全局速度等量取 :math:`(v_0,0,0)` 与 :math:`(-v_0,0,0)`，
   :math:`v_0=\sqrt{3k_BT_0/m}`，:math:`T_0=300\,\mathrm K`。
   三种模型与两种调度各运行一次，每组默认使用 16384 个粒子、2000 步、随机种子 42。
   :math:`\Delta t=10^{-7}\,\mathrm s`，总时长 :math:`200\,\mu\mathrm s`；
   :math:`n=10^{21}\,\mathrm{m^{-3}}`，:math:`d_{\mathrm{ref}}=4\times10^{-10}\,\mathrm m`；
   VHS/VSS 的 :math:`\omega=0.81`，VSS 的 :math:`\alpha=1.4`，权重按 :math:`W=nV/N` 设置。
   粒子数用于减小统计涨落，支持下述 1% 相对误差检查。

.. container:: ap-lang ap-lang-en

   Hold positions fixed in one cylindrical cell and evolve velocities only.
   Equal populations start at :math:`(v_0,0,0)` and :math:`(-v_0,0,0)`, with :math:`v_0=\sqrt{3k_BT_0/m}` and :math:`T_0=300\,\mathrm K`.
   Run each model/schedule once with 16384 particles, 2000 steps and seed 42.
   Use :math:`\Delta t=10^{-7}\,\mathrm s` (total :math:`200\,\mu\mathrm s`), :math:`n=10^{21}\,\mathrm{m^{-3}}`, and :math:`d_{\mathrm{ref}}=4\times10^{-10}\,\mathrm m`.
   VHS/VSS use :math:`\omega=0.81`; VSS uses :math:`\alpha=1.4`; set :math:`W=nV/N`.
   The particle count reduces fluctuations sufficiently for the 1% mean-equilibrium checks below.

.. rubric:: 2. Figure and interpretation

.. container:: ap-lang ap-lang-zh

   图中展示 VSS + 随机舍入 NTC 的一次计算。
   令 :math:`\mathbf c_i=\mathbf v_i-\overline{\mathbf v}`，两个纵轴分别为

.. container:: ap-lang ap-lang-en

   The figure shows VSS with randomized-rounding NTC. With :math:`\mathbf c_i=\mathbf v_i-\overline{\mathbf v}`, the two ordinates are

.. math::

   F_a=\frac{\sum_i c_{i,a}^2}{\sum_i|\mathbf c_i|^2},\quad a\in\{x,y,z\},
   \qquad
   \kappa_x=\frac{\langle c_x^4\rangle}{\langle c_x^2\rangle^2}.

.. container:: ap-lang ap-lang-zh

   这里的尖括号表示同一时刻对粒子的平均。

.. container:: ap-lang ap-lang-en

   Angle brackets here mean a particle average at one instant.

.. container:: ap-lang ap-lang-zh

   1. 横轴为物理时间，终点 :math:`200\,\mu\mathrm s` 对应第 2000 步。
   2. 上图的方向能量份额从 :math:`(1,0,0)` 趋近各 :math:`1/3`；下图的峰度从 1 趋近 3。
      两个目标分别检验方向能量均分和速度分布的四阶统计特征。
   3. 灰色区域标出 :math:`100\text{–}200\,\mu\mathrm s` 的取平均区间。
      曲线保留逐步输出的统计涨落；图内 ``Late mean`` 标注该区间的时间均值。

.. container:: ap-lang ap-lang-en

   1. Physical time ends at :math:`200\,\mu\mathrm s`, step 2000.
   2. Directional energy fractions evolve from :math:`(1,0,0)` toward :math:`1/3` each; x kurtosis evolves from 1 toward 3.
      These targets test energy isotropy and the fourth-order distribution statistic.
   3. The shaded :math:`100\text{–}200\,\mu\mathrm s` interval supplies the time averages labelled ``Late mean``.
      Curves retain all instantaneous fluctuations.

.. rubric:: 3. Automated regression criteria

.. container:: ap-lang ap-lang-zh

   对后半程 :math:`(100,200]\,\mu\mathrm s` 的 1000 个等间隔输出取时间均值，
   即第 1001–2000 步。对每个时刻先计算 :math:`F_a` 和 :math:`\kappa_x`，再求均值：

.. container:: ap-lang ap-lang-en

   Average 1000 equally spaced outputs in :math:`(100,200]\,\mu\mathrm s`, steps 1001–2000.
   Compute :math:`F_a` and :math:`\kappa_x` at each instant first, then take their time means:

.. math::

   \overline h=\frac1M\sum_{j=1}^{M}h(t_j),
   \qquad h\in\{F_x,F_y,F_z,\kappa_x\},\quad M=1000.

.. container:: ap-lang ap-lang-zh

   三个方向采用最大的相对误差，峰度采用相对目标 3 的误差，统一要求

.. container:: ap-lang ap-lang-en

   Use the largest directional relative error and the kurtosis error relative to 3, with the same tolerance:

.. math::

   \begin{aligned}
   \varepsilon_F
   &=\max_{a\in\{x,y,z\}}\frac{|\overline{F_a}-1/3|}{1/3}\leq10^{-2},\\
   \varepsilon_\kappa
   &=\frac{|\overline{\kappa_x}-3|}{3}\leq10^{-2}.
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   两项均须通过，用于检查后期均值与平衡目标的一致性。
   固定使用后半程采样，避免按某个瞬时末态的涨落决定结果；自选步数时沿用同一取样规则。

.. container:: ap-lang ap-lang-en

   Both conditions must pass. The fixed second-half window checks consistency of late-time means with equilibrium targets;
   custom step counts use the same sampling rule.

.. container:: ap-lang ap-lang-zh

   数值守恒单独逐步检查：温度相对变化 :math:`|T/T_0-1|` 和
   归一化平均速度变化 :math:`|\overline{\mathbf v}-\overline{\mathbf v}_0|/v_0`
   全程均须不超过 :math:`10^{-10}`。任一检查失败，程序返回非零状态。

.. container:: ap-lang ap-lang-en

   Check numerical conservation separately at every step: :math:`|T/T_0-1|` and
   :math:`|\overline{\mathbf v}-\overline{\mathbf v}_0|/v_0` must remain at or below :math:`10^{-10}`.
   Any failed check returns a nonzero process status.

.. container:: ap-lang ap-lang-zh

   ``summary.csv`` 同时保留末态值、后期时间均值、两项相对误差及全程最大守恒误差；
   ``run.log`` 记录检查结果。空间输运和输运系数需相应算例。

.. container:: ap-lang ap-lang-en

   ``summary.csv`` retains endpoint values, late-time means, both relative errors and maximum conservation residuals;
   ``run.log`` records the checks. Spatial transport and transport coefficients require their own cases.

.. raw:: html

   </details>

.. _g03-xenon-a1:

Full neutral-flow validation without PIC
--------------------------------------------------------------

.. container:: ap-lang ap-lang-zh

   **300 K 环形氙冷流**　采用 `Boccelli 等（2021） <https://doi.org/10.2514/1.B38346>`__ 图 2 的几何，和图 3 首行的冷阳极结果对比。
   通道长 25 mm，半径 35–50 mm。阳极全环面以 5 mg/s、零漂移供气，阳极和固壁均作 300 K 漫反射。

.. container:: ap-lang ap-lang-en

   **Annular Xe cold flow at 300 K.** The geometry and reference profiles follow Figs. 2 and 3 (first row) of `Boccelli et al. (2021) <https://doi.org/10.2514/1.B38346>`__.
   The 25 mm channel spans radii 35–50 mm. The entire anode supplies 5 mg/s at zero drift. All walls, including the anode, reflect diffusely at 300 K.

.. container:: ap-lang ap-lang-zh

   **文献设置。** SPARTA 采用 280 × 280 格和 1 µs 步长，Intel i5 单核计算约 15 分钟。稳态时约有 15 万个模拟粒子，作者未给出宏粒子权重。

   **本组设置。** 每组用 8 个 AMD EPYC 9754 核心（8 MPI 进程，每进程 1 线程）。70 mm × 70 mm 计算域划分为 140 × 140 个碰撞与统计格（0.5 mm），其中 15,100 个为气相格。定位格 0.05 mm，步长 0.2 µs，每个宏粒子代表 10¹¹ 个氙原子，随机种子为 341291。

   每步先推进粒子，处理反射和逸出，再完成跨区迁移和注入，最后逐格调用 G03 碰撞核。FM 保留壁面反射，关闭气相碰撞。原计算每 250 步保存一次检查点，仓库算例按同一间隔在线统计。

.. container:: ap-lang ap-lang-en

   **Published setup.** SPARTA used 280 × 280 cells and a 1 µs step. Each case took about 15 minutes on one Intel i5 core. The authors report roughly 150,000 particles at steady state and give no particle weight.

   **Present setup.** Each case uses eight AMD EPYC 9754 cores (8 MPI ranks, one thread each). The 70 mm × 70 mm domain has 140 × 140 collision and sampling cells (0.5 mm), including 15,100 gas cells. Position cells are 0.05 mm wide. Each step spans 0.2 µs and each simulated particle represents 10¹¹ Xe atoms. The seed is 341291.

   Each step advances the particles, handles reflection and escape, migrates and injects particles, then calls G03 in each gas cell. FM keeps wall reflection and disables gas collisions. The original runs saved checkpoints every 250 steps. The repository test samples in memory at the same interval.

.. container:: ap-lang ap-lang-zh

   **稳态与计时。** 四组都从空域开始，计算至 5 ms。4–5 ms 内，每组域内粒子总数的峰谷差均小于该组均值的 0.4%，通道出口平均净流率为 4.996–5.007 mg/s，与供气量接近。按这两项指标，四组在最后 1 ms 均已基本达到统计稳态。

   表中 ω 为黏度指数，α 为散射参数。单步耗时取最后 20 个时间窗的求解总用时除以 5,000 步，不含启动、检查点读写和导出。

.. container:: ap-lang ap-lang-en

   **Steady state and timing.** All four runs started empty and reached 5 ms. Between 4 and 5 ms the peak-to-peak inventory range was below 0.4% of the mean in each case. Mean net channel outflow was 4.996–5.007 mg/s, close to the supply rate. Both measures indicate approximate statistical steady state over the final millisecond.

   In the table, ω is the viscosity exponent and α is the scattering parameter. Time per step is the measured solver time over the last 20 windows divided by 5,000 steps, excluding startup, checkpoint I/O and export.

.. container:: ap-lang ap-lang-zh

   .. csv-table::
      :header-rows: 1
      :delim: |
      :widths: auto

      模型|ω|α|参考直径 / nm|稳态单步耗时 / ms
      文献|0.85|1.44|0.565000|—
      FM|—|—|—|4.59
      HS|0.50|1.00|0.489351|9.44
      VHS|0.85|1.00|0.573233|9.50
      VSS|0.85|1.44|0.565000|9.48

.. container:: ap-lang ap-lang-en

   .. csv-table::
      :header-rows: 1
      :delim: |
      :widths: auto

      Model|ω|α|Reference diameter (nm)|Steady-state time per step (ms)
      Paper|0.85|1.44|0.565000|—
      FM|—|—|—|4.59
      HS|0.50|1.00|0.489351|9.44
      VHS|0.85|1.00|0.573233|9.50
      VSS|0.85|1.44|0.565000|9.48

.. container:: ap-lang ap-lang-zh

   VSS 参数取自文献。HS、VHS 的参考直径按三种模型在 273.15 K 下剪切黏度相同的条件换算。

.. container:: ap-lang ap-lang-en

   VSS parameters follow the paper. The HS and VHS reference diameters match the VSS shear viscosity at 273.15 K.

.. raw:: html

   <details><summary><span class="ap-lang ap-lang-zh">碰撞截面与参考直径的换算</span>
   <span class="ap-lang ap-lang-en">Cross sections and reference diameters</span></summary>

.. container:: ap-lang ap-lang-zh

   **参数来源。** 文献给出变软球（VSS）的参考直径 0.565 nm、参考温度 273.15 K、
   黏度指数 :math:`\omega=0.85` 和散射参数 :math:`\alpha=1.44`。
   硬球（HS）和变硬球（VHS）是本组增加的对照。为了让三者在参考温度下描述同一氙气剪切黏度，
   先用 VSS 参数求出 :math:`\mu_*=2.11116\times10^{-5}` Pa·s，再按各自的角度与速率权重反求直径。
   取氙原子质量 :math:`m=2.1801714\times10^{-25}` kg，:math:`k_B` 为玻尔兹曼常数，星号表示参考状态。

.. container:: ap-lang ap-lang-en

   **Calibration.** The paper specifies variable soft sphere (VSS) parameters of 0.565 nm, 273.15 K,
   viscosity exponent :math:`\omega=0.85` and angular parameter :math:`\alpha=1.44`.
   Hard sphere (HS) and variable hard sphere (VHS) are additional controls.
   With :math:`m=2.1801714\times10^{-25}` kg, VSS gives :math:`\mu_*=2.11116\times10^{-5}` Pa·s.
   Inverting the model-specific angular and speed weights matches this viscosity at the reference temperature (star). Here :math:`k_B` is the Boltzmann constant.

.. math::

   C(\omega,\alpha)=\frac{5(\alpha+1)(\alpha+2)}
   {4\alpha(5-2\omega)(7-2\omega)}, \qquad
   \mu_*=\frac{C}{d_*^2}\sqrt{\frac{m k_B T_*}{\pi}} .

.. math::

   d_{*,i}=d_{*,\mathrm{VSS}}\sqrt{\frac{C_i}{C_\mathrm{VSS}}},\qquad
   g_*=\sqrt{4 k_B T_*/m}=263.04\ \mathrm{m/s} .

.. math::

   \sigma(g)=\frac{\pi d_*^2}{\Gamma(5/2-\omega)}
   \left(\frac{g_*}{g}\right)^{2\omega-1},\qquad
   \cos\chi=2U^{1/\alpha}-1 .

.. container:: ap-lang ap-lang-zh

   这里 :math:`g` 为原子对相对速率，:math:`\chi` 为相对速度的偏转角，:math:`\Gamma` 为伽马函数，:math:`U` 在 (0,1) 上均匀分布。HS 截面恒定，VHS 与 VSS 均随 :math:`g^{-0.70}` 变化。
   HS、VHS 各向同性散射，VSS 更偏向小角度。

.. container:: ap-lang ap-lang-en

   Here :math:`g` is relative speed, :math:`\chi` is the deflection angle of the relative velocity, :math:`\Gamma` is the gamma function and :math:`U` is uniform on (0,1). HS has constant cross section. VHS and VSS scale as :math:`g^{-0.70}`.
   HS and VHS scatter isotropically, while VSS favours smaller angles.

.. raw:: html

   </details>

Comparison
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. figure:: /images/tests/009_collision/G03_DSMC/xe_flow_contours.png
   :width: 100%
   :alt: Density contours from the paper and four simulations. Gaussian width 1 mm applies only to the displayed simulation contours.

.. container:: ap-lang ap-lang-zh

   **等密度线。** 黑实线按文献图 3 读数重绘。橙色虚线取 4.05–5.00 ms 的 20 帧平均密度。

.. container:: ap-lang ap-lang-en

   **Density contours.** Black lines trace the published contours in Fig. 3. Orange dashes show mean density from 20 snapshots at 4.05–5.00 ms.

.. figure:: /images/tests/009_collision/G03_DSMC/xe_flow_profiles.png
   :width: 100%
   :alt: Mid-radius density and mean axial velocity with signed simulation minus reference values below.

.. container:: ap-lang ap-lang-zh

   **中径密度与轴速。** 取半径 42.5 mm，横坐标零点为通道出口。沿轴向每 2 mm 分别统计数密度和轴向通量，用通量除以密度得到平均轴向速度。

.. container:: ap-lang ap-lang-en

   **Mid-radius profiles.** At a radius of 42.5 mm the horizontal origin marks the channel exit. In each 2 mm axial bin, divide the pooled axial flux by the pooled density to obtain mean axial velocity.

Velocity distributions
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. figure:: /images/tests/009_collision/G03_DSMC/xe_flow_distributions.png
   :width: 100%
   :alt: Pre- and post-collision VSS distributions in four regions. Columns show axial, radial and azimuthal velocities. Each percentage gives the negative fraction.

.. container:: ap-lang ap-lang-zh

   **四个区域的速度分布。** 蓝实线为碰前，橙虚线为碰后。每格左上角标出该速度分量为负的样本占比。轴向以向下游为正，径向以远离旋转轴为正。

.. container:: ap-lang ap-lang-en

   **Velocity distributions in four regions.** Blue solid curves show both collision partners before scattering and orange dashes after. Percentages indicate the negative fraction of each component. Downstream and radially outward are positive.

.. container:: ap-lang ap-lang-zh

   **通道内（第一行）。** 碰撞把部分径向和周向动能转到轴向，正、反两个方向的速度分布都展宽。反向粒子占比由 31.3% 增至 32.1%，但碰撞对的总动量守恒，同一批原子的平均轴向速度仍为 60.8 m/s。

.. container:: ap-lang ap-lang-en

   **Channel (row 1).** Some radial and azimuthal kinetic energy transfers to axial motion. The distribution broadens in both directions and the negative fraction rises from 31.3% to 32.1%. Pair momentum is conserved, so the same atoms retain a mean axial velocity of 60.8 m/s.

Momentum and transport
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   **羽流平均轴向速度为什么升高？** 气相碰撞改变了哪些粒子会撞壁，以及它们撞壁时的速度。壁面随后与气体交换轴向动量，交换方式取决于壁面朝向。

   - **通道内外圆柱侧壁** 的轴向是切向。漫反射后的平均轴向速度接近零，反向粒子平均获得轴向动量，正向粒子平均损失轴向动量。
   - **阳极和出口内、外唇口端面** 垂直于轴向，面向下游。反向粒子撞上这些端面后，轴向速度由负变正。

.. container:: ap-lang ap-lang-en

   **Why is the plume faster?** Gas collisions change which atoms reach the walls and their incident velocities. The axial momentum exchanged with a wall depends on its orientation.

   - **Inner and outer cylindrical walls.** Axial motion is tangential. The mean axial velocity after diffuse reflection is near zero. Reverse arrivals gain axial momentum on average and forward arrivals lose it.
   - **Anode and both exit lip faces.** These planes face downstream, perpendicular to the axis. Reverse arrivals leave with positive axial velocity.

.. container:: ap-lang ap-lang-zh

   4–5 ms 内，**反向粒子入射到壁面时的平均轴向速度** 从 FM 的 −110.1 m/s 变为 VSS 的 −113.8 m/s。反向撞壁次数略减，气体却多获得 35.34 nN·s。正向撞壁次数减少，气体又少损失 45.97 nN·s。

   壁面给气体的净轴向冲量合计增加 **81.31 nN·s**。其中 **66.40 nN·s 来自通道外侧壁吸收的轴向动量减少**。在相同的羽流体积内，20 帧平均的轴向总动量增加 1.7%，平均数密度却下降 6.2%。用总动量除以气体总质量，得到的平均轴向速度由 156.7 升至 169.9 m/s。

.. container:: ap-lang ap-lang-en

   Over 4–5 ms, **the mean axial velocity of reverse-moving particles immediately before wall impact** changed from −110.1 m/s in FM to −113.8 m/s in VSS. Slightly fewer reverse impacts delivered 35.34 nN·s more to the gas. Fewer forward impacts reduced losses by 45.97 nN·s.

   The walls supplied **81.31 nN·s** more net axial impulse. The outer channel wall alone absorbed **66.40 nN·s less**. Over 20 snapshots in the same plume volume, mean axial momentum rose by 1.7% while mean number density fell by 6.2%. Dividing pooled axial momentum by pooled gas mass gives a velocity increase from 156.7 to 169.9 m/s.

.. raw:: html

   <details><summary><span class="ap-lang ap-lang-zh">按壁面和三个开口核对轴向动量</span>
   <span class="ap-lang ap-lang-en">Axial momentum by wall and opening</span></summary>

.. container:: ap-lang ap-lang-zh

   按壁面分解同一笔 81.31 nN·s，阳极贡献 +11.31，内、外唇口端面分别为 +3.52、+1.85，内、外圆柱侧壁分别为 −1.77、+66.40。外侧壁仍在吸收气体动量，吸收量由 682.65 降至 616.25 nN·s。

   以向下游为正，VSS 比 FM 多注入 1.31 nN·s，域内储存动量的首尾增量多出 3.68 nN·s。这部分仍留在域内，所以三个开口合计多带走 **1.31 + 81.31 − 3.68 = 78.94 nN·s**，其中下游 +91.50，径向 −12.56，上游外环为零。

.. container:: ap-lang ap-lang-en

   The same 81.31 nN·s splits by surface into +11.31 at the anode, +3.52 and +1.85 at the inner and outer lip faces, and −1.77 and +66.40 at the inner and outer channel walls. The outer wall still absorbed momentum, down from 682.65 to 616.25 nN·s.

   With downstream positive, VSS injected 1.31 nN·s more than FM. The change in stored momentum was 3.68 nN·s greater. That portion stayed inside the domain. The openings carried away **1.31 + 81.31 − 3.68 = 78.94 nN·s** more, split into +91.50 downstream, −12.56 radially and zero upstream.

.. raw:: html

   </details>

.. _g03-plume-asymmetry:

.. container:: g03-plume-transport

   .. container:: ap-lang ap-lang-zh

      **为什么碰撞会扩大羽流内外侧的密度差？** 在出口下游 10–15 mm 处，比较内侧（半径 25–35 mm）和外侧（50–60 mm）两个环带。0.5 mm 主算例中，从 FM 到 VSS，内侧数密度升高 1.4%，外侧降低 14.2%。内外密度比从 1.08 升至 1.28，主要因为外侧密度下降。

   .. container:: ap-lang ap-lang-en

      **Why do collisions increase the density contrast across the plume?** Compare the inner (25–35 mm radius) and outer (50–60 mm) bands 10–15 mm downstream of the exit. In the 0.5 mm runs, switching from FM to VSS raised the inner number density by 1.4% and lowered the outer density by 14.2%. The inner-to-outer ratio rose from 1.08 to 1.28, mainly because the outer density fell.

   .. container:: ap-lang ap-lang-zh

      **在通道出口，粒子向外运动的偏向减弱。** 带有周向速度的粒子即使沿直线飞行，越过离轴最近点后也会由向内转为向外。碰撞可以让已经向外飞的粒子重新转向内侧。独立的 0.25 mm 轨迹统计显示，在向下游穿过出口的粒子中，径向速度为负的比例从 FM 的 45.8% 升至 VSS 的 47.5%。

      **离开出口后，更多粒子能越过内缘。** 有些粒子虽向内飞，但周向速度较大，原本只会从半径 35 mm 的内缘旁擦过。碰撞改变了飞行方向，使其中一部分粒子得以进入内侧羽流。

      **密度还取决于粒子停留多久。** 在这组细网格轨迹中，粒子进入内侧环带的次数增加了 8.8%，足以抵消平均停留时间缩短 6.1% 的影响。外侧环带的进入次数减少了 5.7%，平均停留时间又缩短了 8.6%，两者共同降低了外侧密度。

   .. container:: ap-lang ap-lang-en

      **The outward bias weakens at the channel exit.** An atom with an azimuthal velocity component can switch from inward to outward motion as it passes its closest point to the axis, even on a straight path. Scattering can redirect an outward-moving atom inward. In a separate 0.25 mm run for each model, the share of downstream exit crossings with negative radial velocity rose from 45.8% in FM to 47.5% in VSS.

      **More atoms reach the inner plume after leaving the channel.** Some inward-moving atoms have enough azimuthal speed to skim past the inner edge at a radius of 35 mm. A collision can redirect them across that edge.

      **Density also depends on residence time.** In the fine-grid trajectories, 8.8% more entries into the inner band offset a 6.1% drop in mean visit time. The outer band saw 5.7% fewer entries and 8.6% shorter visits. Both changes reduced the outer density.

.. raw:: html

   <details><summary><span class="ap-lang ap-lang-zh">数据来源与复核命令</span>
   <span class="ap-lang ap-lang-en">Data sources and checks</span></summary>

.. container:: ap-lang ap-lang-zh

   主算例为 0.5 mm 网格。碰撞前后分布和驻留时间另取 0.25 mm 网格的逐事件统计，二者均覆盖 4–5 ms。图示四区每次碰撞的两颗原子都计入统计，上游外环仅计入全域碰撞总数。同一原子多次碰撞时重复计数，各分布按完整速度范围归一化。
   网页直接展示原计算的图片。以下命令从空域重新运行四组主算例和两组细网格算例，检查粒子数与轴向动量收支，再用新结果绘图。需额外安装 MPI。

.. container:: ap-lang ap-lang-en

   Main cases use 0.5 mm cells. The pre/post collision and residence diagnostics use a separate 0.25 mm mesh over the same 4–5 ms interval.
   Both atoms are counted for each collision in the four plotted regions. The upstream exterior passage contributes only to the domain-wide count. Repeated collisions contribute repeatedly. Each distribution is normalized over its full velocity range.
   This page includes figures from the original runs. The command below uses MPI to run four main cases and two fine-grid cases from an empty domain, check particle and axial momentum balances, and plot the new results.

.. code-block:: bash

   bash tests/009_collision/G03_DSMC/application_reference/run.sh

Boccelli, S., Magin, T. E. and Frezzotti, A. (2021).
`Numerical Investigation of Reversed Gas-Feed Configurations for Hall Thrusters <https://doi.org/10.2514/1.B38346>`__.
*Journal of Propulsion and Power*, 37(6), 919–927.
`Fig. 2 <https://arxiv.org/pdf/2107.09446#page=5>`__ · `Fig. 3 <https://arxiv.org/pdf/2107.09446#page=6>`__.

.. raw:: html

   </details>

.. include:: /rst_files/G_Collision/G03_DSMC/contributors.inc

.. 2026-12-16 20:06 +08:00 | Yingjie Chen | Codex-assisted

.. 2026-12-16 20:57 +08:00 | Yingjie Chen | Codex-assisted

.. 2026-12-16 21:33 +08:00 | Yingjie Chen | Codex-assisted
.. 2026-12-16 21:47 +08:00 | Yingjie Chen | Codex-assisted

.. 2026-12-16 22:12 +08:00 | Yingjie Chen | Codex-assisted

.. 2026-12-17 01:08 +08:00 | Yingjie Chen | Codex-assisted
.. 2026-12-17 01:15 +08:00 | Yingjie Chen | Codex-assisted
.. 2026-12-17 01:29 +08:00 | Yingjie Chen | Codex-assisted

.. 2026-12-17 02:04 +08:00 | Yingjie Chen | Codex-assisted
.. 2026-12-17 02:19 +08:00 | Yingjie Chen | Codex-assisted
.. 2026-12-18 16:58 +08:00 | Yingjie Chen | Codex-assisted

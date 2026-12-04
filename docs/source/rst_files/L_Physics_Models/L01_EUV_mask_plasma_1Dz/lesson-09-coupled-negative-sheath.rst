Lesson 9 · The coupled negative sheath in the afterglow
=======================================================

.. container:: l01-lesson

   .. raw:: html

      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/lesson.css?v=223edd3ca2">
      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/escape-cone.css">
      <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 第九讲 · 离子也开始运动后，负鞘的电势由谁决定？

      负掩模排斥电子，吸引正离子。若它再负一点，哪些电子还能撞壁？撞壁电流的变化又会让掩模继续变负，还是使它回升？要回答这个问题，须允许电势改变粒子运动，同时让粒子反过来改变电势。

   .. container:: ap-lang ap-lang-en

      A negative mask repels electrons and attracts positive ions. If the mask becomes a little more negative, which electrons can still reach it? Will the change in current make it more negative still, or bring it back up? The potential changes particle motion, and the particles in turn change the potential.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 1　从一个可以判定符号的电荷收支开始

   .. container:: ap-lang ap-lang-en

      .. rubric:: 1　Start with the sign of the wall-charge change

   .. container:: ap-lang ap-lang-zh

      令 :math:`t` 从开光计时，:math:`\tau=t-100\,\mathrm{ns}` 从关光计时。:doc:`第七讲 <lesson-07-switch-off-and-reversal>` 得到基准算例的表面电荷在 :math:`\tau_r=0.745\,\mathrm{ns}` 过零。到 :math:`\tau_i=26.084\,\mathrm{ns}`，质子对电场的响应也要计入。以下讨论 :math:`\tau>\tau_i`。记 :math:`G_i,G_e` 为单位面积、单位时间撞壁的正离子和电子数，两者均取正的入射大小。掩模在 :math:`z=0`，壁外法向电场为 :math:`E_w=E_z(0^+)`。在背面场变化可忽略的近似下，表面电荷的变化由下式给出。

   .. container:: ap-lang ap-lang-en

      Measure :math:`t` from turn-on and :math:`\tau=t-100\,\mathrm{ns}` from switch-off. In :doc:`Lesson 7 <lesson-07-switch-off-and-reversal>` the benchmark wall charge crossed zero at :math:`\tau_r=0.745\,\mathrm{ns}`. By :math:`\tau_i=26.084\,\mathrm{ns}` protons can respond to changes in the field. Consider :math:`\tau>\tau_i`. Let :math:`G_i,G_e` be positive incident ion and electron number fluxes per unit wall area. The mask is at :math:`z=0` and the normal field just outside it is :math:`E_w=E_z(0^+)`. Neglecting changes of the back-side field, the change in surface charge obeys

   .. math::

      \epsilon_0\,\frac{dE_w}{dt}=e(G_i-G_e).\tag{L9.1}

   .. container:: ap-lang ap-lang-zh

      其中 :math:`e` 为元电荷，:math:`\epsilon_0` 为真空介电常数。若 :math:`G_e>G_i`，表面负电荷增加，随之升高的电子势垒会挡住更多电子。要知道挡住了多少，得看电子的能量和飞行方向。

   .. container:: ap-lang ap-lang-en

      Here :math:`e` is the elementary charge and :math:`\epsilon_0` the vacuum permittivity. If :math:`G_e>G_i` the wall accumulates negative charge. The rising barrier then turns back more electrons. How many return depends on both energy and direction.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 2　同样能量的电子，也会有不同结局

   .. container:: ap-lang ap-lang-en

      .. rubric:: 2　Electrons of equal energy can have different fates

   .. container:: ap-lang ap-lang-zh

      取外部电子库电势为零，电子能量尺度写成电压 :math:`A>0`。用 :math:`B=-\phi_w/A` 和 :math:`\psi=-\phi(z)/A` 表示壁面势垒和观测点势降。电子动能为 :math:`eAx`，令 :math:`\mu=v_z/v` 为速度方向与正法向的方向余弦。在负鞘中 :math:`0\le\psi\le B`。向壁飞的电子只有法向动能 :math:`eAx\mu^2` 才能用来克服剩余势垒 :math:`eA(B-\psi)`。动能不足的电子折返，能越过势垒的被壁吸收，因此相应的向外返回方向是空的。占据的方向为 :math:`-1\le\mu\le\mu_c`。

   .. container:: ap-lang ap-lang-en

      Set the reservoir potential to zero and express the electron energy scale as a voltage :math:`A>0`. Write :math:`B=-\phi_w/A` for the wall barrier and :math:`\psi=-\phi(z)/A` for the local drop. An electron has kinetic energy :math:`eAx` and direction cosine :math:`\mu=v_z/v` relative to the outward normal. In the negative sheath :math:`0\le\psi\le B`. A wallward electron can use only its normal energy :math:`eAx\mu^2` to overcome the remaining barrier :math:`eA(B-\psi)`. Electrons with insufficient normal energy turn back. Those crossing the barrier are absorbed, leaving their corresponding outward directions empty. The occupied directions are :math:`-1\le\mu\le\mu_c`.

   .. math::

      \mu_c=\min\!\left(1,\sqrt{\frac{B-\psi}{x}}\right),\qquad
      a_0=\frac12\int_{-1}^{\mu_c}d\mu=\frac{1+\mu_c}{2} .\tag{L9.2}

   .. container:: ap-lang ap-lang-zh

      拖动滑块改变电子能量，观察还能返回的方向。若动能恰好是剩余势垒能量的四倍，则 :math:`\mu_c=1/2`，这一能量层在全部方向中占据 :math:`a_0=3/4`。这只是一个能量层；把各能量层按实际电子数加权后才能得到密度。

   .. container:: ap-lang ap-lang-en

      Move the energy slider to see which return directions remain populated. At four times the remaining barrier energy, :math:`\mu_c=1/2` and :math:`a_0=3/4` of the angular interval is occupied. This counts directions at one energy. The density requires weighting each energy by its population.

   .. raw:: html

      <div class="l01-cone-demo"></div>
      <script src="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/escape-cone.js" defer></script>

   .. container:: ap-lang ap-lang-zh

      TS 保留气生和壁射电子在关光时留下的能谱，以及余辉碰撞与逃逸导致的耗减。记 :math:`\ell` 为相对麦克斯韦谱的对数耗减量，:math:`R_x` 为对应的能量权重。按式（L9.2）计数，再用 10 mm 处实际离子格心密度 :math:`n_{\rm ref}` 归一化，得到

   .. container:: ap-lang ap-lang-en

      TS retains the gas-born and wall-emitted electron spectra from switch-off and their subsequent depletion by collisions and escape. Let :math:`\ell` be the logarithmic depletion relative to a Maxwellian and :math:`R_x` the corresponding energy weight. Count electrons using (L9.2) and normalize to the physical-cell ion density :math:`n_{\rm ref}` at 10 mm to obtain

   .. math::

      \begin{aligned}
      R_x&=\sqrt{x}\,\exp[-x-\psi-\ell(x+\psi)],\\
      \mathcal N(\psi)&=\int_0^\infty R_x\,a_0\,dx,\qquad
      n_e(z,t)=n_{\rm ref}\frac{\mathcal N(\psi)}{\mathcal N(0)} .
      \end{aligned}\tag{L9.3}

   .. raw:: html

      <details><summary><span class="ap-lang ap-lang-zh">展开 · 同一能谱怎样给出电子入壁通量和温度？</span><span class="ap-lang ap-lang-en">Details · How does the same spectrum give wall flux and temperature?</span></summary>

   .. container:: ap-lang ap-lang-zh

      再乘方向余弦积分，得 :math:`a_1=(\mu_c^2-1)/4`。归一化的一阶矩 :math:`U` 含有方向和速率，因此能用于求入壁通量。无量纲中心二阶矩 :math:`\mathcal G` 扣去漂移能，给出电子热电压 :math:`T_e=A\mathcal G` （单位 V）。令 :math:`m_e` 为电子质量，储库热电压 :math:`T` 决定 :math:`A=T/\mathcal G(0)`。

   .. container:: ap-lang ap-lang-en

      Weighting the angular integral by direction cosine gives :math:`a_1=(\mu_c^2-1)/4`. The normalized first moment :math:`U` includes both direction and speed and gives the loss flux. Subtracting drift energy from the second moment gives the dimensionless central moment :math:`\mathcal G` and the electron thermal voltage :math:`T_e=A\mathcal G` in volts. Here :math:`m_e` is the electron mass and the reservoir thermal voltage :math:`T` sets :math:`A=T/\mathcal G(0)`.

   .. math::

      \begin{aligned}
      U&=\frac{\int_0^\infty R_x\sqrt{x}\,a_1\,dx}{\mathcal N(\psi)},\\
      \mathcal G&=\tfrac23\left[\frac{\int_0^\infty R_x x\,a_0\,dx}{\mathcal N(\psi)}-U^2\right],\\
      G_e&=-n_{\rm ref}\sqrt{2eA/m_e}\,U(0).
      \end{aligned}\tag{L9.4}

   .. container:: ap-lang ap-lang-zh

      这里的 :math:`U(0)` 在储库电势处求值，代表流向掩模的净损失。储库随碰撞能损、逃逸电子带走的能量及横向和轴向膨胀而冷却。将这些能损加到储库能量方程后，下一时刻的谱形和势垒能标也随之变化。

   .. container:: ap-lang ap-lang-en

      Evaluate :math:`U(0)` at reservoir potential to count net losses to the mask. Collisions, energy carried off by escaping electrons, and lateral and axial expansion cool the reservoir. Advancing its energy balance changes the spectrum and barrier energy scale at the next time.

   .. raw:: html

      <div class="l01-disclosure-end"><hr><span class="ap-lang ap-lang-zh">推导结束</span><span class="ap-lang ap-lang-en">End of derivation</span></div>
      </details>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 3　从电场算离子，再从粒子算回电场

   .. container:: ap-lang ap-lang-en

      .. rubric:: 3　Use the field to move ions, then recover the field from charge

   .. container:: ap-lang ap-lang-zh

      先试一个随时间变化的电场。对仍保持定向运动的离子，按 :math:`m_j\dot V=eE_z`、:math:`\dot Z=V` 推进速度和位置（:math:`m_j` 为物种质量），记录第一次撞壁的离子。把散射离子计入双极扩散的部分，按 :doc:`第八讲 <lesson-08-analytical-afterglow>` 的方式区分定向输运和扩散。密度和通量分别按同一批离子的数目和有号速度加权。近壁分子离子还需要补入持续向壁流动的部分。

   .. container:: ap-lang ap-lang-en

      Start with a trial field history. Advance directed ion survivors with :math:`m_j\dot V=eE_z` and :math:`\dot Z=V`, where :math:`m_j` is the species mass, and record first hits at the mask. Scattered ions contribute an ambipolarly spreading component, retaining the distinction between directed transport and spreading from :doc:`Lesson 8 <lesson-08-analytical-afterglow>`. Count ions for density and weight the same ions by signed velocity for flux. Molecular ions near the wall also have a replenishing inward-flow component.

   .. raw:: html

      <details><summary><span class="ap-lang ap-lang-zh">展开 · 近壁分子离子怎样补给？</span><span class="ap-lang ap-lang-en">Details · How are near-wall molecular ions replenished?</span></summary>

   .. container:: ap-lang ap-lang-zh

      定义 :math:`\mathbf m_j=(n_j,\Gamma_j)`。由轨迹和散射给出的结果记为 :math:`\mathbf m_{j,\rm kin}`，有限入壁通量的参考分布记为 :math:`\mathbf m_{j,\rm ref}`。在三个局部德拜长度的匹配层内，补给权重 :math:`\omega_j` 取决于层内粒子已经更新的比例，以及离子下落穿过电势差所增的能量。层外以及对质子取 :math:`\omega_j=0`。归一化系数 :math:`\alpha_j` 使每种离子的柱积分符合库存。

   .. container:: ap-lang ap-lang-en

      Write :math:`\mathbf m_j=(n_j,\Gamma_j)`. Trajectories and scattering supply :math:`\mathbf m_{j,\rm kin}`, and a reference population with finite inward flux supplies :math:`\mathbf m_{j,\rm ref}`. Within three local Debye lengths the replenishment weight :math:`\omega_j` depends on the fraction of the inventory replaced and the energy gained through the potential drop. Set :math:`\omega_j=0` outside the layer and for protons. The factor :math:`\alpha_j` normalizes each species to its column inventory.

   .. math::

      \mathbf m_j=\omega_j\mathbf m_{j,\rm ref}
      +\alpha_j(1-\omega_j)\mathbf m_{j,\rm kin},
      \qquad u_j=\Gamma_j/n_j\quad(n_j>0).\tag{L9.5}

   .. raw:: html

      <div class="l01-disclosure-end"><hr><span class="ap-lang ap-lang-zh">推导结束</span><span class="ap-lang ap-lang-en">End of derivation</span></div>
      </details>

   .. container:: ap-lang ap-lang-zh

      现在有了总正离子密度 :math:`n_i=\sum_j n_j` 和入壁通量 :math:`G_i`。给定试探的 :math:`B`，用式（L9.3）把 :math:`n_e` 写成电势的函数。在高度 :math:`L=20\,\mathrm{mm}` 的诊断柱内，用泊松方程求能容纳这些电荷的场。理论允许粒子穿过上端，选外侧场为零。气体内取法向总电流为零时，电子平均速度还包含位移电流项。

   .. container:: ap-lang ap-lang-en

      This gives the total ion density :math:`n_i=\sum_j n_j` and wall flux :math:`G_i`. For a trial :math:`B`, (L9.3) makes :math:`n_e` a function of potential. Solve Poisson's equation for the field consistent with that charge in the diagnostic column of height :math:`L=20\,\mathrm{mm}`. The theory allows particles to cross its upper end and takes the outer field to be zero. Under the assumption of zero total normal current, the electron drift in the gas includes a displacement-current term.

   .. math::

      \begin{aligned}
      \partial_z E_z&=\frac{e}{\epsilon_0}(n_i-n_e),&
       E_z&=-\partial_z\phi,\\
       E_z(L)&=0,& \phi(0)&=-A B,\\
      u_e&=\frac{\sum_j\Gamma_j+(\epsilon_0/e)\partial_tE_z}{n_e}.
      \end{aligned}\tag{L9.6}

   .. container:: ap-lang ap-lang-zh

      调整 :math:`B`，使所得壁面场的变化与式（L9.1）的入壁电流相符；储库按此时的能损推进。再用更新后的场重新推进整段离子轨迹，比较前后两轮的电势和离子库存。这就是 TS 需要迭代的地方。式（L9.3）给出了指定势下的密度，但势和入壁通量都依赖轨迹。若遇局部正势区，模型另取 :math:`n_e=n_{\rm ref}\exp(\phi/T)` 和 :math:`T_e=T`。

   .. container:: ap-lang ap-lang-en

      Adjust :math:`B` until the change of wall field agrees with the incident current in (L9.1), and advance the reservoir energy. Recompute the ion trajectories over the afterglow in the updated field and compare potential and ion inventories between passes. This is the iteration in TS. Equation (L9.3) gives density for a specified potential, while that potential and the wall flux depend on the trajectories. In a local positive-potential pocket the model instead uses :math:`n_e=n_{\rm ref}\exp(\phi/T)` and :math:`T_e=T`.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 4　用两个时刻分别检验鞘层与输运

   .. container:: ap-lang ap-lang-en

      .. rubric:: 4　Test the sheath and the transport at two times

   .. container:: ap-lang ap-lang-zh

      **300 ns，检验近壁势差。** 在两种计算中都取 :math:`\Delta\phi=\phi(1.335\,\mathrm{mm})-\phi(9.842\,\mathrm{mm})`。TS 给出 −1.98 V，PIC 给出 −1.95 V，相差约 0.03 V。这个量只用两个气体格心，消除了电势零点选择的影响。AB 在余辉采用准中性闭合，不能独立给出负鞘势差。`查看此时的势差剖面 <maps/afterglow-electrons.html?quantity=off-field&l01-t-ns=300#comparison>`__。

      **20 μs，检验还剩多少离子。** 对 0–20 mm 的 :math:`n_i(z)` 沿高度积分，每平方米柱中剩下的离子数，AB、TS、PIC 依次为 :math:`(3.08,3.14,1.24)\times10^{12}\,\mathrm{m^{-2}}`。同一对格心的势差此时为 TS −0.127 V、PIC −0.004 V。TS 在较早时刻算准了一处势差，晚期却保留了过多离子。理论的光电离源延伸到 40 mm；PIC 在 20 mm 设接地壁。要区分上边界、横向粒子损失和输运近似各自的影响，还需匹配这些条件。`查看周期末的总离子密度 <maps/afterglow-ion-transport.html?quantity=off-i-density&l01-t-ns=20000#comparison>`__。两处时刻均从开光计时。

      论文对应 :ref:`电子能谱（13∗） <l01-eq-spectrum>`、:ref:`电荷与电流（14∗） <l01-eq-feedback>`、:ref:`离子矩（15∗） <l01-eq-ionmix>` 和 :ref:`储库能量（29） <l01-eq-energy>`。

   .. container:: ap-lang ap-lang-en

      **At 300 ns, test the near-wall voltage.** Use the same two gas cells in both calculations, :math:`\Delta\phi=\phi(1.335\,\mathrm{mm})-\phi(9.842\,\mathrm{mm})`. TS gives −1.98 V and PIC gives −1.95 V, a difference of about 0.03 V. This difference removes the choice of potential zero. AB uses quasineutral afterglow electrons and does not independently resolve the negative sheath voltage. `Inspect the voltage profile at this time <maps/afterglow-electrons.html?quantity=off-field&l01-t-ns=300#comparison>`__.

      **At 20 μs, count the ions left in the column.** Integrate :math:`n_i(z)` over 0–20 mm. The ion inventories per unit area for AB, TS, and PIC are :math:`(3.08,3.14,1.24)\times10^{12}\,\mathrm{m^{-2}}`. The voltage between the same cells is now −0.127 V in TS and −0.004 V in PIC. TS captured the earlier voltage at these cells, yet retains too many late ions. The theoretical source extends to 40 mm, while PIC has a grounded wall at 20 mm. Separating the effects of that boundary, lateral losses, and transport approximations requires matching the geometry and source. `Inspect the end-of-period ion density <maps/afterglow-ion-transport.html?quantity=off-i-density&l01-t-ns=20000#comparison>`__. Both times are measured from turn-on.

      Manuscript counterparts are the :ref:`electron spectrum (13∗) <l01-eq-spectrum>`, :ref:`charge and current (14∗) <l01-eq-feedback>`, :ref:`ion moments (15∗) <l01-eq-ionmix>`, and :ref:`reservoir energy (29) <l01-eq-energy>`.

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 08:58 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:59 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

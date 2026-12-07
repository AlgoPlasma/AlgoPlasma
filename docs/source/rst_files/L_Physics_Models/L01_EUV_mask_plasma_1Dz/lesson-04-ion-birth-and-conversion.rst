Lesson 4 · Ion birth and conversion during illumination
=======================================================

.. container:: l01-lesson

   .. raw:: html

      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/lesson.css?v=223edd3ca2">
      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/beams.css">
      <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 第四讲 · 开光期间，三种离子怎样积累？

      在离掩模 0.50 mm 处，假设气体每秒产生同样多向左、向右运动的质子。开光 100 ns 后，这里的净通量会是零吗？答案取决于两群质子各自能从多远的地方飞到这里。先算清这个例子，再加入分子离子的转化，就能从同一批粒子得到三个物种的密度、通量和平均速度。

   .. container:: ap-lang ap-lang-en

      At 0.50 mm above the mask, suppose the gas produces equal numbers of protons moving in each direction every second. Is the net flux there zero after 100 ns of illumination? It depends on how far away a proton in each stream could have been born. Once we can count those births, we can include molecular conversion and calculate the density, flux, and drift of all three ion species.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 1　沿质子轨迹倒推，能回到哪里？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 1　How far back can a proton be traced?

   .. container:: ap-lang ap-lang-zh

      掩模在 :math:`z=0`，正方向指向气体。开光前气体中没有离子，开光后整个光源区 :math:`0\lt z\lt S` 都能产生离子，:math:`S=40\,\mathrm{mm}` 是理论模型的光源上沿。AB 解析基准近似让离子保持出生时的法向速度 :math:`w`。在时刻 :math:`t` 看到一个年龄为 :math:`a` 的质子，它的出生高度必为 :math:`z_b=z-wa`。出生时刻不能早于开光，出生位置也要在气体光源中。因此最大可达年龄 :math:`a_*` 为

   .. container:: ap-lang ap-lang-en

      The mask is at :math:`z=0` and positive velocity points into the gas. The gas initially contains no ions. After turn-on, ions can be born anywhere in :math:`0\lt z\lt S`, where :math:`S=40\,\mathrm{mm}` is the upper edge of the model's optical source. In the analytical baseline (AB) an ion keeps its normal birth velocity :math:`w`. A proton of age :math:`a` at height :math:`z` and time :math:`t` must have been born at :math:`z_b=z-wa`. Its birth must lie inside the source and after turn-on. Its maximum possible age :math:`a_*` is therefore

   .. math::

      a_*(z,w,t)=
      \begin{cases}
      \min(t,z/w), & w>0,\\
      \min(t,(S-z)/|w|), & w\lt0,\\
      t, & w=0 .
      \end{cases}\tag{L4.1}

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/ion-characteristics.svg
      :alt: Both proton streams cross the black observation point. Tracing backward, the orange dashed line goes down to the mask and the teal solid line goes up to the birth height at turn-on.
      :width: 29.5em
      :align: center

   .. container:: ap-lang ap-lang-zh

      **图 1. 从同一个观测点，倒查两群质子各在哪里出生。** 左端黑点是我们在时刻 :math:`t`、距掩模 :math:`z` 处数质子的位置。沿任一条线向右读，横轴 :math:`a` 表示往回数了多久。线上每一点都对应一个可能的出生事件，其出生时刻为 :math:`t-a`，出生高度为纵轴 :math:`\xi=z_b=z-wa`。从这个点向左读回黑点，就是质子从出生到被观测的实际飞行过程。

      * **橙色虚线，离壁质子** （:math:`w=+v`）。它出生在黑点下方的气体中，随后向上飞到观测高度。倒查时从黑点沿橙线向右下走，在 :math:`a=z/v` 处碰到掩模表面的空心圆。圆圈标出气相出生的边界。再往前推，灰色点线已进入金属，这一段对质子数的贡献为零。
      * **蓝绿色实线，向壁质子** （:math:`w=-v`）。它出生在黑点上方的气体中，随后向掩模飞，在途中经过观测高度。倒查时从黑点沿实线向右上走。图中 :math:`z+vt\lt S`，所以到开光时刻就停止，此时 :math:`a=t`，出生高度为 :math:`z+vt`。若先到光源上沿 :math:`S`，式（L4.1）给出的截止年龄是 :math:`(S-z)/v`。

      **把图中的示意线换成具体数值。** 取 :math:`z=0.50` mm、:math:`t=100` ns、:math:`v=10` km/s。若两个质子都在开光后 75 ns 出生，它们各飞了 25 ns，也就是 0.25 mm。离壁质子从 **0.25 mm** 飞到 **0.50 mm**，向壁质子从 **0.75 mm** 飞到 **0.50 mm**。沿两条线继续往回查，在这组参数下，橙线回查 50 ns 就到掩模，蓝绿线回查 100 ns 则到开光时距掩模 1.50 mm 的气体中。

   .. container:: ap-lang ap-lang-en

      **Figure 1. Where were the protons crossing the observation point born?** The black dot on the left marks the height :math:`z` where we count protons at time :math:`t`. Read either line to the right. The horizontal coordinate :math:`a` tells how far back to look. Each point on a line gives a possible birth at time :math:`t-a` and height :math:`\xi=z_b=z-wa` on the vertical axis. Reading from that point back to the black dot follows the proton forward in time from birth to observation.

      * **Orange dashed line, outward protons** (:math:`w=+v`). A proton is born in the gas below the observation height and flies up to it. Trace the orange line down and to the right from the black dot. The open circle at :math:`a=z/v` marks the mask surface and the limit of gas-phase births. The gray dotted extension lies inside the metal and contributes no protons.
      * **Teal solid line, inward protons** (:math:`w=-v`). A proton is born higher in the gas and passes the observation height on its way toward the mask. Trace the solid line up and to the right from the black dot. Here :math:`z+vt\lt S`, so the trace ends at turn-on, at age :math:`a=t` and birth height :math:`z+vt`. If it reaches the source edge :math:`S` first, Eq. (L4.1) gives the cutoff age :math:`(S-z)/v`.

      **To put numbers on the schematic, take two protons born 75 ns after turn-on.** Let :math:`z=0.50` mm, :math:`t=100` ns, and :math:`v=10` km/s. Each proton has traveled 0.25 mm in 25 ns. The outward proton flew from **0.25 mm to 0.50 mm**. The inward proton flew from **0.75 mm to 0.50 mm**. For these parameters the orange trace reaches the mask after looking back 50 ns. The teal trace reaches turn-on after looking back 100 ns, at a height of 1.50 mm.

   .. _l01-lesson4-two-streams:

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 2　两束出生得一样多，为什么会有净通量？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 2　How can equal birth rates give a net flux?

   .. container:: ap-lang ap-lang-zh

      想象在距掩模 :math:`z=0.50` mm 处放一个观察面，在开光后 :math:`t=100` ns 时数穿过它的质子。气体中各处的出生率相同，总出生率为 :math:`q` （m⁻³ s⁻¹）。其中一半以 :math:`+v` 离壁飞行，另一半以 :math:`-v` 向壁飞行。两束速率都是 10 km/s，100 ns 能飞 1 mm。

      沿图 1 的橙线倒查。若一个离壁质子在开光时就出生，它必须从观察面下方 1 mm 处出发，那里已经在掩模里面。气体中能飞到这里的离壁质子，最早也只能在开光约 50 ns 时、紧靠掩模处出生。因此离壁束只有最近 50 ns 的气相出生能贡献。沿蓝绿线倒查，开光时在 1.50 mm 高处出生的向壁质子恰好能到达观察面，后来在更近处出生的也能到。向壁束因此可以计入整整 100 ns 的出生。

      把例子推广到任意观察高度 :math:`z` 和时刻 :math:`t`，仍取 :math:`S-z>vt`，使光源上沿足够远。沿每条轨迹，可计入的每小段出生时间 :math:`da` 都贡献密度 :math:`(q/2)\,da`。离壁束的时间上限是 :math:`a_+=\min(t,z/v)`，向壁束的时间上限是 :math:`t`。把两束的密度相加得到总密度。要数每秒穿过单位面积的净粒子数，则把各束密度乘以各自带符号的速度再相加。

   .. container:: ap-lang ap-lang-en

      Place an observation plane 0.50 mm above the mask and count the protons crossing it at :math:`t=100` ns. The gas produces protons everywhere at the same constant rate :math:`q` (m⁻³ s⁻¹). Half are born with outward velocity :math:`+v` and half with inward velocity :math:`-v`. At 10 km/s either stream can travel 1 mm in 100 ns.

      Trace the orange line in Fig. 1 backward. An outward proton born at turn-on would have had to start 1 mm below the plane, inside the mask. The earliest gas births that can reach the plane occurred close to the mask about 50 ns after turn-on. Only the most recent 50 ns of births contribute to this stream. For the teal line, an inward proton born 1.50 mm above the mask at turn-on reaches the plane at 100 ns. Younger protons born closer to the plane can also reach it. The inward stream draws on the full 100 ns of births.

      For a general height :math:`z` and time :math:`t`, keep :math:`S-z>vt` so the upper source edge is out of reach. Each small birth interval :math:`da` contributes :math:`(q/2)\,da` to the density along a reachable path. The outward stream has :math:`a_+=\min(t,z/v)` of such intervals and the inward stream has :math:`t`. Add the two densities to count all protons. To count net crossings per unit area and time, multiply each density by its signed velocity before adding.

   .. math::

      \begin{aligned}
      n_+&=\tfrac12 q a_+,\qquad n_-=\tfrac12 qt,\\
      n&=n_++n_-,\\
      \Gamma_z&=v(n_+-n_-),\qquad u_z=\Gamma_z/n .
      \end{aligned}\tag{L4.2}

   .. container:: ap-lang ap-lang-zh

      **代入 0.50 mm 的数值。** 以 :math:`qt` 为密度单位，离壁束给出 :math:`n_+/(qt)=0.25`，向壁束给出 :math:`n_-/(qt)=0.50`。因此总密度是 :math:`0.75qt`，净通量是 :math:`-0.25qtv`，平均速度是 :math:`-v/3`。负号表示每秒向掩模方向穿过观察面的质子更多。每个质子仍以速率 :math:`v` 飞行。

      把下方滑块从 0.50 mm 移到 1.00 mm。观察面离掩模越远，离壁束能计入的出生时间越长，向壁束始终保有 100 ns。到 1.00 mm 时，两束各贡献 :math:`0.50qt`，两个方向仍有质子穿过，净通量恰好为零。

   .. container:: ap-lang ap-lang-en

      **At 0.50 mm**, the outward density is :math:`0.25qt` and the inward density is :math:`0.50qt`. Their sum is :math:`0.75qt`, their signed flux is :math:`-0.25qtv`, and the mean velocity is :math:`-v/3`. The negative sign tells us that more protons cross toward the mask each second. Each individual proton still travels at speed :math:`v`.

      Move the slider from 0.50 to 1.00 mm. As the plane moves away from the mask, the outward stream draws on a longer birth interval. The inward interval stays at 100 ns. At 1.00 mm both streams contribute :math:`0.50qt`. Protons still cross in both directions and the net flux is zero.

   .. raw:: html

      <div class="l01-beams-demo"></div>
      <script src="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/beams.js" defer></script>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 3　给每批分子离子加上转化概率

   .. container:: ap-lang ap-lang-en

      .. rubric:: 3　Weight each molecular-ion cohort by its age

   .. container:: ap-lang ap-lang-zh

      接下来数 :math:`\mathrm{H_2^+}`。沿图 1 的方法找到一个可能的出生点后，还要判断这个正离子到达观察点时是否仍是原来的物种。氢分子被光电离时可产生一个 :math:`\mathrm{H_2^+}` （母离子）。它若在途中与一个中性 :math:`\mathrm{H_2}` 发生下式的反应，就在反应处产生一个 :math:`\mathrm{H_3^+}` （子离子）。基准模型 AB 让子离子沿母离子原来的轨迹继续飞行，因此这次转化改变的是到达时的物种计数。

      在 5 Pa 氢气中取恒定转化频率 :math:`\nu=2.73\times10^6\,\mathrm{s^{-1}}`。对于同一时刻出生、都已经飞了 :math:`a` 秒的一批离子，仍以母离子到达的比例是 :math:`e^{-\nu a}`，以子离子到达的比例是 :math:`1-e^{-\nu a}`。气体一直在产生新离子，要把从零到 :math:`a_*` 的每个可达年龄按各自的比例计入。

   .. container:: ap-lang ap-lang-en

      Now count :math:`\mathrm{H_2^+}`. After tracing a possible birth as in Fig. 1, we need to know which species carries the positive charge when it reaches the observation point. Photoionization can create a parent :math:`\mathrm{H_2^+}`. If it reacts with a neutral :math:`\mathrm{H_2}` along the way, a daughter :math:`\mathrm{H_3^+}` is born at the reaction site. The analytical baseline (AB) lets the daughter continue on the parent's original path, so conversion changes which species we count at arrival.

      Take the conversion frequency to be constant at :math:`\nu=2.73\times10^6\,\mathrm{s^{-1}}` in hydrogen at 5 Pa. Among ions born together and followed for :math:`a` seconds, a fraction :math:`e^{-\nu a}` arrive as parents and a fraction :math:`1-e^{-\nu a}` as daughters. With continuous births, every reachable age from zero to :math:`a_*` contributes with its own fraction.

   .. math::

      \begin{gathered}
      \mathrm{H_2^+ + H_2 \longrightarrow H_3^+ + H},\\
      W_\nu(a_*)=\int_0^{a_*}e^{-\nu a}\,da
      =\frac{1-e^{-\nu a_*}}{\nu},\qquad W_0(a_*)=a_* .
      \end{gathered}\tag{L4.3}

   .. container:: ap-lang ap-lang-zh

      **100 ns 对哪一批离子而言？** 只看开光时出生的那一批，经过 100 ns 已有 23.9% 转化。现在改为统计某一速度组内、可回溯 100 ns 的所有出生。刚出生的离子几乎都还是母离子。将各年龄相加，式（L4.3）给出母离子的有效时长 :math:`W_\nu(100\,\mathrm{ns})=87.5\,\mathrm{ns}`，子离子的有效时长为 :math:`100-87.5=12.5` ns。把该速度组恒定的出生率乘以这两个时长，就得到观察点处两种离子的密度贡献。这一组连续出生的离子中，子离子约占 12.5%。两个时长相加仍为 100 ns，因为每次转化前后都只有一个正离子。

   .. container:: ap-lang ap-lang-en

      **Which ions have had 100 ns to convert?** Of the ions born at turn-on, 23.9% have converted after 100 ns. Now take a velocity group with 100 ns of reachable births and count all birth times. Almost all of the youngest ions are still parents. Adding the ages in (L4.3) gives an effective parent interval :math:`W_\nu(100\,\mathrm{ns})=87.5\,\mathrm{ns}` and a daughter interval of :math:`100-87.5=12.5` ns. Multiplying each interval by the constant birth rate for this group gives its density contribution at the observation point. Daughters make up about 12.5% of this continuously produced group. The intervals add back to 100 ns because each conversion leaves one positive ion.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 4　把出生通道相加，得到 AB 的三个剖面

   .. container:: ap-lang ap-lang-en

      .. rubric:: 4　Add the birth channels to obtain the three AB profiles

   .. container:: ap-lang ap-lang-zh

      回看第 2 节，两个可能的出生速度 :math:`+v` 和 :math:`-v` 各占一半。实际光电离产生的离子有一系列出生速度。计算时仍可逐个速度 :math:`w` 倒查，先用式（L4.1）求它能回看多久，再用式（L4.3）求应计入母离子或未损失粒子的有效时长 :math:`W_\lambda`。上标 :math:`\lambda=0` 表示全数保留，:math:`\lambda=\nu` 表示只保留尚未转化的母离子。

      式（L4.4）的尖括号表示按该出生通道的速度分布取平均。:math:`k=p,d,m` 分别代表单质子、双质子和分子离子通道。对 :math:`W_\lambda` 直接取平均得到 :math:`D`，单位是秒。出生率乘 :math:`D` 给出密度。若在取平均前先乘带符号的 :math:`w`，就得到 :math:`M`，单位是米。出生率乘 :math:`M` 给出净通量。两个方向的粒子都会增加 :math:`D`，它们对 :math:`M` 的贡献则可相互抵消。

   .. container:: ap-lang ap-lang-en

      In Sec. 2 the two velocities :math:`+v` and :math:`-v` were equally likely. Actual photoionization channels produce a distribution of birth velocities. For each normal velocity :math:`w`, first use (L4.1) to find its reachable birth interval, then use (L4.3) to weight that interval by survival. The superscript :math:`\lambda=0` counts every age in the interval. The choice :math:`\lambda=\nu` counts only surviving parents.

      The brackets in (L4.4) denote an average over the velocity distribution of channel :math:`k`. The labels :math:`p,d,m` denote the single-proton, double-proton and molecular-ion channels. Averaging :math:`W_\lambda` gives :math:`D` in seconds. Multiplying a birth rate by :math:`D` gives density. Weight each term by its signed velocity :math:`w` before taking the same average and the result is :math:`M` in meters. Multiplying the birth rate by :math:`M` gives net flux. Both directions add to :math:`D`, while opposite directions can cancel in :math:`M`.

   .. math::

      D_k^\lambda=\big\langle W_\lambda(a_*)\big\rangle_k,\qquad
      M_k^\lambda=\big\langle w W_\lambda(a_*)\big\rangle_k .\tag{L4.4}

   .. container:: ap-lang ap-lang-zh

      这些离子的出生率来自 :doc:`第二讲 <lesson-02-photon-sources>`。光源因子 :math:`Q(z)` 是氢分子密度乘入射与反射光子通量之和。乘一个通道的事件截面 :math:`\sigma_p`、:math:`\sigma_{pp}` 或 :math:`\sigma_2` （m²），就得到该通道每单位体积每秒的事件数。一次事件分别产生一个质子、两个质子或一个分子离子。气体在这些短轨迹上光学很薄，因此用观察高度处的 :math:`Q(z)` 近似沿途的光源因子。

      **还有一些离子出生得更晚。** 设一次分子光电离先产生一个 :math:`\mathrm{H_2^+}` 和一个光电子。这个光电子先在气体里飞行，首次碰撞才有可能再产生一个慢离子。:math:`b_p` 和 :math:`b_2` 分别是首次碰撞产生慢质子和慢 :math:`\mathrm{H_2^+}` 的分支概率。:math:`J_\lambda` （秒）把这段等待计入慢离子的有效积累时长。

   .. container:: ap-lang ap-lang-en

      The birth rates come from :doc:`Lesson 2 <lesson-02-photon-sources>`. The optical factor :math:`Q(z)` is the hydrogen molecular density times the sum of incident and reflected photon flux magnitudes. Multiplying by a channel cross section :math:`\sigma_p`, :math:`\sigma_{pp}` or :math:`\sigma_2` (m²) gives its event rate per unit volume. One event produces one proton, two protons or one molecular ion, respectively. Since these short paths are optically thin, the model uses :math:`Q(z)` at the observation height along each path.

      **Some ions are born later.** Suppose molecular photoionization first produces an :math:`\mathrm{H_2^+}` ion and a photoelectron. The electron flies through the gas before its first collision can produce another, slow ion. The first-collision branching probabilities for a slow proton and a slow :math:`\mathrm{H_2^+}` are :math:`b_p` and :math:`b_2`. The effective accumulation time :math:`J_\lambda`, in seconds, accounts for the wait.

   .. raw:: html

      <details class="l01-birth-delay" id="l01-first-collision"><summary><span class="ap-lang ap-lang-zh">展开推导 · 首次碰撞为何引入另一个时间积分？</span><span class="ap-lang ap-lang-en">Derivation · Why does the first collision introduce another time integral?</span></summary>

   .. container:: ap-lang ap-lang-zh

      这里要倒查的是光电子。固定首次碰撞的位置 :math:`z`，假设电子以速率 :math:`v_g`、沿与正法向夹角为 :math:`\theta` 的方向飞了 :math:`s` 秒。倒推得到电子出生高度 :math:`z-v_gs\cos\theta`。只有这个位置落在光源区 :math:`(0,S)` 内，该方向才对碰撞有贡献，这就是指示函数取 1 的条件。:math:`\langle\cdot\rangle_\Omega` 对各向同性的出生方向取平均。再乘恒定碰撞频率 :math:`\beta` 对应的首碰延迟概率密度 :math:`\beta e^{-\beta s}`，得到 :math:`K(z,s)` （s⁻¹）。

      例如在开光后 100 ns 观测，若电子要飞 20 ns 才首次碰撞，那么即使它在开光时就出生，碰撞产生的慢离子也最多只有 80 ns 大。后来出生的电子还能产生更年轻的慢离子。因此给定延迟 :math:`s` 后，慢离子可计入的年龄从 0 到 :math:`t-s`，由 :math:`W_\lambda(t-s)` 求和。式（L4.5）再对各个可能的电子飞行时长 :math:`s` 求和，得到 :math:`J_\lambda`。

   .. container:: ap-lang ap-lang-en

      Here we trace a photoelectron. Fix its first collision at height :math:`z`. If the electron has flown for :math:`s` seconds at speed :math:`v_g` and angle :math:`\theta` to the positive normal, its birth height was :math:`z-v_gs\cos\theta`. The indicator is one only if that point lies in the optical source :math:`(0,S)`. The brackets :math:`\langle\cdot\rangle_\Omega` average this test over isotropic birth directions. Multiplying by the first-collision delay density :math:`\beta e^{-\beta s}` for a constant collision frequency :math:`\beta` gives :math:`K(z,s)` in s⁻¹.

      For example, observe the ions at 100 ns and consider electrons that fly for 20 ns before their first collision. Even an electron born at turn-on can then produce a slow ion at most 80 ns old. Electrons born later can produce younger ions. For a given delay :math:`s`, the possible slow-ion ages thus run from zero to :math:`t-s`, with effective interval :math:`W_\lambda(t-s)`. Equation (L4.5) sums these contributions over possible electron flight times to obtain :math:`J_\lambda`.

   .. math::

      \begin{aligned}
      K(z,s)&=\beta e^{-\beta s}\big\langle\mathbf 1_{(0,S)}
         (z-v_gs\cos\theta)\big\rangle_\Omega,\\
      J_\lambda(z,t)&=\int_0^t K(z,s)W_\lambda(t-s)\,ds .
      \end{aligned}\tag{L4.5}

   .. raw:: html

      <div class="l01-disclosure-end"><hr><span class="ap-lang ap-lang-zh">推导结束</span><span class="ap-lang ap-lang-en">End of derivation</span></div>
      </details>

   .. container:: ap-lang ap-lang-zh

      把出生率和有效时长相乘，就能在给定的 :math:`(z,t)` 分别数出质子 :math:`\mathrm{H^+}`、母离子 :math:`\mathrm{H_2^+}` 和子离子 :math:`\mathrm{H_3^+}`。式（L4.6）按这个顺序写三行，下标分别是 :math:`p,2,3`。

   .. container:: ap-lang ap-lang-en

      Multiply each birth rate by the appropriate effective interval to count each species at :math:`(z,t)`. The three rows of (L4.6) give protons :math:`\mathrm{H^+}`, parents :math:`\mathrm{H_2^+}` and daughters :math:`\mathrm{H_3^+}`, with subscripts :math:`p,2,3` in that order.

   .. math::

      \begin{aligned}
      n_p/Q&=\sigma_pD_p^0+2\sigma_{pp}D_d^0+\sigma_2 b_pJ_0,\\
      n_2/(Q\sigma_2)&=D_m^\nu+b_2J_\nu,\\
      n_3/(Q\sigma_2)&=D_m^0-D_m^\nu+b_2(J_0-J_\nu).
      \end{aligned}\tag{L4.6}

   .. container:: ap-lang ap-lang-zh

      * **质子。** 第一项数单质子通道。第二项里，一个双电离事件生出两个质子，所以 :math:`\sigma_{pp}` 前乘 2。第三项数由光电子首次碰撞产生的慢质子。
      * **母离子。** :math:`D_m^\nu` 数直接光生且飞到观察点时仍为 :math:`\mathrm{H_2^+}` 的部分。:math:`b_2J_\nu` 数稍后由首次碰撞产生、到观测时仍未转化的慢母离子。
      * **子离子。** 对上述两个来源分别做一次减法。:math:`D_m^0-D_m^\nu` 是直接光生的分子离子中已转化的部分，:math:`b_2(J_0-J_\nu)` 是慢分子离子中已转化的部分。

      同一套计数也给出式（L4.7）的净通量。对有出生速度分布的粒子，把 :math:`D` 换成带方向的 :math:`M`。AB 近似取首次碰撞产生的慢离子的定向通量为零，所以 :math:`J` 出现在密度式里。慢离子依然计入平均速度 :math:`u_j=\Gamma_j/n_j` 的分母。

   .. container:: ap-lang ap-lang-en

      * **Protons.** The first term counts the single-proton channel. The second carries a factor of two because each double-ionization event produces two protons. The third counts slow protons born in photoelectron collisions.
      * **Parents.** :math:`D_m^\nu` counts prompt molecular ions that arrive as :math:`\mathrm{H_2^+}`. The term :math:`b_2J_\nu` counts slow parents born later in first collisions and still unconverted at observation.
      * **Daughters.** Subtract the surviving parents from the total for each source. The converted prompt contribution is :math:`D_m^0-D_m^\nu`. The converted slow contribution is :math:`b_2(J_0-J_\nu)`.

      To obtain the fluxes in (L4.7), apply the same count with the signed factor :math:`M` in place of :math:`D` for the birth-velocity distributions. AB assigns zero directed flux to the slow first-collision products. Their :math:`J` terms enter the densities, so these ions still contribute to the denominator of the mean velocity :math:`u_j=\Gamma_j/n_j`.

   .. math::

      \begin{aligned}
      \Gamma_p/Q&=\sigma_p M_p^0+2\sigma_{pp} M_d^0,\\
      \Gamma_2/(Q\sigma_2)&=M_m^\nu,\\
      \Gamma_3/(Q\sigma_2)&=M_m^0-M_m^\nu,\\
      u_j&=\Gamma_j/n_j\quad(n_j>0).
      \end{aligned}\tag{L4.7}

   .. container:: ap-lang ap-lang-zh

      可以用正离子总数检查这三行。将母、子离子密度相加，所有转化项相消，剩下 :math:`n_2+n_3=Q\sigma_2(D_m^0+b_2J_0)`。它正好是两个来源留下的分子离子总密度。再加质子密度 :math:`n_p` 就得到总正离子密度 :math:`n_i` （m⁻³）。对应的粒子通量单位为 m⁻² s⁻¹，平均速度单位为 m s⁻¹。

   .. container:: ap-lang ap-lang-en

      Check the count by adding parents and daughters. The conversion terms cancel, giving :math:`n_2+n_3=Q\sigma_2(D_m^0+b_2J_0)`, the total molecular-ion density from both sources. Add the proton density :math:`n_p` to obtain the total positive-ion density :math:`n_i` (m⁻³). The corresponding particle fluxes are in m⁻² s⁻¹ and mean velocities in m s⁻¹.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 5　AB 与 TS 的分叉：让电场改变离子轨迹

   .. container:: ap-lang ap-lang-en

      .. rubric:: 5　Where AB and TS diverge: ion acceleration

   .. container:: ap-lang ap-lang-zh

      AB 用出生速度把图 1 画成直线。现在设想两个正离子都朝远离掩模的方向飞，后一个更靠近掩模。若后一个受到的向外加速更强，它们之间的距离就可能缩短。这样，单位厚度的气体中能聚集更多正离子，同时它们的平均速度仍然向外。要检验这个机制，需要知道每批离子到观测时飞到了哪里、速度变成了多少。

      TS 半解析模型沿用前面的出生通道，从每批离子的出生位置、出生时刻和出生速度出发，沿时间向前计算。式（L4.8）第一行给出位置 :math:`Z` 和法向速度 :math:`V` 的变化。已知开光期驱动场 :math:`E_z(Z,t)`，电荷为 :math:`+e`、质量为 :math:`m_j` 的离子受到的加速度为 :math:`eE_z/m_j`。例如 :math:`E_z>0` 时速度向正方向变化，原本向壁飞的离子会先减速。离子若撞到掩模，它的轨迹就到此终止。

      如果在途中发生分子转化，TS 在反应位置结束母离子的轨迹，并从那里继续算子离子。在这里采用的反应模型中，:math:`\mathrm{H_3^+}` 的初始法向速度是母离子速度的一半加上反应给它的法向反冲速度。此后用子离子的质量推进。这样，子离子可以在与母离子原直线预测不同的位置被观测到。

   .. container:: ap-lang ap-lang-en

      AB draws straight lines in Fig. 1 using the birth velocity. Now consider two positive ions moving away from the mask, one behind the other. If the trailing ion accelerates outward more strongly, the gap between them can shrink. More ions can occupy a layer of given thickness while their mean velocity still points outward. To test this mechanism we need both the positions and the velocities of the ions at observation.

      The trajectory-corrected semi-analytical model (TS) uses the same birth channels. Starting at each cohort's birth time with its birth position and velocity, it follows the motion forward in time. The first line of (L4.8) updates position :math:`Z` and normal velocity :math:`V`. In the prescribed illuminated-phase driving field :math:`E_z(Z,t)`, an ion of charge :math:`+e` and mass :math:`m_j` has acceleration :math:`eE_z/m_j`. For example, a positive field increases the signed velocity, so an initially wallward ion first slows down. An ion that hits the mask ends its trajectory there.

      If molecular conversion occurs in flight, TS ends the parent track at the reaction site and starts the daughter there. In this reaction model the initial normal velocity of :math:`\mathrm{H_3^+}` is half the parent velocity plus the normal component of the reaction recoil. Subsequent acceleration uses the daughter's mass. The daughter can therefore reach a different location from that predicted by continuing the parent's original straight line.

   .. math::

      \begin{aligned}
      \dot Z&=V,\qquad m_j\dot V=eE_z(Z,t),\\
      (n_{j,i},\Gamma_{j,i})&=\frac{1}{\Delta z_i}
      \int\chi_j W_i(Z)\,(1,V)\,d\mathcal B .
      \end{aligned}\tag{L4.8}

   .. container:: ap-lang ap-lang-zh

      **在一个观测格里怎样数离子？** 取第 :math:`i` 个薄层，厚度为 :math:`\Delta z_i`。每一批出生粒子的权重 :math:`d\mathcal B` 表示每单位面积出生了多少个离子（m⁻²）。先用 :math:`\chi_j` 选出观测时仍在气体中、且属于物种 :math:`j` 的部分，再用 :math:`W_i(Z)` 把这一批在当前位置的粒子数分给相邻格心。这里的 :math:`W_i` 是空间分配权重，无量纲。

      式（L4.8）中的 :math:`(1,V)` 表示把同一批离子数两遍。第一遍每个离子按 1 计，累加后除以格宽得到体密度 :math:`n_{j,i}`。第二遍按观测时的带符号速度 :math:`V` 加权，向外为正、向壁为负，得到净通量 :math:`\Gamma_{j,i}`。用净通量除以密度，就得到该格中该物种的平均法向速度。

      **用 PIC 同时检验聚集和流向。** 在关光前一刻（100 ns）、距掩模 1.335 mm 的格心，PIC 给出的总正离子密度是 1.232（单位 10¹⁵ m⁻³）。AB 给出 0.848，TS 给出 1.225。再看同一格内 :math:`\mathrm{H_2^+}` 的平均法向速度。PIC 为 +4.67 km/s，表示分子离子整体向外流。AB 给出 −0.0025 km/s，几乎没有净流动。TS 给出 +4.28 km/s。在这个格心，计入离子的加速历史后，模型既给出了接近 PIC 的局部总密度，也给出了分子离子的向外流向。

      查看 100 ns 的 `总离子密度剖面 <maps/on-i-density.html?l01-t-ns=100#l01-on-i-density-comparison>`__ 和 `分子离子速度剖面 <maps/on-m-velocity.html?l01-t-ns=100#l01-on-m-velocity-comparison>`__。对照论文可从 :ref:`双束例子（18） <l01-eq-twobeam>`、:ref:`出生积分（2） <l01-eq-birthkernel>`、:ref:`AB 密度（3∗） <l01-eq-onions>` 或 :ref:`TS 轨迹矩（4∗） <l01-eq-raymom>` 进入。

   .. container:: ap-lang ap-lang-en

      **How are ions counted in one observation cell?** Take cell :math:`i` of thickness :math:`\Delta z_i`. The birth weight :math:`d\mathcal B` is the number of ions born in a cohort per unit area (m⁻²). The factor :math:`\chi_j` selects the fraction still in the gas and belonging to species :math:`j` at observation. The dimensionless spatial weight :math:`W_i(Z)` assigns a share to cell :math:`i` according to the cohort's current position between neighboring cell centers.

      The pair :math:`(1,V)` in (L4.8) counts the same ions twice. Giving each ion a weight of one, summing and dividing by cell thickness gives the volume density :math:`n_{j,i}`. Using each ion's current signed velocity :math:`V` as its weight gives the net flux :math:`\Gamma_{j,i}`, positive outward and negative toward the mask. Dividing flux by density gives the mean normal velocity of that species in the cell.

      **Test both accumulation and flow against PIC.** Just before switch-off (100 ns), in the cell centered 1.335 mm above the mask, PIC gives a total positive-ion density of 1.232 in units of 10¹⁵ m⁻³. AB gives 0.848 and TS gives 1.225. Now consider just :math:`\mathrm{H_2^+}` in that cell. Its mean normal velocity in PIC is +4.67 km/s, an outward flow. AB gives −0.0025 km/s, close to zero. TS gives +4.28 km/s. Including the acceleration history thus brings the total density close to PIC at this cell and reproduces the outward molecular-ion flow there.

      Inspect the 100 ns `total ion density profiles <maps/on-i-density.html?l01-t-ns=100#l01-on-i-density-comparison>`__ and `molecular-ion drift profiles <maps/on-m-velocity.html?l01-t-ns=100#l01-on-m-velocity-comparison>`__. See the manuscript's :ref:`two-stream example (18) <l01-eq-twobeam>`, :ref:`birth integrals (2) <l01-eq-birthkernel>`, :ref:`AB densities (3∗) <l01-eq-onions>`, and :ref:`TS moments (4∗) <l01-eq-raymom>`.

   .. container:: ap-lang ap-lang-zh

      :doc:`第五讲 · 电子为什么会折返，反鞘怎样形成？ <lesson-05-electron-return-and-inverse-sheath>`

   .. container:: ap-lang ap-lang-en

      :doc:`Lesson 5 · Electron return and inverse-sheath formation <lesson-05-electron-return-and-inverse-sheath>`

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 09:44 +0800

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 10:13 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 10:19 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 10:29 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 08:35 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

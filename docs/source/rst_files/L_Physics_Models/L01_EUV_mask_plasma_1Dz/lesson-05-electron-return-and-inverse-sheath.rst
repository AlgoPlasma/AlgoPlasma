Lesson 5 · Electron return and inverse-sheath formation
=======================================================

.. container:: l01-lesson

   .. raw:: html

      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/lesson.css?v=223edd3ca2">
      <link rel="stylesheet" href="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/orbit.css">
      <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 第五讲 · 电子为什么会折返，反鞘怎样形成？

      掩模正向气体发射电子。在同一高度，有些电子向外飞，有些却已朝掩模飞回来。哪些电子会折返？它们在近壁多停留的一段路，又会怎样改变电子密度 :math:`n_e(z,t)` 和相对电势？我们沿着第一个光脉冲，从开光瞬间走到关光前。

   .. container:: ap-lang ap-lang-en

      The mask emits electrons into the gas. At the same height some are moving out, while others are already coming back. Which electrons turn, and how does their return change the electron density :math:`n_e(z,t)` and potential near the mask? Follow the first pulse from turn-on to just before switch-off.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 1　为什么不能一直按自由飞行计数？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 1　Why does free flight end?

   .. container:: ap-lang ap-lang-zh

      掩模在 :math:`z=0`，正方向指向气体。一个电子离开浮置金属，就在金属上留下一个正的元电荷 :math:`e`。把发射、离子入壁和电子入壁的粒子通量都记为非负大小，分别为 :math:`\Gamma_0,\Gamma_{i,\rm in},\Gamma_{e,\rm in}` （m⁻² s⁻¹）。用横线表示在金属面积上的平均。由电荷收支，平均表面电荷密度 :math:`\overline{\sigma}_w` （C m⁻²）满足

   .. container:: ap-lang ap-lang-en

      The mask is at :math:`z=0`, with the positive normal pointing into the gas. Each electron leaving the floating metal leaves one positive elementary charge :math:`e` behind. Let :math:`\Gamma_0,\Gamma_{i,\rm in},\Gamma_{e,\rm in}` be positive magnitudes for emission, ion incidence, and electron incidence (m⁻² s⁻¹). A bar denotes an average over the metal area. The mean surface charge density :math:`\overline{\sigma}_w` (C m⁻²) obeys

   .. _l01-mask-charge-balance:

   .. math::

      \frac{d\overline{\sigma}_w}{dt}
      =e\big(\overline{\Gamma}_0+\overline{\Gamma}_{i,\rm in}-\overline{\Gamma}_{e,\rm in}\big).\tag{L5.1}

   .. container:: ap-lang ap-lang-zh

      刚开光时来不及形成回流。正的掩模和外侧的负电子云之间出现向外的电场 :math:`E_z=-\partial_z\phi>0`。它加速正离子，却使向外飞的电子减速。这种壁面电势高于外侧气体、能把发射电子拉回来的近壁层称为 **反鞘**。:doc:`第三讲 <lesson-03-electron-free-flight>` 用早期电场的冲量估得自由飞行时标 :math:`t_{\rm ff}=0.2004\,\mathrm{ns}`。超过这个时标，判断电子能否到达某处就要计入电场做功。

   .. container:: ap-lang ap-lang-en

      Immediately after turn-on the return current has had little time to build. The positively charging mask and the electron cloud outside produce an outward field :math:`E_z=-\partial_z\phi>0`. It accelerates positive ions but slows outward-moving electrons. A near-wall layer with a higher wall potential that draws emitted electrons back is an **inverse sheath**. The early field impulse in :doc:`Lesson 3 <lesson-03-electron-free-flight>` gives a free-flight timescale :math:`t_{\rm ff}=0.2004\,\mathrm{ns}`. Beyond this scale, reachability depends on the work done by the field.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 2　跟着一个电子找到折返点

   .. container:: ap-lang ap-lang-en

      .. rubric:: 2　Follow one electron to its turning point

   .. container:: ap-lang ap-lang-zh

      先固定一个时刻的势形，近似认为一次电子飞行期间势形不变，忽略碰撞。设掩模电势为 :math:`\phi_w`，鞘外缘电势为 :math:`\phi_b`，势差 :math:`\Delta\phi_w=\phi_w-\phi_b>0`。电子质量为 :math:`m_e`，电荷为 :math:`-e`，离开掩模时的法向速率为 :math:`v_0`。电场只沿法向做功，因此只需比较法向动能和势垒。

   .. container:: ap-lang ap-lang-en

      Freeze the potential during one collisionless electron flight. Let :math:`\phi_w` be the wall potential, :math:`\phi_b` the sheath-edge potential, and :math:`\Delta\phi_w=\phi_w-\phi_b>0`. An electron of mass :math:`m_e` and charge :math:`-e` leaves with normal speed :math:`v_0`. The field does work only along the normal, so only the normal kinetic energy enters the barrier test.

   .. math::

      \tfrac12 m_e v_z^2(z)=\tfrac12 m_e v_0^2-e[\phi_w-\phi(z)],
      \qquad v_\star=\sqrt{\frac{2e\Delta\phi_w}{m_e}} .\tag{L5.2}

   .. container:: ap-lang ap-lang-zh

      如果 :math:`v_0\lt v_\star`，电子会在动能降到零的地方折返；如果 :math:`v_0>v_\star`，则穿过鞘边并保有正的法向速度。图中滑块调节初始动能与势垒能量之比 :math:`\alpha=(v_0/v_\star)^2`。横轴是电子已经走过的电势降占总势降的比例 :math:`d=(\phi_w-\phi)/\Delta\phi_w`。取 :math:`\alpha=0.50`，电子在势降达到一半时折返；折返点的实际高度还取决于势形。

   .. container:: ap-lang ap-lang-en

      For :math:`v_0\lt v_\star` the normal kinetic energy reaches zero and the electron turns back. For :math:`v_0>v_\star` it crosses the edge with finite speed. The slider varies the launch energy relative to the barrier, :math:`\alpha=(v_0/v_\star)^2`. The horizontal axis is the fraction of the total potential drop already traversed, :math:`d=(\phi_w-\phi)/\Delta\phi_w`. At :math:`\alpha=0.50` the electron turns halfway through the voltage drop. Its turning height also depends on the spatial shape of the potential.

   .. raw:: html

      <div class="l01-orbit-demo"></div>
      <script src="../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/orbit.js" defer></script>

   .. container:: ap-lang ap-lang-zh

      把单电子的结论用到一群电子上。对发射的半麦克斯韦分布，穿过单位面积的电子要按法向速度加权。只从 :math:`v_\star` 积到无穷，再除以全部出射通量，可得越过势垒的发射通量份额 :math:`\Gamma_{\rm pass}/\Gamma_0=\exp(-\Delta\phi_w/V_s)`，其中 :math:`V_s=3\,\mathrm V` 为发射热电压。100 ns 的驱动势垒约为 9.20 V，在这个冻结势形中，约 4.7% 的发射通量能越过鞘边。

   .. container:: ap-lang ap-lang-en

      Apply the single-electron result to the emitted half-Maxwellian. Weight its velocity distribution by normal speed to count electrons crossing a unit area. Integrating from :math:`v_\star` upward and dividing by the total outgoing flux gives the passing fraction :math:`\Gamma_{\rm pass}/\Gamma_0=\exp(-\Delta\phi_w/V_s)`, where :math:`V_s=3\,\mathrm V` is the emission thermal voltage. The driving barrier is about 9.20 V at 100 ns, so about 4.7% of the emitted flux passes the edge in this frozen potential.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 3　从折返电子数到反鞘的空间形状

   .. container:: ap-lang ap-lang-en

      .. rubric:: 3　Count the returning electrons and recover the sheath shape

   .. container:: ap-lang ap-lang-zh

      在准稳反鞘内，定义热速 :math:`v_T=\sqrt{eV_s/m_e}`，并写 :math:`y=(\phi-\phi_b)/V_s`。在高度 :math:`z` 向内飞的电子中，:math:`|v_z|\lt v_T\sqrt{2y}` 的来自壁面折返，更快的可从外缘进入。在外缘当地，把向外电子的密度除以全部电子密度，得到另一种份额 :math:`f`。用 :math:`N_b(t)` 表示距壁 10 mm 处 AB 给出的总离子密度，作为外侧电子密度标度。在两侧热速度宽度相同的近似下，对这些速度区间积分，得到无量纲的电子过剩密度 :math:`G_f`。

   .. container:: ap-lang ap-lang-en

      In the quasi-steady layer, define the thermal speed :math:`v_T=\sqrt{eV_s/m_e}`, and normalized potential :math:`y=(\phi-\phi_b)/V_s`. Of the inward electrons at :math:`z`, those with :math:`|v_z|\lt v_T\sqrt{2y}` have turned back from wall emission. Faster inward electrons can arrive from the edge. Let :math:`f` be the fraction of edge electron density moving outward. Use the AB total ion density 10 mm above the mask, :math:`N_b(t)`, for the edge density scale. Assuming equal thermal widths for the two electron populations, integration over the accessible velocities gives the dimensionless excess density :math:`G_f`.

   .. math::

      G_f(y)=e^y\!\left[1+(2f-1)\operatorname{erf}\sqrt y\right]-1 .\tag{L5.3}

   .. raw:: html

      <details><summary><span class="ap-lang ap-lang-zh">展开推导 · 误差函数从哪里来？</span><span class="ap-lang ap-lang-en">Derivation · Where does the error function enter?</span></summary>

   .. container:: ap-lang ap-lang-zh

      误差函数 :math:`\operatorname{erf}(x)=(2/\sqrt\pi)\int_0^x e^{-s^2}ds` 是高斯分布在有限速度区间的积分，补误差函数 :math:`\operatorname{erfc}=1-\operatorname{erf}`。能量守恒把外缘麦克斯韦分布带到当地，给出共同的因子 :math:`e^y`。以 :math:`N_b e^y` 为密度单位，向外支贡献 :math:`f`，壁射折返支贡献 :math:`f\operatorname{erf}\sqrt y`，从外缘进入的高速支贡献 :math:`(1-f)\operatorname{erfc}\sqrt y`。三项相加并扣去外缘背景 :math:`N_b`，就得到过剩密度 :math:`N_bG_f(y)`。在外缘 :math:`y=0`，过剩密度恰好为零。

   .. container:: ap-lang ap-lang-en

      The error function :math:`\operatorname{erf}(x)=(2/\sqrt\pi)\int_0^x e^{-s^2}ds` is a Gaussian integral over a finite velocity interval, with complement :math:`\operatorname{erfc}=1-\operatorname{erf}`. Conservation of energy carries the edge Maxwellian to the observation point with a common factor :math:`e^y`. In units of :math:`N_b e^y`, the outward branch contributes :math:`f`, the returning wall branch contributes :math:`f\operatorname{erf}\sqrt y`, and the fast inward branch from the edge contributes :math:`(1-f)\operatorname{erfc}\sqrt y`. Add them and subtract the background :math:`N_b` to get :math:`N_bG_f(y)`, which vanishes at the edge.

   .. raw:: html

      <div class="l01-disclosure-end"><hr><span class="ap-lang ap-lang-zh">推导结束</span><span class="ap-lang ap-lang-en">End of derivation</span></div>
      </details>

   .. container:: ap-lang ap-lang-zh

      有了过剩电子密度，就有了鞘内净电荷 :math:`-eN_bG_f`。把它代入一维泊松方程，乘 :math:`dy/dz`，从外缘的 :math:`y=0,\ E_z=0` 积到当地。记 :math:`\epsilon_0` 为真空介电常数，:math:`H_f` 为过剩密度对归一化电势的积分，则

   .. container:: ap-lang ap-lang-en

      The excess electrons supply a charge density :math:`-eN_bG_f`. Insert it in the planar Poisson equation, multiply by :math:`dy/dz`, and integrate from the edge where :math:`y=0,\ E_z=0`. With vacuum permittivity :math:`\epsilon_0` and integrated excess :math:`H_f`, this gives

   .. math::

      \begin{aligned}
      \frac{d^2y}{dz^2}&=\frac{eN_b}{\epsilon_0 V_s}G_f(y),&
      H_f(y)&=\int_0^y G_f(\eta)\,d\eta,\\
      \frac12\left(\frac{dy}{dz}\right)^2&=\frac{eN_b}{\epsilon_0V_s}H_f(y).
      \end{aligned}\tag{L5.4}

   .. container:: ap-lang ap-lang-zh

      势随高度降低，取负的 :math:`dy/dz`。在壁面，出射半群密度 :math:`n_w^+=\sqrt{\pi/2}\,\Gamma_0/v_T` 等于 :math:`fN_b e^{B_f}`，这就定出壁面的归一化势垒 :math:`B_f`。从壁面积到观测点得到距离。

   .. container:: ap-lang ap-lang-en

      Potential decreases with height, selecting the negative root for :math:`dy/dz`. At the wall the emitted half-population :math:`n_w^+=\sqrt{\pi/2}\,\Gamma_0/v_T` equals :math:`fN_b e^{B_f}`, fixing the normalized wall barrier :math:`B_f`. Integrate from the wall to the observation point for the distance.

   .. math::

      \begin{aligned}
      B_f&=\ln\!\frac{n_w^+}{fN_b},\\
      z&=\sqrt{\frac{\epsilon_0 V_s}{2eN_b}}
           \int_{y_f(z)}^{B_f}\frac{d\eta}{\sqrt{H_f(\eta)}} .
      \end{aligned}\tag{L5.5}

   .. container:: ap-lang ap-lang-zh

      从 :math:`y=B_f` 逐步减到零，就能得到一列从掩模到外缘的高度。反查这列高度即得 :math:`y_f(z)`，外缘以外延续为零。式（L5.5）的有限外缘解要求 :math:`B_f>0,\ f>1/2`。这一步说明了为什么解析理论可以把势形写成一个确定的积分，求指定高度的数值时仍要反查积分。

   .. container:: ap-lang ap-lang-en

      Decreasing :math:`y` from :math:`B_f` to zero gives a sequence of heights from the mask to the edge. Inverting this monotone relation gives :math:`y_f(z)`. Extend it as zero outside. The finite-edge solution in (L5.5) requires :math:`B_f>0,\ f>1/2`. The integral specifies the profile, and inversion gives its value at a chosen height.

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 4　把电子密度接回开光时间线

   .. container:: ap-lang ap-lang-en

      .. rubric:: 4　Place the density on the pulse timeline

   .. container:: ap-lang ap-lang-zh

      用 :doc:`第四讲 <lesson-04-ion-birth-and-conversion>` 的 :math:`N_0(z,t)=n_i^{\rm AB}(z,t)` 作气体背景，令 :math:`D_1=N_bG_1(y_1)` 为 :math:`f=1` 时的准稳过剩密度。刚刚开光，壁射电子只能贡献第三讲的自由飞行项 :math:`n_{\rm ff}=n_w^+\operatorname{erfc}[z/(\sqrt2v_Tt)]`。之后 AB 用它限制近壁层建立的速度。记 :math:`t_c` 为电子的集体响应时标，由 :math:`t_c\sqrt{e^2N_b(t_c)/(m_e\epsilon_0)}=1` 给出，基准算例为 3.418 ns。于是

   .. container:: ap-lang ap-lang-en

      Use the gas background :math:`N_0(z,t)=n_i^{\rm AB}(z,t)` from :doc:`Lesson 4 <lesson-04-ion-birth-and-conversion>`. Let :math:`D_1=N_bG_1(y_1)` be the quasi-steady excess for :math:`f=1`. Immediately after turn-on the wall supplies only the free-flight term :math:`n_{\rm ff}=n_w^+\operatorname{erfc}[z/(\sqrt2v_Tt)]` from Lesson 3. AB subsequently uses it to limit how quickly the layer can form. Its collective-response time :math:`t_c` solves :math:`t_c\sqrt{e^2N_b(t_c)/(m_e\epsilon_0)}=1` and is 3.418 ns in the benchmark. Thus

   .. math::

      n_e^{\rm AB}=N_0+
      \begin{cases}
      n_{\rm ff}, & 0\lt t\le t_{\rm ff},\\
      \min(n_{\rm ff},D_1), & t_{\rm ff}\lt t\lt t_c,\\
      D_1, & t_c\le t\le t_L^- .
      \end{cases}\tag{L5.6}

   .. container:: ap-lang ap-lang-zh

      这里 :math:`t_L^-` 表示 100 ns 关光前一刻。过渡期可以直接从 AB 的过剩密度 :math:`D=n_e^{\rm AB}-N_0` 求场：在外侧场为零的条件下，:math:`E_z(z)=(e/\epsilon_0)\int_z^\infty D(z')\,dz'`。再从 :math:`z` 积到参考高度 :math:`z_r`，即得 :math:`\phi(z)-\phi(z_r)`。

      **TS 在何时改用另一条密度曲线？** 自由飞行期，TS 在 :math:`n_{\rm ff}` 上加的是尚未首次碰撞的气生初级电子密度。自由飞行后先采用 AB 密度。等电子有时间横穿两次金属宽度（本例约 48 ns），并且当地位移电流足够小，才在辅助鞘内用中央条带的向外份额 :math:`f_C` 代替 1。此时

   .. container:: ap-lang ap-lang-en

      Here :math:`t_L^-` denotes the instant just before switch-off at 100 ns. During formation the AB excess :math:`D=n_e^{\rm AB}-N_0` also gives the field. With zero outer field, :math:`E_z(z)=(e/\epsilon_0)\int_z^\infty D(z')\,dz'`. Integrating this from :math:`z` to a reference height :math:`z_r` gives :math:`\phi(z)-\phi(z_r)`.

      **When does TS use a different density profile?** In free flight TS adds uncollided primary gas electrons to :math:`n_{\rm ff}`. After free flight it initially uses the AB density. Once electrons have had time to cross the metal width twice (about 48 ns here), and the local displacement current is small enough, TS uses the outward fraction :math:`f_C` of the central strip inside the auxiliary sheath. There the result is

   .. math::

      n_e^{\rm TS}(z,t)=N_0(z,t)+N_b(t)\,G_{f_C}\!\big(y_{f_C}(z,t)\big) .\tag{L5.7}

   .. raw:: html

      <details><summary><span class="ap-lang ap-lang-zh">展开 · 中央条带的向外份额怎样确定？</span><span class="ap-lang ap-lang-en">Details · What sets the outward fraction in the central strip?</span></summary>

   .. container:: ap-lang ap-lang-zh

      浮置条件约束整块金属上的净电流，中央条带可以有净流出。设 :math:`x` 沿掩模表面，:math:`g(x)` 为归一化高斯光斑强度。TS 假设向外运动的局部份额 :math:`p(x)` 满足 :math:`p/(1-p)=k g(x)`。常数 :math:`k` 由整个金属区 :math:`M` 的电流平衡决定，再在观测条带 :math:`C` 上按光强加权平均。式中 :math:`\beta_i` 是金属处的有号离子数通量除以电子通量尺度 :math:`\sqrt{2/\pi}\,v_T N_b`。

   .. container:: ap-lang ap-lang-en

      The floating condition constrains the net current over the whole metal, allowing a net outflow from its central strip. Let :math:`x` run along the surface and :math:`g(x)` be the normalized Gaussian light intensity. TS assumes that the local outward fraction :math:`p(x)` obeys :math:`p/(1-p)=k g(x)`. Current balance over the metal :math:`M` sets the constant :math:`k`. An intensity-weighted average over the observation strip :math:`C` then gives its fraction. Here :math:`\beta_i` is the signed ion number flux at the metal divided by the electron flux scale :math:`\sqrt{2/\pi}\,v_T N_b`.

   .. math::

      \int_M g(x)\,[2p(x)-1-\beta_i]\,dx=0,\qquad
      f_C=\frac{\int_C g(x)p(x)\,dx}{\int_C g(x)\,dx} .\tag{L5.8}

   .. container:: ap-lang ap-lang-zh

      当地还要求 :math:`\epsilon_0|\partial_t E_{\rm aux}|\le 0.1e|\Gamma_C|`。左侧是辅助电场的位移电流密度大小，右侧使用条带电子数通量 :math:`\Gamma_C=(2f_C-1)\sqrt{2/\pi}\,v_T N_b`。这些是模型选择准稳密度支的条件。

   .. container:: ap-lang ap-lang-en

      The local gate additionally requires :math:`\epsilon_0|\partial_t E_{\rm aux}|\le 0.1e|\Gamma_C|`. The left side is the displacement current density magnitude of the auxiliary field, and the right side uses the strip electron flux :math:`\Gamma_C=(2f_C-1)\sqrt{2/\pi}\,v_T N_b`. These are model conditions for selecting the quasi-steady density branch.

   .. raw:: html

      <div class="l01-disclosure-end"><hr><span class="ap-lang ap-lang-zh">补充说明结束</span><span class="ap-lang ap-lang-en">End of note</span></div>
      </details>

   .. container:: ap-lang ap-lang-zh

      .. rubric:: 5　哪一条势用来推动离子？

   .. container:: ap-lang ap-lang-en

      .. rubric:: 5　Which potential accelerates the ions?

   .. container:: ap-lang ap-lang-zh

      TS 用 :math:`f_C` 的辅助势计算电子密度，气体背景始终用 :math:`N_0=n_i^{\rm AB}`。第四讲推进离子轨迹时，用的是 :math:`f=1` 的电场。为使开光瞬间驱动力从零建立，论文让驱动势垒按 :math:`t^2` 起步，到达准稳值 :math:`B_1` 后封顶。记驱动势为 :math:`y_{\rm d}`，在式（L5.5）中以 :math:`B_*,N_*` 代替 :math:`B_1,N_b` 即可求得。

   .. container:: ap-lang ap-lang-en

      TS uses the :math:`f_C` auxiliary potential for electron density and retains :math:`N_0=n_i^{\rm AB}` as its gas background. Ion trajectories in Lesson 4 use the :math:`f=1` field. To build the force from zero at turn-on, the model starts its barrier proportional to :math:`t^2` and caps it at the quasi-steady value :math:`B_1`. Compute the driving potential :math:`y_{\rm d}` from (L5.5) with :math:`B_*,N_*` in place of :math:`B_1,N_b`.

   .. math::

      \begin{aligned}
       B_*&=\min\!\left[B_1,\frac{e\Gamma_0v_T}{\epsilon_0V_s}
                          \sqrt{\frac{\pi}{8}}\,t^2\right],\quad
       N_*=n_w^+e^{-B_*},\\
       E_z^{\rm drive}&=\sqrt{\frac{2eN_*V_s}{\epsilon_0}H_1(y_{\rm d})},\\
       \phi(z)-\phi(z_r)&=V_s[y_{\rm d}(z)-y_{\rm d}(z_r)] .
      \end{aligned}\tag{L5.9}

   .. image:: /_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/lessons/sheath-closures.svg
      :alt: At 100 ns the ion-driving normalized potential reaches zero at 1.445 mm and the auxiliary electron-density potential at 2.723 mm.
      :width: 28.8em
      :align: center

   .. container:: ap-lang ap-lang-zh

      **图 1.** 在 100 ns，驱动势在 1.445 mm 回到外缘值，辅助势在 2.723 mm 才回到外缘值（:math:`f_C=0.58403`）。例如距壁 2 mm 处，模型的离子驱动场已经为零，电子密度仍可有近壁修正。由 TS 输出的电子和离子密度重新解泊松方程，一般会得到另一条电场。

      **与 PIC 对照。** 距壁 0.302 mm 处，AB、TS、PIC 的电子密度依次为 3.080、3.041、3.036（单位 10¹⁵ m⁻³）。电势给出了另一个检验：取 :math:`\phi(1.335\,\mathrm{mm})-\phi(9.842\,\mathrm{mm})`，两种理论均约为 :math:`+1.2\times10^{-4}\,\mathrm V`，PIC 为 :math:`-1.00\,\mathrm V`。理论在这个近壁格心能描述电子密度，但低估了两个气体格心之间的势差，也没有给出其符号。

      查看 `1.0016 ns 的过渡密度 <maps/transition-electrons.html?l01-t-ns=1.0016#l01-transition-electrons-comparison>`__、`100 ns 的电子密度 <maps/inverse-electrons.html?l01-t-ns=100#l01-inverse-electrons-comparison>`__ 和 `100 ns 的相对电势 <maps/on-field.html?l01-t-ns=100#l01-on-field-comparison>`__。论文对应 :ref:`反鞘积分（6） <l01-eq-inv>`、:ref:`开光电子密度（7∗） <l01-eq-ondensity>`、:ref:`离子驱动场（8∗） <l01-eq-force>` 和 :ref:`浮置电流条件（19） <l01-eq-floatwindow>`。

   .. container:: ap-lang ap-lang-en

      **Figure 1.** At 100 ns the driving potential reaches its edge value at 1.445 mm. The auxiliary potential reaches it at 2.723 mm (:math:`f_C=0.58403`). Thus at 2 mm the model's ion-driving field already vanishes, while the electron density can still have a sheath correction. Applying Poisson's equation anew to the reported TS ion and electron densities generally gives a different field.

      **Comparison with PIC.** At 0.302 mm the AB, TS, and PIC electron densities are 3.080, 3.041, and 3.036 in units of 10¹⁵ m⁻³. The potential provides a separate test. For :math:`\phi(1.335\,\mathrm{mm})-\phi(9.842\,\mathrm{mm})` both theories give about :math:`+1.2\times10^{-4}\,\mathrm V`, while PIC gives :math:`-1.00\,\mathrm V`. The predicted electron density is close at this near-wall cell, while the theory misses the sign and magnitude of the voltage between the two gas cells.

      Inspect the `1.0016 ns transition density <maps/transition-electrons.html?l01-t-ns=1.0016#l01-transition-electrons-comparison>`__, `100 ns electron density <maps/inverse-electrons.html?l01-t-ns=100#l01-inverse-electrons-comparison>`__, and `100 ns relative potential <maps/on-field.html?l01-t-ns=100#l01-on-field-comparison>`__. The corresponding manuscript results are the :ref:`inverse-sheath integral (6) <l01-eq-inv>`, :ref:`illuminated density (7∗) <l01-eq-ondensity>`, :ref:`ion-driving field (8∗) <l01-eq-force>`, and :ref:`floating-current condition (19) <l01-eq-floatwindow>`.

.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 10:13 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 08:35 +0800
.. Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

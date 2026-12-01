AB and TS formula atlas · AB 与 TS 公式总览
============================================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

.. container:: ap-lang ap-lang-en

   Use a physical quantity to find its derivation, or follow a numbered equation from the manuscript. Heights are measured outward from the mask. Number flux is positive toward the gas. Temperatures are thermal voltages in V, with the same numerical value as energy in eV. The model scripts and sampling windows are described in :doc:`Model scripts · 模型脚本 <scripts>`.

.. container:: ap-lang ap-lang-zh

   可按物理量进入对应推导，也可按论文式号查找。高度从掩模向外量起，数通量向气体为正。热电压单位 V，数值等于以 eV 表示的热能。模型脚本页说明输入、可用的采样时窗与运行方法。

.. container:: ap-lang ap-lang-en

   **Using the profiles together.** During illumination each TS ion drift is the flux divided by the density of the same trajectory population. The electron density, electron energy and accelerating field each use their own closure. At switch-off both models inherit ion populations and directed flux. TS also carries the electron spectra and surface charge through reversal. Once ions respond, TS solves the spectrum, surface charge, Poisson field and ion motion together.

.. container:: ap-lang ap-lang-zh

   **怎样组合使用各量。** 开光期间，TS 中同一批离子轨道给出密度与通量，两者之比给出该物种漂移速度。电子密度、电子能量和离子驱动场分别采用各自的闭合。关光时，两种模型承接已有离子群及定向通量，TS 还承接电子谱和壁面电荷。离子开始响应后，TS 联立能谱、表面充电、泊松场及离子轨道。

Look up a predicted quantity · 按物理量查阅
--------------------------------------------------------------------------

.. _l01-field-ne:

**Electron density · 电子密度**

:doc:`Free-flight electron density · 开光初段电子密度 <maps/early-electrons>` · :doc:`Electron density as the sheath forms · 开光过渡电子密度 <maps/transition-electrons>` · :doc:`Electron density in the mature inverse sheath · 准稳反鞘电子密度 <maps/inverse-electrons>` · :doc:`Electron density after switch-off · 关光余辉电子密度 <maps/off-ne>`

.. _l01-field-phi:

.. _l01-field-ez:

**Relative potential and normal electric field · 相对电势与法向电场**

:doc:`Illuminated potential and normal field · 开光阶段电势与法向电场 <maps/on-field>` · :doc:`Afterglow potential and normal field · 关光余辉电势与法向电场 <maps/off-field>`

.. _l01-field-ni:

**Total positive-ion density · 总正离子密度**

:doc:`Total positive-ion density during illumination · 开光阶段总正离子密度 <maps/on-i-density>` · :doc:`Total positive-ion density after switch-off · 关光余辉总正离子密度 <maps/off-i-density>`

.. _l01-field-nhp:

**Proton density · 质子密度**

:doc:`Proton production and density during illumination · 开光阶段质子密度 <maps/on-p-density>` · :doc:`Proton density after switch-off · 关光余辉质子密度 <maps/off-p-density>`

.. _l01-field-nh2:

.. _l01-field-nh3:

**Molecular-ion densities · 分子离子密度**

:doc:`Molecular-ion densities during illumination · 开光阶段分子离子密度 <maps/on-m-density>` · :doc:`Molecular-ion densities after switch-off · 关光余辉分子离子密度 <maps/off-m-density>`

.. _l01-field-ue:

.. _l01-field-ge:

**Electron velocity and number flux · 电子速度与数通量**

:doc:`Illuminated electron velocity and net flux · 开光阶段电子法向速度 <maps/on-e-velocity>` · :doc:`Afterglow electron velocity and net flux · 关光余辉电子法向速度 <maps/off-e-velocity>`

.. _l01-field-uhp:

.. _l01-field-ghp:

**Proton velocity and number flux · 质子速度与数通量**

:doc:`Illuminated proton velocity and flux · 开光阶段质子法向速度 <maps/on-p-velocity>` · :doc:`Afterglow proton velocity and flux · 关光余辉质子法向速度 <maps/off-p-velocity>`

.. _l01-field-uh2:

.. _l01-field-uh3:

.. _l01-field-gh2:

.. _l01-field-gh3:

**Molecular-ion velocities and fluxes · 分子离子速度与数通量**

:doc:`Illuminated molecular-ion velocities and fluxes · 开光阶段分子离子法向速度 <maps/on-m-velocity>` · :doc:`Afterglow molecular-ion velocities and fluxes · 关光余辉分子离子法向速度 <maps/off-m-velocity>`

.. _l01-field-te:

**Electron scalar temperature · 电子标量温度**

:doc:`Illuminated electron scalar temperature · 开光阶段电子标量温度 <maps/on-e-temperature>` · :doc:`Afterglow electron scalar temperature · 关光余辉电子标量温度 <maps/off-e-temperature>`

.. _l01-field-thp:

**Proton thermal diagnostic · 质子热诊断**

:doc:`Illuminated proton scalar temperature · 开光阶段质子标量温度 <maps/on-p-temperature>` · :doc:`Afterglow proton scalar temperature · 关光余辉质子标量温度 <maps/off-p-temperature>`

.. _l01-field-th2:

.. _l01-field-th3:

**Molecular-ion temperature and its closure limit · 分子离子温度及其闭合限制**

:doc:`Molecular-ion temperature during illumination · 开光阶段分子离子标量温度 <maps/on-m-temperature>` · :doc:`Molecular-ion temperature after switch-off · 关光余辉分子离子标量温度 <maps/off-m-temperature>`

**Wall and composition diagnostics · 表面与组分诊断**

:doc:`Fraction of positive ions present as H₃⁺ · 首脉冲H₃⁺占比 <maps/triatomic-fraction>` · :doc:`One-way particle fluxes onto the mask · 首脉冲入壁粒子通量 <maps/wall-flux>` · :doc:`Mask voltage and charging current · 首脉冲掩膜电位与电流 <maps/mask-voltage>`

Paper equations · 论文公式
--------------------------------------------

.. container:: ap-lang ap-lang-en

   The equation numbers follow the manuscript. A star (∗) marks a result formula used to evaluate an observable. AB denotes the analytical baseline; TS denotes the trajectory-corrected semi-analytical model. Some AB expressions contain definite averages or an implicit potential inversion. A species subscript p, 2 or 3 denotes H⁺, H₂⁺ or H₃⁺. The symbol glossary gives the physical definitions and units.

.. container:: ap-lang ap-lang-zh

   式号按论文顺序排列，星号（∗）标出用于求取观测量的结果公式。AB 为解析基线，TS 为轨迹修正半解析模型；AB 的完整剖面仍需求定积分、谱平均和隐式势函数求逆。下标 p、2、3 分别表示质子、二氢与三氢离子。每条结果下方给出用到它的专题。符号的物理定义与单位见 `Symbol glossary · 符号表 <../../../_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/derivations/symbols.html>`__。

.. _l01-eq-source:

(1) Optical source · 气体光生源
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；照光体源。量纲：Q (m⁻⁵ s⁻¹), σQ (m⁻³ s⁻¹)。对应或参与计算的输出：``nHp``, ``nH2``, ``nH3``。

.. container:: ap-lang ap-lang-en

   AB · TS · light, gas source. Units: Q (m⁻⁵ s⁻¹), σQ (m⁻³ s⁻¹). Related outputs: ``nHp``, ``nH2``, ``nH3``.


.. math::

   Q(z)=n_g F_w\big(e^{\kappa z}+R e^{-\kappa z}\big),\qquad 0<z<S .

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光阶段质子密度 <maps/on-p-density>` · :doc:`开光阶段分子离子密度 <maps/on-m-density>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Proton production and density during illumination <maps/on-p-density>` · :doc:`Molecular-ion densities during illumination <maps/on-m-density>`

.. _l01-eq-birthkernel:

(2) Reachable birth integrals · 可达出生积分
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；照光与残余首碰。量纲：K (s⁻¹), D (s), M (m)。对应或参与计算的输出：``nHp``, ``nH2``, ``nH3``。

.. container:: ap-lang ap-lang-en

   AB · TS · illumination and delayed first impacts. Units: K (s⁻¹), D (s), M (m). Related outputs: ``nHp``, ``nH2``, ``nH3``.


.. math::

   \begin{aligned}
   D_k^\lambda&=\langle W_\lambda(a_*)\rangle_k,\quad
    M_k^\lambda=\langle wW_\lambda(a_*)\rangle_k,\\
    J_\lambda&=\int_0^t K(z,s)W_\lambda(t-s)\,ds .
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光阶段质子密度 <maps/on-p-density>` · :doc:`开光阶段分子离子密度 <maps/on-m-density>` · :doc:`开光阶段质子法向速度 <maps/on-p-velocity>` · :doc:`开光阶段分子离子法向速度 <maps/on-m-velocity>` · :doc:`开光阶段质子标量温度 <maps/on-p-temperature>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Proton production and density during illumination <maps/on-p-density>` · :doc:`Molecular-ion densities during illumination <maps/on-m-density>` · :doc:`Illuminated proton velocity and flux <maps/on-p-velocity>` · :doc:`Illuminated molecular-ion velocities and fluxes <maps/on-m-velocity>` · :doc:`Illuminated proton scalar temperature <maps/on-p-temperature>`

.. _l01-eq-onions:

(3∗) Illuminated AB ion densities · 开光 AB 离子密度
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB；照光。量纲：n (m⁻³), Γ (m⁻² s⁻¹)。对应或参与计算的输出：``nHp``, ``nH2``, ``nH3``, ``GHp``, ``GH2``, ``GH3``。

.. container:: ap-lang ap-lang-en

   AB · illumination. Units: n (m⁻³), Γ (m⁻² s⁻¹). Related outputs: ``nHp``, ``nH2``, ``nH3``, ``GHp``, ``GH2``, ``GH3``.


.. math::

   \begin{aligned}
   n_p/Q &= \sigma_pD_p^0+2\sigma_{pp}D_d^0+\sigma_2 b_pJ_0,\\
    n_2/(Q\sigma_2)&=D_m^\nu+b_2J_\nu,\\
    n_3/(Q\sigma_2)&=D_m^0-D_m^\nu+b_2(J_0-J_\nu).
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光阶段质子密度 <maps/on-p-density>` · :doc:`开光阶段分子离子密度 <maps/on-m-density>` · :doc:`开光阶段总正离子密度 <maps/on-i-density>` · :doc:`开光阶段质子法向速度 <maps/on-p-velocity>` · :doc:`开光阶段分子离子法向速度 <maps/on-m-velocity>` · :doc:`首脉冲H₃⁺占比 <maps/triatomic-fraction>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Proton production and density during illumination <maps/on-p-density>` · :doc:`Molecular-ion densities during illumination <maps/on-m-density>` · :doc:`Total positive-ion density during illumination <maps/on-i-density>` · :doc:`Illuminated proton velocity and flux <maps/on-p-velocity>` · :doc:`Illuminated molecular-ion velocities and fluxes <maps/on-m-velocity>` · :doc:`Fraction of positive ions present as H₃⁺ <maps/triatomic-fraction>`

.. _l01-eq-raymom:

(4∗) TS trajectory moments · TS 轨迹沉积
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；已出生且尚存的离子。量纲：n (m⁻³), Γ (m⁻² s⁻¹)。对应或参与计算的输出：``nHp``, ``nH2``, ``nH3``, ``GHp``, ``GH2``, ``GH3``。

.. container:: ap-lang ap-lang-en

   TS · surviving ion cohorts. Units: n (m⁻³), Γ (m⁻² s⁻¹). Related outputs: ``nHp``, ``nH2``, ``nH3``, ``GHp``, ``GH2``, ``GH3``.


.. math::

   (n_{s,i},\Gamma_{s,i})=
    \frac{1}{\Delta z_i}\int\chi_s W_i(Z)(1,V)\,d\mathcal B .

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光阶段质子密度 <maps/on-p-density>` · :doc:`开光阶段分子离子密度 <maps/on-m-density>` · :doc:`开光阶段总正离子密度 <maps/on-i-density>` · :doc:`开光阶段质子法向速度 <maps/on-p-velocity>` · :doc:`开光阶段分子离子法向速度 <maps/on-m-velocity>` · :doc:`开光阶段分子离子标量温度 <maps/on-m-temperature>` · :doc:`首脉冲H₃⁺占比 <maps/triatomic-fraction>` · :doc:`首脉冲入壁粒子通量 <maps/wall-flux>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Proton production and density during illumination <maps/on-p-density>` · :doc:`Molecular-ion densities during illumination <maps/on-m-density>` · :doc:`Total positive-ion density during illumination <maps/on-i-density>` · :doc:`Illuminated proton velocity and flux <maps/on-p-velocity>` · :doc:`Illuminated molecular-ion velocities and fluxes <maps/on-m-velocity>` · :doc:`Molecular-ion temperature during illumination <maps/on-m-temperature>` · :doc:`Fraction of positive ions present as H₃⁺ <maps/triatomic-fraction>` · :doc:`One-way particle fluxes onto the mask <maps/wall-flux>`

.. _l01-eq-early:

(5∗) Ballistic electrons · 弹道发射电子
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；弹道初段壁射电子。量纲：n (m⁻³), Γ (m⁻² s⁻¹)。对应或参与计算的输出：``ne``, ``Ge``, ``ue``。

.. container:: ap-lang ap-lang-en

   AB · TS · early free wall emission. Units: n (m⁻³), Γ (m⁻² s⁻¹). Related outputs: ``ne``, ``Ge``, ``ue``.


.. math::

   \begin{aligned}
   n_{\rm ff}&=n_w^+\operatorname{erfc}[z/(\sqrt{2}v_Tt)],\\
    \Gamma_{\rm ff}&=\Gamma_0\exp[-z^2/(2v_T^2t^2)],\\
    n_e^{\rm AB}&=N_0+n_{\rm ff},\quad
    \Gamma_e^{\rm AB}=\Gamma_{i,\rm bg}+\Gamma_{\rm ff}.
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光初段电子密度 <maps/early-electrons>` · :doc:`开光过渡电子密度 <maps/transition-electrons>` · :doc:`开光阶段电势与法向电场 <maps/on-field>` · :doc:`开光阶段电子法向速度 <maps/on-e-velocity>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Free-flight electron density <maps/early-electrons>` · :doc:`Electron density as the sheath forms <maps/transition-electrons>` · :doc:`Illuminated potential and normal field <maps/on-field>` · :doc:`Illuminated electron velocity and net flux <maps/on-e-velocity>`

.. _l01-eq-inv:

(6) Inverse-sheath quadrature · 反鞘积分
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；反鞘成立时。量纲：z (m), y and B (1)。对应或参与计算的输出：``ne``, ``phi``, ``Ez``。

.. container:: ap-lang ap-lang-en

   AB · TS · positive inverse sheath. Units: z (m), y and B (1). Related outputs: ``ne``, ``phi``, ``Ez``.


.. math::

   \begin{aligned}
   G_f(y)&=e^y[1+(2f-1)\operatorname{erf}\sqrt y]-1,\\
    H_f(y)&=\int_0^y G_f(\eta)\,d\eta,\qquad
    B_f=\ln[n_w^+/(fN_b)],\\
    z&=\sqrt{\frac{\epsilon_0 V_s}{2eN_b}}
          \int_{y_f(z)}^{B_f}\frac{d\eta}{\sqrt{H_f(\eta)}} .
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光过渡电子密度 <maps/transition-electrons>` · :doc:`准稳反鞘电子密度 <maps/inverse-electrons>` · :doc:`开光阶段电势与法向电场 <maps/on-field>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Electron density as the sheath forms <maps/transition-electrons>` · :doc:`Electron density in the mature inverse sheath <maps/inverse-electrons>` · :doc:`Illuminated potential and normal field <maps/on-field>`

.. _l01-eq-ondensity:

(7∗) Illuminated electron density · 开光电子密度
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；照光电子密度分段。量纲：n (m⁻³)。对应或参与计算的输出：``ne``。

.. container:: ap-lang ap-lang-en

   AB · TS · illuminated density branches. Units: n (m⁻³). Related outputs: ``ne``.


.. math::

   n_e^{\rm AB}=N_0+N_bG_1(y_1),\qquad
    n_e^{\rm TS}=N_0+N_bG_{f_C}(y_{f_C}).

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光过渡电子密度 <maps/transition-electrons>` · :doc:`准稳反鞘电子密度 <maps/inverse-electrons>` · :doc:`开光阶段电子法向速度 <maps/on-e-velocity>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Electron density as the sheath forms <maps/transition-electrons>` · :doc:`Electron density in the mature inverse sheath <maps/inverse-electrons>` · :doc:`Illuminated electron velocity and net flux <maps/on-e-velocity>`

.. _l01-eq-force:

(8∗) Field driving the ions · 离子驱动场
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；驱动离子的正鞘场。量纲：Δφ (V), E (V m⁻¹)。对应或参与计算的输出：``phi``, ``Ez``。

.. container:: ap-lang ap-lang-en

   AB · TS · positive wall, ion-driving field. Units: Δφ (V), E (V m⁻¹). Related outputs: ``phi``, ``Ez``.


.. math::

   \begin{aligned}
   B_*&=\min\!\left[B_1,\frac{e\Gamma_0v_T}{\epsilon_0V_s}
                         \sqrt{\frac{\pi}{8}}t^2\right],\quad
    N_* = n_w^+ e^{-B_*},\\
    E_z &= \sqrt{2eN_*V_sH_1(y)/\epsilon_0},\\
    \phi(z)-\phi(z_r)&=V_s[y(z)-y(z_r)] .
   \end{aligned}

.. container:: ap-lang ap-lang-en

   At 100 ns the driving field vanishes at both faces of the cell centered at 1.624 mm, while its reported TS charge gives e(nᵢ−nₑ)/ε₀ = 3.15 × 10⁶ V m⁻². Apply Eq. (8∗) to the illuminated trajectories. The coupled Poisson solve begins in the negative-sheath afterglow. :doc:`Benchmark diagnostics <diagnostics>`.

.. container:: ap-lang ap-lang-zh

   在 100 ns、中心位于 1.624 mm 的格子，离子驱动场在两格面均为零，而 TS 密度给出的 e(nᵢ−nₑ)/ε₀ 为 3.15 × 10⁶ V m⁻²。照光离子轨道使用式（8∗）的场；余辉负鞘中的联立泊松求解另见式（14∗）。:doc:`论文算例诊断 <diagnostics>`。


.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光阶段电势与法向电场 <maps/on-field>` · :doc:`首脉冲掩膜电位与电流 <maps/mask-voltage>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Illuminated potential and normal field <maps/on-field>` · :doc:`Mask voltage and charging current <maps/mask-voltage>`

.. _l01-eq-temp:

(9∗) Illuminated electron thermal voltage · 开光电子热电压
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；开光且电子密度大于零。量纲：T (eV)。对应或参与计算的输出：``Te``。

.. container:: ap-lang ap-lang-en

   AB · TS · light, nonzero electron density. Units: T (eV). Related outputs: ``Te``.


.. math::

   \begin{aligned}
   T_e^{\rm AB}&=V_s=3~\mathrm{V},\\
    T_e^{\rm TS}&=\frac{Q_v}{3N}
      -\frac{m_e}{3e}\left|\frac{\mathbf J}{N}\right|^2+\frac{K_T}{N}.
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光阶段电子标量温度 <maps/on-e-temperature>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Illuminated electron scalar temperature <maps/on-e-temperature>`

.. _l01-eq-heatclock:

(10∗) Cooling and spreading clock · 冷却与扩散时钟
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB；关光后的冷却与展宽。量纲：T (eV), H (m²), D (m² s⁻¹)。对应或参与计算的输出：``Te``。

.. container:: ap-lang ap-lang-en

   AB · afterglow cooling and spreading. Units: T (eV), H (m²), D (m² s⁻¹). Related outputs: ``Te``.


.. math::

   \begin{aligned}
   T_e^{\rm AB}&=(3~{\rm V})/(1+\tau/t_h)^2,\quad t_h=679.178~{\rm ns},\\
    H(\tau)&=\mu\int_0^\tau[T_i+T_e^{\rm AB}(s)]
              [1-e^{-\nu_m(\tau-s)}]\,ds .
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉质子密度 <maps/off-p-density>` · :doc:`关光余辉电子标量温度 <maps/off-e-temperature>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Proton density after switch-off <maps/off-p-density>` · :doc:`Afterglow electron scalar temperature <maps/off-e-temperature>`

.. _l01-eq-aball:

(11∗) AB afterglow ion density and flux · AB 余辉离子密度与通量
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB；余辉物种输运。量纲：n (m⁻³), Γ (m⁻² s⁻¹)。对应或参与计算的输出：``nHp``, ``nH2``, ``nH3``, ``GHp``, ``GH2``, ``GH3``。

.. container:: ap-lang ap-lang-en

   AB · afterglow species transport. Units: n (m⁻³), Γ (m⁻² s⁻¹). Related outputs: ``nHp``, ``nH2``, ``nH3``, ``GHp``, ``GH2``, ``GH3``.


.. math::

   \begin{aligned}
   n_j&=n^b_j+\Big\langle X_v\int_0^\infty K_-F_j\,d\xi\Big\rangle_\sigma,\\
    \Gamma_j&=\Gamma^b_j-D\partial_z(n_j-n_j^b)\\
    &\quad+\Big\langle v_ze^{-\gamma\tau}X_v\int_0^\infty K_+F_j\,d\xi
                    \Big\rangle_\sigma ,
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉质子密度 <maps/off-p-density>` · :doc:`关光余辉分子离子密度 <maps/off-m-density>` · :doc:`关光余辉总正离子密度 <maps/off-i-density>` · :doc:`关光余辉质子法向速度 <maps/off-p-velocity>` · :doc:`关光余辉分子离子法向速度 <maps/off-m-velocity>` · :doc:`首脉冲H₃⁺占比 <maps/triatomic-fraction>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Proton density after switch-off <maps/off-p-density>` · :doc:`Molecular-ion densities after switch-off <maps/off-m-density>` · :doc:`Total positive-ion density after switch-off <maps/off-i-density>` · :doc:`Afterglow proton velocity and flux <maps/off-p-velocity>` · :doc:`Afterglow molecular-ion velocities and fluxes <maps/off-m-velocity>` · :doc:`Fraction of positive ions present as H₃⁺ <maps/triatomic-fraction>`

.. _l01-eq-abdarkne:

(12∗) AB afterglow electron moments · AB 余辉电子矩
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB；余辉准中性体区。量纲：n (m⁻³), u (m s⁻¹)。对应或参与计算的输出：``ne``, ``ue``, ``Ge``。

.. container:: ap-lang ap-lang-en

   AB · quasineutral afterglow bulk. Units: n (m⁻³), u (m s⁻¹). Related outputs: ``ne``, ``ue``, ``Ge``.


.. math::

   n_e^{\rm AB}=n_i^{\rm AB},\qquad
    u_e^{\rm AB}=\frac{-H'\partial_z n_i^{\rm AB}
                    +e^{-\nu_m\tau}\Gamma_{i,L}}{n_i^{\rm AB}} ,

.. container:: ap-lang ap-lang-en

   At the first cell center (0.041 mm) the illuminated AB endpoint gives 19.59 × 10¹⁵ m⁻³ at 100 ns. Applying the quasineutral closure to the same ion state gives 0.64 × 10¹⁵ m⁻³. AB treats the rapid return of excess emitted electrons as instantaneous on the ion time scale.

.. container:: ap-lang ap-lang-zh

   第一格中心距壁 0.041 mm。AB 在 100 ns 开光末态的电子密度为 19.59 × 10¹⁵ m⁻³；把关光后的准中性闭合应用于同一离子状态，结果为 0.64 × 10¹⁵ m⁻³。AB 将过量发射电子的快速返壁近似为离子时标上的瞬时过程。


.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉电子密度 <maps/off-ne>` · :doc:`关光余辉电势与法向电场 <maps/off-field>` · :doc:`关光余辉电子法向速度 <maps/off-e-velocity>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Electron density after switch-off <maps/off-ne>` · :doc:`Afterglow potential and normal field <maps/off-field>` · :doc:`Afterglow electron velocity and net flux <maps/off-e-velocity>`

.. _l01-eq-spectrum:

(13∗) TS spectral electron closure · TS 电子能谱闭合
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；负鞘逃逸能谱。量纲：n (m⁻³), T (eV)。对应或参与计算的输出：``ne``, ``Te``。

.. container:: ap-lang ap-lang-en

   TS · negative-sheath escape spectrum. Units: n (m⁻³), T (eV). Related outputs: ``ne``, ``Te``.


.. math::

   \begin{aligned}
   \mu_c&=\min[1,\sqrt{(B-\psi)/x}],\quad
    R_x=\sqrt{x}\,e^{-x-\psi-\ell(x+\psi)},\\
    \mathcal N(\psi)&=\int_0^\infty R_x(1+\mu_c)/2\,dx,\\
    n_e^{\rm TS}&=n_{\rm ref}\mathcal N(\psi)/\mathcal N(0),\qquad
    T_e^{\rm TS}=A\,\mathcal G(\psi).
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉电子密度 <maps/off-ne>` · :doc:`关光余辉电势与法向电场 <maps/off-field>` · :doc:`关光余辉电子标量温度 <maps/off-e-temperature>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Electron density after switch-off <maps/off-ne>` · :doc:`Afterglow potential and normal field <maps/off-field>` · :doc:`Afterglow electron scalar temperature <maps/off-e-temperature>`

.. _l01-eq-feedback:

(14∗) Local charge and current balance · 局地电荷与电流平衡
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；余辉场与电荷反馈。量纲：E (V m⁻¹), Γ (m⁻² s⁻¹)。对应或参与计算的输出：``Ez``, ``phi``, ``Ge``, ``ue``。

.. container:: ap-lang ap-lang-en

   TS · afterglow field feedback. Units: E (V m⁻¹), Γ (m⁻² s⁻¹). Related outputs: ``Ez``, ``phi``, ``Ge``, ``ue``.


.. math::

   \begin{aligned}
   \partial_z E_z&=\frac{e}{\epsilon_0}(n_i^{\rm TS}-n_e^{\rm TS}),
    \quad E_z=-\partial_z\phi,\quad E_z(L)=0,\\
    \phi_w&=-AB,\qquad \epsilon_0\partial_t E_w=e(G_i-G_e),\\
    u_e^{\rm TS}&=\frac{\sum_s\Gamma_s+(\epsilon_0/e)\partial_tE_z}
                         {n_e^{\rm TS}} .
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉电子密度 <maps/off-ne>` · :doc:`关光余辉电势与法向电场 <maps/off-field>` · :doc:`关光余辉电子法向速度 <maps/off-e-velocity>` · :doc:`首脉冲入壁粒子通量 <maps/wall-flux>` · :doc:`首脉冲掩膜电位与电流 <maps/mask-voltage>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Electron density after switch-off <maps/off-ne>` · :doc:`Afterglow potential and normal field <maps/off-field>` · :doc:`Afterglow electron velocity and net flux <maps/off-e-velocity>` · :doc:`One-way particle fluxes onto the mask <maps/wall-flux>` · :doc:`Mask voltage and charging current <maps/mask-voltage>`

.. _l01-eq-ionmix:

(15∗) TS afterglow ion moments · TS 余辉离子矩
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；余辉离子及近壁匹配。量纲：n (m⁻³), Γ (m⁻² s⁻¹)。对应或参与计算的输出：``nHp``, ``nH2``, ``nH3``, ``GHp``, ``GH2``, ``GH3``。

.. container:: ap-lang ap-lang-en

   TS · afterglow ions and near-wall matching. Units: n (m⁻³), Γ (m⁻² s⁻¹). Related outputs: ``nHp``, ``nH2``, ``nH3``, ``GHp``, ``GH2``, ``GH3``.


.. math::

   \mathbf m_j^{\rm TS}=\omega_j\mathbf m_{j,\rm ref}
             +\alpha_j(1-\omega_j)\mathbf m_{j,\rm kin}.

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉质子密度 <maps/off-p-density>` · :doc:`关光余辉分子离子密度 <maps/off-m-density>` · :doc:`关光余辉总正离子密度 <maps/off-i-density>` · :doc:`关光余辉质子法向速度 <maps/off-p-velocity>` · :doc:`关光余辉分子离子法向速度 <maps/off-m-velocity>` · :doc:`关光余辉分子离子标量温度 <maps/off-m-temperature>` · :doc:`首脉冲H₃⁺占比 <maps/triatomic-fraction>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Proton density after switch-off <maps/off-p-density>` · :doc:`Molecular-ion densities after switch-off <maps/off-m-density>` · :doc:`Total positive-ion density after switch-off <maps/off-i-density>` · :doc:`Afterglow proton velocity and flux <maps/off-p-velocity>` · :doc:`Afterglow molecular-ion velocities and fluxes <maps/off-m-velocity>` · :doc:`Molecular-ion temperature after switch-off <maps/off-m-temperature>` · :doc:`Fraction of positive ions present as H₃⁺ <maps/triatomic-fraction>`

.. _l01-eq-bench-error:

(16) Thickness-weighted density error · 格厚加权密度误差
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS · PIC；共同有效的比较区间。量纲：ε (%)。对应或参与计算的输出：``ne``, ``ni``。

.. container:: ap-lang ap-lang-en

   AB · TS · PIC · common valid comparison interval. Units: ε (%). Related outputs: ``ne``, ``ni``.


.. math::

   \mathcal E_{n}=100\,
    \frac{\sum_j h_j\,|n_j-n_j^{\rm PIC}|}
         {\sum_j h_j\,n_j^{\rm PIC}}
    \quad(\%).

.. container:: ap-lang ap-lang-en

   The overlap length hⱼ is the thickness of the part of cell j inside the height window. For 0–3 mm the sum uses 22 complete cells and part of the next one. The temperature-error weights are nₑᴾᴵᶜ hⱼ. Retain the same finite samples in the numerator and denominator. :doc:`Benchmark diagnostics <diagnostics>`.

.. container:: ap-lang ap-lang-zh

   hⱼ 表示第 j 格与选定高度区间的交叠长度。0–3 mm 区间包含 22 个完整格以及下一格的一部分。电子温度误差以各格的 PIC 电子密度乘 hⱼ 为权重；分子与分母使用共同有效样本。:doc:`论文算例诊断 <diagnostics>`。


.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光阶段总正离子密度 <maps/on-i-density>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Total positive-ion density during illumination <maps/on-i-density>`

.. _l01-eq-momentstart:

(17) Planar fluid moments · 一维流体矩
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；任一局部物种的分布矩。量纲：n (m⁻³), u (m s⁻¹), T (eV)。对应或参与计算的输出：``ne``, ``ni``, ``Ge``, ``GHp``, ``GH2``, ``GH3``。

.. container:: ap-lang ap-lang-en

   AB · TS · local species moments. Units: n (m⁻³), u (m s⁻¹), T (eV). Related outputs: ``ne``, ``ni``, ``Ge``, ``GHp``, ``GH2``, ``GH3``.


.. math::

   \begin{aligned}
   \partial_t n_s+\partial_z\Gamma_s&=\langle1\rangle_{\mathcal C_s},\\
    m_s\partial_t\Gamma_s+\partial_z\Pi_s
      &=q_sn_s E_z+\langle m_sv_z\rangle_{\mathcal C_s},\\
    \partial_t\mathcal E_s+\partial_z\mathcal Q_s
      &=q_s E_z\Gamma_s+\langle m_sv^2/2\rangle_{\mathcal C_s}.
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光初段电子密度 <maps/early-electrons>` · :doc:`开光阶段质子标量温度 <maps/on-p-temperature>` · :doc:`开光阶段分子离子标量温度 <maps/on-m-temperature>` · :doc:`关光余辉质子标量温度 <maps/off-p-temperature>` · :doc:`关光余辉分子离子标量温度 <maps/off-m-temperature>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Free-flight electron density <maps/early-electrons>` · :doc:`Illuminated proton scalar temperature <maps/on-p-temperature>` · :doc:`Molecular-ion temperature during illumination <maps/on-m-temperature>` · :doc:`Afterglow proton scalar temperature <maps/off-p-temperature>` · :doc:`Molecular-ion temperature after switch-off <maps/off-m-temperature>`

.. _l01-eq-twobeam:

(18) Two recoil streams · 双束反冲
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB；双束、无转化极限。量纲：n (m⁻³), Γ (m⁻² s⁻¹)。对应或参与计算的输出：``ni``。

.. container:: ap-lang ap-lang-en

   AB · two-stream limit without conversion. Units: n (m⁻³), Γ (m⁻² s⁻¹). Related outputs: ``ni``.


.. math::

   \begin{aligned}
   a_+&=\min(t,z/v),\quad n=\tfrac12 q(t+a_+),\\
    \Gamma_z&=\tfrac12 qv(a_+-t),\quad
    u_z=v(a_+-t)/(t+a_+).
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光阶段质子密度 <maps/on-p-density>` · :doc:`开光阶段质子法向速度 <maps/on-p-velocity>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Proton production and density during illumination <maps/on-p-density>` · :doc:`Illuminated proton velocity and flux <maps/on-p-velocity>`

.. _l01-eq-floatwindow:

(19) Floating metal and sampled strip · 浮置金属与采样条带
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；横向电流闭合已建立。量纲：p, f (1)。对应或参与计算的输出：``ne``, ``Ge``。

.. container:: ap-lang ap-lang-en

   TS · after transverse current closure develops. Units: p, f (1). Related outputs: ``ne``, ``Ge``.


.. math::

   \begin{aligned}
   p(x)&=\frac{k g(x)}{1+k g(x)},&
    0&=\int_M g(2p-1-\beta_i)\,dx,\\
    f_C&=\frac{\int_C g p\,dx}{\int_C g\,dx}.
   \end{aligned}

.. container:: ap-lang ap-lang-en

   In the mature TS branch the metal must support two thermal crossings and the displacement-to-particle current ratio must be below 0.1. A finite sheath edge additionally requires B_f > 0 and f > 1/2. At equality the edge lies asymptotically far away.

.. container:: ap-lang ap-lang-zh

   TS 采用成熟双向电子群闭合时，要满足两次热速横穿和位移电流与粒子电流之比小于 0.1 的判据。有限鞘缘还要求 B_f > 0 且 f > 1/2；f = 1/2 时仅在渐近意义下到达边缘。


.. container:: ap-lang ap-lang-zh

   推导　:doc:`准稳反鞘电子密度 <maps/inverse-electrons>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Electron density in the mature inverse sheath <maps/inverse-electrons>`

.. _l01-eq-return:

(20∗) Normal current with lateral return · 横向回流与法向流
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；成熟照光中央柱。量纲：Γ (m⁻² s⁻¹)。对应或参与计算的输出：``ue``, ``Ge``。

.. container:: ap-lang ap-lang-en

   TS · mature illuminated strip. Units: Γ (m⁻² s⁻¹). Related outputs: ``ue``, ``Ge``.


.. math::

   \Gamma_e=\Gamma_{i,\rm bg}
      +\left\langle\int_M
      \frac{h\,g_J(x')\,dx'}{\pi[h^2+(x-x')^2]}
      \right\rangle_C+\delta\Gamma_q .

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光阶段电子法向速度 <maps/on-e-velocity>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Illuminated electron velocity and net flux <maps/on-e-velocity>`

.. _l01-eq-heatmemory:

(21) Memory of thermal pressure · 热压匹配余项
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；集体响应之后。量纲：K (eV m⁻³)。对应或参与计算的输出：``Te``。

.. container:: ap-lang ap-lang-en

   TS · after collective response. Units: K (eV m⁻³). Related outputs: ``Te``.


.. math::

   \begin{aligned}
   K_T&=e^{-\nu_\epsilon\Delta t}\mathcal A_{\sigma^2/2}K_{T0},\\
    K_{T0}&=N(t_c)[T_e(t_c)-T_{\rm mom}(t_c)] .
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`开光阶段电子标量温度 <maps/on-e-temperature>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Illuminated electron scalar temperature <maps/on-e-temperature>`

.. _l01-eq-images:

(22) Even and odd image kernels · 奇偶镜像核
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；余辉吸收壁。量纲：G (m⁻¹), H (m²)。对应或参与计算的输出：``nHp``, ``nH2``, ``nH3``。

.. container:: ap-lang ap-lang-en

   AB · TS · absorbing wall in the afterglow. Units: G (m⁻¹), H (m²). Related outputs: ``nHp``, ``nH2``, ``nH3``.


.. math::

   \begin{aligned}
   G_h(r)&=e^{-r^2/(4h)}/\sqrt{4\pi h},\\
    K_\pm(h;z,\xi)&=G_h(z-\xi)\pm G_h(z+\xi).
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉分子离子密度 <maps/off-m-density>` · :doc:`关光余辉总正离子密度 <maps/off-i-density>` · :doc:`首脉冲入壁粒子通量 <maps/wall-flux>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Molecular-ion densities after switch-off <maps/off-m-density>` · :doc:`Total positive-ion density after switch-off <maps/off-i-density>` · :doc:`One-way particle fluxes onto the mask <maps/wall-flux>`

.. _l01-eq-spread:

(23) Transverse strip sampling · 有限条带因子
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；有限照明与诊断柱。量纲：strip factor (1)。对应或参与计算的输出：``ni``。

.. container:: ap-lang ap-lang-en

   AB · TS · finite beam and sampled column. Units: strip factor (1). Related outputs: ``ni``.


.. math::

   X(h,d)=\frac{\sum_{\pm}\operatorname{erf}[(W/2\pm d)/\sqrt{b^2+4h}]}
    {2\operatorname{erf}[W/(2b)]},

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉分子离子密度 <maps/off-m-density>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Molecular-ion densities after switch-off <maps/off-m-density>`

.. _l01-eq-abmol:

(24) Molecular and delayed sources · 分子与剩余碰撞源
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；关光后延迟碰撞。量纲：S (m⁻³ s⁻¹)。对应或参与计算的输出：``nH2``, ``nH3``。

.. container:: ap-lang ap-lang-en

   AB · TS · delayed collisions after switch-off. Units: S (m⁻³ s⁻¹). Related outputs: ``nH2``, ``nH3``.


.. math::

   \begin{aligned}
   \mathbf n^b={}&C(\tau)\mathcal A_{H(\tau)}\mathbf n_L^b\\
    &+\int_0^\tau\!\mathcal A_{\Delta H}\!
    \left[C(\tau-s)\mathbf S_{\rm rem}(s)
    +e^{-\nu_m s}C(\tau)\mathbf d_L\right]ds ,
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉分子离子密度 <maps/off-m-density>` · :doc:`关光余辉分子离子法向速度 <maps/off-m-velocity>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Molecular-ion densities after switch-off <maps/off-m-density>` · :doc:`Afterglow molecular-ion velocities and fluxes <maps/off-m-velocity>`

.. _l01-eq-cxtags:

(25) Charge exchange and conversion · 电荷交换与转化
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   AB · TS；余辉中的电荷交换。量纲：p (1), ν (s⁻¹)。对应或参与计算的输出：``nHp``, ``nH2``, ``nH3``。

.. container:: ap-lang ap-lang-en

   AB · TS · afterglow charge exchange. Units: p (1), ν (s⁻¹). Related outputs: ``nHp``, ``nH2``, ``nH3``.


.. math::

   \begin{aligned}
   p_p&=\exp[-\textstyle\int_0^\tau c_x(s)ds],\\
    p_2&=\int_0^\tau c_x(s)p_p(s)e^{-\nu(\tau-s)}ds,\quad
    p_3=1-p_p-p_2 .
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉质子密度 <maps/off-p-density>` · :doc:`关光余辉分子离子密度 <maps/off-m-density>` · :doc:`关光余辉质子法向速度 <maps/off-p-velocity>` · :doc:`关光余辉质子标量温度 <maps/off-p-temperature>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Proton density after switch-off <maps/off-p-density>` · :doc:`Molecular-ion densities after switch-off <maps/off-m-density>` · :doc:`Afterglow proton velocity and flux <maps/off-p-velocity>` · :doc:`Afterglow proton scalar temperature <maps/off-p-temperature>`

.. _l01-eq-mat:

(26∗) Frozen-ion reversal stage · 冻结离子鞘层
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；鞘反向后的冻结离子区间。量纲：ψ (1), Δφ (V)。对应或参与计算的输出：``phi``, ``Ez``, ``ne``。

.. container:: ap-lang ap-lang-en

   TS · reversal to ion response. Units: ψ (1), Δφ (V). Related outputs: ``phi``, ``Ez``, ``ne``.


.. math::

   \frac{n_e}{N_{\rm bg}}=
    e^{-\psi}\frac{1+\operatorname{erf}\sqrt{B-\psi}}
    {1+\operatorname{erf}\sqrt B},\qquad 0\leq\psi\leq B .

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉电子密度 <maps/off-ne>` · :doc:`关光余辉电势与法向电场 <maps/off-field>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Electron density after switch-off <maps/off-ne>` · :doc:`Afterglow potential and normal field <maps/off-field>`

.. _l01-eq-turnover:

(27) Molecular near-wall replenishment · 分子近壁补给
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；余辉分子离子近壁区。量纲：weight (1)。对应或参与计算的输出：``nH2``, ``nH3``, ``GH2``, ``GH3``。

.. container:: ap-lang ap-lang-en

   TS · near-wall molecular ions in the afterglow. Units: weight (1). Related outputs: ``nH2``, ``nH3``, ``GH2``, ``GH3``.


.. math::

   \omega_s=
    \left[1-\exp\!\left(-\int_{\tau_r}^\tau\!\frac{G_w^0}{N_{<z}}ds\right)\right]
    \frac{2\Delta V}{T_b+T_i+2\Delta V}.

.. container:: ap-lang ap-lang-en

   Replenishment and energy gain set a local weight inside three Debye lengths. Normalizing the molecular density enforces one column inventory per species. Checking local continuity additionally requires the source and boundary fluxes for each layer.

.. container:: ap-lang ap-lang-zh

   三个德拜长度内的补给率与加速能量决定局部权重。每种分子离子的归一化约束其沿柱积分的库存；逐层检验连续性还需核对该层的反应源及两侧通量。


.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉分子离子密度 <maps/off-m-density>` · :doc:`关光余辉分子离子法向速度 <maps/off-m-velocity>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Molecular-ion densities after switch-off <maps/off-m-density>` · :doc:`Afterglow molecular-ion velocities and fluxes <maps/off-m-velocity>`

.. _l01-eq-angularT:

(28∗) Angular moments of the escape spectrum · 逃逸谱角矩
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；局部电子逃逸分布。量纲：T (eV), u (m s⁻¹)。对应或参与计算的输出：``Te``。

.. container:: ap-lang ap-lang-en

   TS · local electron loss-cone distribution. Units: T (eV), u (m s⁻¹). Related outputs: ``Te``.


.. math::

   \begin{aligned}
   U(\psi)&=\mathcal N^{-1}\int_0^\infty R_x\sqrt{x}\,a_1dx,\\
    \mathcal G(\psi)&=\tfrac23\left[\mathcal N^{-1}
                \int_0^\infty R_x x a_0dx-U^2\right],\\
    G_e&=-n_{\rm ref}\sqrt{2eA/m_e}\,U(0).
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉电子法向速度 <maps/off-e-velocity>` · :doc:`关光余辉电子标量温度 <maps/off-e-temperature>` · :doc:`首脉冲入壁粒子通量 <maps/wall-flux>` · :doc:`首脉冲掩膜电位与电流 <maps/mask-voltage>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Afterglow electron velocity and net flux <maps/off-e-velocity>` · :doc:`Afterglow electron scalar temperature <maps/off-e-temperature>` · :doc:`One-way particle fluxes onto the mask <maps/wall-flux>` · :doc:`Mask voltage and charging current <maps/mask-voltage>`

.. _l01-eq-energy:

(29) Reservoir energy balance · 热库能量平衡
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. container:: ap-lang ap-lang-zh

   TS；余辉电子整体热库。量纲：dT/dt (eV s⁻¹)。对应或参与计算的输出：``Te``。

.. container:: ap-lang ap-lang-en

   TS · afterglow electron reservoir. Units: dT/dt (eV s⁻¹). Related outputs: ``Te``.


.. math::

   \begin{aligned}
   \tfrac32\dot T={}&-P_g-
    \frac{(\bar E_{\rm hit}-3T/2)G_e}{n_{\rm ref}L}\\
    &-T\left[\nu_{\rm side}+\frac{c_s}
    {L_{\rm exp}+\int_0^\tau c_s(s)\,ds}\right].
   \end{aligned}

.. container:: ap-lang ap-lang-zh

   推导　:doc:`关光余辉电子标量温度 <maps/off-e-temperature>`

.. container:: ap-lang ap-lang-en

   Derivation　:doc:`Afterglow electron scalar temperature <maps/off-e-temperature>`

.. toctree::
   :hidden:
   :maxdepth: 1

   maps/early-electrons
   maps/transition-electrons
   maps/inverse-electrons
   maps/on-field
   maps/on-e-velocity
   maps/on-e-temperature
   maps/on-p-density
   maps/on-m-density
   maps/on-i-density
   maps/on-p-velocity
   maps/on-m-velocity
   maps/on-p-temperature
   maps/on-m-temperature
   maps/off-p-density
   maps/off-m-density
   maps/off-i-density
   maps/off-p-velocity
   maps/off-m-velocity
   maps/off-ne
   maps/off-field
   maps/off-e-velocity
   maps/off-e-temperature
   maps/off-p-temperature
   maps/off-m-temperature
   maps/triatomic-fraction
   maps/wall-flux
   maps/mask-voltage

.. Contributor: OpenAI Codex, 2026-12-01 08:40 +0800

.. Contributor: OpenAI Codex 2026-12-01 08:55 +0800
.. Contributor: OpenAI Codex 2026-12-01 11:29 +0800

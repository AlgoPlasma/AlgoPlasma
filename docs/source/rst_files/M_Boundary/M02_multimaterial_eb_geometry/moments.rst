07. Physical Moments
====================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 体矩、面积矩与法向矩

   在 :doc:`单格算例 <examples>` 中，把等离子体记作 :math:`V`，把弯曲的球面片记作 :math:`F`。要算体积，只需在体内对 1 积分。换成对 :math:`x` 积分，再除以体积，就得到质心的横坐标。把被积函数换成更高次的单项式，得到的积分统称为 **矩**。

   M02 给每个体和每张面各选一个展开中心，用该行的 ``center()`` 读取。设位置向量为 :math:`x=(x_1,x_2,x_3)`，中心为 :math:`c`。多重指标 :math:`\alpha=(i,j,k)` 表示幂次，:math:`(x-c)^\alpha=(x_1-c_1)^i(x_2-c_2)^j(x_3-c_3)^k`，总次数为 :math:`|\alpha|=i+j+k`。面上各点的单位法向 :math:`\mathbf n_F` 取原图的参考方向。

   .. math::

      \begin{aligned}
      M^\alpha(c_V)&=\int_V (x-c_V)^\alpha\,dV,\\
      S^\alpha(c_F)&=\int_F (x-c_F)^\alpha\,dA,\\
      \mathbf N^\alpha(c_F)&=\int_F (x-c_F)^\alpha\,\mathbf n_F(x)\,dA.
      \end{aligned}

   - **体行** 的 ``at({i,j,k})`` 返回体矩 :math:`M^\alpha`，单位为 :math:`\mathrm m^{3+|\alpha|}`。``at({})`` 就是体积。
   - **面行** 的 ``area({i,j,k})`` 返回面积矩 :math:`S^\alpha`，``normal({i,j,k})`` 返回三个法向矩分量。两者单位都是 :math:`\mathrm m^{2+|\alpha|}`。
   - ``area({})`` 给出面积，``normal({})`` 给出有向面积向量。曲面上不同位置的法向会相互抵消，所以向量的模可能小于面积。

   .. rubric:: 展开中心对矩的影响

   取边长 1 m 的正方体，横坐标从 0 到 1。以下按米取数值，另两个方向的积分各贡献因子 1。只改变横向中心 :math:`c`，观察第 :math:`p` 次体矩的数值。

   .. math::

      I_p(c)=\int_0^1 (x-c)^p\,dx
      =\frac{(1-c)^{p+1}-(-c)^{p+1}}{p+1}.

   .. container:: m02-power-lab

      取 :math:`p=1` 时，:math:`I_1=1/2-c`。取 :math:`p=2`、:math:`c=1/2` 时，:math:`I_2=1/12`。

   解析演示。蓝色和橙色分别表示正、负贡献。把中心移到中点，所有奇次项左右抵消。切到零次，积分始终等于 1。

   **展开中心与质心。** 记 :math:`M^{100}` 为指标 :math:`(1,0,0)` 对应的矩，:math:`M^0` 为零次矩。由 :math:`x=(x-c_x)+c_x` 得质心横坐标 :math:`\bar x=c_x+M^{100}/M^0`。对切格，先读中心再作这一步修正。

   .. rubric:: 矩的平移与多项式积分

   把体行从中心 :math:`c` 移到 :math:`d`，对每个方向分别用二项式定理。下式中的不等号逐分量比较，组合数是各方向组合数的乘积。面积矩和法向矩也按同一公式平移。

   .. math::

      M^\alpha(d)=\sum_{\beta\leq\alpha}
      \binom{\alpha}{\beta}(c-d)^{\alpha-\beta} M^\beta(c).

   令 :math:`d=0`，以横坐标 :math:`x` 的平方为例。

   .. math::

      \int_V x^2\,dV=M^{200}+2c_x M^{100}+c_x^2 M^0.

   除以 :math:`M^0` 得体平均。把右边各项换成该面的面积矩和 **面行自己的中心**，就得到球面上 :math:`x^2` 的积分。取体的外向通量时，记 :math:`\sigma_{VF}=+1` 表示参考法向朝外，朝内时取 :math:`-1`。由于 :math:`\nabla(x^2)=(2x,0,0)`，通量为 :math:`2\sigma_{VF}(N_x^{100}+c_x N_x^0)`。

   :doc:`示例 <examples>` 在 ``<algoplasma/geometry/moments.hpp>`` 中选用 ``MomentDegrees{2, 2, 1}``。前两类需要二次，求导后法向只需一次。下面这张 EB 的参考方向恰好指向等离子体外侧，故符号为正。

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/material_moments_getting_started.cpp
      :language: cpp
      :start-at: const auto s = checked
      :end-at: flux +=
      :dedent: 8

   三个上限分别限制体矩、面积矩和法向矩的 **总次数**，各自可设为 0 到 8。默认 XYZ 为 ``{3, 3, 2}``。例如 ``{2,1,0}`` 的总次数是 3。所需次数必须在 ``prepare_moments`` 前申请。各行保留积分原值，需要平均量时由调用方除以对应的体积或面积。后续 Poisson 求解可用体平均量做加权最小二乘（WLS）重构。

   .. rubric:: 八分之一球的解析验证

   在半径 :math:`R=0.5\,\mathrm m` 的八分之一球中，:math:`x^2,y^2,z^2` 的积分相等，三者之和为到球心距离的平方 :math:`\rho^2`。在球面上 :math:`\rho=R` 且外法向的横向分量为 :math:`x/R`。因此三个输出按顺序为

   .. math::

      \begin{aligned}
      \langle x^2\rangle_V
          &=\frac{1}{3}\,\frac{\int_0^R \rho^4\,d\rho}{\int_0^R \rho^2\,d\rho}
          =\frac{R^2}{5}=\frac{1}{20}\,\mathrm{m^2},\\
      \int_F x^2\,dA&=\frac{R^2}{3} A_F=\frac{\pi}{96}\,\mathrm{m^4},\\
      \int_F \nabla(x^2)\cdot\mathbf n\,dA
          &=\frac{2}{R}\int_F x^2\,dA=\frac{\pi}{24}\,\mathrm{m^3}.
      \end{aligned}

   **小测**　球面换成壁材一侧，哪一项变号？同一球面上的标量积分保持不变，外向通量变号。体平均若改算壁材，积分区域也变了。

   :ref:`体和面的查询接口 <m02-query-zh>` · 下一步看 :doc:`怎样从面矩得到体矩 <integration>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Volume, area and normal moments

   In the :doc:`single-cell example <examples>`, let :math:`V` be the plasma fragment and :math:`F` the curved patch. Integrating 1 over the fragment gives its volume. Integrating :math:`x` and dividing by the volume gives the x coordinate of its centroid. These integrals and those of higher monomials are called **moments**.

   Each fragment and face has its own expansion center, available through the row's ``center()``. Write :math:`x=(x_1,x_2,x_3)` for position and :math:`c` for the center. A multi-index :math:`\alpha=(i,j,k)` denotes the powers in :math:`(x-c)^\alpha=(x_1-c_1)^i(x_2-c_2)^j(x_3-c_3)^k`. Its total degree is :math:`|\alpha|=i+j+k`. The unit normal :math:`\mathbf n_F` follows the reference orientation in the graph.

   .. math::

      \begin{aligned}
      M^\alpha(c_V)&=\int_V (x-c_V)^\alpha\,dV,\\
      S^\alpha(c_F)&=\int_F (x-c_F)^\alpha\,dA,\\
      \mathbf N^\alpha(c_F)&=\int_F (x-c_F)^\alpha\,\mathbf n_F(x)\,dA.
      \end{aligned}

   - A **volume row** returns :math:`M^\alpha` in :math:`\mathrm m^{3+|\alpha|}` through ``at({i,j,k})``. Read the volume with ``at({})``.
   - A **face row** returns :math:`S^\alpha` through ``area({i,j,k})`` and three normal components through ``normal({i,j,k})``. Both have units :math:`\mathrm m^{2+|\alpha|}`.
   - ``area({})`` gives the area and ``normal({})`` gives the oriented area vector. Normals on a curved patch can cancel, so the magnitude of that vector can be smaller than the area.

   .. rubric:: Effect of the expansion center on moments

   Use a cube of side 1 m with x from 0 to 1. Taking numerical coordinates in metres, each transverse integration contributes a factor of 1. Change only the x component :math:`c` of the center and observe the degree :math:`p` moment.

   .. math::

      I_p(c)=\int_0^1 (x-c)^p\,dx
      =\frac{(1-c)^{p+1}-(-c)^{p+1}}{p+1}.

   .. container:: m02-power-lab

      At :math:`p=1`, :math:`I_1=1/2-c`. At :math:`p=2` and :math:`c=1/2`, :math:`I_2=1/12`.

   Analytical illustration. Blue and orange mark positive and negative contributions. At the midpoint all odd powers cancel. At degree zero the integral stays at 1.

   **Expansion center and centroid.** Write :math:`M^{100}` for the moment with index :math:`(1,0,0)` and :math:`M^0` for the zeroth moment. Expand :math:`x=(x-c_x)+c_x` to get :math:`\bar x=c_x+M^{100}/M^0`. In a cut cell, read the center and apply this correction.

   .. rubric:: Moment translation and polynomial integration

   To translate a row from :math:`c` to :math:`d`, apply the binomial theorem along each axis. Compare indices component by component and multiply the binomial coefficients across axes. The same translation applies to area and normal moments.

   .. math::

      M^\alpha(d)=\sum_{\beta\leq\alpha}
      \binom{\alpha}{\beta}(c-d)^{\alpha-\beta} M^\beta(c).

   Set :math:`d=0` and use the square of the x coordinate.

   .. math::

      \int_V x^2\,dV=M^{200}+2c_x M^{100}+c_x^2 M^0.

   Divide by :math:`M^0` for the volume mean. To integrate :math:`x^2` on the sphere, substitute area moments and **the face row's own center**. For outward flux use :math:`\sigma_{VF}=+1` when the reference normal points out of the fragment and :math:`-1` otherwise. Since :math:`\nabla(x^2)=(2x,0,0)`, the flux is :math:`2\sigma_{VF}(N_x^{100}+c_x N_x^0)`.

   The :doc:`example <examples>` includes ``<algoplasma/geometry/moments.hpp>`` and requests ``MomentDegrees{2, 2, 1}``. Volume and area require degree two. Differentiation reduces the normal requirement to degree one. The example's reference normal points out of the plasma, giving a positive sign.

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/material_moments_getting_started.cpp
      :language: cpp
      :start-at: const auto s = checked
      :end-at: flux +=
      :dedent: 8

   The three limits are **total degrees** for volume, area and normal moments respectively. Each ranges from 0 to 8. The XYZ defaults are ``{3, 3, 2}``. An index ``{2,1,0}`` has total degree 3. Request the necessary degrees before calling ``prepare_moments``. To form a mean, divide the integral by the appropriate volume or area. A Poisson solver can use volume means for weighted least squares (WLS) reconstruction.

   .. rubric:: Analytical checks for a spherical octant

   In a spherical octant of radius :math:`R=0.5\,\mathrm m`, the integrals of :math:`x^2,y^2,z^2` are equal. Their sum integrates the squared distance :math:`\rho^2` from the sphere center. On the sphere :math:`\rho=R` and the outward normal has x component :math:`x/R`. The last three example outputs are therefore

   .. math::

      \begin{aligned}
      \langle x^2\rangle_V
          &=\frac{1}{3}\,\frac{\int_0^R \rho^4\,d\rho}{\int_0^R \rho^2\,d\rho}
          =\frac{R^2}{5}=\frac{1}{20}\,\mathrm{m^2},\\
      \int_F x^2\,dA&=\frac{R^2}{3} A_F=\frac{\pi}{96}\,\mathrm{m^4},\\
      \int_F \nabla(x^2)\cdot\mathbf n\,dA
          &=\frac{2}{R}\int_F x^2\,dA=\frac{\pi}{24}\,\mathrm{m^3}.
      \end{aligned}

   **Quick quiz.** What changes sign on the wall side? On the same spherical patch the scalar integral stays fixed and outward flux reverses. A volume mean over the wall would also change its domain.

   :ref:`Volume and face queries <m02-query-en>` · Next, :doc:`recover volume moments from face moments <integration>`.

.. include:: contributors.inc

.. 2026-12-28 13:52 +0800 | Kunpeng Zhong | create (Codex-assisted)

08. Computing High-Order Moments
================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 线段上的矩积分

   已知一条线段的两端，怎样求线上每一阶矩？对整数 :math:`p\ge0`，直接把两个端点代入原函数即可。

   .. math::

      \int_a^b (x-c)^p\,dx
       =\frac{(b-c)^{p+1}-(a-c)^{p+1}}{p+1}.

   左端取负、右端取正，正好是两端外法向的符号。一次原函数让幂次增加了 1。升到二维以后，端点变成边，求差变成沿各条边累加外向通量。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/divergence.svg
      :align: center
      :width: 800px
      :alt: 线段、直角三角形和球体八分之一上的外向通量。

      解析示意。取坐标原点为展开中心，蓝色突出零次体矩公式中有贡献的边界，箭头表示外法向。

   .. rubric:: 直角三角形的面积与一阶矩

   取 :math:`T=\{x\ge0,y\ge0,x+y\le1\}`，按单位长度计算。向量场 :math:`(x,y)` 的散度为 2。两条直角边上，它与外法向垂直。斜边长 :math:`\sqrt 2`，外法向为 :math:`(1,1)/\sqrt 2`。代入散度定理，

   .. math::

      2|T|=\int_{\partial T}(x,y)\cdot\mathbf n\,ds
          =\frac{1}{\sqrt{2}}\sqrt{2}=1.

   于是面积为 :math:`1/2`。再将向量场乘以 :math:`x`，散度变为 :math:`3x`。斜边上 :math:`ds=\sqrt2\,dx`，故

   .. math::

      \int_T x\,dA=\frac13\int_0^1 x\,dx=\frac16.

   除以面积，得到质心横坐标 :math:`1/3`。同一条边上的不同次积分给出了面积和一阶矩。

   .. rubric:: 三维材料体的散度公式

   记 :math:`u=x-c`，:math:`c` 为体行中心。对第 :math:`i` 个分量 :math:`u_i u^\alpha` 求相应偏导，得到

   .. math::

      \nabla\cdot(u\,u^\alpha)
         =\sum_{i=1}^3(1+\alpha_i)u^\alpha
         =(3+|\alpha|)u^\alpha.

   对闭合、分片光滑的材料体应用散度定理。先把 :doc:`各面法向矩 <moments>` 平移到同一中心 :math:`c`，再用原图的关联符号 :math:`\sigma_{VF}` 转为体外向。令 :math:`e_i` 表示第 :math:`i` 个单位多重指标，则

   .. math::

      M^\alpha(c)=\frac{1}{3+|\alpha|}
          \sum_{F\subset\partial V}\sigma_{VF}
          \sum_{i=1}^3 N_{F,i}^{\alpha+e_i}(c).

   边界要包括普通开口、外边界和 EB。两体共用一张面时，可以共用一行参考法向矩，两侧取相反的符号。恢复 :math:`p` 次体矩所需的 :math:`p+1` 次法向矩由实现内部处理。调用者只需申请自己要读取的次数。

   **回到球面。** 为了手算，取球心为共同原点。三个平面上 :math:`x\cdot\mathbf n=0`，球面上 :math:`x\cdot\mathbf n=R`。由上式 :math:`3V=RA_{\mathrm{EB}}`，代入 :math:`R=1/2` 和 :math:`A_{\mathrm{EB}}=\pi/8` 即得 :math:`V=\pi/48`。若改在别处展开，平面项也可能有贡献。

   .. rubric:: 面矩计算与局部细分

   :ref:`Schwartz 等（2015） <m02-references-zh>` 用散度定理把区域积分与边界积分联系起来。M02 从拓扑已经确定的有限面、裁剪范围和方向出发。矩计算沿用这些数据，不重新判定材料归属。

   1. 规则箱可分方向积分。对受支持的二次高度图和旋转二次母线，可用递推降低次数并与直接求积核对。其他参数片按适用条件使用多项式求积或比较不同阶的 Gauss 求积结果。
   2. 曲率变化快时，若误差估计偏大，就在积分参数域内细分，再把各片移到共同中心求和。细分只增加积分工作量，图上的面标识和宿主网格保持不变。
   3. 小体积可能来自几个大面项相减。必要时提高关联面的积分精度，再恢复相邻体的矩。可从 ``report()`` 读取细分次数和误差估计，详见 :doc:`精度与诊断 <implementation>`。

   下一步看 :doc:`在柱网格上怎样选测度和方向 <cylindrical>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Moments on a line segment

   Given just the endpoints of a segment, how can we find every moment? For an integer :math:`p\ge0`, evaluate a primitive at the endpoints.

   .. math::

      \int_a^b (x-c)^p\,dx
       =\frac{(b-c)^{p+1}-(a-c)^{p+1}}{p+1}.

   The minus and plus signs are the outward normals at the left and right endpoints. The primitive raises the degree by one. In two dimensions endpoints become edges, and the difference becomes a sum of outward fluxes.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/divergence.svg
      :align: center
      :width: 800px
      :alt: Outward flux on a segment, a right triangle and a spherical octant.

      Analytical sketch with the origin as expansion center. Blue highlights boundary terms contributing to the zeroth volume moment. Arrows indicate outward normals.

   .. rubric:: Area and first moment of a right triangle

   Take :math:`T=\{x\ge0,y\ge0,x+y\le1\}` in units of a reference length. The field :math:`(x,y)` has divergence 2 and is tangent to the two legs. The hypotenuse has length :math:`\sqrt 2` and outward normal :math:`(1,1)/\sqrt 2`. The divergence theorem gives

   .. math::

      2|T|=\int_{\partial T}(x,y)\cdot\mathbf n\,ds
          =\frac{1}{\sqrt{2}}\sqrt{2}=1.

   The area is :math:`1/2`. Multiply the field by :math:`x`. Its divergence becomes :math:`3x`. Since :math:`ds=\sqrt2\,dx` on the hypotenuse,

   .. math::

      \int_T x\,dA=\frac13\int_0^1 x\,dx=\frac16.

   Divide by the area to get the centroid coordinate :math:`1/3`. Two different powers on the same edge give area and first moment.

   .. rubric:: Divergence identity for a three-dimensional fragment

   Set :math:`u=x-c` with :math:`c` the volume row center. Differentiate each component :math:`u_i u^\alpha` with respect to its coordinate.

   .. math::

      \nabla\cdot(u\,u^\alpha)
         =\sum_{i=1}^3(1+\alpha_i)u^\alpha
         =(3+|\alpha|)u^\alpha.

   Apply the divergence theorem to a fragment with a closed, piecewise smooth boundary. Translate the :doc:`normal moments <moments>` of every face to :math:`c` and apply the incidence sign :math:`\sigma_{VF}` to point out of the fragment. Write :math:`e_i` for the ith unit multi-index. Then

   .. math::

      M^\alpha(c)=\frac{1}{3+|\alpha|}
          \sum_{F\subset\partial V}\sigma_{VF}
          \sum_{i=1}^3 N_{F,i}^{\alpha+e_i}(c).

   Include openings, exterior faces and EB patches. Two adjacent fragments share a reference row and use opposite signs. The extra normal degree :math:`p+1` needed to recover volume degree :math:`p` is handled internally. Request the degrees you want to read.

   **Check the sphere.** Use its center as the common origin. On the three coordinate planes :math:`x\cdot\mathbf n=0`. On the sphere :math:`x\cdot\mathbf n=R`. Thus :math:`3V=RA_{\mathrm{EB}}`. With :math:`R=1/2` and :math:`A_{\mathrm{EB}}=\pi/8` this gives :math:`V=\pi/48`. Moving the expansion center may give nonzero terms on the planes.

   .. rubric:: Face integration and local subdivision

   :ref:`Schwartz et al. (2015) <m02-references-en>` relate domain and boundary integrals through the divergence theorem. M02 starts with the finite patches, trims and orientations already resolved by topology. Moment preparation reuses those material assignments.

   1. Regular boxes admit separate integration along each axis. Supported quadratic height graphs and quadratic meridians of revolution admit degree reduction with a direct quadrature check. Other charts use polynomial quadrature or comparisons between Gauss orders where applicable.
   2. Rapidly varying curvature can lead to large error estimates. Split the integration parameter domain and sum the pieces at a common center. This increases integration work while keeping the host cells and face identities fixed.
   3. A tiny volume can arise from cancellation of large face contributions. When needed, improve quadrature on the incident faces and recover moments on both sides again. See :doc:`accuracy and diagnostics <implementation>` for the subdivision count and error estimate in ``report()``.

   Next, :doc:`choose the physical measure and directions on a cylindrical mesh <cylindrical>`.

.. include:: contributors.inc

.. 2026-12-28 13:49 +0800 | Kunpeng Zhong | create (Codex-assisted)

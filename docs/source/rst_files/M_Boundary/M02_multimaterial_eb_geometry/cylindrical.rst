09. Cylindrical Geometry and Moments
====================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 周期接缝和轴线

   Cartesian 网格用三个直角方向。柱坐标网格沿半径、方位角和高度排列，角度 :math:`\phi` 从正 x 朝正 y 增大。半径为常数的格面本身可以是曲面。对整周均匀的 :math:`N_\phi` 个扇区，最后一个的正向邻居是第一个。轴上的所有角度对应同一物理位置。:math:`r=0` 没有有限面积的径向开口，不能借轴线把所有扇区直接连起来。

   例如给出四个扇区、径向和轴向各一格的单位圆柱。平面 :math:`x=0.25` 只切开正 x 一侧的两个扇区。故总计 :math:`2\times2+2=6` 个材料体。用 ``r*cos(phi)-0.25`` 重写平面，应得到相同的材料划分。

   整周只有一个扇区时，接缝的两侧可能指向同一个体。求闭合关系要保留两条关联。

   .. rubric:: 环形扇区的体积与面元

   取半径从 :math:`r_1` 到 :math:`r_2`、角宽 :math:`\Delta\phi`、高度 :math:`h` 的环形扇区。角方向一小段的实际长度是 :math:`r\,d\phi`。下式的面积下标表示保持不变的坐标。

   .. math::

      dV=r\,dr\,d\phi\,dz,\qquad
      \begin{aligned}
      dA_{r}&=r\,d\phi\,dz,\\
      dA_{\phi}&=dr\,dz,\\
      dA_z&=r\,dr\,d\phi.
      \end{aligned}

   体积是 :math:`\Delta\phi\,h(r_2^2-r_1^2)/2`。同样的径向宽度，在外圈占的体积更大。M02 返回的矩已经计入物理测度和实际角宽，读取后无需再乘 :math:`r` 或 :math:`2\pi`。

   .. rubric:: 圆柱侧面的 XYZ 与 RZ 法向矩

   - **XYZ** 用固定的物理坐标 :math:`(x,y,z)` 定义幂次和法向分量。跨越周期接缝时，:math:`x=r\cos\phi`、:math:`y=r\sin\phi` 仍然连续。对偏心球等非轴对称几何，使用这组矩。
   - **RZ** 对具备旋转支撑的几何开放。幂次只有 :math:`(r,z)` 两个方向，``normal`` 仍返回三个分量，顺序为每个积分点的局部 :math:`(r,\phi,z)`。整周圆柱侧面向外时，每一点都有 :math:`n_r=1`。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/radial.svg
      :align: center
      :width: 800px
      :alt: 整周圆柱俯视图和不同角度处的法向分量。

      解析示意。左图中相对两点的 XYZ 法向相反。右图先在各点的局部基上取分量，再沿圆周积分。

   半径为 :math:`R`、高为 :math:`h` 的整周圆柱侧面，面积是 :math:`2\pi Rh`。XYZ 的零次法向矩是零向量，RZ 的零次法向矩为 :math:`(2\pi Rh,0,0)`。先把 XYZ 向量加完再旋转，已经无法找回这个径向分量。

   .. rubric:: 轴向原函数与体矩恢复

   令 :math:`i,j` 分别为径向和轴向次数。取只有轴向分量的向量场，该分量为 :math:`(r-c_r)^i(z-c_z)^{j+1}/(j+1)`。对 :math:`z` 求导即可得到被积函数，且物理测度中的 :math:`r` 与 :math:`z` 无关。把面矩都移到同一中心 :math:`c` 后，

   .. math::

      \begin{aligned}
      M_{\mathrm{rz}}^{i,j}
        &=\int_V(r-c_r)^i(z-c_z)^j\,dV\\
        &=\frac{1}{j+1}\sum_{F\subset\partial V}
           \sigma_{VF}N_{F,z}^{i,j+1}(c).
      \end{aligned}

   取 :math:`i=j=0`，对于上面的环形扇区，只有顶面和底面的轴向分量有贡献。两端的差恰好给出高度 :math:`h`。

   .. rubric:: 霍尔通道 0–8 次矩的解析验证

   :doc:`通道 <validation>` 的内外半径依次为 :math:`b=35` mm、:math:`a=50` mm，出口高度 :math:`c=25` mm。出口以下，等离子体占一圈环带。出口以上，它占满圆盘。下面用 :download:`霍尔 C++ 程序 <../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_moments.cpp>` 申请三类 RZ 矩。绘图需要 Python 3.10+ 和 Matplotlib 3.6+。

   .. code-block:: bash

      bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh --moments

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_moments.cpp
      :language: cpp
      :start-at: const auto hall =
      :end-at: const auto mg =
      :dedent: 4

   ``request.xyz.reset()`` 表示这次只需要 RZ。``ml`` 对应三层网格，``mg`` 对应粗化后的网格。后文会解释如何选择这些层上的体和面。

   **用解析积分核对 0–8 阶矩。** :doc:`霍尔示例 <examples>` 的柱网格取 :math:`R_{\max}=H=70` mm，半径上界与隐函数参数 R 含义不同。对 :math:`r^p` 分别计算出口开口的面积分 :math:`A_p`、全部等离子体的体积分 :math:`V_p` 和壁面上乘等离子体外法向分量 :math:`n_r` 的面积分 :math:`N_p`。用米代入各长度，体矩单位为 :math:`\mathrm{m}^{3+p}`，两类面矩单位为 :math:`\mathrm{m}^{2+p}`。

   .. math::

      \begin{aligned}
      A_p &= \frac{2\pi}{p+2}(a^{p+2}-b^{p+2}),\\
      V_p &= c A_p + (H-c)\frac{2\pi R_{\max}^{p+2}}{p+2},\\
      N_p &= 2\pi c(a^{p+1}-b^{p+1}).
      \end{aligned}

   圆柱侧壁的外法向在内壁指向轴线，在外壁背离轴线。水平端面的 :math:`n_r=0`。因此 :math:`N_0` 是两个侧壁面积之差。RZ 行已含角向范围和物理测度。若展开中心半径为 :math:`s`，按 :math:`r^p=\sum_{k=0}^p\binom{p}{k}s^{p-k}(r-s)^k` 合并各阶局部矩。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/hall_moments.svg
      :align: center
      :width: 850px
      :alt: 霍尔通道的出口和壁面法向，三类径向矩及其逐阶相对误差。

      左图显示积分范围与法向。右图实线连接解析值，标记取自 C++ 输出。纵轴以各自的零阶解析值乘 :math:`R_{\max}^p` 归一化。下图显示原始积分的有符号相对误差。本次图中最大绝对相对误差为 :math:`1.72\times10^{-15}`。

   :download:`独立核对脚本 <../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/moments.py>` 检查全部 27 项。缺行、非有限值或任一相对误差的绝对值超过 :math:`5\times10^{-11}` 都会失败。

   下一步看 :doc:`为什么这些积分可以从细层继承 <hierarchy>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Seam and axis

   A Cartesian mesh uses three rectangular directions. A cylindrical mesh orders radius, azimuth and height. Angle :math:`\phi` increases from positive x towards positive y. A constant-radius grid face can itself be curved. For :math:`N_\phi` uniform sectors over a full turn, the positive neighbor of the last sector is the first. All angles at the axis describe the same physical position. At :math:`r=0` there is no finite-area radial opening through which all sectors could connect.

   Consider a unit cylinder with one radial interval, one height interval and four sectors. The plane :math:`x=0.25` cuts just the two sectors on the positive x side. Count :math:`2\times2+2=6` fragments. Writing ``r*cos(phi)-0.25`` gives the same physical partition.

   With a single full-turn sector the two sides of the seam can refer to the same fragment. Keep both incidences when checking closure.

   .. rubric:: Volume and surface elements of an annular sector

   Take an annular sector spanning radii :math:`r_1` to :math:`r_2`, angle :math:`\Delta\phi` and height :math:`h`. The physical length of an angular increment is :math:`r\,d\phi`. An area subscript below denotes the coordinate held fixed.

   .. math::

      dV=r\,dr\,d\phi\,dz,\qquad
      \begin{aligned}
      dA_{r}&=r\,d\phi\,dz,\\
      dA_{\phi}&=dr\,dz,\\
      dA_z&=r\,dr\,d\phi.
      \end{aligned}

   The volume is :math:`\Delta\phi\,h(r_2^2-r_1^2)/2`. A strip of given radial width occupies more volume at larger radius. M02 already includes the physical measure and actual angular extent. No extra factor of :math:`r` or :math:`2\pi` is needed.

   .. rubric:: XYZ and RZ normal moments on a cylindrical wall

   - **XYZ** uses fixed physical coordinates :math:`(x,y,z)` for both powers and vector components. Across the periodic seam, :math:`x=r\cos\phi` and :math:`y=r\sin\phi` stay continuous. Use these moments for non-axisymmetric surfaces such as an off-axis sphere.
   - **RZ** is available for supported geometry of revolution. Powers use just :math:`(r,z)`. The three values returned by ``normal`` are integrated in the pointwise local :math:`(r,\phi,z)` frame. The outward radial component on the full cylindrical side is everywhere :math:`n_r=1`.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/radial.svg
      :align: center
      :width: 800px
      :alt: Top view of a cylinder and normal components at several angles.

      Analytical sketch. Opposite points on the left have opposite XYZ normals. On the right, take components in the local frame at each point before integrating.

   The side of a full cylinder of radius :math:`R` and height :math:`h` has area :math:`2\pi Rh`. The zeroth XYZ normal moment is zero. Its RZ counterpart is :math:`(2\pi Rh,0,0)`. Rotating the integrated XYZ vector cannot recover this radial component.

   .. rubric:: Volume moments from an axial primitive

   Let :math:`i,j` denote radial and axial degrees. Use a vector field whose only nonzero component is :math:`(r-c_r)^i(z-c_z)^{j+1}/(j+1)` in the axial direction. Its z derivative gives the integrand, and the factor :math:`r` in the measure is independent of :math:`z`. Translate all face moments to a common center :math:`c` to obtain

   .. math::

      \begin{aligned}
      M_{\mathrm{rz}}^{i,j}
        &=\int_V(r-c_r)^i(z-c_z)^j\,dV\\
        &=\frac{1}{j+1}\sum_{F\subset\partial V}
           \sigma_{VF}N_{F,z}^{i,j+1}(c).
      \end{aligned}

   Set :math:`i=j=0` for the annular sector. Only the two caps contribute to the axial sum. The difference in their heights gives exactly :math:`h`.

   .. rubric:: Analytical checks for Hall channel moments through degree eight

   The :doc:`channel <validation>` has inner and outer radii :math:`b=35` mm and :math:`a=50` mm, with the outlet at :math:`c=25` mm. Plasma fills an annulus below the outlet and a full disk above it. Request all three RZ families in the :download:`Hall C++ example <../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_moments.cpp>`. Plotting uses Python 3.10+ and Matplotlib 3.6+.

   .. code-block:: bash

      bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh --moments

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_moments.cpp
      :language: cpp
      :start-at: const auto hall =
      :end-at: const auto mg =
      :dedent: 4

   ``request.xyz.reset()`` selects an RZ-only calculation. The example uses ``ml`` for the three mesh levels and ``mg`` for their coarsened result. The next lesson explains where the fragments and faces come from.

   **Check degrees 0–8 by analytic integration.** The :doc:`Hall example <examples>` uses a cylindrical grid with :math:`R_{\max}=H=70` mm. The grid radius differs from the implicit function parameter R. Integrate :math:`r^p` over the open outlet for :math:`A_p` and the entire plasma for :math:`V_p`. For :math:`N_p`, integrate :math:`r^p n_r` over the plasma–wall interface using the outward plasma normal. Enter lengths in metres. Volume moments have units :math:`\mathrm{m}^{3+p}` and both surface moments have units :math:`\mathrm{m}^{2+p}`.

   .. math::

      \begin{aligned}
      A_p &= \frac{2\pi}{p+2}(a^{p+2}-b^{p+2}),\\
      V_p &= c A_p + (H-c)\frac{2\pi R_{\max}^{p+2}}{p+2},\\
      N_p &= 2\pi c(a^{p+1}-b^{p+1}).
      \end{aligned}

   The normal points toward the axis at the inner wall and away at the outer wall. Horizontal caps have :math:`n_r=0`, so :math:`N_0` is the difference of the two cylindrical wall areas. RZ rows include the angular extent and physical measure. For each row centred at radius :math:`s`, expand :math:`r^p=\sum_{k=0}^p\binom{p}{k}s^{p-k}(r-s)^k` before summing.

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/hall_moments.svg
      :align: center
      :width: 850px
      :alt: Hall outlet and wall normals, three radial moment sequences and relative errors by degree.

      The section shows the integration regions and normals. Lines connect analytic values and markers show C++ output. The plot scales each series by its analytic zeroth moment times :math:`R_{\max}^p`. The bars show signed relative errors in the original integrals. The largest absolute relative error in this run was :math:`1.72\times10^{-15}`.

   The :download:`independent checker <../../../../../examples/M02_multimaterial_eb_geometry/hall_channel/moments.py>` verifies all 27 entries. Missing rows, nonfinite values and absolute relative errors above :math:`5\times10^{-11}` fail the check.

   Next, :doc:`inherit these integrals from finer levels <hierarchy>`.

.. include:: contributors.inc

.. 2026-12-28 13:49 +0800 | Kunpeng Zhong | create (Codex-assisted)

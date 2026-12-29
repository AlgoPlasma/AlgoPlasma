01. A Sphere in One Cell
========================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 球面切割单格

   取边长 :math:`1\,\mathrm{m}` 的立方体，三个坐标都从 0 到 1。下文在表达式中使用以米为单位的坐标数值。在原点放置半径 :math:`0.5\,\mathrm{m}` 的球，球内是等离子体，球外是壁材。格子只容纳球的八分之一。

   .. math::

      f(x,y,z)=x^2+y^2+z^2-\tfrac14.

   在原点，:math:`f=-1/4`。沿正 x 方向走到 :math:`x=1/2` 时碰到球面，继续走就进入壁材。这里约定 :math:`f<0` 表示等离子体，:math:`f>0` 表示壁材，双方共用的球面部分是嵌入边界（EB）。

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/octant.svg
      :align: center
      :width: 800px
      :alt: 八分之一球、六个格面的展开图和两种材料。

      解析示意。左边绿色曲面是 EB。中间上排三个过原点的格面各分成蓝色和沙色两片，下排三面全为壁材。右图的 P 表示等离子体，W 表示壁材。

   .. rubric:: 面数与关联数

   在一个网格单元（cell）内，同一种材料的每个连通区域称为一个 **材料体（fragment）**。这里等离子体和壁材各占一个连通区域，所以一格里有两个材料体。

   把每张面只数一次。经过原点的三个格面各被切成两片，另外三个格面各保留一整片。加上格内的一张球面，共有

   .. math::

      N_\mathrm{face}=3\times2+3+1=10.

   从一个材料体看一张面，形成一条 **关联（incidence）**。从等离子体出发，能看到三片外边界和球面。从壁材出发，能看到六片外边界和同一张球面。于是

   .. math::

      N_\mathrm{incidence}=(3+1)+(6+1)=11.

   球面只算一张面，却同时属于两个材料体，因此有两条关联。

   如果在右边再接一格壁材，原来的右侧外边界就成了两格壁材的共享面。相邻两格中，同种材料能通过共享面相连的每一片连通区域称为一个 **普通开口（opening）**。本例中，整个共享面就是一个开口。

   .. rubric:: 建图流程

   先验证函数和材料规则，再判断球面在哪些面上出现。随后在格内区分材料体，核对共享面的两侧，最后才给实体分配可查询的身份。图中保存几何与关联，调用者可以在图外按身份绑定密度和电势。

   .. rubric:: 拓扑不变时的体积与面积变化

   把半径记为 :math:`R`。只要 :math:`0<R<1\,\mathrm m`，等离子体体积和球面片面积都等于整球相应量的八分之一。这里只算弯曲的 EB 面积，三个平面片另计。

   .. math::

      V=\frac{1}{8}\frac{4\pi R^3}{3}=\frac{\pi R^3}{6},\qquad
      A_{\mathrm{EB}}=\frac{4\pi R^2}{8}=\frac{\pi R^2}{2}.

   .. container:: m02-octant-lab

      取 :math:`R=0.5\,\mathrm m`，得 :math:`V=\pi/48\,\mathrm{m^3}`、:math:`A_{\mathrm{EB}}=\pi/8\,\mathrm{m^2}`。

   解析演示。拖动半径观察过球心的截面，读数按上式计算。半径减半，面积变为原来的四分之一，体积变为八分之一。

   **小测**　把半径缩小到 :math:`0.3\,\mathrm{m}`，试着重新计算面数和关联数。

   **答案**　仍有 10 张面、11 条关联。球面仍然只与经过原点的三个格面相交。球面面积和两种材料的体积都变了，连接关系保持不变。

   下一步看 :doc:`运行单格算例，核对这两个数 <examples>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: A sphere in one cell

   Take the unit cube with coordinates from 0 to 1. Expressions use numerical coordinates in metres. Centre a sphere of radius :math:`0.5\,\mathrm{m}` at the origin, with plasma inside and wall material outside. One octant of the sphere lies in the cell.

   .. math::

      f(x,y,z)=x^2+y^2+z^2-\tfrac14.

   At the origin :math:`f=-1/4`. Move along the positive x axis. At :math:`x=1/2` you meet the sphere and then enter the wall. Here :math:`f<0` means plasma and :math:`f>0` means wall. The shared spherical patch is the embedded boundary (EB).

   .. figure:: /images/M_Boundary/M02_multimaterial_eb_geometry/octant.svg
      :align: center
      :width: 800px
      :alt: A spherical octant, six box faces and two material regions.

      Analytical sketch. Green marks the EB. Each of the three faces through the origin splits into blue and sand patches. The opposite faces are all wall. P denotes plasma and W denotes wall material.

   .. rubric:: Faces and incidences

   Each connected region of a single material inside a cell is a **fragment**. The plasma and the wall each form one connected region, giving two fragments in this cell.

   Count each distinct face once. The three cell faces through the origin split into two patches each. The three opposite faces stay whole. Including the curved face inside the cell gives

   .. math::

      N_\mathrm{face}=3\times2+3+1=10.

   An **incidence** records one use of a face by a fragment. Plasma sees three exterior patches and the sphere. The wall sees six exterior patches and the same sphere. Thus

   .. math::

      N_\mathrm{incidence}=(3+1)+(6+1)=11.

   Visiting every fragment's faces counts the EB twice.

   Adding a wall cell to the right turns the right exterior face into a shared face. Each connected patch through which the same material continues from one cell to the next is an **opening**. Here the entire shared face is one opening.

   .. rubric:: Graph construction

   Validate the functions and material rules, then find the box faces that meet the sphere. Identify fragments inside the cell, match both sides of shared faces and give the entities queryable identities. The graph stores geometry and incidences. Callers can associate density and potential with these identities in separate storage.

   .. rubric:: Changes in volume and area at fixed connectivity

   Let :math:`R` be the radius. For :math:`0<R<1\,\mathrm m`, the plasma volume and the curved area are one eighth of their full-sphere values. The three flat patches have their own areas.

   .. math::

      V=\frac{1}{8}\frac{4\pi R^3}{3}=\frac{\pi R^3}{6},\qquad
      A_{\mathrm{EB}}=\frac{4\pi R^2}{8}=\frac{\pi R^2}{2}.

   .. container:: m02-octant-lab

      At :math:`R=0.5\,\mathrm m`, :math:`V=\pi/48\,\mathrm{m^3}` and :math:`A_{\mathrm{EB}}=\pi/8\,\mathrm{m^2}`.

   Analytical illustration. Vary the radius in a section through the sphere center. The readings use the formulas above. Halving the radius divides area by four and volume by eight.

   **Quick quiz.** Reduce the radius to :math:`0.3\,\mathrm{m}` and count the faces and incidences again.

   **Answer.** There are still 10 faces and 11 incidences. The sphere still cuts only the three cell faces through the origin. The curved area and both volumes change while connectivity stays the same.

   Next, :doc:`run the single-cell examples and check both values <examples>`.

.. include:: contributors.inc

.. 2026-12-28 13:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)

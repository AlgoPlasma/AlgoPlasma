References and Acknowledgments
==============================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 方法来源与参考软件

   - `M. S. Day, P. Colella, M. J. Lijewski, C. A. Rendleman & D. L. Marcus (1998), Embedded Boundary Algorithms for Solving the Poisson Equation on Complex Domains <https://escholarship.org/uc/item/7xq402q1>`__。:doc:`连通图 <graph>` 和 :doc:`粗化 <hierarchy>` 借鉴了用局部图记录切格及从细图合并粗体的思路。
   - `P. Schwartz et al. (2015), High-accuracy embedded boundary grid generation using the divergence theorem <https://doi.org/10.2140/camcos.2015.10.83>`__。:doc:`高阶矩计算 <integration>` 以文中的散度定理、矩递推和局部细分为起点。多材料面的共享方向和 :doc:`柱坐标物理矩 <cylindrical>` 采用 M02 的约定。
   - `Chombo 3.2 EBGraph <https://davis.lbl.gov/Manuals/CHOMBO-RELEASE-3.2/classEBGraph.html>`__。对照体、面、邻接和粗细对应的组织方式。M02 还按材料与实际几何范围区分开口、界面及低维接触。
   - `AMReX EB2 <https://amrex-codes.github.io/amrex/docs_html/EB.html>`__。参考隐函数组合、网格层级和几何数据组织。Chombo 和 AMReX 均为设计参考，可独立构建 M02。

   .. rubric:: 计算库与致谢

   感谢下列项目的开发者与维护者。版本为 M02 已核对的构建组合，具体组件和来源见 :download:`THIRD_PARTY_NOTICES.md <../../../../../M_Boundary/M02_multimaterial_eb_geometry/notices/THIRD_PARTY_NOTICES.md>`。

   - `IBEX 2.9 <https://ibex-team.github.io/ibex-lib/interval.html>`__、GAOL 和 Ultim 提供区间运算环境。`MPFR <https://www.mpfr.org/>`__ 用于定向舍入。`GMP <https://gmplib.org/>`__ 支持高精度整数和有理数计算。
   - `CGAL Algebraic Kernel <https://doc.cgal.org/latest/Algebraic_kernel_d/index.html>`__、CGAL Core 和相关计算几何组件提供代数根、曲线、精确分区与布尔操作。参考构建使用 CGAL 5.6。构建过程在构建目录生成部分经过校验和调整的私有头文件，保留原安装与来源信息。
   - `Boost <https://www.boost.org/>`__ 为部分连通分量计算和基础工具提供支持。`nlohmann/json <https://json.nlohmann.me/>`__ 解析结构化输入。
   - `NumPy <https://numpy.org/>`__ 和 `Matplotlib <https://matplotlib.org/>`__ 用于数据处理和科学绘图。正文区分解析示意、C++ 输出与实测数据。

   本模块许可见 :download:`LICENSE <../../../../../M_Boundary/M02_multimaterial_eb_geometry/LICENSE>`。库的依赖和许可声明保留在随附说明中。图由本文方程、仓库示例及 :doc:`历史测试数据 <implementation>` 绘制。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Methods and reference implementations

   - `M. S. Day, P. Colella, M. J. Lijewski, C. A. Rendleman & D. L. Marcus (1998), Embedded Boundary Algorithms for Solving the Poisson Equation on Complex Domains <https://escholarship.org/uc/item/7xq402q1>`__. The :doc:`graph <graph>` and :doc:`coarsening <hierarchy>` lessons draw on its representation of cut cells and aggregation from fine graphs.
   - `P. Schwartz et al. (2015), High-accuracy embedded boundary grid generation using the divergence theorem <https://doi.org/10.2140/camcos.2015.10.83>`__. The :doc:`integration lesson <integration>` draws on its divergence identities, moment recurrence and local subdivision. Shared material faces and :doc:`cylindrical moments <cylindrical>` use M02 conventions.
   - `Chombo 3.2 EBGraph <https://davis.lbl.gov/Manuals/CHOMBO-RELEASE-3.2/classEBGraph.html>`__. Compare volume, face, neighbor and coarsening relationships. M02 also identifies material sides, separate openings, interfaces and lower-dimensional contacts by their actual extent.
   - `AMReX EB2 <https://amrex-codes.github.io/amrex/docs_html/EB.html>`__. Reference for implicit function composition, mesh levels and the organization of geometry data. M02 builds independently of both Chombo and AMReX.

   .. rubric:: Software acknowledgments

   We thank the developers and maintainers of these projects. Versions refer to tested M02 configurations. See :download:`THIRD_PARTY_NOTICES.md <../../../../../M_Boundary/M02_multimaterial_eb_geometry/notices/THIRD_PARTY_NOTICES.md>` for components, modifications and attribution.

   - `IBEX 2.9 <https://ibex-team.github.io/ibex-lib/interval.html>`__, GAOL and Ultim supply interval computation. `MPFR <https://www.mpfr.org/>`__ supports directed rounding. `GMP <https://gmplib.org/>`__ provides multiprecision integer and rational arithmetic.
   - `CGAL Algebraic Kernel <https://doc.cgal.org/latest/Algebraic_kernel_d/index.html>`__, CGAL Core and associated geometry packages support algebraic roots, curves, exact partitions and Boolean operations. The reference build uses CGAL 5.6. It generates selected verified and modified private headers in the build tree, preserving installed files and provenance.
   - `Boost <https://www.boost.org/>`__ supplies utilities and some connected-component computations. `nlohmann/json <https://json.nlohmann.me/>`__ parses structured input.
   - `NumPy <https://numpy.org/>`__ and `Matplotlib <https://matplotlib.org/>`__ support data handling and scientific plots. Captions distinguish analytical sketches, C++ output and measurements.

   See the component :download:`LICENSE <../../../../../M_Boundary/M02_multimaterial_eb_geometry/LICENSE>` and accompanying dependency notices. Figures use equations in these lessons, repository examples and :doc:`historical measurements <implementation>`.

.. 2026-12-27 15:52 +0800 | Kunpeng Zhong | edit (Codex-assisted)

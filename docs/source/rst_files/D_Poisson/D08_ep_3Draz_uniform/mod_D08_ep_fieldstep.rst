mod_D08_ep_fieldstep.f90
------------------------

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh ap-d08-doc

   .. rubric:: 直接用途

   需要在多个进程上一起求电势时，使用这个模块。它调用 D03 求解泊松方程，再把求出的电势代回方程，检查误差是否在允许范围内。

   .. rubric:: 公开入口与 include 关系

   .. code-block:: fortran

      use mod_D08_ep_fieldstep, only: sub_D08_ep_solve

   - :doc:`sub_D08_ep_solve`

   .. rubric:: 调用注意

   子程序由模块通过 ``include`` 引入，只编译模块文件。 先编译 D03 与 D08 本地装配模块，链接双精度 HYPRE。所有进程按相同顺序初始化、更新、释放。

   验证见 :doc:`/tests/001_poisson/D08_ep_3Draz_uniform`。

.. container:: ap-lang ap-lang-en ap-d08-doc

   .. rubric:: Direct Purpose

   This module wraps the collective D03/HYPRE solve. Residual checks and error reporting are private.

   .. rubric:: Public Entries and Includes

   .. code-block:: fortran

      use mod_D08_ep_fieldstep, only: sub_D08_ep_solve

   - :doc:`sub_D08_ep_solve`

   .. rubric:: Usage Notes

   The module includes the routine sources. Compile only the module file. Build D03 and the local D08 kernels first. Link double-precision HYPRE. Initialize, update and release in the same order on all ranks.

   See :doc:`/tests/001_poisson/D08_ep_3Draz_uniform`.
.. 2026-12-17 13:23 +08:00 | Zhijun Zhou
.. 2026-12-17 14:44 +08:00 | Zhijun Zhou

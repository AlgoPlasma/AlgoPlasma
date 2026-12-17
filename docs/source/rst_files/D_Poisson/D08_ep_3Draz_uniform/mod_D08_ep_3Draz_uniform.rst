mod_D08_ep_3Draz_uniform.f90
----------------------------

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language switch">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh ap-d08-doc

   .. rubric:: 直接用途

   这个模块在本地单元计算响应系数并装配七点矩阵。单独验证时无需链接 MPI 和 HYPRE。

   .. rubric:: 公开入口与 include 关系

   .. code-block:: fortran

      use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa, sub_D08_ep_assemble

   - :doc:`sub_D08_ep_kappa`
   - :doc:`sub_D08_ep_assemble`

   .. rubric:: 调用注意

   子程序由模块通过 ``include`` 引入，只编译模块文件。 先计算本地系数，再填充分区和周期保护层。直接调用求势接口时，由该接口完成装配。

   验证见 :doc:`/tests/001_poisson/D08_ep_3Draz_uniform`。

.. container:: ap-lang ap-lang-en ap-d08-doc

   .. rubric:: Direct Purpose

   This module computes the local response and assembles the seven-point matrix. Local tests need neither MPI nor HYPRE.

   .. rubric:: Public Entries and Includes

   .. code-block:: fortran

      use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa, sub_D08_ep_assemble

   - :doc:`sub_D08_ep_kappa`
   - :doc:`sub_D08_ep_assemble`

   .. rubric:: Usage Notes

   The module includes the routine sources. Compile only the module file. Compute the response, then fill partition and periodic halos. The collective solver performs assembly internally.

   See :doc:`/tests/001_poisson/D08_ep_3Draz_uniform`.
.. 2026-12-17 13:23 +08:00 | Zhijun Zhou

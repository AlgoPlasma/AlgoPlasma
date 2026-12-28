11. Updating a Geometry Snapshot
================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language">
     <button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button>
     <button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button>
   </div>

.. container:: ap-lang ap-lang-zh m02-lesson

   .. rubric:: 壁面移动后的几何更新

   在边长 1 m 的立方体中，水平壁面从 :math:`z=0.375` m 移到 :math:`z=0.40625` m。壁面下方仍然只有一个体，体积却从 0.375 变成了 :math:`0.40625\,\mathrm{m^3}`。即使体数和面数都没变，原来的矩也已经过时。

   可变 EB 的位置由宿主更新。宿主可以交给 Geometry 一份新的节点标量场（level set），用零值面表示两种材料的分界。Geometry 根据这份输入建立新图并准备新矩表。

   .. rubric:: 水平壁面的快照替换示例

   沿用 :doc:`第二讲 <examples>` 的构建目录，运行 :download:`水平壁面示例 <../../../../../examples/M02_multimaterial_eb_geometry/level_set_step.cpp>`。

   .. code-block:: bash

      cmake --build .build-m02 --parallel 2 --target level_set_step
      .build-m02/level_set_step

   下列片段从宿主已经给出新数据 ``field`` 的地方开始。同步更新几何和图的版本，检查新图，按需比较前后两份节点场对应的图，再准备矩表。

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/level_set_step.cpp
      :language: cpp
      :start-at: request.version="1";
      :end-at: auto candidate=
      :dedent: 4

   示例中的 ``checked`` 会在失败处停止。检查通过后再换用新的只读对象，从它的 ``topology()`` 重新取得体、面标识。旧表只描述旧边界。前一步成功无法保证下一步仍可解析，失败时保留上一次可用的快照，读出本次诊断。

   :ref:`节点输入约定 <m02-nodes-zh>` · 下一步看 :doc:`如何检查精度、开销和诊断 <implementation>`。

.. container:: ap-lang ap-lang-en m02-lesson

   .. rubric:: Geometry updates after wall motion

   In a cube of side 1 m, a horizontal wall moves from :math:`z=0.375` m to :math:`z=0.40625` m. There is still one fragment below it, yet the volume changes from 0.375 to :math:`0.40625\,\mathrm{m^3}`. The previous moments are out of date even when fragment and face counts stay the same.

   The host updates a moving EB. It can supply Geometry with a new nodal scalar field (level set) whose zero surface separates two materials. Geometry builds a new graph and prepares moments for that input.

   .. rubric:: Snapshot replacement for a horizontal wall

   Use the build from :doc:`lesson 2 <examples>` to run the :download:`horizontal wall example <../../../../../examples/M02_multimaterial_eb_geometry/level_set_step.cpp>`.

   .. code-block:: bash

      cmake --build .build-m02 --parallel 2 --target level_set_step
      .build-m02/level_set_step

   This excerpt starts once the host has supplied the new ``field``. Update the geometry and graph versions, check the graph, optionally compare the two nodal snapshots and then prepare moments.

   .. literalinclude:: ../../../../../examples/M02_multimaterial_eb_geometry/level_set_step.cpp
      :language: cpp
      :start-at: request.version="1";
      :end-at: auto candidate=
      :dedent: 4

   The example's ``checked`` stops at the failing operation. Switch to the new read-only object only after validation. Obtain fresh fragment and face identifiers from its ``topology()``. The old table describes only the previous boundary. A successful step cannot guarantee that the next input is resolvable. On failure, keep the last usable snapshot and read the new diagnostics.

   :ref:`Nodal input conventions <m02-nodes-en>` · Next, :doc:`check accuracy, cost and diagnostics <implementation>`.

.. include:: contributors.inc

.. 2026-12-28 13:52 +0800 | Kunpeng Zhong | create (Codex-assisted)

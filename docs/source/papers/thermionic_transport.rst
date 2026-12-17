Thermionic electron transport across a plasma gap
=================================================

.. raw:: html

   <div class="ap-language-switch" role="group" aria-label="Language"><button type="button" class="ap-lang-button" data-ap-set-lang="zh">中文</button><button type="button" class="ap-lang-button" data-ap-set-lang="en">English</button></div>

Wushun Zhang, Weixing Zhou, Yinjian Zhao. `Full-gap kinetic limitation of thermionic-electron transport for electron transpiration cooling <https://doi.org/10.1016/j.ast.2026.113517>`__.
*Aerospace Science and Technology* 179 (2026), 113517.
`arXiv:2605.07083v1 <https://arxiv.org/abs/2605.07083v1>`__.

.. _etc-main-script:

.. container:: ap-lang ap-lang-zh

   .. rubric:: 阴极发射的电子更多，为什么净通量反而下降？

   电子从受热的阴极表面逸出时，会带走能量，使表面冷却。部分电子在间隙中折返，把能量带回阴极，削弱了冷却效果。

   在一维 WarpX 模拟中，阴极和阳极相距 10 cm，电势分别为 0 V 和 40 V，间隙内充满氦等离子体。我们在阴极表面统计电子的进出，**用发射通量减去回流通量，得到净通量。**

   **原始模拟主脚本**　`查看并下载 picmi_He_energy.py <../_static/papers/thermionic_transport/data.html?zh#etc-main-script>`__　·　发射通量为 7.25 × 10¹⁹ m⁻² s⁻¹。

   **完整补充材料**　`Zenodo DOI 10.5281/zenodo.25314268 <https://doi.org/10.5281/zenodo.25314268>`__　·　中英文讲解视频、数据、脚本和 WarpX 源码。

.. container:: ap-lang ap-lang-en

   .. rubric:: Why can a cathode emit more electrons yet deliver a lower net flux?

   Electrons carry energy away as they leave a hot cathode, cooling its surface. Some turn back in the plasma and return energy to the cathode, reducing the cooling effect.

   Our one-dimensional WarpX simulations track electrons across a 10 cm gap filled with helium plasma. The cathode is at 0 V and the anode at 40 V. **The net flux of emitted electrons is the emission flux minus the flux returning to the cathode.**

   **Original simulation script** · `View and download picmi_He_energy.py <../_static/papers/thermionic_transport/data.html?en#etc-main-script>`__ · Emission flux of 7.25 × 10¹⁹ m⁻² s⁻¹.

   **Full archive** · `Zenodo DOI 10.5281/zenodo.25314268 <https://doi.org/10.5281/zenodo.25314268>`__ · Videos in Chinese and English, data, scripts and WarpX source code.

.. _etc-flux-8m:

.. raw:: html

   <iframe id="etc-plots" src="../_static/papers/thermionic_transport/data.html?embed#etc-flux-8m"
           title="热发射电子输运交互图" width="100%" height="470"
           style="display:block;border:0;margin:0 0 1.5rem"></iframe>
   <script>
   (() => {
     const plots = document.getElementById("etc-plots");
     function syncLanguage() {
       const en = document.documentElement.dataset.apLang === "en";
       plots.title = en ? "Interactive plots of thermionic electron transport" : "热发射电子输运交互图";
       plots.contentWindow.postMessage({type:"etc-language", lang:en ? "en" : "zh"}, "*");
     }
     plots.addEventListener("load", syncLanguage);
     new MutationObserver(syncLanguage).observe(document.documentElement, {attributeFilter:["data-ap-lang"]});
     window.addEventListener("message", e => {
       if (e.source !== plots.contentWindow || e.data?.type !== "etc-height") return;
       if (Number.isFinite(e.data.height) && e.data.height > 0) plots.height = Math.ceil(e.data.height);
     });
     syncLanguage();
   })();
   </script>

.. container:: ap-lang ap-lang-zh

   `图 3 和表 2 <../_static/papers/thermionic_transport/data.html?zh#etc-flux-8m>`__ 显示，发射通量从 7.00 增至 7.25，增幅只有 3.6%，回流通量却从 0.90 增至 4.17。新增的回流超过了新增的发射，**净通量从 6.10 降至 3.08，几乎减半**。

.. container:: ap-lang ap-lang-en

   Two cases in `Fig. 3 and Table 2 <../_static/papers/thermionic_transport/data.html?en#etc-flux-8m>`__ stand out. The emission flux rises by just 3.6%, from 7.00 to 7.25, while the returning flux rises from 0.90 to 4.17. The extra backflow far exceeds the extra emission, so **the net flux falls by nearly half, from 6.10 to 3.08.**

.. _etc-field-profiles:

.. container:: ap-lang ap-lang-zh

   .. rubric:: 图 5 · 电势变化如何影响电子回流？

   主脚本中设定的发射通量为 **7.25 × 10¹⁹ m⁻² s⁻¹**。电子与氦原子碰撞后，可能转向阴极。要回到阴极，电子还需要足够的轴向动能越过沿途的电势垒。

   `图 5 <../_static/papers/thermionic_transport/data.html?zh#etc-field-profiles>`__ 展示了这一算例中电势和密度随时间的变化。从 0.67 μs 到 33.61 μs，间隙中点电势从 39.79 V 降至 3.56 V。从中点向阴极运动的电子遇到的势垒随之降低，更容易返回阴极。

.. container:: ap-lang ap-lang-en

   .. rubric:: Figure 5 · How does the potential profile affect electron backflow?

   The main script sets the emission flux to **7.25 × 10¹⁹ m⁻² s⁻¹**. A collision with a helium atom can redirect an electron toward the cathode. To reach it, the electron still needs enough axial kinetic energy to cross the potential barrier along its path.

   `Fig. 5 <../_static/papers/thermionic_transport/data.html?en#etc-field-profiles>`__ shows how the potential and densities evolve in this case. Between 0.67 μs and 33.61 μs, the midgap potential falls from 39.79 V to 3.56 V. Electrons heading back from the midpoint now face a lower barrier.

.. _etc-steady:

.. container:: ap-lang ap-lang-zh

   `图 A.2 和表 A.4 <../_static/papers/thermionic_transport/data.html?zh#etc-steady>`__ 给出了同一算例的回流率。拖动滑块可比较不同时段。论文选取第 490 万至 500 万步（32.938–33.610 μs）作为统计时段。前后半段的平均回流率分别为 57.38% 和 57.53%，整个时段的平均值就是表 2 中的 **57.46%**。

.. container:: ap-lang ap-lang-en

   `Fig. A.2 and Table A.4 <../_static/papers/thermionic_transport/data.html?en#etc-steady>`__ show the return fraction for the same case. Move the slider to compare intervals. Over steps 4,900,000–5,000,000 (32.938–33.610 μs), the mean return fraction was 57.38% in the first half and 57.53% in the second. The mean over the full interval gives the **57.46%** reported in Table 2.

.. _etc-velocity:

.. container:: ap-lang ap-lang-zh

   .. rubric:: 不同发射强度下的电子轴向速度分布

   `图 7 <../_static/papers/thermionic_transport/data.html?zh#etc-velocity>`__ 同时统计背景电子和阴极发射的电子。默认显示第 240 万步（16.133 μs）时整个间隙内的速度分布。

   * **弱发射（1.50，蓝线）**　发射电子只占少数，零点附近的峰主要来自背景电子。
   * **中等发射（7.00，橙线）**　电子的轴向速度更分散，曲线变得低而宽。
   * **强发射（10.00，绿线）**　许多发射电子沿轴向运动缓慢，零点附近再次出现明显的峰。

   详细讲解见 `Zenodo 补充材料 <https://doi.org/10.5281/zenodo.25314268>`__ 中的 **视频 09《电子回流与净输运》**，从 **5:22「速度分布为什么会变」** 看起。

.. container:: ap-lang ap-lang-en

   .. rubric:: Axial electron velocity distributions at different emission levels

   `Fig. 7 <../_static/papers/thermionic_transport/data.html?en#etc-velocity>`__ includes both background electrons and electrons emitted by the cathode. The default view shows the full gap at step 2,400,000 (16.133 μs).

   * **Weak emission (1.50, blue).** Emitted electrons are a small minority. Background electrons account for most of the peak near zero.
   * **Moderate emission (7.00, orange).** Axial velocities span a wider range, so the curve is lower and broader.
   * **Strong emission (10.00, green).** Many emitted electrons move slowly along the axis, and a pronounced peak reappears near zero.

   For the physical explanation, open **Video 09, Backflow and net transport** in the `Zenodo supplement <https://doi.org/10.5281/zenodo.25314268>`__ and start at **5:19, “How velocities evolve”**.

.. container:: ap-lang ap-lang-zh

   **补充材料贡献者**　张武顺（Wushun Zhang）

.. container:: ap-lang ap-lang-en

   **Supplementary materials by** Wushun Zhang (张武顺)

.. 2026-12-06 16:36 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-06 16:48 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-06 23:08 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-06 23:55 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 18:10 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 18:57 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 19:38 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 19:49 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 19:51 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 19:54 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 20:09 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 20:28 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 20:29 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 20:33 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 20:36 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-12 23:49 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-13 00:22 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-13 11:31 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-14 12:26 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-14 12:39 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-14 13:16 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-14 17:05 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-14 17:46 +0800 | Wushun Zhang | Codex-assisted
.. 2026-12-15 00:24 +0800 | Wushun Zhang | Codex-assisted
.. 2026-12-17 10:43 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 10:49 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 11:11 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 11:33 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 11:34 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 11:36 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 11:40 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 11:47 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 11:48 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 11:51 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 12:01 +08:00 | Wushun Zhang | Codex-assisted
.. 2026-12-17 12:53 +08:00 | Wushun Zhang | Codex-assisted

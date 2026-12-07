/* Keep English titles in the left sidebar navigation; localize body headings only. */
(() => {
  'use strict';

  const chineseTitles = new Map([
    ['L02 Embedded Boundaries', 'L02 嵌入边界'],
    ['L02 Program Guide', 'L02 程序说明'],
    ['L02 High-Order CEB and Verification', 'L02 高阶 CEB 与验证'],
    ['Lesson 1: Geometry and Poisson Assembly', '第一节：EB 几何与泊松方程装配'],
    ['1.1 Cut-Cell Geometry', '1.1 一个切格里留下了什么？'],
    ['1.2 Local Poisson Equation', '1.2 把这一格写成一行方程'],
    ['Numerical Substitution', '把图中的数值代入一次'],
    ['1.3 Global Assembly and Solution', '1.3 组装所有网格，再一起求解'],
    ['Wall-Normal Reconstruction', '斜壁处怎样重建法向梯度？'],
    ['1.4 EB Geometry Generation', '1.4 怎样定义和生成 EB 几何？'],
    ['Option 1: Analytic Surfaces', '方式一：用解析函数描述表面'],
    ['Option 2: Built-in Geometry', '方式二：组合内置几何'],
    ['Option 3: STL Import', '方式三：从 CAD 导入 STL 表面'],
    ['Grid Intersections', '最后一步：与背景网格求交'],
    ['Other Boundary Conditions and Curved EB', '其他边界条件与曲面 EB'],
    ['Lesson 2: Boundary Fluxes and Multigrid', '第二节：边界通量与多重网格'],
    ['2.1 Setup and Notation', '2.1 问题设置与记号'],
    ['2.2 Open-Face Flux Evaluation', '2.2 开放面被切掉一部分，通量在哪儿算？'],
    ['2.3 Wall-Normal Gradients', '2.3 壁面倾斜后，法向梯度怎样算？'],
    ['2.4 Geometry and Moments', '2.4 面积、质心和几何矩从哪里来？'],
    ['2.5 Fourth-Order Reconstruction', '2.5 从二阶到四阶，具体改进了什么？'],
    ['2.6 Flux-to-Matrix Assembly', '2.6 通量怎样装进矩阵？'],
    ['Why Multigrid?', '为什么需要多重网格？'],
    ['2.7 Cut-Cell Connectivity', '2.7 用图结构记录切格之间的连接'],
    ['2.8 Graph Coarsening', '2.8 按连通关系粗化网格'],
    ['2.9 Multigrid Corrections', '2.9 用多重网格迭代修正电势'],
    ['Coarse-Grid Correction', '粗层上的修正方程'],
    ['Iteration and Discretization Errors', '迭代误差与空间离散误差'],
    ['V-Cycle: Restriction and Prolongation', 'V 循环：残差下传，修正上送'],
    ['Material Interfaces', '延伸阅读：多材料界面'],
    ['References', '参考文献'],
  ]);

  document.addEventListener('DOMContentLoaded', () => {
    const headings = [];
    const titles = document.querySelectorAll(
      '.ap-eb :is(h1, h2, h3, h4), .rst-breadcrumbs li:last-child'
    );
    for (const heading of titles) {
      if (heading.closest('.ap-lang')) continue;
      // Replace only the label text, preserving permalinks and navigation controls.
      const label = Array.from(heading.childNodes).find(
        (node) => node.nodeType === Node.TEXT_NODE && node.textContent.trim()
      );
      if (!label) continue;
      const english = label.textContent;
      const chinese = chineseTitles.get(english.trim());
      if (chinese) headings.push({label, english, chinese});
    }
    if (!headings.length) return;

    const root = document.documentElement;
    function update() {
      const useEnglish = root.dataset.apLang === 'en';
      for (const {label, english, chinese} of headings) {
        label.textContent = useEnglish ? english : chinese;
      }
    }

    update();
    new MutationObserver(update).observe(root, {
      attributes: true,
      attributeFilter: ['data-ap-lang'],
    });
  });
})();

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-10-26 12:19 +08:00 | Zhe Liu | git abf2349
// 2026-11-02 13:08 +08:00 | Zhe Liu | git ddf84ee
// 2026-11-12 13:53 +08:00 | Zhe Liu | git b11c615
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
// 2026-12-07 12:55 +08:00 | Zhe Liu | edit (AI-assisted)

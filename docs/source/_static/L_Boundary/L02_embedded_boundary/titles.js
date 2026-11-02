/* Keep L02 headings and navigation in English for both content languages. */
(() => {
  'use strict';
  const titles = {
  "L_Boundary": "L_Boundary",
  "L02 EB 嵌入边界": "L02 Embedded Boundaries",
  "第一节：EB 边界怎么进入泊松方程": "Lesson 1: Geometry and Poisson Assembly",
  "1.1 一格实际留下哪些量": "1.1 Cut-Cell Geometry",
  "1.2 把这一格写成一行方程": "1.2 Local Poisson Equation",
  "把图中的数值代入一次": "Numerical Substitution",
  "1.3 组装所有网格，再一起求解": "1.3 Global Assembly and Solution",
  "斜壁处，换成法向梯度重建": "Wall-Normal Reconstruction",
  "1.4 怎样定义并生成 EB 边界": "1.4 EB Geometry Generation",
  "方式一：用解析函数描述表面": "Option 1: Analytic Surfaces",
  "方式二：用内置几何，再做组合": "Option 2: Built-in Geometry",
  "方式三：从 CAD 导入 STL 表面": "Option 3: STL Import",
  "最后一步：与背景网格求交": "Grid Intersections",
  "番外：其他边界条件与曲线 EB": "Other Boundary Conditions and Curved EB",
  "参考文献与本页对应内容": "References",
  "第二节：复杂边界通量与多重网格求解": "Lesson 2: Boundary Fluxes and Multigrid",
  "2.1 第一节已经解决了什么，还剩下什么？": "2.1 Setup and Notation",
  "2.2 开放面被切掉一部分，通量在哪儿算？": "2.2 Open-Face Flux Evaluation",
  "2.3 壁面倾斜后，法向梯度怎样算？": "2.3 Wall-Normal Gradients",
  "2.4 面积、质心和几何矩从哪里来？": "2.4 Geometry and Moments",
  "2.5 从二阶到四阶，具体改进了什么？": "2.5 Fourth-Order Reconstruction",
  "2.6 算出的通量，怎样接回第一节？": "2.6 Flux-to-Matrix Assembly",
  "2.7 用图结构记录切格之间的连接": "2.7 Cut-Cell Connectivity",
  "2.8 按连通关系粗化网格": "2.8 Graph Coarsening",
  "2.9 用多重网格迭代修正电势": "2.9 Multigrid Corrections",
  "粗层求什么：当前电势还需要补上的修正量": "Coarse-Grid Correction",
  "一次 V-cycle：残差下传，修正上送": "V-Cycle: Restriction and Prolongation",
  "延伸阅读：多材料界面": "Material Interfaces",
  "参考文献与本节对应内容": "References"
};
  function update() {
    const selectors = '.ap-eb h1,.ap-eb h2,.ap-eb h3,.ap-eb h4,.wy-menu a,.wy-breadcrumbs li,.wy-breadcrumbs a,.toctree-wrapper a,.rst-footer-buttons a';
    for (const element of document.querySelectorAll(selectors)) {
      if (element.closest('.ap-lang')) continue;
      for (const node of element.childNodes) {
        if (node.nodeType !== Node.TEXT_NODE) continue;
        const title = titles[node.textContent.trim()];
        if (title) node.textContent = title;
      }
    }
    const pageTitle = document.title.split(' — ')[0];
    if (titles[pageTitle]) document.title = titles[pageTitle] + ' — AlgoPlasma documentation';
    for (const link of document.querySelectorAll('a[title]')) {
      if (titles[link.title]) link.title = titles[link.title];
    }
  }
  document.addEventListener('DOMContentLoaded', update);
})();

/* Keep L02 headings and native navigation aligned with the shared language switch. */
(() => {
  'use strict';
  const pairs = {
  "L_Boundary": "L_Boundary",
  "第二节：复杂边界通量与多重网格求解": "Lesson 2: Complex-Boundary Fluxes and Multigrid",
  "2.1 第一节已经解决了什么，还剩下什么？": "2.1 What did Lesson 1 establish, and what remains?",
  "2.2 开放面被切掉一部分，通量在哪儿算？": "2.2 Where is flux evaluated on a partially open face?",
  "2.3 壁面倾斜后，法向梯度怎样算？": "2.3 How is the normal gradient reconstructed at an inclined wall?",
  "2.4 面积、质心和几何矩从哪里来？": "2.4 How are area, centroid and geometric moments obtained?",
  "2.5 从二阶到四阶，具体改进了什么？": "2.5 What changes between second and fourth order?",
  "2.6 算出的通量，怎样接回第一节？": "2.6 How does the constructed flux enter the matrix?",
  "2.7 用图结构记录切格之间的连接": "2.7 Representing cut-cell connectivity with a graph",
  "2.8 按连通关系粗化网格": "2.8 Coarsening according to connectivity",
  "2.9 用多重网格迭代修正电势": "2.9 Correcting potential with multigrid",
  "粗层求什么：当前电势还需要补上的修正量": "What does a coarse level solve? The missing correction",
  "一次 V-cycle：残差下传，修正上送": "One V-cycle: Restrict residuals, prolong corrections",
  "延伸阅读：多材料界面": "Further reading: Material interfaces",
  "参考文献与本节对应内容": "References and their roles in this lesson",
  "第一节：EB 边界怎么进入泊松方程": "Lesson 1: From EB Geometry to the Poisson System",
  "1.1 一格实际留下哪些量": "1.1 Which geometric quantities remain in a cut cell?",
  "1.2 把这一格写成一行方程": "1.2 Turning one cut cell into one equation",
  "把图中的数值代入一次": "Substituting the numbers in the figure",
  "1.3 组装所有网格，再一起求解": "1.3 Assembling all cells and solving them together",
  "斜壁处，换成法向梯度重建": "At an inclined wall, reconstruct the normal gradient",
  "1.4 怎样定义并生成 EB 边界": "1.4 Defining geometry and generating EB data",
  "方式一：用解析函数描述表面": "Option 1: An analytic surface function",
  "方式二：用内置几何，再做组合": "Option 2: Built-in shapes and combinations",
  "方式三：从 CAD 导入 STL 表面": "Option 3: Importing an STL surface from CAD",
  "最后一步：与背景网格求交": "Final step: Intersecting geometry with the grid",
  "番外：其他边界条件与曲线 EB": "Supplements: Other boundary conditions and curved EB",
  "参考文献与本页对应内容": "References and their roles in this lesson",
  "L02 EB 嵌入边界": "L02 Embedded Boundaries"
};
  const mapping = new Map();
  const originalLabels = new WeakMap();
  for (const [zh, en] of Object.entries(pairs)) {
    mapping.set(zh, {zh, en});
    mapping.set(en, {zh, en});
  }
  function update() {
    const lang = document.documentElement.dataset.apLang === 'en' ? 'en' : 'zh';
    const selectors = '.ap-eb h1,.ap-eb h2,.ap-eb h3,.ap-eb h4,.wy-menu a,.wy-breadcrumbs li,.wy-breadcrumbs a,.toctree-wrapper a,.rst-footer-buttons a';
    for (const element of document.querySelectorAll(selectors)) {
      if (element.closest('.ap-lang')) continue;
      for (const node of element.childNodes) {
        if (node.nodeType !== Node.TEXT_NODE) continue;
        let pair = originalLabels.get(node);
        if (!pair) {
          pair = mapping.get(node.textContent.trim());
          if (pair) originalLabels.set(node, pair);
        }
        if (pair) node.textContent = pair[lang];
      }
    }
    const title = document.title.split(' — ')[0];
    if (mapping.has(title)) document.title = mapping.get(title)[lang] + ' — AlgoPlasma documentation';
    for (const link of document.querySelectorAll('a[title]')) {
      const pair = mapping.get(link.title);
      if (pair) link.title = pair[lang];
    }
  }
  document.addEventListener('DOMContentLoaded', () => {
    update();
    new MutationObserver(update).observe(document.documentElement, {
      attributes:true, attributeFilter:['data-ap-lang']
    });
  });
})();

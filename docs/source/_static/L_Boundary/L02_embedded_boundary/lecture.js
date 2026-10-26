/* Render authored TeX in HTML disclosures with Sphinx's local KaTeX runtime. */
(() => {
  'use strict';
  function renderSupplements(root) {
    if (!window.katex) return;
    const ignored = 'pre,code,textarea,script,style,svg,math,annotation,.math,.katex,.eb-math';
    const walker = document.createTreeWalker(root, NodeFilter.SHOW_TEXT, {
      acceptNode(node) {
        return node.parentElement.closest(ignored) || !/\\[([]/.test(node.data)
          ? NodeFilter.FILTER_REJECT : NodeFilter.FILTER_ACCEPT;
      }
    });
    const nodes = [];
    while (walker.nextNode()) nodes.push(walker.currentNode);
    for (const node of nodes) {
      const text = node.data;
      const fragment = document.createDocumentFragment();
      const opening = /\\([([])/g;
      let at = 0;
      let match;
      let changed = false;
      while ((match = opening.exec(text))) {
        const display = match[1] === '[';
        const close = display ? '\\]' : '\\)';
        const end = text.indexOf(close, opening.lastIndex);
        if (end < 0) continue;
        fragment.append(document.createTextNode(text.slice(at, match.index)));
        const formula = document.createElement('span');
        formula.className = 'eb-math' + (display ? ' eb-math-display' : '');
        try {
          window.katex.render(text.slice(opening.lastIndex, end), formula, {
            displayMode: display, output: 'htmlAndMathml', throwOnError: true,
            trust: false, strict: 'ignore', maxExpand: 1000
          });
        } catch (error) {
          formula.classList.add('eb-math-error');
          formula.textContent = text.slice(match.index, end + close.length);
          formula.title = error.message;
        }
        fragment.append(formula);
        at = opening.lastIndex = end + close.length;
        changed = true;
      }
      if (changed) {
        fragment.append(document.createTextNode(text.slice(at)));
        node.replaceWith(fragment);
      }
    }
  }
  function init() {
    const root = document.querySelector('.ap-eb');
    if (!root) return;
    renderSupplements(root);
    for (const exercise of root.querySelectorAll('.self-check')) {
      const options = Array.from(exercise.querySelectorAll('[data-answer]'));
      const status = exercise.querySelector('[role="status"]');
      const english = Boolean(exercise.closest('.ap-lang-en'));
      if (!status) continue;
      for (const button of options) {
        button.setAttribute('aria-pressed', 'false');
        button.addEventListener('click', () => {
          const correct = button.dataset.answer === 'rhs';
          for (const option of options) {
            option.setAttribute('aria-pressed', String(option === button));
          }
          status.textContent = english
            ? (correct
              ? 'Correct. The wall potential φᴮ is known. Moving its term to the right adds +(25/17)φᴮ; unknown-potential coefficients enter the matrix.'
              : 'The wall potential φᴮ is known. Move its term to the right, adding +(25/17)φᴮ. Matrix columns correspond to unknown potentials.')
            : (correct
              ? '正确。壁面电势 φᴮ 已知，移项后在右端增加 +(25/17)φᴮ；未知电势前的系数进入矩阵。'
              : 'φᴮ 是已知壁面电势，应移到右端，增加 +(25/17)φᴮ。矩阵列对应待求电势。');
          status.className = correct ? 'is-correct' : 'try-again';
        });
      }
    }
  }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', init);
  else init();
})();

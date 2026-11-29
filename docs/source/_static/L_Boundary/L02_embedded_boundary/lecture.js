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
    for (const link of root.querySelectorAll('a[data-open-supplement]')) {
      const target = document.getElementById(link.dataset.openSupplement);
      if (!target || target.tagName !== 'DETAILS' || !root.contains(target)) continue;
      link.addEventListener('click', () => {
        target.open = true;
      });
    }
    for (const exercise of root.querySelectorAll('.self-check')) {
      const options = Array.from(exercise.querySelectorAll('[data-answer]'));
      const status = exercise.querySelector('[role="status"]');
      const correctAnswer = exercise.dataset.correctAnswer;
      const correctFeedback = exercise.dataset.feedbackCorrect || '';
      if (!status || !correctAnswer) continue;
      for (const button of options) {
        button.setAttribute('aria-pressed', 'false');
        if (status.id) button.setAttribute('aria-describedby', status.id);
        button.addEventListener('click', () => {
          const correct = button.dataset.answer === correctAnswer;
          for (const option of options) {
            option.setAttribute('aria-pressed', String(option === button));
          }
          status.textContent = correct
            ? correctFeedback
            : (button.dataset.feedback || '');
          status.className = correct ? 'is-correct' : 'try-again';
          renderSupplements(status);
        });
      }
    }
  }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', init);
  else init();
})();

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-10-26 12:19 +08:00 | Zhe Liu | git abf2349
// 2026-11-02 12:19 +08:00 | Zhe Liu | git 89c20eb
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)

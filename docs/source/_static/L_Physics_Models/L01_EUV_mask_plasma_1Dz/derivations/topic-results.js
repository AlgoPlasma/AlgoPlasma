/* Mount the selected archived comparison and its own ordered data dependencies. */
(() => {
  "use strict";

  const panel = document.querySelector(".l01-topic-comparison");
  if (!panel) return;
  const picker = panel.querySelector("select");
  const templates = new Map();
  for (const template of panel.querySelectorAll("template[data-quantity]")) {
    templates.set(template.dataset.quantity, template);
  }
  if (!picker || !templates.size) return;

  const url = new URL(location.href);
  const requested = url.searchParams.get("quantity");
  const selected = templates.get(requested) || templates.get(panel.dataset.default) || templates.values().next().value;
  const language = () => {
    const lang = document.documentElement.dataset.apLang || document.documentElement.lang || "en";
    return lang.toLowerCase().startsWith("zh") ? "zh" : "en";
  };
  function updateLabels() {
    const lang = language();
    picker.setAttribute("aria-label", lang === "zh" ? "选择比较量" : "Select a comparison");
    for (const option of picker.options) {
      const labels = templates.get(option.value).dataset;
      option.textContent = labels[lang] || labels.en || option.value;
    }
  }
  picker.replaceChildren();
  for (const key of templates.keys()) picker.add(new Option(key, key));
  picker.value = selected.dataset.quantity;
  picker.disabled = templates.size === 1;
  updateLabels();
  new MutationObserver(updateLabels).observe(document.documentElement, {
    attributes: true, attributeFilter: ["data-ap-lang", "lang"]
  });
  picker.addEventListener("change", () => {
    const next = new URL(location.href);
    next.searchParams.set("quantity", picker.value);
    next.hash = panel.id;
    location.assign(next.href);
  });

  // The explorer reads its archive at startup. Install the mount first, then run
  // each external classic script in template order with its original script URL.
  const content = selected.content.cloneNode(true);
  const sources = Array.from(content.querySelectorAll("script[src]"), node => {
    const source = node.getAttribute("src");
    node.remove();
    return source;
  });
  panel.append(content);
  async function start() {
    for (const source of sources) {
      await new Promise((resolve, reject) => {
        const script = document.createElement("script");
        script.src = source;
        script.onload = resolve;
        script.onerror = reject;
        panel.append(script);
      });
    }
  }
  start().catch(() => {
    const status = document.createElement("p");
    status.setAttribute("role", "alert");
    status.textContent = language() === "zh" ? "载入本地对比图失败，请刷新页面重试。" :
      "The local comparison failed to load. Reload the page to retry.";
    panel.append(status);
  });
})();
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:53 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

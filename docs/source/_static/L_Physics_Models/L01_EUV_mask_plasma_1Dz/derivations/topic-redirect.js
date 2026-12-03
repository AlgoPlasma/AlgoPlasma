/* Resolve bookmarks from the per-observable maps to the matching result. */
(() => {
  const link = document.querySelector("a.l01-topic-destination");
  if (!link) return;
  const target = new URL(link.href);
  const previous = new URL(location.href);
  for (const [key, value] of previous.searchParams) {
    if (key !== "quantity") target.searchParams.set(key, value);
  }
  const oldAnchor = previous.hash;
  if (oldAnchor.endsWith("-comparison") || oldAnchor === "#l01-explorer" || oldAnchor === "#comparison") {
    target.hash = "comparison";
  } else if (oldAnchor.startsWith("#orig-")) {
    const branch = oldAnchor.startsWith("#orig-a") ? "ab" : "ts";
    const modelAnchor = link.dataset[branch];
    if (modelAnchor) target.hash = modelAnchor;
  }
  // Allow the Sphinx shell to finish loading before replacing the history entry.
  if (document.readyState === "complete") location.replace(target.href);
  else window.addEventListener("load", () => location.replace(target.href), {once: true});
})();
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:58 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

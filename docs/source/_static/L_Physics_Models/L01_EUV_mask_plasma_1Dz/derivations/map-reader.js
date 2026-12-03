/* Native disclosures keep the calculation next to the step that uses it. */
(() => {
  "use strict";
  const frame = document.querySelector(".l01-map-frame");
  if (!frame) return;
  const pane = frame.querySelector(".l01-map-viewport");
  const surface = pane.querySelector(".l01-map-surface");
  const toolbar = frame.querySelector(".l01-map-bar");
  const zoomOut = toolbar.querySelector(".l01-zoom-out");
  const zoomIn = toolbar.querySelector(".l01-zoom-in");
  const fullscreen = toolbar.querySelector(".l01-fullscreen");
  const result = frame.querySelector(".l01-results");
  const model = toolbar.querySelector("select");
  const english = () => document.documentElement.dataset.apLang === "en";
  let zoom = 1;
  let dialog;

  for (const formula of frame.querySelectorAll(".l01-equation")) {
    // The same local KaTeX distribution as the atlas; MathML uses browser math fonts.
    if (window.katex) window.katex.render(formula.textContent, formula, {
      displayMode: true, output: "mathml", throwOnError: false, strict: "ignore"
    });
  }

  const noteFor = new Map();
  const formulaSize = new ResizeObserver(entries => {
    for (const {target} of entries) {
      const overflows = target.clientWidth > 0 && target.scrollWidth > target.clientWidth + 2;
      target.toggleAttribute("data-overflow", overflows);
      noteFor.get(target).hidden = !overflows;
      if (overflows) target.tabIndex = 0;
      else target.removeAttribute("tabindex");
    }
  });
  for (const formula of frame.querySelectorAll(".l01-equation")) {
    const hint = document.createElement("span");
    hint.className = "l01-equation-hint";
    hint.hidden = true;
    hint.innerHTML = '<span lang="zh-CN">↔ 横向滚动查看完整公式</span><span lang="en">↔ Scroll across the equation</span>';
    formula.after(hint);
    noteFor.set(formula, hint);
    formulaSize.observe(formula);
    formula.addEventListener("keydown", event => {
      if (!formula.hasAttribute("data-overflow") || !["ArrowRight", "ArrowLeft"].includes(event.key)) return;
      event.preventDefault();
      event.stopPropagation();
      formula.scrollLeft += event.key === "ArrowRight" ? 50 : -50;
    });
  }

  function expanded() {
    return document.fullscreenElement === frame || Boolean(dialog?.open);
  }

  function updateControls() {
    const active = expanded();
    fullscreen.textContent = english() ? (active ? "Exit fullscreen" : "Fullscreen") : (active ? "退出全屏" : "全屏");
    fullscreen.setAttribute("aria-pressed", String(active));
    pane.setAttribute("aria-label", english() ? "Scrollable derivation" : "可平移的推导图");
    model.setAttribute("aria-label", english() ? "Show model" : "选择模型");
    zoomOut.setAttribute("aria-label", english() ? "Zoom out" : "缩小");
    zoomIn.setAttribute("aria-label", english() ? "Zoom in" : "放大");
    toolbar.querySelector("output").textContent = Math.round(100 * zoom) + "%";
    zoomIn.disabled = zoom >= 3;
    zoomOut.disabled = zoom <= 0.5;
  }
  function sizeSurface() {
    surface.style.width = pane.clientWidth + "px";
    surface.style.zoom = zoom;
  }
  function zoomAt(value, x = pane.clientWidth / 2, y = pane.clientHeight / 2) {
    const next = Math.max(0.5, Math.min(3, value));
    if (next === zoom) return;
    const bounds = pane.getBoundingClientRect();
    const before = surface.getBoundingClientRect();
    const worldX = (bounds.left + x - before.left) / zoom;
    const worldY = (bounds.top + y - before.top) / zoom;
    zoom = next;
    sizeSurface();
    const after = surface.getBoundingClientRect();
    pane.scrollBy(after.left + worldX * zoom - bounds.left - x, after.top + worldY * zoom - bounds.top - y);
    updateControls();
  }
  zoomIn.onclick = () => zoomAt(zoom * 1.25);
  zoomOut.onclick = () => zoomAt(zoom / 1.25);
  toolbar.querySelector(".l01-center").onclick = () => {
    zoom = 1;
    sizeSurface();
    pane.scrollTo(0, 0);
    updateControls();
  };
  toolbar.querySelector(".l01-to-result").onclick = () => {
    pane.scrollTop += result.getBoundingClientRect().top - pane.getBoundingClientRect().top - 8;
    result.querySelector(".l01-end:not([hidden]) summary").focus({preventScroll: true});
  };
  model.addEventListener("change", () => {
    frame.dataset.model = model.value;
    for (const branch of surface.querySelectorAll("[data-model]")) {
      branch.hidden = model.value !== "both" && model.value !== branch.dataset.model;
    }
  });

  pane.addEventListener("wheel", event => {
    if (!event.deltaY || event.shiftKey) return;
    event.preventDefault();
    const unit = event.deltaMode === 1 ? 16 : event.deltaMode === 2 ? pane.clientHeight : 1;
    const factor = Math.exp(Math.max(-0.7, Math.min(0.7, -event.deltaY * unit * 0.002)));
    const bounds = pane.getBoundingClientRect();
    zoomAt(zoom * factor, event.clientX - bounds.left, event.clientY - bounds.top);
  }, {passive: false});

  let drag;
  let suppressClick = false;
  pane.addEventListener("pointerdown", event => {
    suppressClick = false;
    if (!event.isPrimary || event.button !== 0 || event.pointerType === "touch") return;
    if (event.target.closest("a")) return;
    const bounds = pane.getBoundingClientRect();
    if (event.clientX >= bounds.left + pane.clientLeft + pane.clientWidth ||
        event.clientY >= bounds.top + pane.clientTop + pane.clientHeight) return;
    const equation = event.target.closest(".l01-equation[data-overflow]");
    drag = {equation, equationLeft: equation?.scrollLeft, id: event.pointerId, x: event.clientX, y: event.clientY,
            left: pane.scrollLeft, top: pane.scrollTop, moved: false};
  });

  window.addEventListener("pointermove", event => {
    if (!drag || event.pointerId !== drag.id) return;
    if (!(event.buttons & 1)) {
      finishDrag();
      return;
    }
    const dx = event.clientX - drag.x;
    const dy = event.clientY - drag.y;
    if (!drag.moved && Math.hypot(dx, dy) < 4) return;
    if (!drag.moved) {
      drag.moved = true;
      drag.withinEquation = drag.equation && Math.abs(dx) > Math.abs(dy);
      pane.setPointerCapture(event.pointerId);
      pane.classList.add("l01-dragging");
    }
    if (drag.withinEquation) {
      drag.equation.scrollLeft = drag.equationLeft - dx / zoom;
      return;
    }
    pane.scrollLeft = drag.left - dx;
    pane.scrollTop = drag.top - dy;
  });

  function finishDrag(event) {
    if (!drag || (event?.pointerId !== undefined && event.pointerId !== drag.id)) return;
    suppressClick = drag.moved;
    const id = drag.id;
    drag = null;
    pane.classList.remove("l01-dragging");
    if (pane.hasPointerCapture(id)) pane.releasePointerCapture(id);
  }
  window.addEventListener("pointerup", finishDrag);
  window.addEventListener("pointercancel", finishDrag);
  window.addEventListener("blur", finishDrag);
  pane.addEventListener("lostpointercapture", finishDrag);
  pane.addEventListener("click", event => {
    if (suppressClick && event.detail > 0) {
      event.preventDefault();
      event.stopPropagation();
    }
  }, true);

  // Embedded browsers may decline native fullscreen. A modal then fills the app viewport.
  function openDialog() {
    const marker = document.createComment("derivation map");
    frame.before(marker);
    dialog = document.createElement("dialog");
    dialog.className = "l01-map-dialog";
    dialog.setAttribute("aria-label", english() ? "Derivation map" : "公式推导图");
    document.body.append(dialog);
    dialog.append(frame);
    dialog.addEventListener("close", () => {
      marker.replaceWith(frame);
      dialog.remove();
      dialog = undefined;
      sizeSurface();
      updateControls();
      fullscreen.focus({preventScroll: true});
    }, {once: true});
    dialog.showModal();
    fullscreen.focus({preventScroll: true});
    sizeSurface();
    updateControls();
  }
  async function exitExpanded() {
    if (dialog?.open) {
      const closed = new Promise(resolve => dialog.addEventListener("close", resolve, {once: true}));
      dialog.close();
      await closed;
    } else if (document.fullscreenElement === frame) {
      await document.exitFullscreen();
    }
  }
  fullscreen.addEventListener("click", async () => {
    if (expanded()) {
      await exitExpanded();
      return;
    }
    if (document.fullscreenEnabled && frame.requestFullscreen) {
      try {
        await frame.requestFullscreen();
        return;
      } catch {
        // The host may disallow fullscreen for embedded content.
      }
    }
    openDialog();
  });
  document.addEventListener("fullscreenchange", () => {
    sizeSurface();
    updateControls();
  });

  function revealResult() {
    const target = document.getElementById(location.hash.slice(1));
    if (!target || !frame.contains(target)) return;
    const disclosure = target.matches("details") ? target : target.querySelector("details");
    if (!disclosure) return;
    const end = disclosure.closest(".l01-end");
    if (end?.hidden) {
      model.value = "both";
      model.dispatchEvent(new Event("change"));
    }
    disclosure.open = true;
    disclosure.scrollIntoView({block: "nearest"});
  }
  frame.addEventListener("click", async event => {
    const link = event.target.closest(".l01-compare-link");
    if (!link || !expanded() || event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
    event.preventDefault();
    await exitExpanded();
    location.assign(link.href);
  });
  window.addEventListener("hashchange", revealResult);
  if (document.readyState === "complete") revealResult();
  else window.addEventListener("load", revealResult, {once: true});
  new ResizeObserver(sizeSurface).observe(pane);
  new MutationObserver(updateControls).observe(document.documentElement, {attributes: true, attributeFilter: ["data-ap-lang"]});
  sizeSurface();
  updateControls();
})();

// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:53 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:46 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:54 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 20:09 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:58 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

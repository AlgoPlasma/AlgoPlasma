/* Collisionless emission in the frozen, ion-driving potential (f = 1). */
(() => {
  "use strict";

  function bilingual(zh, en) {
    return '<span lang="zh-CN">' + zh + '</span><span lang="en">' + en + '</span>';
  }

  // d = (phi_wall - phi)/(phi_wall - phi_edge), u = v_z / v_star.
  // u^2 = alpha - d. Sampling u resolves the two branches at u = 0.
  function point(alpha, u) {
    return [4 + 292 * (alpha - u * u), 72 - 44 * u];
  }

  function branch(alpha, start, end) {
    const segments = 56;
    const commands = [];
    for (let k = 0; k <= segments; k++) {
      const u = start + (end - start) * k / segments;
      const [x, y] = point(alpha, u);
      commands.push((k ? "L" : "M") + x.toFixed(3) + " " + y.toFixed(3));
    }
    return commands.join(" ");
  }

  function mount(box, index) {
    if (box.querySelector("input")) return;
    box.innerHTML = '<div class="l01-orbit-control"><label>' +
      bilingual("初始法向动能与势垒能量之比", "Initial normal energy / barrier energy") +
      ' <var>α</var></label><output></output>' +
      '<input type="range" min="0" max="2" step="0.01" value="0.50"></div>' +
      '<p class="l01-orbit-units">' +
      bilingual("把 100 ns 的离子驱动势固定下来。纵轴速度以刚好克服势垒所需的发射速率为单位。",
        "Hold the 100 ns ion-driving potential fixed. The speed unit is the launch speed needed to overcome the barrier.") +
      '</p><div class="l01-orbit-plot" aria-hidden="true">' +
      '<div class="l01-orbit-legend"><span>Normal velocity, <var>v</var><sub>z</sub>/<var>v</var><sub>★</sub></span>' +
      '<span class="l01-orbit-key-out">Outward</span><span class="l01-orbit-key-back">Return</span></div>' +
      '<div class="l01-orbit-panel"><div class="l01-orbit-ticks"><span>1</span><span>0</span><span>−1</span></div>' +
      '<svg viewBox="0 0 300 144" preserveAspectRatio="none">' +
      '<path class="l01-orbit-grid" d="M4 28H296 M4 116H296 M150 5V139"/>' +
      '<path class="l01-orbit-axes" d="M4 5V139 M4 72H296 M296 5V139"/>' +
      '<path data-out class="l01-orbit-out"/><path data-back class="l01-orbit-back"/>' +
      '<circle data-end r="3.3" class="l01-orbit-marker"/></svg></div>' +
      '<div class="l01-orbit-xticks"><span>Wall · 0</span><span>0.5</span><span>1 · Edge</span></div>' +
      '<div class="l01-orbit-xlabel">Potential drop / wall-to-edge drop, <var>d</var></div></div>' +
      '<div class="l01-orbit-result" aria-live="polite" aria-atomic="true"></div>';
    const slider = box.querySelector("input");
    slider.id = "l01-orbit-energy-" + index;
    box.querySelector("label").htmlFor = slider.id;
    const output = box.querySelector("output");
    output.setAttribute("for", slider.id);
    const outward = box.querySelector("[data-out]");
    const returning = box.querySelector("[data-back]");
    const marker = box.querySelector("[data-end]");
    const result = box.querySelector(".l01-orbit-result");

    function update() {
      const alpha = Number(slider.value);
      const launch = Math.sqrt(alpha);
      const edge = Math.sqrt(Math.max(0, alpha - 1));
      const turns = alpha > 0 && alpha < 1;
      output.textContent = alpha.toFixed(2);
      outward.setAttribute("d", branch(alpha, launch, edge));
      returning.setAttribute("d", turns ? branch(alpha, 0, -launch) : "");
      const [x, y] = point(alpha, edge);
      marker.setAttribute("cx", x.toFixed(3));
      marker.setAttribute("cy", y.toFixed(3));
      if (alpha === 0) {
        result.innerHTML = bilingual("起始法向速度为零，电子不能离开掩模。", "With zero normal launch speed the electron cannot leave the mask.");
      } else if (turns) {
        const d = alpha.toFixed(2);
        result.innerHTML = bilingual("电子在 d = " + d + " 处减速到零，随后沿负速度分支返回掩模。",
          "The electron slows to zero at d = " + d + ", then follows the negative-velocity branch back to the mask.");
      } else if (alpha === 1) {
        result.innerHTML = bilingual("临界轨迹在鞘边 d = 1 的极限速度为零。", "The threshold orbit has zero limiting speed at the sheath edge, d = 1.");
      } else {
        result.innerHTML = bilingual("电子越过鞘边 d = 1，剩余法向速度为 " + edge.toFixed(3) + " v★。",
          "The electron passes the edge at d = 1 with normal speed " + edge.toFixed(3) + " v★.");
      }
    }
    slider.addEventListener("input", update);
    update();
  }

  document.querySelectorAll(".l01-orbit-demo").forEach(mount);
})();
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 10:09 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

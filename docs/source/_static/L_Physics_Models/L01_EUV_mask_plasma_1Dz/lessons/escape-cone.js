/* Accessible angular interval for a fixed electron energy in a negative sheath. */
(() => {
  "use strict";
  const words = (zh, en) => '<span lang="zh-CN">' + zh + '</span><span lang="en">' + en + '</span>';
  document.querySelectorAll(".l01-cone-demo").forEach((box, i) => {
    if (box.querySelector("input")) return;
    const id = "l01-cone-energy-" + i;
    box.innerHTML = '<label for="' + id + '">' +
      words("电子动能 / 剩余势垒能量", "Electron kinetic energy / remaining barrier energy") +
      ' <output for="' + id + '"></output></label>' +
      '<input id="' + id + '" type="range" min="0.25" max="4" step="0.05" value="2">' +
      '<div class="l01-cone-labels"><span>' + words("向壁", "Wallward") +
      '</span><span>' + words("离壁", "Outward") + '</span></div>' +
      '<div class="l01-cone-bar" aria-hidden="true"><div></div></div>' +
      '<div class="l01-cone-labels"><span>−1</span><span>μ = 0</span><span>+1</span></div>' +
      '<p>' + words("实色为有电子占据的方向，斜线为缺少返回电子的方向。", "Solid shading marks occupied directions. Hatching marks the missing return directions.") +
      '</p><p aria-live="polite">' + words("方向截止", "Cutoff") + ' μ<sub>c</sub> = <b data-cut></b> · ' +
      words("占据比例", "Occupied fraction") + ' <b data-fraction></b></p>';
    const slider = box.querySelector("input");
    const update = () => {
      const ratio = Number(slider.value);
      const cutoff = Math.min(1, 1 / Math.sqrt(ratio));
      const fraction = (1 + cutoff) / 2;
      box.querySelector("output").textContent = ratio.toFixed(2);
      box.querySelector("[data-cut]").textContent = cutoff.toFixed(3);
      box.querySelector("[data-fraction]").textContent = (fraction * 100).toFixed(1) + "%";
      box.querySelector(".l01-cone-bar > div").style.width = (fraction * 100) + "%";
    };
    slider.addEventListener("input", update);
    update();
  });
})();
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 08:58 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

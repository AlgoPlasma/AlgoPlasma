/* Single-speed, continuously born ion streams in manuscript Eq. (18). */
(() => {
  "use strict";

  const observationNs = 100;
  const speedKmS = 10;
  const sourceExtentMm = 40;
  const travelMm = speedKmS * observationNs * 1e-3;

  function bilingual(zh, en) {
    return '<span lang="zh-CN">' + zh + '</span><span lang="en">' + en + '</span>';
  }

  function beamRow(direction, zh, en) {
    return '<div class="l01-beam-row" data-stream="' + direction + '">' +
      '<div class="l01-beam-values">' +
      '<span class="l01-beam-name">' + bilingual(zh, en) + '</span>' +
      '<span><span data-age></span> ns · <span data-share></span> <var>qt</var></span></div>' +
      '<div class="l01-beam-track" aria-hidden="true"><i></i></div></div>';
  }

  function showBeam(row, ageNs) {
    const availableFraction = ageNs / observationNs;
    row.querySelector("[data-age]").textContent = ageNs.toFixed(0);
    row.querySelector("[data-share]").textContent = (0.5 * availableFraction).toFixed(3);
    row.querySelector("i").style.width = (100 * availableFraction) + "%";
  }

  function mount(box, index) {
    if (box.querySelector("input")) return;
    box.innerHTML = '<p class="l01-beams-inputs">' +
      bilingual("教学取值", "Illustrative speed") + ' · <var>v</var> = 10 km/s, <var>t</var> = 100 ns</p>' +
      '<div class="l01-beams-control"><label>' + bilingual("距掩模高度", "Height above mask") +
      ' <var>z</var></label><output></output>' +
      '<input type="range" min="0" max="2" step="0.01" value="0.50"></div>' +
      '<p class="l01-beams-key">' +
      bilingual("可达出生时长 · 各束贡献的密度", "Reachable birth interval · density in each stream") + '</p>' +
      beamRow("out", "离壁束 (+v)", "Outward (+v)") +
      beamRow("in", "向壁束 (−v)", "Inward (−v)") +
      '<div class="l01-beams-results" aria-live="polite" aria-atomic="true">' +
      '<div>' + bilingual("总密度", "Total density") +
      ' <span><var>n</var>/(<var>qt</var>) = <strong data-density></strong></span></div>' +
      '<div>' + bilingual("法向漂移", "Normal drift") +
      ' <span><var>u</var>/<var>v</var> = <strong data-drift></strong></span></div></div>' +
      '<p class="l01-beams-note" data-asymmetry>' +
      bilingual("向壁束可追溯到开光，离壁束倒推会提前碰到掩模，因此净粒子通量指向壁面。",
                "The inward stream reaches turn-on when traced back. The outward stream reaches the mask sooner, giving a wallward net flux.") +
      '</p><p class="l01-beams-note" data-symmetry>' +
      bilingual("两束都可追溯到开光，对密度贡献相等；方向相反的通量恰好抵消。",
                "Both streams reach turn-on when traced back. They contribute equally to density and their opposite fluxes cancel.") +
      '</p>';

    const slider = box.querySelector("input");
    slider.id = "l01-beams-height-" + index;
    box.querySelector("label").htmlFor = slider.id;
    const output = box.querySelector("output");
    output.setAttribute("for", slider.id);
    const outward = box.querySelector('[data-stream="out"]');
    const inward = box.querySelector('[data-stream="in"]');
    const density = box.querySelector("[data-density]");
    const drift = box.querySelector("[data-drift]");
    const asymmetry = box.querySelector("[data-asymmetry]");
    const symmetry = box.querySelector("[data-symmetry]");

    function update() {
      const heightMm = Number(slider.value);
      const outwardNs = observationNs * Math.min(1, heightMm / travelMm);
      const inwardNs = observationNs * Math.min(1, (sourceExtentMm - heightMm) / travelMm);
      output.textContent = heightMm.toFixed(2) + " mm";
      slider.setAttribute("aria-valuetext", output.textContent);
      showBeam(outward, outwardNs);
      showBeam(inward, inwardNs);
      density.textContent = ((outwardNs + inwardNs) / (2 * observationNs)).toFixed(3);
      drift.textContent = ((outwardNs - inwardNs) / (outwardNs + inwardNs)).toFixed(3).replace("-", "−");
      asymmetry.hidden = outwardNs === inwardNs;
      symmetry.hidden = outwardNs !== inwardNs;
    }
    slider.addEventListener("input", update);
    update();
  }

  document.querySelectorAll(".l01-beams-demo").forEach(mount);
})();
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 09:39 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

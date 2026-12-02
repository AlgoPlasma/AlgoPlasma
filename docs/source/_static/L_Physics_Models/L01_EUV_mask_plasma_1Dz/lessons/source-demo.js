/* Optical source terms at the gas side of the mask during the flat-top pulse. */
(() => {
  "use strict";

  const photonFluxAtMask = 5.684e23;  // incident photons per square metre per second
  const neutralDensity = 5 / (1.380649e-23 * 300);
  const electronProductionCrossSection = (4.846 + 1.053 + 2 * 0.2792) * 1e-24;
  const photoelectronYield = 0.02;  // per incident photon
  const incidentGasRate = neutralDensity * photonFluxAtMask * electronProductionCrossSection;
  const wallEmission = photoelectronYield * photonFluxAtMask;

  function label(zh, en) {
    return '<span lang="zh-CN">' + zh + '</span><span lang="en">' + en + '</span>';
  }

  function row(key, name, unit) {
    return '<div class="l01-source-row" data-output="' + key + '">' +
      '<div class="l01-source-name">' + name + '</div>' +
      '<div class="l01-source-readout"><strong></strong> ' + unit + '</div>' +
      '<div class="l01-source-comparison"><span class="l01-source-bar" aria-hidden="true"><i></i></span>' +
      '<span class="l01-source-ratio"></span></div></div>';
  }

  function showValue(rowNode, value, ratio) {
    const [mantissa, exponent] = value.toExponential(2).split("e");
    rowNode.querySelector("strong").innerHTML = mantissa + " × 10<sup>" + Number(exponent) + "</sup>";
    rowNode.querySelector(".l01-source-ratio").textContent = ratio.toFixed(2) + "×";
    rowNode.querySelector(".l01-source-bar i").style.width = (50 * ratio) + "%";
  }

  function mount(box) {
    if (box.querySelector(".l01-source-toggle")) return;
    box.innerHTML = '<label class="l01-source-toggle"><input type="checkbox" checked>' +
      label("计入掩模的单次反射", "Include one reflection from the mask") +
      '<span class="l01-source-r"></span></label>' +
      '<p class="l01-source-caption">' +
      label("倍数以各自只计入射光时的值为 1。", "Each ratio is relative to its own incident-only value.") + '</p>' +
      '<div class="l01-source-results" aria-live="polite" aria-atomic="true">' +
      row("gas", label("气相直接光生电子体源", "Direct gas photoelectron source") + " <i>S</i><sub>e,γ</sub>(0⁺)", "m⁻³ s⁻¹") +
      row("wall", label("壁面光电子出射通量", "Photoelectron flux emitted by the mask") + " Γ<sub>ph</sub>", "m⁻² s⁻¹") + '</div>';
    const control = box.querySelector("input");
    function render() {
      const reflectivity = control.checked ? 0.65 : 0;
      box.querySelector(".l01-source-r").textContent = "R = " + reflectivity;
      showValue(box.querySelector('[data-output="gas"]'), incidentGasRate * (1 + reflectivity), 1 + reflectivity);
      showValue(box.querySelector('[data-output="wall"]'), wallEmission, 1);
    }
    control.addEventListener("change", render);
    render();
  }

  function start() {
    document.querySelectorAll(".l01-source-demo").forEach(mount);
  }
  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", start, {once: true});
  else start();
})();
// Contributor: OpenAI Codex 2026-12-02 08:41 +0800

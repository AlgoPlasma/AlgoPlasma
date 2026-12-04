/* Free flight of wall-emitted electrons during the initial EUV pulse. */
(() => {
  "use strict";

  const svgNS = "http://www.w3.org/2000/svg";
  const thermalSpeed = Math.sqrt(1.602176634e-19 * 3 / 9.1093837139e-31); // m/s
  const wallFlux = 0.02 * 5.684e23; // emitted electrons per m² per second
  const wallDensity = Math.sqrt(Math.PI / 2) * wallFlux / thermalSpeed;
  const maxHeightUm = 400;
  const maxRatio = 1;

  // Abramowitz & Stegun, Handbook of Mathematical Functions, Eq. 7.1.26.
  // Evaluate the complementary tail directly for x >= 0 to avoid subtraction at large x.
  function erfc(x) {
    if (x === 0) return 1;
    const u = 1 / (1 + 0.3275911 * x);
    const poly = ((((1.061405429 * u - 1.453152027) * u + 1.421413741) * u
      - 0.284496736) * u + 0.254829592) * u;
    return poly * Math.exp(-x * x);
  }

  function bilingual(zh, en) {
    return '<span lang="zh-CN">' + zh + '</span><span lang="en">' + en + '</span>';
  }

  function node(tag, attributes, text) {
    const element = document.createElementNS(svgNS, tag);
    for (const [key, value] of Object.entries(attributes)) element.setAttribute(key, value);
    if (text !== undefined) element.textContent = text;
    return element;
  }

  function mount(box, index) {
    if (box.querySelector(".l01-flight-control")) return;
    box.innerHTML = '<div class="l01-flight-control"><label>' +
      bilingual("开光后时间", "Time since turn-on") + '</label><output></output>' +
      '<input type="range" min="0.020" max="0.200" step="0.001" value="0.100"></div>' +
      '<svg class="l01-flight-plot" role="img" aria-label="Wall-emitted electron density versus distance from the mask"></svg>' +
      '<p class="l01-flight-mark"><i aria-hidden="true"></i><span><var>z</var> = <var>v</var><sub>T</sub><var>t</var> = ' +
      '<strong data-height></strong> <span>µm</span> · <var>n</var><sub>ff</sub>/<var>n</var><sub>w</sub><sup>+</sup> = ' +
      erfc(1 / Math.SQRT2).toFixed(4) + '</span></p>' +
      '<p class="l01-flight-caption">' + bilingual("曲线只计从掩模发出的电子。", "The curve counts electrons emitted from the mask.") +
      ' <var>n</var><sub>w</sub><sup>+</sup> = ' + (wallDensity / 1e16).toFixed(2) + ' × 10<sup>16</sup> m⁻³.</p>';

    const slider = box.querySelector("input");
    const output = box.querySelector("output");
    slider.id = "l01-flight-time-" + index;
    box.querySelector("label").htmlFor = slider.id;
    output.setAttribute("for", slider.id);
    const markerHeight = box.querySelector("[data-height]");
    const svg = box.querySelector("svg");
    const curve = node("path", {class: "l01-flight-curve"});
    const guide = node("line", {class: "l01-flight-guide"});
    const point = node("circle", {class: "l01-flight-point", r: 4.8});
    let width = 0;
    const left = 35, right = 11, top = 30, bottom = 155;

    const X = z => left + (width - left - right) * z / maxHeightUm;
    const Y = density => bottom - (bottom - top) * density / maxRatio;

    function updateProfile() {
      const timeNs = Number(slider.value);
      const lengthUm = thermalSpeed * timeNs * 1e-3;
      output.textContent = timeNs.toFixed(3) + " ns";
      slider.setAttribute("aria-valuetext", output.textContent);
      markerHeight.textContent = lengthUm.toFixed(1);
      const points = [];
      for (let i = 0; i <= 320; i++) {
        const z = maxHeightUm * i / 320;
        const ratio = erfc(z / (Math.SQRT2 * lengthUm));
        points.push((i === 0 ? "M" : "L") + X(z).toFixed(2) + " " + Y(ratio).toFixed(2));
      }
      curve.setAttribute("d", points.join(" "));
      const x = X(lengthUm);
      const y = Y(erfc(1 / Math.SQRT2));
      guide.setAttribute("x1", x);
      guide.setAttribute("x2", x);
      guide.setAttribute("y1", y);
      guide.setAttribute("y2", bottom);
      point.setAttribute("cx", x);
      point.setAttribute("cy", y);
    }

    function layout() {
      const next = Math.round(svg.getBoundingClientRect().width);
      if (next < 1 || width === next) return;
      width = next;
      svg.setAttribute("viewBox", "0 0 " + width + " 210");
      const axes = node("g", {class: "l01-flight-axes"});
      for (const value of [0, 0.5, 1]) {
        const y = Y(value);
        axes.append(node("line", {x1: left, x2: width-right, y1: y, y2: y}),
          node("text", {x: left-6, y: y+5, "text-anchor": "end"}, value));
      }
      for (const value of [0, 100, 200, 300, 400]) {
        const x = X(value);
        axes.append(node("line", {x1:x, x2:x, y1:bottom, y2:bottom+4}),
          node("text", {x, y:bottom+22, "text-anchor": value === 400 ? "end" : "middle"}, value));
      }
      axes.append(node("path", {d: "M" + left + " " + top + "V" + bottom + "H" + (width-right)}),
        node("text", {x: left, y: 18}, "Normalized density"),
        node("text", {x: (left + width-right)/2, y: 204, "text-anchor": "middle"}, "Distance from mask, z (µm)"));
      svg.replaceChildren(axes, curve, guide, point);
      updateProfile();
    }

    slider.addEventListener("input", updateProfile);
    new ResizeObserver(layout).observe(svg);
    layout();
  }

  document.querySelectorAll(".l01-flight-demo").forEach(mount);
})();
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-02 09:13 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

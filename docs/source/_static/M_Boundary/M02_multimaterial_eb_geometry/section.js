(function () {
  "use strict";
  const labs = document.querySelectorAll(".m02-section-lab");
  const rows = [];
  labs.forEach(function (el) {
    const zh = !!el.closest(".ap-lang-zh");
    const label = document.createElement("label");
    label.style.display = "inline-block";
    label.textContent = zh ? "截面高度 z (mm) " : "Slice height z (mm) ";
    const slider = document.createElement("input");
    slider.type = "range";
    slider.min = 0;
    slider.max = 125;
    slider.value = 0;
    slider.style.cssText = "vertical-align:middle;width:min(245px,60%);accent-color:#006d69";
    label.append(slider);
    const reset = document.createElement("button");
    reset.type = "button";
    reset.textContent = zh ? "复位" : "Reset";
    reset.style.cssText = "margin-left:1em;padding:.25rem .6rem;color:#173550;background:white;border:1px solid #7495a5;border-radius:4px";
    const out = document.createElement("output");
    out.style.cssText = "display:block;margin:.6rem 0;font-variant-numeric:tabular-nums";
    const drawing = document.createElement("div");
    drawing.style.textAlign = "center";
    drawing.innerHTML = '<svg width="540" viewBox="0 0 540 238" role="img" style="max-width:100%;display:block;margin:auto" xmlns="http://www.w3.org/2000/svg">' +
      '<g font-family="sans-serif" font-size="15" fill="#173550" text-anchor="middle">' +
      '<rect x="32" y="16" width="184" height="184" fill="#f6dbad"/>' +
      '<path fill="#91d7ed" stroke="#173550" stroke-width="1.8"/>' +
      '<path fill="none" stroke="#45647a" stroke-dasharray="4 4"/>' +
      '<text x="124" y="225">x (0–550 mm)</text><text transform="translate(18 108) rotate(-90)">y (0–550 mm)</text>' +
      '<rect x="269" y="16" width="238" height="184" fill="#eff5f8"/>' +
      '<polyline fill="none" stroke="#006d69" stroke-width="3"/>' +
      '<circle r="6" fill="#ba4428"/><text x="388" y="225">z (0–125 mm)</text>' +
      '<text transform="translate(254 108) rotate(-90)">R (300–500 mm)</text>' +
      '</g></svg>';
    const svg = drawing.firstChild;
    const radius = z => 1000 * Math.sqrt(Math.log(1.25 - z / 1000));
    const baseRadius = 184*radius(0)/550;
    svg.querySelectorAll("path")[1].setAttribute("d", "M32 " + (200 - baseRadius) + "a" + baseRadius + " " + baseRadius + " 0 0 1 " + baseRadius + " " + baseRadius);
    const point = z => [269 + 238 * z / 125, 200 - 184 * (radius(z) - 300) / 200];
    svg.querySelector("polyline").setAttribute("points", Array.from({length:126}, (_,z) => point(z).join(",")).join(" "));
    const row = { paint(z) {
      const r = radius(z), a = 184*r/550, p = point(z);
      slider.value = z;
      svg.querySelector("path").setAttribute("d", "M32 200v-" + a + "a" + a + " " + a + " 0 0 1 " + a + " " + a + "Z");
      const dot = svg.querySelector("circle");
      dot.setAttribute("cx", p[0]);
      dot.setAttribute("cy", p[1]);
      out.textContent = "z = " + z + " mm  ·  R = " + r.toFixed(2) + " mm";
      svg.setAttribute("aria-label", (zh ? "局部截面和半径随高度的变化，" : "Cropped section and radius versus height, ") + out.textContent);
    }};
    rows.push(row);
    slider.addEventListener("input", () => rows.forEach(r => r.paint(Number(slider.value))));
    reset.addEventListener("click", () => rows.forEach(r => r.paint(0)));
    el.append(label, reset, out, drawing);
    el.style.cssText = "margin:1rem 0 1.5rem;padding:1rem;background:#f5f9fb;border-left:3px solid #006d69";
    row.paint(0);
  });
}());

// 2026-12-21 11:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)

/* Absorbing half-space response of a unit packet initially at z = xi. */
(() => {
  "use strict";
  const svgNS = "http://www.w3.org/2000/svg";
  const left = 42, right = 420, top = 10, bottom = 142, xMax = 4, yMax = 1.05;
  const xAt = x => left + (right - left) * x / xMax;
  const yAt = y => bottom - (bottom - top) * y / yMax;

  function element(parent, name, attrs, label) {
    const el = document.createElementNS(svgNS, name);
    for (const [key, val] of Object.entries(attrs)) el.setAttribute(key, val);
    parent.append(el);
    if (label) el.textContent = label;
    return el;
  }
  // erf on the finite slider interval, by composite Simpson quadrature.
  function erf(x) {
    let sum = 1 + Math.exp(-x*x);
    const steps = 100;
    for (let j = 1; j < steps; j++) {
      const u = x*j/steps;
      sum += (j % 2 ? 4 : 2) * Math.exp(-u*u);
    }
    return 2*x*sum/(3*steps*Math.sqrt(Math.PI));
  }
  function mount(box, id) {
    if (box.querySelector("input")) return;
    const label = (zh,en) => '<span lang="zh-CN">'+zh+'</span><span lang="en">'+en+'</span>';
    box.innerHTML = '<label for="l01-kernel-'+id+'">'+label("自由扩散宽度 / 出生高度","Free packet width / birth height")+
      ' <var>ℓ</var> = <output></output></label><input id="l01-kernel-'+id+'" type="range" min="0.4" max="1.6" step="0.01" value="1">'+
      '<div class="ab8-keys"><span>Free</span><span>Image</span><span>Gas</span></div>'+
      '<svg viewBox="0 0 440 184" aria-hidden="true"></svg>'+
      '<div class="ab8-share" aria-live="polite">'+label("气体中剩余","Remaining in gas")+
      ' <b data-remaining></b> · '+label("已被吸收","Absorbed")+' <b data-lost></b></div>';
    const plot = box.querySelector("svg");
    const slider = box.querySelector("input");
    for (const y of [0,0.5,1]) {
      element(plot,"line",{x1:left,y1:yAt(y),x2:right,y2:yAt(y),class:"ab8-grid"});
      element(plot,"text",{x:left-5,y:yAt(y)+4,"text-anchor":"end"},String(y));
    }
    element(plot,"line",{x1:left,y1:top,x2:left,y2:bottom,class:"ab8-axis"});
    element(plot,"line",{x1:left,y1:bottom,x2:right,y2:bottom,class:"ab8-axis"});
    for (let x=0;x<=xMax;x++) {
      element(plot,"line",{x1:xAt(x),x2:xAt(x),y1:bottom,y2:bottom+3,class:"ab8-axis"});
      element(plot,"text",{x:xAt(x),y:bottom+18,"text-anchor":"middle"},String(x));
    }
    element(plot,"text",{x:(left+right)/2,y:181,"text-anchor":"middle"},"Height  z / ξ");
    const paths = ["ab8-free","ab8-image","ab8-gas"].map(c=>element(plot,"path",{class:c,fill:"none"}));
    function draw() {
      const width = Number(slider.value);
      const curves = [[],[],[]];
      for(let k=0;k<=200;k++) {
        const x = xMax*k/200, norm = 1/(Math.sqrt(2*Math.PI)*width);
        const free = norm*Math.exp(-0.5*((x-1)/width)**2);
        const image = norm*Math.exp(-0.5*((x+1)/width)**2);
        [free,image,free-image].forEach((v,j)=>{
          curves[j].push((k?"L":"M")+xAt(x).toFixed(2)+" "+yAt(v).toFixed(2));
        });
      }
      paths.forEach((path,i)=>path.setAttribute("d",curves[i].join(" ")));
      const surviving = erf(1/(Math.SQRT2*width));
      box.querySelector("output").textContent=width.toFixed(2);
      box.querySelector("[data-remaining]").textContent=(100*surviving).toFixed(1)+"%";
      box.querySelector("[data-lost]").textContent=(100*(1-surviving)).toFixed(1)+"%";
    }
    slider.addEventListener("input",draw);
    draw();
  }
  document.querySelectorAll(".l01-ab8-kernel").forEach(mount);
})();
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 08:56 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

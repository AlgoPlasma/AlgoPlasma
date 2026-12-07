/* Teaching controls for fixed acoustic modes, drifting electrons and a growth-rate measurement. */
(() => {
  'use strict';
  const {soundSpeed, argon, pulse} = globalThis.IonAcoustic;
  const sound = soundSpeed(4, argon), length = 0.12, probe = 0.09;
  const phases = [0.4, 2.5, 1.2, 5.1, 3.3, 0.8, 4.6, 1.9];
  const mint = '#b5efcf', gold = '#f4c583', pale = '#e7f1ef', grid = '#455b60';
  // x in metres, time in seconds, result as a percentage of background density.
  function mode(j, x, time) {
    const k = 2 * Math.PI * j / length;
    const direction = j % 2 ? 1 : -1;
    return Math.cos(k * (x - direction * sound * time) + phases[j-1]) / Math.sqrt(j);
  }
  function sumModes(count, x, time) {
    let sum = 0;
    for (let j=1; j<=count; j++) sum += mode(j,x,time);
    return sum;
  }
  const envelope = (gamma, time) => Math.exp(gamma*time);
  const estimate = (a,b,dt) => Math.log(b/a)/dt;
  function valueText(key,v) {
    if (key==='time') return (2.5*v).toFixed(1)+' µs';
    if (key==='rate') return v.toFixed(1)+' s⁻¹';
    if (key==='drift') return v.toFixed(1)+' vₜₑ';
    return String(v);
  }
  function reading(kind,s,en) {
    if (kind==='modes') {
      const j=s.count;
      return (en?'Component ':'第 ')+j+(en?' · amplitude ':' 支 · 振幅 ')+(1/Math.sqrt(j)).toFixed(2)+'% n₀'+
        (en?' · wavelength ':' · 波长 ')+(100*length/j).toFixed(2)+' cm';
    }
    if (kind==='slope') {
      const first=envelope(s.rate,1), last=envelope(s.rate,3);
      return 'A(1 s) = '+first.toFixed(3)+' V/m　·　A(3 s) = '+last.toFixed(3)+' V/m'+
        (en?'　·　slope ':'　·　斜率 ')+estimate(first,last,2).toFixed(2)+' s⁻¹';
    }
    if (kind==='drift') {
      if (s.drift===0.2) return en?'The wave samples the distribution at its peak.':'波的相速度恰好落在分布峰顶。';
      return s.drift>0.2 ? (en?'At the phase speed the electron distribution slopes upward.':'在波的相速度处，电子分布向右上升。')
        : (en?'At the phase speed the electron distribution slopes downward.':'在波的相速度处，电子分布向右下降。');
    }
    return en?'Initial compression 4% · α = +1.5':'初始压缩 4% · α = +1.5';
  }
  function draw(canvas,kind,s) {
    const ctx=canvas.getContext('2d'), w=canvas.clientWidth, h=canvas.clientHeight;
    if (!ctx || !w || !h) return;
    const dpr=Math.min(devicePixelRatio||1,2);
    if (canvas.width!==Math.round(w*dpr) || canvas.height!==Math.round(h*dpr)) {
      canvas.width=Math.round(w*dpr); canvas.height=Math.round(h*dpr);
    }
    ctx.setTransform(dpr,0,0,dpr,0,0);
    ctx.fillStyle='#141f25';ctx.fillRect(0,0,w,h);
    const size=w<500?15:18;
    ctx.font='600 '+size+'px "Segoe UI",sans-serif';
    function label(str,x,y,align='left',color=pale) {
      ctx.fillStyle=color;ctx.textAlign=align;ctx.fillText(str,x,y);
    }
    function line(x,y,x2,y2,color,dash=[]) {
      ctx.beginPath();ctx.strokeStyle=color;ctx.lineWidth=1.3;ctx.setLineDash(dash);
      ctx.moveTo(x,y);ctx.lineTo(x2,y2);ctx.stroke();ctx.setLineDash([]);
    }
    function panel(top,bottom,xmin,xmax,ymin,ymax,xt,yt,title,unit) {
      const left=42,right=w-18;
      const X=x=>left+(x-xmin)/(xmax-xmin)*(right-left);
      const Y=y=>bottom-(y-ymin)/(ymax-ymin)*(bottom-top);
      label(title,8,top-9);
      for (const y of yt) {
        line(left,Y(y),right,Y(y),y===0?'#a2b7b5':grid);
        label(y,left-5,Y(y)+5,'right');
      }
      for (const x of xt) {
        line(X(x),top,X(x),bottom,grid);label(x,X(x),bottom+size,'center');
      }
      label(unit,(left+right)/2,bottom+size*2.15,'center');
      function curve(f,color,dash=[]) {
        ctx.save();ctx.beginPath();ctx.rect(left,top,right-left,bottom-top);ctx.clip();
        ctx.beginPath();ctx.strokeStyle=color;ctx.lineWidth=dash.length?2:3;ctx.setLineDash(dash);
        for(let px=left;px<=right;px++){
          const x=xmin+(px-left)/(right-left)*(xmax-xmin);
          if(px===left)ctx.moveTo(px,Y(f(x)));else ctx.lineTo(px,Y(f(x)));
        }
        ctx.stroke();ctx.restore();
      }
      function dot(x,y,color) {
        ctx.beginPath();ctx.fillStyle=color;ctx.arc(X(x),Y(y),4,0,2*Math.PI);ctx.fill();
      }
      return {X,Y,curve,dot};
    }
    const t=s.time*2.5e-6;
    if (kind==='pulse-pair') {
      const p=panel(36,h-50,0,12,-1.5,5.5,[0,3,6,9,12],[-1,0,2,4,5],'δn / n₀ (%)','x (cm)');
      p.curve(x=>100*pulse(x/100,0,4,argon,1.5).density,gold,[6,5]);
      p.curve(x=>100*pulse(x/100,t,4,argon,1.5).density,mint);
    } else if (kind==='modes') {
      const snapshot=panel(30,h*0.47-34,0,12,-5,5,[0,3,6,9,12],[-4,0,4],'δn / n₀ (%)','x (cm)');
      snapshot.curve(x=>sumModes(s.count,x/100,t),mint);
      if(s.component)snapshot.curve(x=>mode(s.count,x/100,t),gold,[6,4]);
      snapshot.dot(9,sumModes(s.count,probe,t),pale);
      const record=panel(h*0.53+24,h-42,0,40,-5,5,[0,10,20,30,40],[-4,0,4],'δn / n₀ (%)','t (µs)');
      record.curve(us=>sumModes(s.count,probe,us*1e-6),mint);
      if(s.component)record.curve(us=>mode(s.count,probe,us*1e-6),gold,[6,4]);
      record.dot(t*1e6,sumModes(s.count,probe,t),pale);
    } else if (kind==='drift') {
      const p=panel(38,h-48,-3,4,0,1.12,[-3,-2,-1,0,1,2,3,4],[0,0.5,1],'fₑ / max(fₑ)','v / vₜₑ');
      const density=v=>Math.exp(-0.5*(v-s.drift)**2);
      p.curve(density,mint);line(p.X(0.2),p.Y(0),p.X(0.2),p.Y(1.12),gold,[5,4]);p.dot(0.2,density(0.2),gold);
    } else if (kind==='slope') {
      const p=panel(36,h-50,0,4,-3,3,[0,1,2,3,4],[-3,-2,-1,0,1,2,3],'ln[A(t) / A(0)]','t (s)');
      p.curve(x=>Math.log(envelope(s.rate,x)),mint);
      for (const x of [1,3]) p.dot(x,Math.log(envelope(s.rate,x)),gold);
    }
  }
  globalThis.IonTurbulence = {mode,sumModes,envelope,estimate};
  globalThis.WaveLessonFigure = {defaults:{count:1,component:false,drift:0,rate:0.4},valueText,reading,draw};
})();

/* Plasma-wave contribution history.
 * 2026-12-07 10:22 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */

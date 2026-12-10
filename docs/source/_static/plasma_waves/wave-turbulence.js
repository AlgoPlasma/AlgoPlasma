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
  // Compare one phase cycle of each wave at the same wavelength in argon.
  const wavelength = 0.06, density = 1e15, energyEV = 4;
  const k = 2 * Math.PI / wavelength;
  const electron = globalThis.PlasmaDerivationModel;
  const thermalSpeed = Math.sqrt(energyEV * electron.E / electron.ME);
  const kDebye = k * thermalSpeed / electron.plasmaFrequency(density);
  const langmuirPeriod = 2 * Math.PI / electron.omega(k, density, Math.sqrt(3) * thermalSpeed);
  const acousticPeriod = wavelength / (sound * IonAcoustic.phaseRatio(kDebye));

  // Coordinates are in wavelengths. The slope of the displacement is most
  // negative at phase + 1/4, where neighboring markers bunch most closely.
  function markerPosition(origin, phase, displacement) {
    return origin - displacement * Math.sin(2 * Math.PI * (origin - phase - 0.25));
  }
  function clockText(acoustic, phase) {
    return acoustic ? (acousticPeriod * phase * 1e6).toFixed(2) + ' µs'
      : (langmuirPeriod * phase * 1e9).toFixed(2) + ' ns';
  }
  function valueText(key,v,kind) {
    if (key==='time' && kind==='particle-pair') return Math.round(25*v)+'%';
    if (key==='time') return (2.5*v).toFixed(1)+' µs';
    if (key==='rate') return v.toFixed(1)+' s⁻¹';
    if (key==='drift') return v.toFixed(1)+' vₜₑ';
    return String(v);
  }
  // Selected readings of Liu et al. (2024), figure 5, run M25E10.
  // Coordinates are k λDe / (2π) and ω / ωpe. See the author note for digitization.
  const earlyRidge = [[-.20,.20],[-.16,.17],[-.12,.12],[-.08,.10],[-.04,.04]];
  const lateRidge = [[-.20,.10],[-.16,.07],[-.12,.06],[-.08,.08],[-.04,.07],[.10,.19],[.14,.23],[.18,.29]];
  // Two additional high-frequency local peaks visible in the broad late band.
  const lateUpperPeaks = [[-.12,.20],[-.08,.14]];
  const linearBranch = [[-.24,.188],[-.22,.181],[-.20,.172],[-.18,.163],[-.16,.154],
    [-.14,.142],[-.12,.131],[-.10,.114],[-.08,.094],[-.06,.074],[-.04,.051],[-.02,.023],[0,0]];
  // Figure 4(a), run Main: |k| λDe / (2π), N(k) at ωpe t = 1000 and 2000.
  const powerSamples = [[.16,11,3.8],[.20,2.2,.95],[.25,1.5,.22],[.30,.64,.10],[.32,.58,.053]];
  const stages = [1,2,3];
  function normal(v,mean,sigma) {
    return Math.exp(-0.5*((v-mean)/sigma)**2)/(Math.sqrt(2*Math.PI)*sigma);
  }
  function electrons(v,stage) {
    if (stage===1) return normal(v,1.15,0.70);
    const tail=stage===2?0.22:0.35;
    return (1-tail)*normal(v,0.29,0.89)+tail*normal(v,stage===2?1.9:2.7,1.2);
  }
  const ionWidths = [0.32,0.52,0.72];
  // Both heating views use the same variance, in units of the early-stage value.
  function relativeIonTemperature(time) {
    const i = time<=2?0:1;
    const width = ionWidths[i]+(time-1-i)*(ionWidths[i+1]-ionWidths[i]);
    return (width/ionWidths[0])**2;
  }
  const relativeElectronTemperature = t=>1+0.28*(t-1);
  // A normalized teaching sketch with a smooth maximum at stage 2.
  function fieldEnergy(t) {
    const scale=t<=2?0.83:1.15;
    return 0.14+0.86*Math.exp(-Math.pow((t-2)/scale,2));
  }
  function reading(kind,s,en) {
    if (['feedback','heating','ridge','comparison'].includes(kind)) return '';
    if (kind==='particle-pair') {
      const phase = s.time / 4;
      return (en?'Langmuir wave ':'朗缪尔波 ')+clockText(false,phase)+
        (en?' · Ion-acoustic wave ':' · 离子声波 ')+clockText(true,phase);
    }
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
      ctx.fillStyle=color;ctx.textAlign=align;
      if (!String(str).includes('<sub>')) {ctx.fillText(str,x,y);return;}
      const parts=str.split(/<sub>(.*?)<\/sub>/g);
      const normalFont=ctx.font, subFont='600 '+Math.round(size*0.72)+'px "Segoe UI",sans-serif';
      const widths=parts.map((part,i)=>{
        ctx.font=i%2?subFont:normalFont;
        return ctx.measureText(part).width;
      });
      const total=widths.reduce((a,b)=>a+b,0);
      let start=align==='center'?x-total/2:align==='right'?x-total:x;
      ctx.textAlign='left';
      parts.forEach((part,i)=>{
        ctx.font=i%2?subFont:normalFont;
        ctx.fillText(part,start,y+(i%2?size*0.22:0));start+=widths[i];
      });
      ctx.font=normalFont;
    }
    function line(x,y,x2,y2,color,dash=[]) {
      ctx.beginPath();ctx.strokeStyle=color;ctx.lineWidth=1.3;ctx.setLineDash(dash);
      ctx.moveTo(x,y);ctx.lineTo(x2,y2);ctx.stroke();ctx.setLineDash([]);
    }
    function panel(top,bottom,xmin,xmax,ymin,ymax,xt,yt,title,unit,left=42,right=w-18,formatY=String) {
      const X=x=>left+(x-xmin)/(xmax-xmin)*(right-left);
      const Y=y=>bottom-(y-ymin)/(ymax-ymin)*(bottom-top);
      label(title,left===42?8:left+3,top-12);
      for (const y of yt) {
        line(left,Y(y),right,Y(y),y===0?'#a2b7b5':grid);
        label(formatY(y),left-5,Y(y)+5,'right');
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
      return {X,Y,curve,dot,top,bottom};
    }
    function triangle(p,x,y,color) {
      const px=p.X(x), py=p.Y(y);
      ctx.beginPath();ctx.moveTo(px,py-6);ctx.lineTo(px+6,py+5);ctx.lineTo(px-6,py+5);
      ctx.closePath();ctx.strokeStyle=color;ctx.lineWidth=2.3;ctx.stroke();
    }
    function phaseMarker(p,stage,value) {
      line(p.X(stage),p.Y(0),p.X(stage),p.Y(value),pale,[3,5]);
      p.dot(stage,value,gold);
    }
    function distribution(p,current,previous,vmin,vmax,fn) {
      ctx.fillStyle='rgba(244,197,131,0.14)';
      ctx.fillRect(p.X(vmin),p.top,p.X(vmax)-p.X(vmin),p.bottom-p.top);
      if (previous) p.curve(v=>fn(v,previous),pale,[5,5]);
      p.curve(v=>fn(v,current),mint);
    }
    function evolution(stage) {
      const wide=w>=650;
      const rightEdge=wide?w/2-18:w-20;
      const secondLeft=wide?w/2+55:50;
      const secondTop=wide?40:h/2+36;
      const firstBottom=wide?h-54:h/2-50;
      if (kind==='feedback') {
        const energy=panel(40,firstBottom,.65,3.25,0,1.1,stages,[0,.5,1],
          'Field energy (scaled)','Stage',50,rightEdge);
        energy.curve(fieldEnergy,mint);phaseMarker(energy,stage,fieldEnergy(stage));
        const velocity=panel(secondTop,h-54,-2,5,0,.63,[-2,0,2,4],[0,.3,.6],
          'Electron distribution (a.u.)','v / v<sub>Te0</sub>',secondLeft,w-20);
        distribution(velocity,stage,stage-1,.05,.35,electrons);
      } else {
        const velocity=panel(40,firstBottom,-2,2,0,1.4,[-2,-1,0,1,2],[0,.6,1.2],
          'Ion distribution (a.u.)','v / c<sub>s0</sub>',50,rightEdge);
        distribution(velocity,stage,stage-1,.85,1.15,(v,i)=>normal(v,0,ionWidths[i-1]));
        const temp=panel(secondTop,h-54,.88,3.12,0,5.5,stages,[0,1,3,5],
          'T / T(initial)','Stage',secondLeft,w-20);
        for (const [law,color,dash] of [[relativeIonTemperature,mint,[]],[relativeElectronTemperature,gold,[5,5]]]) {
          temp.curve(t=>t<1||t>3?NaN:law(t),color,dash);
          temp.dot(stage,law(stage),color);
        }
      }
    }
    function spectralPositions(compare,stage) {
      const p=panel(37,h-52,-.24,.20,0,.32,[-.20,-.12,0,.10,.18],[0,.08,.16,.24,.32],
        'ω / ω<sub>pe</sub>','k λ<sub>De</sub> / (2π)',54,w-23);
      if (compare || stage>=2) {
        ctx.beginPath();ctx.strokeStyle=pale;ctx.lineWidth=2;ctx.setLineDash([7,5]);
        linearBranch.forEach(([x,y],i)=>{if (i===0) ctx.moveTo(p.X(x),p.Y(y));else ctx.lineTo(p.X(x),p.Y(y));});
        ctx.stroke();ctx.setLineDash([]);
      }
      if (compare || stage===3) {
        line(p.X(-.12),p.Y(0),p.X(-.12),p.Y(.30),'#789499',[2,5]);
      }
      for (const [x,y] of earlyRidge) p.dot(x,y,mint);
      if (compare) for (const [x,y] of [...lateRidge,...lateUpperPeaks]) triangle(p,x,y,gold);
    }
    function spectralPower() {
      const p=panel(38,h-53,.14,.34,-1.45,1.25,[.16,.20,.25,.30],[-1,0,1],
        'N(k) · log scale','|k| λ<sub>De</sub> / (2π)',55,w-24,n=>String(10**n));
      for (const [k,early,late] of powerSamples) {
        const a=Math.log10(early), b=Math.log10(late);
        line(p.X(k),p.Y(b),p.X(k),p.Y(a),grid);
        p.dot(k,a,mint);triangle(p,k,b,gold);
      }
    }
    function particlePair(phase) {
      const stacked = w < 740;
      const panelWidth = stacked ? w : w / 2;
      const panelHeight = stacked ? h / 2 : h;
      const blue = '#9cc8ee';
      function particlePanel(acoustic, left, top) {
        const start = left + 48, end = left + panelWidth - 18;
        const axisY = top + panelHeight - 41;
        const X = position => start + position / 1.5 * (end - start);
        label(acoustic ? 'Ion-acoustic wave' : 'Langmuir wave', left + 10, top + 26);
        label(clockText(acoustic,phase), end, top + 26, 'right', gold);
        const crest = X(phase + 0.25);
        line(crest, top + 42, crest, axisY, pale, [4, 4]);
        const perWave = 4 * Math.max(3, Math.min(9, Math.floor((end-start)/70)));
        const radius = Math.min(3.2, (end-start)/(1.5*perWave)*0.23);
        const ionDisplacement = acoustic ? 0.06 : 0;
        const electronDisplacement = acoustic ? ionDisplacement / (1 + kDebye**2) : 0.06;
        for (const ions of [false, true]) {
          const centerY = top + (ions ? 0.62 : 0.35) * panelHeight;
          const displacement = ions ? ionDisplacement : electronDisplacement;
          label(ions ? 'Ar⁺' : 'e⁻', left + 8, centerY + 6, 'left', ions ? blue : mint);
          ctx.save();
          ctx.beginPath();
          ctx.rect(start - 1, centerY - 23, end - start + 2, 46);
          ctx.clip();
          for (let row = -1; row <= 1; row++) {
            const y = centerY + row * 12;
            for (let j = -perWave; j <= 2 * perWave; j++) {
              const x = X(markerPosition(j/perWave, phase, displacement));
              if (x < start-radius || x > end+radius) continue;
              if (ions) {
                line(x-radius, y, x+radius, y, blue);
                line(x, y-radius, x, y+radius, blue);
              } else {
                ctx.beginPath(); ctx.fillStyle = mint;
                ctx.arc(x,y,radius,0,2*Math.PI); ctx.fill();
              }
            }
          }
          // The ring stays on the same fluid element as the crest passes it.
          ctx.beginPath(); ctx.strokeStyle = gold; ctx.lineWidth = 2;
          ctx.arc(X(markerPosition(0.75, phase, displacement)), centerY, radius+4, 0, 2*Math.PI);
          ctx.stroke(); ctx.restore();
        }
        line(start,axisY,end,axisY,grid);
        for (const cm of [0,3,6,9]) {
          const x = X(cm / (100*wavelength));
          line(x,axisY,x,axisY+4,grid);
          label(cm,x,axisY+19,'center');
        }
        label('x (cm)',(start+end)/2,axisY+36,'center');
      }
      particlePanel(false, 0, 0);
      if (stacked) line(8, panelHeight, w-8, panelHeight, grid);
      else line(panelWidth, 8, panelWidth, h-8, grid);
      particlePanel(true, stacked ? 0 : panelWidth, stacked ? panelHeight : 0);
    }
    if (kind==='particle-pair') return particlePair(s.time / 4);
    const stage = Number(canvas.closest('#lesson').dataset.build);
    if (kind==='feedback' || kind==='heating') return evolution(stage);
    if (kind==='ridge' || kind==='comparison') {
      if (kind==='comparison' && stage===2) return spectralPower();
      return spectralPositions(kind==='comparison',stage);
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
 * 2026-12-07 12:52 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-08 09:19 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */

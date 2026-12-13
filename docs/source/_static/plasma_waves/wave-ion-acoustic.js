/* Small-amplitude, long-wavelength initial-value problem in SI units. */
(() => {
  'use strict';
  const e = 1.602176634e-19, atomicMass = 1.66053906660e-27;
  const argon = 39.948, xenon = 131.293;
  const amplitude = 0.04, width = 0.007, center = 0.06, probe = center + 0.03;
  const soundSpeed = (energyEV, massU) => Math.sqrt(e * energyEV / (atomicMass * massU));
  const gaussian = x => amplitude * Math.exp(-0.5 * ((x - center) / width) ** 2);
  function pulse(x, time, energyEV, massU, bias = 0) {
    const c = soundSpeed(energyEV, massU), shift = c * time;
    const left = x + shift, right = x - shift;
    // Initial u_i = bias * c * delta_n / n0 sets the two traveling amplitudes.
    const leftDensity = (1 - bias) * gaussian(left) / 2;
    const rightDensity = (1 + bias) * gaussian(right) / 2;
    return {
      density: leftDensity + rightDensity, velocity: c * (rightDensity - leftDensity),
      field: energyEV * ((left - center)*leftDensity + (right - center)*rightDensity) / width**2
    };
  }
  function labSpeeds(sound, background) {
    return {upstream: background - sound, downstream: background + sound};
  }
  const phaseRatio = q => 1 / Math.hypot(1, q);
  globalThis.IonAcoustic = {soundSpeed, pulse, labSpeeds, phaseRatio, argon, xenon, probe, center};

  // Angular frequency in rad/s for the right-going, long-wave argon branch.
  const acousticOmega = k => soundSpeed(4,argon) * k;
  const mint = '#b5efcf', gold = '#f4c583', white = '#eef4f0', grid = '#42565a';
  const defaults = {energy:4, q:0.5, k:100, bias:0, flow:0};
  function valueText(key, value) {
    if (key==='k') return value+' rad/m';
    if (key==='time') return (3*value).toFixed(1)+' µs';
    if (key==='energy') return value+' eV';
    return value.toFixed(2);
  }
  function reading(kind,s,en) {
    if (kind==='probe') {
      return [[argon,'Ar⁺'], [xenon,'Xe⁺']].map(([mass,name]) => {
        const c = soundSpeed(s.energy,mass);
        const transit = (probe-center)/c * 1e6;
        return name+'　cₛ = '+(c/1000).toFixed(2)+' km/s　·　Δt = '+transit.toFixed(2)+' µs';
      }).join('\n');
    }
    if (kind==='shielding') return (en?'Normalized phase speed  ':'归一化相速度　')+'ω / (k cₛ) = '+phaseRatio(s.q).toFixed(3);
    if (kind==='acoustic-branches') {
      const magnitude = (acousticOmega(s.k) / 1e5).toFixed(2);
      return 'ω₊ = +'+magnitude+' × 10⁵ rad/s　·　ω₋ = −'+magnitude+' × 10⁵ rad/s';
    }
    if (kind==='direction') {
      const right = Math.round(50 * (1 + s.bias));
      const signed = percent => (percent > 0 ? '+' : percent < 0 ? '−' : '') + Math.abs(percent) + '%';
      return en ? 'Relative to the initial peak: left '+signed(100-right)+' · right '+signed(right)
        : '相对初始峰值　左行 '+signed(100-right)+' · 右行 '+signed(right);
    }
    if (kind==='flow') {
      const c = soundSpeed(4,argon);
      const speeds = labSpeeds(c,s.flow*c);
      const unit = en ? ' mm/µs' : ' mm/微秒';
      return 'v₋ = '+(speeds.upstream/1000).toFixed(2)+unit+'　·　v₊ = '+(speeds.downstream/1000).toFixed(2)+unit;
    }
    const time = s.time*3e-6;
    return (en?'Right-going pulse center: displacement  ':'右行脉冲中心移过  ')+(100*soundSpeed(4,argon)*time).toFixed(2)+' cm';
  }
  function draw(canvas, kind, s) {
    const ctx=canvas.getContext('2d'), w=canvas.clientWidth, h=canvas.clientHeight;
    if (!ctx || !w || !h) return;
    const dpr=Math.min(devicePixelRatio || 1,2);
    if (canvas.width!==Math.round(w*dpr) || canvas.height!==Math.round(h*dpr)) {
      canvas.width=Math.round(w*dpr); canvas.height=Math.round(h*dpr);
    }
    ctx.setTransform(dpr,0,0,dpr,0,0);
    ctx.fillStyle='#141f25';ctx.fillRect(0,0,w,h);
    const font=w<400?16:20;
    ctx.font='600 '+font+'px "Segoe UI",sans-serif';
    function label(text,x,y,color=white,align='left') {
      ctx.fillStyle=color;
      ctx.textAlign=align;
      if (!Array.isArray(text)) {
        ctx.fillText(text,x,y);
        return;
      }
      // The Debye-length subscript is a capital D, with no Unicode subscript glyph.
      const [base,subscript,suffix] = text;
      ctx.save();
      const normalFont = ctx.font;
      const baseWidth = ctx.measureText(base).width;
      const suffixWidth = ctx.measureText(suffix).width;
      ctx.font = '600 '+Math.round(font*0.72)+'px "Segoe UI",sans-serif';
      const subWidth = ctx.measureText(subscript).width;
      const start = align==='right' ? x-baseWidth-subWidth-suffixWidth : x;
      ctx.textAlign='left';
      ctx.fillText(subscript,start+baseWidth,y+font*0.22);
      ctx.font=normalFont;
      ctx.fillText(base,start,y);
      ctx.fillText(suffix,start+baseWidth+subWidth,y);
      ctx.restore();
    }
    function line(x1,y1,x2,y2,color,weight=1) {
      ctx.strokeStyle=color;ctx.lineWidth=weight;ctx.beginPath();
      ctx.moveTo(x1,y1);ctx.lineTo(x2,y2);ctx.stroke();
    }
    function panel(top,bottom,xMax,yMin,yMax,labelY,xTicks,yTicks) {
      const left=w<400?48:64, right=w-22;
      const X=v=>left+v/xMax*(right-left);
      const Y=v=>bottom-(v-yMin)/(yMax-yMin)*(bottom-top);
      label(labelY,9,top-12);
      for (const tick of yTicks) {
        line(left,Y(tick),right,Y(tick),tick===0?'#91a4a4':grid);
        label(String(tick),left-6,Y(tick)+font/3,white,'right');
      }
      for (const tick of xTicks) {
        line(X(tick),top,X(tick),bottom,grid);
        label(String(tick),X(tick),bottom+font+3,white,'center');
      }
      function curve(fn,color,dashes=[]) {
        ctx.save();ctx.beginPath();ctx.rect(left,top,right-left,bottom-top);ctx.clip();
        ctx.beginPath();ctx.strokeStyle=color;ctx.lineWidth=3;ctx.setLineDash(dashes);
        for (let px=left;px<=right;px++) {
          const xv=(px-left)/(right-left)*xMax, yy=Y(fn(xv));
          if (px===left)ctx.moveTo(px,yy);else ctx.lineTo(px,yy);
        }
        ctx.stroke();ctx.restore();
      }
      return {X,Y,curve};
    }
    if (kind==='probe') {
      const p=panel(49,h-62,50,0,2.5,'δnᵢ / n₀ (%)',[0,10,20,30,40,50],[0,1,2]);
      p.curve(t=>100*pulse(probe,t*1e-6,s.energy,xenon).density,mint);
      p.curve(t=>100*pulse(probe,t*1e-6,s.energy,argon).density,gold,[7,5]);
      label('t (µs)',w-12,h-9,white,'right');
    } else if (kind==='acoustic-branches') {
      const p = panel(49,h-62,200,-7,7,'ω (10⁵ rad/s)',[0,50,100,150,200],[-6,-3,0,3,6]);
      const ordinate = k => acousticOmega(k) / 1e5;
      p.curve(ordinate,mint);
      p.curve(k=>-ordinate(k),gold,[7,5]);
      const px = p.X(s.k), omega = ordinate(s.k);
      line(px,p.Y(-omega),px,p.Y(omega),white);
      for (const frequency of [omega,-omega]) {
        ctx.beginPath();
        ctx.arc(px,p.Y(frequency),5,0,2*Math.PI);
        ctx.fillStyle = white;
        ctx.fill();
      }
      label('k (rad/m)',w-12,h-9,white,'right');
    } else if (kind==='direction') {
      const p = panel(49,h-62,12,-1.5,5.5,'δn / n₀ (%)',[0,3,6,9,12],[-1,0,2,4,5]);
      p.curve(cm=>100*gaussian(cm/100),'#aab5b8',[7,5]);
      p.curve(cm=>100*pulse(cm/100,10e-6,4,argon,s.bias).density,mint);
      label('x (cm)',w-12,h-9,white,'right');
    } else if (kind==='flow') {
      const c = soundSpeed(4,argon);
      const speeds = labSpeeds(c,s.flow*c);
      const p = panel(49,h-62,10,-36,84,'Δx (mm)',[0,2,4,6,8,10],[-30,0,30,60]);
      // Velocity (m/s) times time (µs), expressed as displacement in mm.
      p.curve(us=>speeds.downstream*us/1000,mint);
      p.curve(us=>speeds.upstream*us/1000,gold,[7,5]);
      label('t (µs)',w-12,h-9,white,'right');
    } else if (kind==='shielding') {
      const p=panel(49,h-62,2,0,2.1,['ωλ','D',' / cₛ'],[0,0.5,1,1.5,2],[0,1,2]);
      p.curve(q=>q,gold,[7,5]);p.curve(q=>q*phaseRatio(q),mint);
      const px=p.X(s.q),py=p.Y(s.q*phaseRatio(s.q));
      ctx.fillStyle=white;ctx.beginPath();ctx.arc(px,py,5,0,2*Math.PI);ctx.fill();
      label(['kλ','D',''],w-15,h-9,white,'right');
    } else {
      const seconds=s.time*3e-6, sample=cm=>pulse(cm/100,seconds,4,argon);
      const p=panel(38,h*0.42,12,-0.25,4.4,'δn / n₀ (%)',[],[0,2,4]);
      p.curve(x=>100*sample(x).density,mint);
      const force=kind==='force';
      const range=force?16:70;
      const bottom=panel(h*0.57,h-58,12,-range,range,force?'E₁ (V/m)':'uᵢ (m/s)',[0,3,6,9,12],force?[-12,0,12]:[-60,0,60]);
      bottom.curve(x=>force?sample(x).field:sample(x).velocity,gold);
      label('x (cm)',w-12,h-8,white,'right');
    }
  }
  globalThis.WaveLessonFigure={defaults,valueText,reading,draw};
})();

/* Plasma-wave contribution history.
 * 2026-12-04 10:13 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-04 12:37 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-04 13:04 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-07 09:38 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-07 09:49 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */

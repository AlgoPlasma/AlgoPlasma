/* Plots for the linear, perpendicular electron cyclotron drift instability. */
(() => {
  'use strict';
  const grid = globalThis.EcdiRoots;
  const stable = sample(1.06), unstable = sample(1);
  const mint = '#acf1cf', gold = '#ffc67c', blue = '#95cbff', ink = '#e7f1ef';
  function sample(q) {
    return grid[Math.round((q - grid[0][0]) / (grid[1][0] - grid[0][0]))];
  }
  function valueText(key, value) {
    if (key === 'time') return (25 * value).toFixed(1);
    return value.toFixed(3);
  }
  function reading(kind, state, en) {
    if (kind === 'spectrum') {
      const [q, real, growth] = sample(state.waveNumber);
      return 'q = '+q.toFixed(3)+'   ·   ωᵣ/Ωₑ = '+real.toFixed(5)+'   ·   γ/Ωₑ = '+growth.toFixed(5);
    }
    if (kind === 'waves') {
      const amplitude = Math.exp(unstable[2] * 25 * state.time).toFixed(2);
      return (en ? 'Amplitude / initial amplitude' : '振幅与初始值之比')+'   ·   q = 1.060: 1.00   ·   q = 1.000: '+amplitude;
    }
    return '';
  }
  function draw(canvas, kind, state) {
    const ctx = canvas.getContext('2d'), width = canvas.clientWidth, height = canvas.clientHeight;
    if (!ctx || !width || !height) return;
    const scale = Math.min(devicePixelRatio || 1, 2);
    const pixels = Math.round(width * scale), rows = Math.round(height * scale);
    if (canvas.width !== pixels || canvas.height !== rows) {
      canvas.width = pixels;
      canvas.height = rows;
    }
    ctx.setTransform(scale,0,0,scale,0,0);
    ctx.fillStyle = '#141f25';
    ctx.fillRect(0,0,width,height);
    ctx.font = '600 '+(width < 440 ? 14 : 17)+'px "Segoe UI", sans-serif';
    function label(msg,x,y,align='left',color=ink) {
      ctx.textAlign=align; ctx.fillStyle=color; ctx.fillText(msg,x,y);
    }
    function path(points,color,dash=[],weight=2.5) {
      ctx.beginPath(); ctx.lineWidth=weight; ctx.strokeStyle=color; ctx.setLineDash(dash);
      points.forEach(([x,y],i) => i ? ctx.lineTo(x,y) : ctx.moveTo(x,y));
      ctx.stroke(); ctx.setLineDash([]);
    }
    function dot(x,y,color,r=5) {
      ctx.fillStyle=color; ctx.beginPath(); ctx.arc(x,y,r,0,2*Math.PI); ctx.fill();
    }
    function axes(top,bottom,xmin,xmax,ymin,ymax,xticks,yticks,ytitle,xtitle) {
      const left=width<440?45:57, right=width-23;
      const X=x=>left+(right-left)*(x-xmin)/(xmax-xmin);
      const Y=y=>bottom-(bottom-top)*(y-ymin)/(ymax-ymin);
      label(ytitle,left,top-9);
      for(const y of yticks) {
        path([[left,Y(y)],[right,Y(y)]],y===0?'#8baba4':'#405961',[],1);
        label(String(y),left-5,Y(y)+4,'right');
      }
      for (const x of xticks) {
        path([[X(x),top],[X(x),bottom]],'#405961',[2,5],1);
        label(String(x),X(x),bottom+17,'center');
      }
      if (xtitle) label(xtitle,(left+right)/2,bottom+35,'center');
      return {X,Y,top,bottom};
    }
    function smooth(a, fn, lo, hi, color, dash=[]) {
      const points=Array.from({length:241},(_,i)=>{
        const x=lo+(hi-lo)*i/240;
        return [a.X(x),a.Y(fn(x))];
      });
      path(points,color,dash);
    }
    if (kind === 'force') {
      const t=axes(34,height*.44,0,1,-1.2,1.2,[0,.25,.5,.75,1],[-1,0,1],'φ₁ / Φ','');
      const b=axes(height*.57,height-42,0,1,-1.2,1.2,[0,.25,.5,.75,1],[-1,0,1],'Eₓ / (kΦ)','x / λ');
      smooth(t,x=>Math.cos(2*Math.PI*x),0,1,mint);
      smooth(b,x=>Math.sin(2*Math.PI*x),0,1,gold);
      for (const x of [.25,.75]) {
        dot(t.X(x),t.Y(0),mint);dot(b.X(x),b.Y(Math.sin(2*Math.PI*x)),gold);
      }
      return;
    }
    if (kind === 'spectrum') {
      const selected=sample(state.waveNumber), xt=[.7,.8,.9,1,1.08];
      const top=axes(34,height*.43,.69,1.09,-.001,.024,xt,[0,.01,.02],'ωᵣ / Ωₑ','');
      const bottom=axes(height*.57,height-44,.69,1.09,-.001,.017,xt,[0,.005,.01,.015],'γ / Ωₑ','q');
      for(const [a,column,color] of [[top,1,blue],[bottom,2,gold]]) {
        path(grid.map(row=>[a.X(row[0]),a.Y(row[column])]),color);
        path([[a.X(selected[0]),a.top],[a.X(selected[0]),a.bottom]],ink,[3,4],1.5);
        dot(a.X(selected[0]),a.Y(selected[column]),color);
      }
      return;
    }
    if (kind === 'waves') {
      const tau=25*state.time;
      for(const [row,top,bottom,color,xtitle] of [
        [stable,34,height*.43,blue,''], [unstable,height*.57,height-42,gold,'ξ']
      ]) {
        const [q,u,g]=row, amplitude=Math.exp(g*tau);
        const a=axes(top,bottom,0,12,-4.7,4.7,[0,3,6,9,12],[-4,0,4],'E₁ / A₀    (q = '+q.toFixed(2)+')',xtitle);
        for(const sign of [-1,1]) path([[a.X(0),a.Y(sign*amplitude)],[a.X(12),a.Y(sign*amplitude)]],color,[4,5],1.2);
        smooth(a,x=>amplitude*Math.cos(q*x-u*tau),0,12,color);
      }
    }
  }
  globalThis.WaveLessonFigure={defaults:{waveNumber:1},valueText,reading,draw};
})();

/* Plasma-wave contribution history.
 * 2026-12-10 12:04 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */

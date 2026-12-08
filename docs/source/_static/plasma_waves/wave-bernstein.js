/* Interactive views for the electron Bernstein wave lesson. */
(() => {
  'use strict';
  const M = globalThis.BernsteinModel;
  const mint = '#acf1cf', gold = '#ffc67c', ink = '#e7f1ef', grid = '#486067';
  const background = '#141f25';
  const branches = Array.from({length: 109}, (_, j) => {
    const q = 0.3 + 2.7*j/108, weights = M.residues(q);
    return {q, u: [1,2,3].map(n => M.modeRoot(n,weights))};
  });
  function valueText(key, value) {
    if (key === 'time') return (value/4).toFixed(2)+' T';
    if (key === 'interval') return value+' < u < '+(value+1);
    return value.toFixed(1);
  }
  function reading(kind, s, en) {
    const turns = s.time/4;
    if (kind === 'orbit' || kind === 'trace') {
      const x = M.orbit(turns).x, E = M.field(x,s.a);
      const time = 't = '+(turns*M.period*1e9).toFixed(2)+' ns';
      if (kind === 'trace') {
        const position = (Math.round(1000*x)/1000).toFixed(3);
        return time+'　·　x / ρ = '+position+'　·　Eₓ / E₀ = '+E.toFixed(3);
      }
      return time+'　·　E / E₀ = '+E.toFixed(2);
    }
    if (kind === 'harmonics') return 'P₂ = '+(200*M.bessel(2,s.a)**2).toFixed(1)+'%';
    if (kind === 'weights') return 'Γ₀ = '+M.gyroWeight(0,s.q).toFixed(3)+'　·　Γ₁ = '+M.gyroWeight(1,s.q).toFixed(3);
    const weights = M.residues(kind === 'zero' ? 1 : s.q);
    if (kind === 'zero') return (en?'Zero of D at u = ':'D 的零点在 u = ')+M.modeRoot(s.interval,weights).toFixed(4);
    return (en?'At the guide, u = ':'竖线处 u = ')+[1,2,3].map(n=>M.modeRoot(n,weights).toFixed(4)).join(' / ');
  }
  function draw(canvas, kind, s) {
    const ctx=canvas.getContext('2d'), w=canvas.clientWidth, h=canvas.clientHeight;
    if (!w || !h || !ctx) return;
    const scale=Math.min(window.devicePixelRatio||1,2);
    if (canvas.width!==Math.round(w*scale) || canvas.height!==Math.round(h*scale)) {
      canvas.width=Math.round(w*scale); canvas.height=Math.round(h*scale);
    }
    ctx.setTransform(scale,0,0,scale,0,0);
    ctx.fillStyle=background; ctx.fillRect(0,0,w,h);
    ctx.font='600 '+(w<420?15:18)+'px "Segoe UI", sans-serif';
    function label(str,x,y,align='left',color=ink) {
      ctx.fillStyle=color; ctx.textAlign=align; ctx.fillText(str,x,y);
    }
    function line(x1,y1,x2,y2,color,dash=[],width=1.3) {
      ctx.beginPath(); ctx.setLineDash(dash); ctx.lineWidth=width; ctx.strokeStyle=color;
      ctx.moveTo(x1,y1); ctx.lineTo(x2,y2); ctx.stroke(); ctx.setLineDash([]);
    }
    function dot(x,y,color,r=5) {
      ctx.beginPath(); ctx.fillStyle=color; ctx.arc(x,y,r,0,2*Math.PI); ctx.fill();
    }
    const turns=s.time/4;
    if (kind==='orbit') {
      const radius=Math.min((w-79)/3.3,(h-72)/3.0);
      const cx=w/2, cy=h/2-1, left=cx-1.55*radius, top=cy-1.37*radius;
      const width=3.10*radius, height=2.74*radius;
      for (let px=0;px<width;px++) {
        const value=M.field((left+px-cx)/radius,s.a);
        ctx.fillStyle=value>=0?'rgba(244,160,70,'+(0.57*value)+')':'rgba(83,165,246,'+(-0.68*value)+')';
        ctx.fillRect(left+px,top,1.1,height);
      }
      line(left,cy,left+width,cy,grid); line(cx,top,cx,top+height,grid);
      ctx.beginPath();ctx.strokeStyle=ink;ctx.lineWidth=2.2;
      ctx.arc(cx,cy,radius,0,2*Math.PI);ctx.stroke();
      dot(cx,cy,ink,2.8);
      const pos=M.orbit(turns), x=cx+radius*pos.x, y=cy-radius*pos.y;
      line(cx,cy,x,y,ink,[4,4]); dot(x,y,background,8); dot(x,y,mint,5.5);
      label('⊙ B₀',left,top-8); label('y / ρ',cx+6,top-8);
      label('−1',cx-radius,top+height+20,'center'); label('0',cx,top+height+20,'center');
      label('1',cx+radius,top+height+20,'center'); label('x / ρ',left+width,top+height+20,'right');
      return;
    }
    const splitTrace = kind === 'trace' && w >= 520;
    const plotWidth = splitTrace ? w/2 : w;
    const plotHeight = kind === 'trace' && !splitTrace ? h/2 : h;
    const l=44,r=plotWidth-21,t=35,b=plotHeight-48;
    function axes(xmin,xmax,ymin,ymax,xt,yt,xlabel,ylabel) {
      const X=x=>l+(r-l)*(x-xmin)/(xmax-xmin), Y=y=>b-(b-t)*(y-ymin)/(ymax-ymin);
      label(ylabel,8,t-12);
      for (const y of yt) {
        line(l,Y(y),r,Y(y),y===0?ink:grid,kind==='branches'?[5,5]:[]);
        label(y,l-6,Y(y)+5,'right');
      }
      for(const x of xt) {
        line(X(x),b,X(x),b+4,ink);label(x,X(x),b+20,'center');
      }
      line(l,b,r,b,grid);label(xlabel,(l+r)/2,plotHeight-5,'center');
      return {X,Y};
    }
    function curve(points,X,Y,color) {
      ctx.save();ctx.beginPath();ctx.rect(l,t,r-l,b-t);ctx.clip();
      ctx.strokeStyle=color; ctx.lineWidth=2.8;ctx.beginPath();
      points.forEach(([x,y],i)=>i?ctx.lineTo(X(x),Y(y)):ctx.moveTo(X(x),Y(y)));
      ctx.stroke();ctx.restore();
    }
    if(kind==='trace') {
      const pos = M.orbit(turns).x, current = M.field(pos,s.a);
      const {X: spaceX,Y: spaceY} = axes(-1,1,-1,1,[-1,0,1],[-1,0,1],'x / ρ','Eₓ(x) / E₀');
      const spatial = Array.from({length:201},(_,i)=>{
        const x = i/100-1;
        return [x,M.field(x,s.a)];
      });
      curve(spatial,spaceX,spaceY,'#91c9f3');
      line(spaceX(pos),b,spaceX(pos),spaceY(current),gold,[3,4]);
      dot(spaceX(pos),spaceY(current),gold);
      ctx.save();
      ctx.translate(splitTrace ? plotWidth : 0, splitTrace ? 0 : plotHeight);
      const {X,Y}=axes(0,1,-1,1,[0,.25,.5,.75,1],[-1,0,1],'t / T','Eₓ(t) / E₀');
      const record=Array.from({length:201},(_,i)=>{
        const phase=i/200;
        return [phase,M.field(M.orbit(phase).x,s.a)];
      });
      curve(record,X,Y,'#648f80');
      const elapsed=record.slice(0,Math.ceil(turns*200));
      elapsed.push([turns,current]);
      curve(elapsed,X,Y,mint);
      line(X(turns),b,X(turns),Y(current),gold,[3,4]);
      dot(X(turns),Y(current),gold);
      ctx.restore();
    } else if(kind==='harmonics' || kind==='weights') {
      const harmonics=kind==='harmonics';
      const {X,Y}=axes(-.5,5.5,0,1,[0,1,2,3,4,5],[0,.5,1],'n',harmonics?'Pₙ':'Γₙ');
      const bar=(r-l)/12;
      for(let n=0;n<=5;n++) {
        const value=harmonics?(n===0?1:2)*M.bessel(n,s.a)**2:M.gyroWeight(n,s.q);
        ctx.fillStyle=n===2?gold:mint; ctx.fillRect(X(n)-bar/2,Y(value),bar,b-Y(value));
      }
    } else if(kind==='zero') {
      const n=s.interval, weights=M.residues(1), u=M.modeRoot(n,weights);
      const {X,Y}=axes(n,n+1,-4,4,[n,n+.5,n+1],[-4,-2,0,2,4],'u','D(u)');
      for(const pole of [n,n+1]) line(X(pole),t,X(pole),b,gold,[5,5]);
      curve(Array.from({length:321},(_,j)=>{
        const x=n+(j+.5)/321;return [x,M.dielectric(x,weights)];
      }),X,Y,mint);
      dot(X(u),Y(0),gold);
    } else if(kind==='branches') {
      const {X,Y}=axes(0,3,.90,4.10,[0,1,2,3],[1,2,3,4],'q','u');
      for(let j=0;j<3;j++) curve(branches.map(row=>[row.q,row.u[j]]),X,Y,mint);
      line(X(s.q),t,X(s.q),b,gold,[3,4]);
      const weights=M.residues(s.q);
      for(const n of [1,2,3]) dot(X(s.q),Y(M.modeRoot(n,weights)),gold,4.5);
    }
  }
  globalThis.WaveLessonFigure={defaults:{a:1,q:1,interval:1},valueText,reading,draw};
})();

/* Plasma-wave contribution history.
 * 2026-12-08 09:40 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-08 10:16 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */

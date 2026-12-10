/* Figures for the crossed-field drift and frequency-shift lesson. */
(() => {
  'use strict';
  const M = globalThis.DriftModel;
  const mint='#acf1cf', gold='#ffc67c', blue='#95cbff', ink='#e7f1ef', grid='#405961';
  const branch = Array.from({length:681}, (_,i)=>{
    const q = 0.3 + i / 400;
    return {q, u:M.restFrequency(q)};
  });
  const u1=M.restFrequency(1);
  function valueText(key, value, kind) {
    if (key==='time') return (value / (kind==='probes'?2:4)).toFixed(2)+' T';
    return value.toFixed(key==='shift' || key==='testDrift' ? 3 : 2);
  }
  function reading(kind,s,en) {
    if (kind === 'restPair') {
      const frequency = M.restFrequency(s.restQ).toFixed(3);
      return 'ω′ / Ωₑ = +' + frequency + ' / −' + frequency;
    }
    if (kind === 'zeroTest') {
      const harmonic = M.shifted(1, s.testDrift, -1);
      const mode = M.shifted(1, s.testDrift, -u1);
      return (en ? 'Harmonic ' : '谐波 ') + harmonic.toFixed(3)
        + (en ? ' · Mode ' : ' · 波模 ') + mode.toFixed(3) + (en ? ' (in units of Ωₑ)' : '（以 Ωₑ 为单位）');
    }
    if (kind === 'growthCheck') return s.growing ? 'γ′ = γ = ln(2)/(2T)' : 'γ′ = γ = 0';
    if(kind==='driftOrbit'){
      const pos=M.orbit(s.time/4,s.drift);
      return (en?'Centre displacement: ':'回旋中心位移：')+pos.center.toFixed(2)+' ρ';
    }
    if(kind==='probes') return (en?'Ion probe: ':'离子系探针：')+'ω/Ωₑ = 1.00　·　'+
      (en?'Moving probe: ':'随动探针：')+'ω′/Ωₑ = '+(1-s.probeSpeed).toFixed(2);
    return (en?'At q = 1, lower branch: ':'q = 1，负频支移频后：')+'ω/Ωₑ = '+
      M.shifted(1,s.shift,-u1).toFixed(4)+(en?'　·　ion reference: ':'　·　离子参考：')+M.ionScale.toFixed(4);
  }
  function draw(canvas,kind,s) {
    const ctx=canvas.getContext('2d'), w=canvas.clientWidth,h=canvas.clientHeight;
    if(!ctx||!w||!h)return;
    const ratio=Math.min(devicePixelRatio||1,2);
    if(canvas.width!==Math.round(ratio*w)||canvas.height!==Math.round(ratio*h)){
      canvas.width=Math.round(ratio*w);canvas.height=Math.round(ratio*h);
    }
    ctx.setTransform(ratio,0,0,ratio,0,0);
    ctx.fillStyle='#141f25';ctx.fillRect(0,0,w,h);
    ctx.font='600 '+(w<450?14:17)+'px "Segoe UI", sans-serif';
    function label(str,x,y,align='left',color=ink){ctx.fillStyle=color;ctx.textAlign=align;ctx.fillText(str,x,y);}
    function line(x,y,a,b,color,dash=[],weight=1.3){
      ctx.strokeStyle=color;ctx.lineWidth=weight;ctx.setLineDash(dash);
      ctx.beginPath();ctx.moveTo(x,y);ctx.lineTo(a,b);ctx.stroke();ctx.setLineDash([]);
    }
    function dot(x,y,r,color,open=false){
      ctx.beginPath();ctx.arc(x,y,r,0,2*Math.PI);
      if(open){ctx.strokeStyle=color;ctx.lineWidth=2.2;ctx.stroke();}else{ctx.fillStyle=color;ctx.fill();}
    }
    function path(points,color,dash=[],weight=2.5){
      ctx.setLineDash(dash);ctx.strokeStyle=color;ctx.lineWidth=weight;ctx.beginPath();
      points.forEach(([x,y],i)=>{if(i)ctx.lineTo(x,y);else ctx.moveTo(x,y);});ctx.stroke();ctx.setLineDash([]);
    }
    const samples=(a,b,count,fn)=>Array.from({length:count+1},(_,i)=>fn(a+(b-a)*i/count));
    if(kind==='driftOrbit'){
      const turns=s.time/4, pos=M.orbit(turns,s.drift);
      const scale=Math.min((w-46)/(2*Math.PI*1.3+2.4),(h-98)/2.7);
      const X=x=>24+(x+1.15)*scale,Y=y=>h/2-y*scale;
      label('⊙ B₀',14,26);label('E₀ ↑',w/2,26,'center');label('drift →',w-14,26,'right',gold);
      line(X(-1),Y(0),X(2*Math.PI*1.3+1),Y(0),grid);
      ctx.beginPath();ctx.setLineDash([4,5]);ctx.strokeStyle=grid;ctx.arc(X(pos.center),Y(0),scale,0,2*Math.PI);ctx.stroke();ctx.setLineDash([]);
      path(samples(0,turns,170,t=>{const a=M.orbit(t,s.drift);return [X(a.x),Y(a.y)];}),mint);
      line(X(pos.center),Y(0),X(pos.x),Y(pos.y),gold,[3,4]);
      dot(X(pos.center),Y(0),4.5,gold);dot(X(pos.x),Y(pos.y),6,mint);
      for(const x of [0,2,4,6,8]){line(X(x),h-45,X(x),h-39,grid);label(x,X(x),h-21,'center');}
      label('x / ρ',(X(0)+X(8))/2,h-2,'center');return;
    }
    const left=s.zoom && kind==='shifted'?61:36,right=w-19;
    function axes(top,bottom,xmin,xmax,ymin,ymax,xt,yt,xtitle,ytitle){
      const X=x=>left+(x-xmin)/(xmax-xmin)*(right-left);
      const Y=y=>bottom-(y-ymin)/(ymax-ymin)*(bottom-top);
      label(ytitle,left,top-9);
      for(const x of xt){line(X(x),top,X(x),bottom,grid,[2,5]);label(x,X(x),bottom+16,'center');}
      for(const y of yt){line(left,Y(y),right,Y(y),y===0?'#78938e':grid);label(y,left-5,Y(y)+4,'right');}
      label(xtitle,(left+right)/2,bottom+34,'center');
      return {X,Y,clip(){ctx.save();ctx.beginPath();ctx.rect(left,top,right-left,bottom-top);ctx.clip();}};
    }
    if(kind==='probes'){
      const t=s.time/2;
      const top=axes(30,h*.43-17,0,3,-1.22,1.22,[0,1,2,3],[-1,0,1],'x / λ','E₁ / A');
      path(samples(0,3,160,x=>[top.X(x),top.Y(Math.cos(2*Math.PI*(x-t)))]),ink);
      dot(top.X(0),top.Y(M.signal(t,0)),6.2,blue,true);
      dot(top.X(t*s.probeSpeed),top.Y(M.signal(t,s.probeSpeed)),4.4,gold);
      const trace=axes(h*.52+19,h-40,0,2,-1.22,1.22,[0,.5,1,1.5,2],[-1,0,1],'t / T','Probe records: E₁ / A');
      for(const [speed,color,dash] of [[0,blue,[]],[s.probeSpeed,gold,[6,4]]]){
        path(samples(0,t,160,x=>[trace.X(x),trace.Y(M.signal(x,speed))]),color,dash);
        dot(trace.X(t),trace.Y(M.signal(t,speed)),speed===0?6:4,color,speed===0);
      }
      return;
    }
    if (kind === 'zeroTest') {
      const a = axes(34,h-46,0,1.5,-1.4,0.6,[0,0.5,1,1.5],[-1,-0.5,0,0.5],'d','ω / Ωₑ');
      line(a.X(s.testDrift),34,a.X(s.testDrift),h-46,ink,[3,5]);
      for (const [root,color,dash] of [[-1,blue,[7,5]],[-u1,gold,[]]]) {
        line(a.X(0),a.Y(root),a.X(1.5),a.Y(M.shifted(1,1.5,root)),color,dash,2.6);
        dot(a.X(s.testDrift),a.Y(M.shifted(1,s.testDrift,root)),5,color);
      }
      return;
    }
    if (kind === 'growthCheck') {
      const a = axes(34,h-46,-0.04,2.04,-2.15,2.15,[0,0.5,1,1.5,2],[-2,-1,0,1,2],'t / T','E₁ / A₀');
      const amplitude = turns => s.growing ? 2 ** (turns/2) : 1;
      for (const [speed,color,dash] of [[0,blue,[]],[1,gold,[7,5]]]) {
        path(samples(0,2,200,t => [a.X(t),a.Y(amplitude(t) * M.signal(t,speed))]),color,dash);
      }
      for (const t of [0,1,2]) {
        dot(a.X(t),a.Y(amplitude(t)),6,blue,true);
        dot(a.X(t),a.Y(amplitude(t)),3.3,gold);
      }
      return;
    }
    const rest = kind === 'restPair';
    const selectedQ = rest ? s.restQ : 1;
    const drift = rest ? 0 : s.shift;
    const root = rest ? M.restFrequency(selectedQ) : u1;
    const a = s.zoom && !rest
      ? axes(34,h-46,.98,1.02,-.012,.012,[.98,1,1.02],[-.01,0,.01],'q','ω / Ωₑ')
      : axes(34,h-46,rest?0.25:0.3,rest?2.05:2,-2,rest?2:4.6,[.3,.5,1,1.5,2],rest?[-2,-1,0,1,2]:[-2,-1,0,1,2,3,4],'q',rest?'ω′ / Ωₑ':'ω / Ωₑ');
    a.clip();
    line(a.X(selectedQ),0,a.X(selectedQ),h,ink,[3,5]);
    for (const [sign,color,dash] of [[1,mint,[7,5]],[-1,gold,[]]]) {
      path(branch.map(b=>[a.X(b.q),a.Y(M.shifted(b.q,drift,sign*b.u))]),color,dash);
      dot(a.X(selectedQ),a.Y(M.shifted(selectedQ,drift,sign*root)),4.4,color);
    }
    if (!rest) dot(a.X(1),a.Y(M.ionScale),6.4,blue,true);
    ctx.restore();
  }
  const example=document.querySelector('.drift-example');
  example.addEventListener('click', () => {
    const controls=example.closest('.lab-settings');
    const slider=controls.querySelector('[data-param="shift"]');
    const zoom=controls.querySelector('[data-param="zoom"]');
    slider.value=1.289;
    slider.dispatchEvent(new Event('input',{bubbles:true}));
    zoom.checked=true;
    zoom.dispatchEvent(new Event('input',{bubbles:true}));
  });
  globalThis.WaveLessonFigure={defaults:{drift:.5,probeSpeed:.5,shift:0,zoom:false,restQ:1,testDrift:1,growing:false},valueText,reading,draw};
})();

/* Plasma-wave contribution history.
 * 2026-12-08 19:31 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-09 10:15 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */

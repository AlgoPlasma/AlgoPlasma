/* Interactive first-pulse profiles. Loads only the selected, script-local preset. */
(() => {
  "use strict";
  const mount = document.getElementById("l01-explorer");
  if (!mount) return;
  const base = new URL(".", document.currentScript.src);
  const ns = "http://www.w3.org/2000/svg";
  const live = ["AB", "TS", "PIC"];
  const colors = {AB: "#1d6279", TS: "#a44718", PIC: "#27323a"};
  const fields = {
    pair:["nₑ, nᵢ", "Electron and total ion densities", "电子与总正离子密度"],
    ne:["nₑ","Electron density","电子密度","m⁻³"], ni:["nᵢ","Total ion density","总正离子密度","m⁻³"],
    nHp:["n(H⁺)","Proton density","质子密度","m⁻³"], nH2:["n(H₂⁺)","Molecular-ion density","二氢离子密度","m⁻³"], nH3:["n(H₃⁺)","Triatomic-ion density","三氢离子密度","m⁻³"],
    phi:["Δφ","Relative potential","相对电势","V"], Ez:["E𝓏","Normal electric field","法向电场","V m⁻¹"],
    Te:["Tₑ","Electron scalar temperature","电子标量温度","eV"], THp:["T(H⁺)","Proton scalar temperature","质子标量温度","eV"],
    TH2:["T(H₂⁺)","Molecular-ion scalar temperature","二氢离子标量温度","eV"], TH3:["T(H₃⁺)","Triatomic-ion scalar temperature","三氢离子标量温度","eV"],
    Ge:["Γₑ","Electron number flux","电子数通量","m⁻² s⁻¹"], GHp:["Γ(H⁺)","Proton number flux","质子数通量","m⁻² s⁻¹"],
    GH2:["Γ(H₂⁺)","Molecular-ion number flux","二氢离子数通量","m⁻² s⁻¹"], GH3:["Γ(H₃⁺)","Triatomic-ion number flux","三氢离子数通量","m⁻² s⁻¹"],
    ue:["uₑ","Electron normal velocity","电子法向速度","m s⁻¹"], uHp:["u(H⁺)","Proton normal velocity","质子法向速度","m s⁻¹"],
    uH2:["u(H₂⁺)","Molecular-ion normal velocity","二氢离子法向速度","m s⁻¹"], uH3:["u(H₃⁺)","Triatomic-ion normal velocity","三氢离子法向速度","m s⁻¹"]
  };
  const defaults = {paper:[5,100], pressure:[7.5,100], short:[5,50]};
  const state = {preset:"paper",field:"pair",mode:"profile",window:"full",t:0,z:0,models:new Set(live)};
  let data, error, sequence=0;
  const pending = new Map();
  const zh = () => (document.documentElement.dataset.apLang || document.documentElement.lang || "en").toLowerCase().startsWith("zh");
  const tr = (en,cn) => zh() ? cn : en;
  function el(tag, text, className) {
    const node = document.createElement(tag);
    if (text != null) node.textContent=text;
    if (className) node.className=className;
    return node;
  }
  function svg(tag, attrs, text) {
    const node = document.createElementNS(ns,tag);
    for(const [key,value] of Object.entries(attrs)) node.setAttribute(key,String(value));
    if(text != null) node.textContent=text;
    return node;
  }
  function pretty(value, digits=4) {
    if(!Number.isFinite(value)) return "—";
    if(value===0) return "0";
    const m=Math.abs(value);
    return m>=1e5 || m<1e-3 ? value.toExponential(digits-1).replace(/\.?0+e/,"e").replace("e+","e") : Number(value.toPrecision(digits)).toString();
  }
  const near = (xs,v) => xs.reduce((i,x,j) => Math.abs(x-v)<Math.abs(xs[i]-v) ? j:i,0);
  const selection = () => state.field==="pair" ? ["ne","ni"] : [state.field];
  function requestCase(key) {
    if (globalThis.L01_CASES?.[key]) return Promise.resolve(globalThis.L01_CASES[key]);
    if (pending.has(key)) return pending.get(key);
    const promise = new Promise((resolve,reject)=>{
      const script=document.createElement("script");
      script.src=new URL("case-"+key+".js",base).href;
      const fail=()=>{script.remove();reject(new Error("Unable to read "+key));};
      script.onload=()=>globalThis.L01_CASES?.[key] ? resolve(globalThis.L01_CASES[key]) : fail();
      script.onerror=fail;
      document.head.append(script);
    });
    pending.set(key,promise);
    promise.catch(()=>pending.delete(key));
    return promise;
  }
  async function changeCase(key) {
    const version=++sequence;
    state.preset=key; data=null;error=null;render();
    try {
      const loaded=await requestCase(key);
      if (version!==sequence) return;
      if (!loaded.t_ns?.length||!loaded.z_mm?.length) throw Error("Empty grid");
      data=loaded;
      state.t=near(data.t_ns,defaults[key][1]); state.z=near(data.z_mm,1.335);
    } catch(reason) { if (version!==sequence) return; error=reason; }
    render();
  }
  function choice(caption,id,options,current,onChange) {
    const holder=el("label",null,"l01-control");
    holder.append(el("span",caption));
    const select=el("select"); select.id="l01-"+id;
    for(const [key,caption] of options) {
      const option=el("option",caption);option.value=key;select.append(option);
    }
    select.value=current;select.onchange=()=>onChange(select.value);holder.append(select);return holder;
  }
  function sampleRange() {
    const profile=state.mode==="profile";
    const axis=profile?data.t_ns:data.z_mm;
    const holder=el("label",null,"l01-samples");
    const label=el("span",profile?tr("Observation time","观察时刻"):tr("Observation height","观察高度"));
    const read=el("output");const input=el("input");
    input.type="range";input.id="l01-sample";input.min="0";input.max=String(axis.length-1);input.step="1";
    input.value=String(profile?state.t:state.z);
    const show=()=>{const val=pretty(axis[Number(input.value)],5)+(profile?" ns":" mm");read.textContent=val;input.setAttribute("aria-valuetext",val);};
    input.oninput=()=>{if(profile)state.t=Number(input.value);else state.z=Number(input.value);show();drawPlots();};
    read.setAttribute("for",input.id);show();holder.append(label,read,input);return holder;
  }
  function render() {
    const focusId=mount.contains(document.activeElement)?document.activeElement.id:"";
    mount.replaceChildren();mount.lang=zh()?"zh-CN":"en";
    const group=el("div",null,"l01-controls");
    const descriptions={
      paper:tr("Paper benchmark","论文基准"),pressure:tr("Higher pressure","提高气压"),short:tr("Shorter pulse","脉宽减半")};
    group.append(choice(tr("Operating point","工况"),"preset",Object.entries(defaults).map(([k,[p,t]])=>[k,descriptions[k]+" · "+p+" Pa / "+t+" ns / 1 mJ"]),state.preset,changeCase));
    group.append(choice(tr("Quantity","物理量"),"field",Object.entries(fields).map(([k,v])=>[k,v[0]+" · "+v[zh()?2:1]]),state.field,v=>{state.field=v;render();}));
    group.append(choice(tr("View","视图"),"mode",[["profile",tr("Spatial profile","空间剖面")],["history",tr("Time history","时间演化")]],state.mode,v=>{state.mode=v;render();}));
    if(state.mode==="profile")group.append(choice(tr("Height range","高度范围"),"window",[["full",tr("Full column · 0–20 mm","全柱 · 0–20 mm")],["mask",tr("Near mask · 0–3 mm","近壁 · 0–3 mm")]],state.window,v=>{state.window=v;drawPlots();}));
    mount.append(group);
    if(!data) {
      const feedback=el("p",error?tr("The saved case could not be opened.","无法打开所选算例。"):tr("Loading the selected case…","正在载入算例…"),"l01-notice");
      feedback.setAttribute("role","status");mount.append(feedback);
      if(error){const retry=el("button",tr("Retry","重试"));retry.type="button";retry.onclick=()=>changeCase(state.preset);mount.append(retry);}
      return;
    }
    const tools=el("div",null,"l01-tools");tools.append(sampleRange());
    const toggles=el("fieldset",null,"l01-overlays");toggles.append(el("legend",tr("Show series","显示曲线")));
    for(const m of live){
      const label=el("label"); const checked=el("input");checked.type="checkbox";checked.id="l01-overlay-"+m;checked.checked=state.models.has(m)&&Boolean(data[m]);checked.disabled=!data[m];
      checked.onchange=()=>{if(checked.checked) state.models.add(m);else state.models.delete(m);drawPlots();};
      const swatch=el("i",null,"l01-series-"+m.toLowerCase());swatch.setAttribute("aria-hidden","true");
      label.append(checked,swatch,document.createTextNode(m));toggles.append(label);
    }
    tools.append(toggles);mount.append(tools);
    const plots=el("div");plots.id="l01-plots";mount.append(plots);
    if(state.preset!=="paper")mount.append(el("p",tr("This operating point contains model predictions. PIC diagnostics were recorded for the paper benchmark.","本工况显示模型预测。PIC 数据对应论文基准工况。"),"l01-notice"));
    mount.append(el("p",tr("PIC has a grounded wall at z = 20 mm. The theory allows particles to pass this height, with gas photoionization extending to 40 mm. Differences near the upper edge are expected. Lateral losses and the transport approximation also affect late inventories. Gaps indicate unavailable or excluded samples.","PIC 在 z = 20 mm 设接地壁。理论允许粒子越过该高度，气体光电离源延伸到 40 mm，因此上边界附近预期存在偏差。横向损失和输运近似也会影响晚期库存。曲线空缺表示该样本无可用值或已被排除。"),"l01-notice"));
    drawPlots();
    if(focusId) document.getElementById(focusId)?.focus({preventScroll:true});
  }
  function seriesFor(field) {
    const profile=state.mode==="profile";
    const coords=profile?data.z_mm:data.t_ns;
    const limit=profile && state.window==="mask"?3:Infinity;
    const rows=[];
    for(let i=0;i<coords.length;i++)if(coords[i]<=limit) {
      const row={x:coords[i]};
      for(const m of live) row[m]=data[m]?.[field]?.[profile?state.t:i]?.[profile?i:state.z]??null;
      rows.push(row);
    }
    return rows;
  }
  function drawPlots() {
    const target=document.getElementById("l01-plots");if(!target||!data)return;
    target.replaceChildren();
    for(const field of selection())target.append(drawChart(field));
  }
  function profileError(field, models) {
    if (state.mode !== "profile" || !models.includes("PIC") || !data.z_faces_mm) return;
    if (field !== "ni" && field !== "Te") return;
    const upper = state.window === "mask" ? 3 : 20;
    const comparison = models.filter(model => model !== "PIC");
    if (comparison.length === 0) return;
    const sums = comparison.map(() => 0);
    let totalWeight = 0;
    const values = data.PIC[field][state.t];
    for (let j = 0; j < values.length; j++) {
      const overlap = Math.min(upper, data.z_faces_mm[j + 1]) - data.z_faces_mm[j];
      const observed = values[j];
      if (overlap <= 0 || !Number.isFinite(observed)) continue;
      const estimates = comparison.map(model => data[model][field]?.[state.t]?.[j]);
      if (!estimates.every(Number.isFinite)) continue;
      const density = field === "Te" ? data.PIC.ne[state.t][j] : observed;
      if (!Number.isFinite(density)) continue;
      const weight = field === "Te" ? overlap * density : overlap;
      totalWeight += overlap * density;
      estimates.forEach((value, index) => { sums[index] += weight * Math.abs(value - observed); });
    }
    if (!(totalWeight > 0)) return;
    const scores = comparison.map((model, i) => field === "ni"
      ? model + " " + (100 * sums[i] / totalWeight).toFixed(1) + "%"
      : model + " " + (sums[i] / totalWeight).toFixed(3) + " eV");
    const method = field === "ni"
      ? tr("Displayed profiles · integrated absolute density error vs PIC", "当前剖面相对 PIC 的密度积分绝对误差")
      : tr("Displayed profiles · PIC-density-weighted mean absolute temperature error", "当前剖面按 PIC 电子密度加权的平均绝对温度误差");
    const note = el("p", method + " · 0–" + upper + " mm · " + scores.join(" / "), "l01-chart-note");
    note.classList.add("l01-profile-score");
    const reference = el("a", tr("Archived manuscript comparisons", "论文存档的对照值"));
    reference.href = "L01_EUV_mask_plasma_1Dz/diagnostics.html";
    note.append(" · ", reference);
    return note;
  }
  function drawChart(field) {
    const chart=el("section",null,"l01-chart");const [symbol,en,cn,unit]=fields[field];
    const head=el("div",null,"l01-chart-head");head.append(el("h3",tr(en,cn)+" · "+symbol));
    const ref=el("a",tr("Derivation","查看推导"));ref.href="L01_EUV_mask_plasma_1Dz/formulas.html#l01-field-"+field.toLowerCase();
    head.append(ref);chart.append(head);
    const profile=state.mode==="profile";
    const rows=seriesFor(field);
    if(field==="phi")chart.append(el("p",tr("Potential relative to the reference height 9.842 mm.","相对电势的参考高度为 9.842 mm。"),"l01-chart-note"));
    const models=live.filter(m=>state.models.has(m)&&data[m]);
    const yVals=rows.flatMap(r=>models.map(m=>r[m])).filter(Number.isFinite);
    if(!yVals.length) {
      const msg=!models.length?tr("Select a series to display its samples.","勾选一条曲线以显示样本。"):tr("No valid samples for this selection.","所选范围与物理量无有效样本。");
      chart.append(el("p",msg,"l01-empty"));return chart;
    }
    const W=700,H=237,L=82,R=19,T=31,B=43,pw=W-L-R,ph=H-T-B;
    let lo=Math.min(...yVals),hi=Math.max(...yVals);
    const logDensity = profile && state.preset === "paper" && field === "ne" &&
      Math.abs(data.t_ns[state.t] - defaults.paper[1]) < 1e-6 && lo > 0;
    if(logDensity){lo = Math.log10(lo); hi = Math.log10(hi);}
    else {
      if(lo>=0)lo=0;
      if(hi<=0)hi=0;
    }
    if(lo===hi){lo-=1;hi+=1;}
    const positiveSpan=hi-lo;hi+=positiveSpan*.055;if(lo<0)lo-=positiveSpan*.055;
    const fullX=profile?(state.window==="mask"?3:20):rows[rows.length-1].x;
    const logScale=!profile && fullX>=500;
    const xTransform=x=>logScale?Math.log1p(x):x;
    const X=x=>L+pw*xTransform(x)/Math.max(xTransform(fullX),1e-30),Y=y=>T+ph*(hi-(logDensity?Math.log10(y):y))/(hi-lo);
    const graph=svg("svg",{viewBox:"0 0 "+W+" "+H,role:"img",class:"l01-svg","aria-label":tr(en,cn)+" ("+unit+"), "+(profile?"z (mm)":"t (ns)")});
    graph.append(svg("title",{},tr(en,cn)+" · "+symbol));
    graph.append(svg("desc",{},tr("Tabulated values are available below the chart.","图下可展开数值表。")));
    const line=(x1,y1,x2,y2,style)=>graph.append(svg("line",{x1,y1,x2,y2,class:style}));
    const txt=(x,y,s,anchor="middle")=>graph.append(svg("text",{x,y,"text-anchor":anchor},s));
    for(let j=0;j<=4;j++){const y=T+ph*j/4;line(L,y,W-R,y,"l01-grid");txt(L-8,y+4,pretty(logDensity ? 10 ** (hi-j*(hi-lo)/4) : hi-j*(hi-lo)/4,3),"end");}
    const xs=logScale?[0,1,10,100,1000,10000,fullX].filter((v,i,arr)=>v<=fullX && arr.indexOf(v)===i):Array.from({length:5},(_,i)=>fullX*i/4);
    for(const x of xs){line(X(x),H-B,X(x),H-B+4,"l01-axis");txt(X(x),H-B+18,pretty(x,3));}
    line(L,T,L,H-B,"l01-axis");line(L,H-B,W-R,H-B,"l01-axis");
    txt(L,T-11,symbol+" ("+unit+")"+(logDensity?" · log scale":""),"start");
    txt(L+pw/2,H-4,profile?"Distance from mask, z (mm)":"Time, t (ns)"+(logScale?" · log₁₀(1+t/ns)":""));
    if(!profile){
      const tL=defaults[state.preset][1];
      if(tL>0 && tL<fullX)line(X(tL),T,X(tL),H-B,"l01-pulse-edge");
    }
    for(const m of models){
      let segment=[];
      function flush(){
        if(!segment.length)return;
        if(m==="PIC" || segment.length===1){
          for(const [x,y] of segment)graph.append(svg("circle",{cx:X(x),cy:Y(y),r:m==="PIC"?2.25:2.8,fill:colors[m]}));
        } else {
          graph.append(svg("polyline",{points:segment.map(([x,y])=>X(x).toFixed(2)+","+Y(y).toFixed(2)).join(" "),fill:"none",stroke:colors[m],"stroke-dasharray":m==="AB"?"6 3":"none","stroke-width":2.2,"stroke-linejoin":"round"}));
        }
        segment=[];
      }
      for(const r of rows){if(Number.isFinite(r[m]))segment.push([r.x,r[m]]);else flush();}flush();
    }
    chart.append(graph);
    const score = profileError(field, models);
    if (score) chart.append(score);
    const missing=models.filter(m=>!rows.some(r=>Number.isFinite(r[m])));
    if(missing.length) chart.append(el("p",missing.join(", ")+tr(" · no valid samples in this selection"," · 当前选区无有效样本"),"l01-chart-note"));
    if(!profile)chart.append(el("p",tr("The vertical dashed line marks pulse switch-off.","竖虚线标记关光时刻。"),"l01-chart-note"));
    const tab=el("details",null,"l01-table");tab.append(el("summary",tr("Sample values","采样数值")+" · "+rows.length));
    const wrap=el("div",null,"l01-scroll"),table=el("table"),thead=el("thead"),trhead=el("tr");
    for(const label of [profile?"z (mm)":"t (ns)",...models.map(m=>m+" ("+unit+")")]){const th=el("th",label);th.scope="col";trhead.append(th);}
    thead.append(trhead);const tbody=el("tbody");
    for(const r of rows){const row=el("tr");const th=el("th",pretty(r.x,6));th.scope="row";row.append(th);for(const m of models)row.append(el("td",pretty(r[m],6)));tbody.append(row);}
    table.append(thead,tbody);wrap.append(table);tab.append(wrap);chart.append(tab);
    return chart;
  }
  new MutationObserver(()=>render()).observe(document.documentElement,{attributes:true,attributeFilter:["data-ap-lang","lang"]});
  changeCase("paper");
})();
/* Contributor: OpenAI Codex 2026-12-01 08:45 +08:00 */
/* Contributor: OpenAI Codex 2026-12-01 11:31 +0800 */

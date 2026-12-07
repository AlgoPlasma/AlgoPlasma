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
  const stage = mount.dataset.stage;
  const topicFields = (mount.dataset.fields || "").split(",").map(key => key.trim()).filter(key => Object.hasOwn(fields, key));
  const isTopic = topicFields.length > 0;
  const allowedFields = isTopic ? topicFields : Object.keys(fields);
  const diagnosticsPage = mount.dataset.diagnostics || "L01_EUV_mask_plasma_1Dz/diagnostics.html";
  const formulaPage = mount.dataset.atlas || "L01_EUV_mask_plasma_1Dz/formulas.html";
  const isMolecularTemperature = isTopic && topicFields.every(k => k === "TH2" || k === "TH3");
  const topicKey = isMolecularTemperature ? stage + "-m-temperature" : stage === "transition" ? "transition-electrons" : "";
  const archiveKey = {TH2:"T2_V", TH3:"T3_V", ne:"ne_m3"};
  const topicArchive = globalThis.L01_TOPIC_PIC;
  const topicRecords = topicArchive?.groups?.[topicKey] || [];
  // Distinct sampling apertures must never share a plotted record.
  const regions = [...new Set(topicRecords.map(record => record.region))];
  if (stage === "transition" && topicRecords.length && !regions.includes("full")) regions.unshift("full");
  const stageNames = {
    early: ["Free flight", "自由飞行"], transition: ["Transition", "过渡阶段"],
    mature: ["Mature inverse sheath", "成熟反鞘"], on: ["Illumination", "开光阶段"], off: ["Afterglow", "余辉阶段"]
  };
  // Benchmark response times are in ns from pulse onset (not universal thresholds).
  function inTopicStage(time) {
    if (!isTopic) return true;
    switch (stage) {
      case "early": return time >= 0 && time <= 0.2004;
      case "transition": return time > 0.2004 && time < 3.415;
      case "mature": return time >= 3.418 && time <= 100;
      case "on": return time >= 0 && time <= 100;
      case "off": return time > 100;
      default: return true;
    }
  }
  const state = {preset:"paper",field:allowedFields[0],mode:"profile",window:mount.dataset.window === "mask" ? "mask" : "full",t:0,z:0,models:new Set(live)};
  state.region = stage === "transition" && regions.includes("strip") ? "strip"
    : regions.includes("full") ? "full" : regions[0];
  let data, paperData, error, sequence=0;
  let times = [];  // Indices into the original sampling grid, shared by both views.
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
  function samplesForRegion(region) {
    const records = topicRecords.filter(row => row.region === region).sort((a, b) => a.t_ns - b.t_ns);
    if (!records.length) return paperData;
    const view = {z_mm:topicArchive.z_mm, t_ns:records.map(row => row.t_ns)};
    for (const model of live) {
      const archive = {};
      for (const field of topicFields) {
        const key = archiveKey[field];
        const series = records.map(row => model === "PIC" ? row.values?.[key] : row.models?.[model]?.[key]);
        if (series.some(Array.isArray)) archive[field] = series;
      }
      if (Object.keys(archive).length) view[model] = archive;
    }
    return view;
  }
  function setSampling(region, desiredTime, desiredHeight) {
    state.region = region;
    data = topicRecords.length ? samplesForRegion(region) : paperData;
    if (!data?.t_ns?.length || !data?.z_mm?.length) throw Error("Empty grid");
    // Supplement records are stage-selected at export using their actual acquisition times.
    const preselected = topicRecords.some(row => row.region === region);
    times = data.t_ns.map((_, i) => i).filter(i => preselected || inTopicStage(data.t_ns[i]));
    if (!times.length) throw Error("No archived samples in this stage");
    state.t = times[near(times.map(i => data.t_ns[i]), desiredTime)];
    state.z = near(data.z_mm, desiredHeight);
  }
  async function changeCase(key) {
    const version=++sequence;
    state.preset=key; data=null;error=null;render();
    try {
      const loaded=await requestCase(key);
      if (version!==sequence) return;
      if (!loaded.t_ns?.length||!loaded.z_mm?.length) throw Error("Empty grid");
      paperData=loaded;
      const requestedTime = new URLSearchParams(location.search).get("l01-t-ns");
      const localTime = isTopic ? Number(requestedTime || mount.dataset.timeNs || defaults[key][1]) : defaults[key][1];
      const selected = Number.isFinite(localTime) ? localTime : defaults[key][1];
      setSampling(state.region, selected, 1.335);
    } catch(reason) { if (version!==sequence) return; data=null; error=reason; }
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
    const axis=profile?times.map(i => data.t_ns[i]):data.z_mm;
    const holder=el("label",null,"l01-samples");
    const label=el("span",profile?tr("Observation time","观察时刻"):tr("Observation height","观察高度"));
    const read=el("output");const input=el("input");
    input.type="range";input.id="l01-sample";input.min="0";input.max=String(axis.length-1);input.step="1";
    input.value=String(profile?times.indexOf(state.t):state.z);
    input.disabled = axis.length === 1;
    const show=()=>{const val=pretty(axis[Number(input.value)],5)+(profile?" ns":" mm");read.textContent=val;input.setAttribute("aria-valuetext",val);};
    input.oninput=()=>{if(profile)state.t=times[Number(input.value)];else state.z=Number(input.value);show();drawPlots();};
    read.setAttribute("for",input.id);show();holder.append(label,read,input);return holder;
  }
  function render() {
    const focusId=mount.contains(document.activeElement)?document.activeElement.id:"";
    mount.replaceChildren();mount.lang=zh()?"zh-CN":"en";
    const group=el("div",null,"l01-controls");
    const descriptions={
      paper:tr("Paper benchmark","论文基准"),pressure:tr("Higher pressure","提高气压"),short:tr("Shorter pulse","脉宽减半")};
    if (isTopic) {
      const phase = stageNames[stage];
      const context = tr("Paper benchmark · 5 Pa / 100 ns / 1 mJ", "论文基准 · 5 Pa / 100 ns / 1 mJ");
      mount.append(el("p", phase ? context + " · " + tr(...phase) : context, "l01-chart-note"));
    } else group.append(choice(tr("Operating point","工况"),"preset",Object.entries(defaults).map(([k,[p,t]])=>[k,descriptions[k]+" · "+p+" Pa / "+t+" ns / 1 mJ"]),state.preset,changeCase));
    if (data && regions.length) {
      const labels = {full:tr("Full central column · y = 50–70 mm", "完整中央柱 · y = 50–70 mm"),
        strip:tr("Central strip · y = 60–60.3125 mm", "中央窄条 · y = 60–60.3125 mm")};
      group.append(choice(tr("Sampling aperture", "横向取样区域"), "region",
        regions.map(key => [key, labels[key] || key]), state.region, key => {
          setSampling(key, data.t_ns[state.t], data.z_mm[state.z]); render();
        }));
    }
    group.append(choice(tr("Quantity","物理量"),"field",allowedFields.map(k=>[k,fields[k][0]+" · "+fields[k][zh()?2:1]]),state.field,v=>{state.field=v;render();}));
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
  function picFieldFromPotential(timeIndex, cell) {
    const z = data.z_mm, values = data.PIC?.phi?.[timeIndex];
    if (!values || cell < 1 || cell >= z.length - 1) return null;
    const left = values[cell - 1], middle = values[cell], right = values[cell + 1];
    if (![left, middle, right].every(Number.isFinite)) return null;
    const hL = (z[cell] - z[cell - 1]) * 1e-3, hR = (z[cell + 1] - z[cell]) * 1e-3;
    if (!(hL > 0 && hR > 0)) return null;
    // Negative derivative of the local quadratic interpolant, in V/m.
    return -(hR * (middle - left) / hL + hL * (right - middle) / hR) / (hL + hR);
  }
  function sample(model, field, time, cell) {
    if (isTopic && model === "PIC" && field === "Ez") return picFieldFromPotential(time, cell);
    return data[model]?.[field]?.[time]?.[cell] ?? null;
  }
  function seriesFor(field) {
    const profile=state.mode==="profile";
    const coords=profile?data.z_mm:times.map(i=>data.t_ns[i]);
    const limit=profile && state.window==="mask"?3:Infinity;
    const rows=[];
    for(let i=0;i<coords.length;i++)if(coords[i]<=limit) {
      const row={x:coords[i]};
      for(const m of live) row[m]=sample(m, field, profile ? state.t : times[i], profile ? i : state.z);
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
    const reference = el("a", tr("Model checks against PIC", "模型与 PIC 对照检验"));
    reference.href = diagnosticsPage;
    note.append(" · ", reference);
    return note;
  }
  function drawChart(field) {
    const chart=el("section",null,"l01-chart");const [symbol,en,cn,unit]=fields[field];
    const head=el("div",null,"l01-chart-head");head.append(el("h3",tr(en,cn)+" · "+symbol));
    const ref=el("a",tr("Derivation","查看推导"));ref.href=formulaPage+"#l01-field-"+field.toLowerCase();
    head.append(ref);chart.append(head);
    const profile=state.mode==="profile";
    const rows=seriesFor(field);
    if(field==="phi")chart.append(el("p",tr("Potential relative to the reference height 9.842 mm.","相对电势的参考高度为 9.842 mm。"),"l01-chart-note"));
    if (isTopic && field === "Ez") chart.append(el("p",tr(
      "PIC E𝓏 is estimated as the negative derivative of a quadratic fitted to three adjacent nonuniform cell-center potentials. It is not an archived field measurement. Endpoints and stencils with a missing potential are omitted.",
      "PIC 法向电场由三个相邻非均匀格心的电势作二次插值，再取负导数估算。存档记录的是电势。两个端点及缺电势的三点组留空。"),"l01-chart-note"));
    if (isTopic && (field === "TH2" || field === "TH3")) {
      const explanation = tr("AB and TS lack the three directional velocity variances needed to close this scalar temperature.",
        "求标量温度需要三个方向的速度方差，AB 和 TS 均未闭合该量。");
      const picNote = data.PIC?.[field]
        ? tr("PIC values are calculated from the archived three-component particle moments for the selected aperture. Excluded cells remain blank.",
          "PIC 温度由所选区域存档的三个方向粒子速度矩计算，未通过采样筛选的格心留空。")
        : tr("No PIC profile for this species is available in the current data.", "当前数据中该物种的 PIC 温度剖面缺失。");
      chart.append(el("p", explanation+" "+picNote, "l01-chart-note"));
    }
    if (isTopic && stage === "transition" && state.region === "strip" && topicRecords.length) {
      chart.append(el("p",tr("The narrow PIC strip covers y = 60–60.3125 mm. The one-dimensional model is evaluated at its six measured times and heights and has no y dependence. AB and TS coincide here.",
        "中央窄条 PIC 取 y = 60–60.3125 mm。一维模型没有 y 方向，在这六个实际采样时刻和相同高度求值。此阶段 AB、TS 两条密度曲线重合。"),"l01-chart-note"));
    }
    if (isTopic && stage === "transition" && state.region !== "strip" && data.PIC && !rows.some(r => Number.isFinite(r.PIC))) {
      const note=el("p",tr("The full central column has no archived PIC profile at the 1 ns transition sample.", "完整中央柱在过渡阶段的 1 ns 样本没有对应的 PIC 剖面。"), "l01-chart-note");
      const link=el("a",tr("Compare electron density at 10 ns in the mature sheath", "查看成熟反鞘 10 ns 的电子密度对比"));
      link.href="illuminated-electrons.html?quantity=inverse-electrons&l01-t-ns=10#comparison";
      if (regions.includes("strip")) note.append(tr(" Select the central strip for six time-matched profiles. "," 可切换至中央窄条查看六组同窗剖面。"));
      note.append(" ",link); chart.append(note);
    }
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
    const startX = !profile && isTopic ? rows[0].x : 0;
    const lowerX = startX === fullX ? startX - 0.5 : startX;
    const upperX = startX === fullX ? fullX + 0.5 : fullX;
    const logScale=!profile && fullX>=500;
    const xTransform=x=>logScale?Math.log1p(x):x;
    const X=x=>L+pw*(xTransform(x)-xTransform(lowerX))/Math.max(xTransform(upperX)-xTransform(lowerX),1e-30),Y=y=>T+ph*(hi-(logDensity?Math.log10(y):y))/(hi-lo);
    const graph=svg("svg",{viewBox:"0 0 "+W+" "+H,role:"img",class:"l01-svg","aria-label":tr(en,cn)+" ("+unit+"), "+(profile?"z (mm)":"t (ns)")});
    graph.append(svg("title",{},tr(en,cn)+" · "+symbol));
    graph.append(svg("desc",{},tr("Tabulated values are available below the chart.","图下可展开数值表。")));
    const line=(x1,y1,x2,y2,style)=>graph.append(svg("line",{x1,y1,x2,y2,class:style}));
    const txt=(x,y,s,anchor="middle")=>graph.append(svg("text",{x,y,"text-anchor":anchor},s));
    for(let j=0;j<=4;j++){const y=T+ph*j/4;line(L,y,W-R,y,"l01-grid");txt(L-8,y+4,pretty(logDensity ? 10 ** (hi-j*(hi-lo)/4) : hi-j*(hi-lo)/4,3),"end");}
    const xs = startX === fullX ? [startX] : logScale
      ? [startX,1,10,100,1000,10000,fullX].filter((v,i,arr)=>v>=startX && v<=fullX && arr.indexOf(v)===i)
      : Array.from({length:5},(_,i)=>startX+(fullX-startX)*i/4);
    for(const x of xs){line(X(x),H-B,X(x),H-B+4,"l01-axis");txt(X(x),H-B+18,pretty(x,3));}
    line(L,T,L,H-B,"l01-axis");line(L,H-B,W-R,H-B,"l01-axis");
    txt(L,T-11,symbol+" ("+unit+")"+(logDensity?" · log scale":""),"start");
    txt(L+pw/2,H-4,profile?"Distance from mask, z (mm)":"Time, t (ns)"+(logScale?" · log₁₀(1+t/ns)":""));
    if(!profile){
      const tL=defaults[state.preset][1];
      if(tL>startX && tL<fullX)line(X(tL),T,X(tL),H-B,"l01-pulse-edge");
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
    if(!profile && (!isTopic || (defaults.paper[1] > startX && defaults.paper[1] < fullX)))chart.append(el("p",tr("The vertical dashed line marks pulse switch-off.","竖虚线标记关光时刻。"),"l01-chart-note"));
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
/* Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:45 +08:00 */
/* Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:31 +0800 */
/* Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 20:14 +0800 */

// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:53 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:37 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

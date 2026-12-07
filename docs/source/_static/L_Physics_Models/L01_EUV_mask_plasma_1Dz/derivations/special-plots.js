/* Published single-pulse diagnostics. Paper-archive data are embedded to keep the
   wall diagnostics usable offline. Profile values come from the shared preset. */
(() => {
  "use strict";
  const archive = {"windows":[[100.0,150.0,2.306289343e+18,3.043052444e+18,6.507037489e+17,2.482008198e+18,6.48355109e+17,4.780894858e+16],[150.0,200.0,2.591626993e+18,3.079529398e+18,1.086400839e+18,2.251400525e+18,5.458352733e+18,1.182798582e+18],[200.0,250.0,1.725289312e+18,2.623166978e+18,1.386821324e+18,1.324030515e+18,3.609654658e+18,1.86580227e+18],[250.0,300.0,1.382365857e+18,2.024245159e+18,1.533291399e+18,1.008233322e+18,2.31423135e+18,1.764032944e+18]],"mask":[{"x":0.0,"PIC":-0.0,"AB":0,"TS":0},{"x":0.1,"PIC":0.41579818073421476,"AB":0.9364520984875838,"TS":0.9363552373268318},{"x":0.2,"PIC":1.53187727183525,"AB":3.745808393950334,"TS":3.7454209493073267},{"x":10.0,"PIC":17.128100293955423,"AB":16.342998579063085,"TS":16.342998579063085},{"x":100.0,"PIC":9.052055600793203,"AB":9.201252064938785,"TS":9.201252064938785},{"x":140.0083051,"TS":-13.10673013},{"x":150.0,"PIC":-12.324744152170954,"TS":-12.7526865},{"x":160.0,"TS":-12.45325488},{"x":180.0,"TS":-11.31456393},{"x":200.0,"PIC":-8.748116053485322,"TS":-10.15539932},{"x":220.0,"PIC":-8.023124656646278,"TS":-9.130013279},{"x":240.0,"TS":-8.299826821},{"x":250.0,"PIC":-7.232737989212236,"TS":-7.956128013},{"x":300.0,"PIC":-6.2761870320703945,"TS":-6.73328906},{"x":350.0,"PIC":-5.464901705526739,"TS":-5.913389957},{"x":400.0,"PIC":-4.781676099932024,"TS":-5.267483788},{"x":450.0,"PIC":-4.193991286671273,"TS":-4.719669059},{"x":500.0,"PIC":-3.7256559452837763,"TS":-4.248464746},{"x":520.0,"PIC":-3.5324130007015153,"TS":-4.076547429},{"x":550.0,"PIC":-3.3015952278060032,"TS":-3.839036738},{"x":600.0,"PIC":-2.9764865841413046,"TS":-3.476411538},{"x":700.0,"PIC":-2.4354483257626582,"TS":-2.883292989},{"x":800.0,"PIC":-2.06356311500018,"TS":-2.42798815},{"x":900.0,"PIC":-1.7613420485331825,"TS":-2.078662907},{"x":1000.0,"PIC":-1.5500249484560997,"TS":-1.815727513},{"x":1200.0,"PIC":-1.2258550691571382,"TS":-1.447207611},{"x":1500.0,"PIC":-0.9323752682279564,"TS":-1.127743442},{"x":1800.0,"PIC":-0.7405127742378657,"TS":-0.9463012367},{"x":2000.0,"PIC":-0.6493482711565107,"TS":-0.8644955884},{"x":3000.0,"PIC":-0.4095414820094328,"TS":-0.6493052097},{"x":4000.0,"PIC":-0.263337242565442,"TS":-0.5582965008},{"x":5000.0,"PIC":-0.19173763225120394,"TS":-0.5031286319},{"x":6000.0,"PIC":-0.1374511897983105,"TS":-0.4613175441},{"x":8000.0,"PIC":-0.08494072752744558,"TS":-0.4044052831},{"x":10000.0,"PIC":-0.05283732548320395,"TS":-0.3610890278},{"x":12000.0,"PIC":-0.043217288214348226,"TS":-0.3247165935},{"x":15000.0,"PIC":-0.033510825917198415,"TS":-0.2815687258},{"x":18000.0,"PIC":-0.03135519240836546,"TS":-0.2506070809},{"x":20000.0,"PIC":-0.030884752968559137,"TS":-0.2330532381}],"current":[[129.0841478,-0.3514176536],[132.0841478,-0.1080749928],[135.0841478,0.0731709935],[138.0841478,0.21227856],[140.0083051,0.2845330457],[141.0841478,0.3207895478],[144.0841478,0.4082493976],[147.0841478,0.4802946935],[150.0,0.5342964652],[150.0841478,0.5357521246],[153.0841478,0.5823556037],[156.0841478,0.621057789],[159.0841478,0.6531137161],[160.0,0.6615536427],[162.0841478,0.6688720736],[165.0841478,0.6769889415],[168.0841478,0.6824655299],[171.0841478,0.6857509418],[174.0841478,0.6868603111],[177.0841478,0.6858276552],[180.0,0.6834031486],[180.0841478,0.683025026],[183.0841478,0.6704912032],[186.0841478,0.6578881746],[189.0841478,0.6452181804],[192.0841478,0.6326206327],[195.0841478,0.6202243088],[198.0841478,0.6075538561],[200.0,0.5979035174],[201.0841478,0.5904587005],[204.0841478,0.5715955337],[207.0841478,0.5539314283],[210.0841478,0.5373596266],[213.0841478,0.5218220065],[216.0841478,0.5042564005],[219.0841478,0.4873926321],[220.0,0.4822745634],[222.0841478,0.4687575504],[225.0841478,0.45119461],[228.0841478,0.4352457766],[231.0841478,0.4193373186],[234.0841478,0.4023089913],[237.0841478,0.3870754775],[240.0,0.3737739775],[240.0841478,0.3732087966],[243.0841478,0.3555556213],[246.0841478,0.339806316],[249.0841478,0.3257213323],[250.0,0.3213822517],[252.0841478,0.3088478203],[255.0841478,0.2932663048],[258.0841478,0.2797034091],[261.0841478,0.2678917575],[264.0841478,0.2575361982],[267.0841478,0.2484686177],[270.0841478,0.2404477414],[273.0841478,0.2327418093],[276.0841478,0.2238069341],[279.0841478,0.216081617],[282.0841478,0.209401196],[285.0841478,0.2035542172],[288.0841478,0.198380678],[291.0841478,0.1938102534],[294.0841478,0.1897514278],[297.0841478,0.1861526763],[300.0,0.1830108322],[305.9085809,0.1711821469],[311.9917185,0.1599792869],[318.2545696,0.1493428907],[324.7024435,0.1412874141],[331.3408064,0.1349870689],[338.1752857,0.1299979998],[345.2116755,0.1259807284],[350.0,0.1234966583],[352.4559406,0.1208201669],[359.9142224,0.1148399661],[367.5928435,0.1074907128],[375.4983133,0.1022682796],[383.6373337,0.09839347959],[392.0168044,0.09536768069],[400.0,0.09300964937],[400.643829,0.09247010812],[409.525721,0.08785048374],[418.6700098,0.08449964068],[428.0844475,0.0808319623],[437.777015,0.07661879633],[447.7559292,0.07361627007],[450.0,0.0728614563],[458.0296494,0.07031191742],[468.6068852,0.06804869557],[479.4966032,0.06624729464],[490.7080352,0.06470051074],[500.0,0.06345413874],[502.2506854,0.06279788884],[514.134339,0.0596543327],[520.0,0.05749590226],[526.3690703,0.05552668229],[538.965251,0.05326396809],[550.0,0.0516510779],[551.9335596,0.05124549802],[565.2849896,0.04975788566],[579.0308597,0.04844856655],[593.1828226,0.04721040251],[600.0,0.04646387858],[607.7528757,0.04530908827],[622.7533705,0.04225053766],[638.1970234,0.03987402574],[654.0969268,0.03817740308],[670.4665594,0.03678324906],[687.3197985,0.03552575223],[700.0,0.0345042375],[704.6709313,0.03383864554],[722.534667,0.03256057784],[740.9261492,0.03101988522],[759.8609693,0.02862219946],[779.355179,0.02703977684],[799.4253042,0.02577105807],[800.0,0.0256965765],[820.0883593,0.02444852278],[841.361861,0.02339013503],[863.2638437,0.02242910552],[885.8128746,0.02150286193],[900.0,0.02054915736],[909.0280694,0.01936282893],[932.9291085,0.01805907287],[957.5362537,0.01707964415],[982.8703654,0.01622170493],[1000.0,0.01555751377],[1008.95292,0.015170213],[1035.80603,0.0146134585],[1063.452458,0.0140029094],[1091.915642,0.01339207301],[1121.219711,0.01222331612],[1151.389508,0.01117356155],[1182.450608,0.01043189848],[1200.0,0.009948045707],[1214.429343,0.009647306276],[1247.352823,0.009295068007],[1281.248957,0.008885760965],[1316.146483,0.008472786192],[1352.074982,0.008058876345],[1389.064914,0.007659696542],[1427.147636,0.006803777125],[1466.355432,0.006240949428],[1500.0,0.00585414016],[1506.72154,0.005748325127],[1548.28018,0.005528783379],[1591.066583,0.005265845196],[1635.117021,0.004999779031],[1680.468837,0.004743504104],[1727.160477,0.00449566067],[1775.231524,0.004253892302],[1800.0,0.004084267247],[1824.722729,0.004011767088],[1875.676048,0.003900103782],[1928.134676,0.003436268924],[1982.143084,0.003183949299],[2000.0,0.003068907564],[2037.747058,0.002903762488],[2094.993734,0.002776845282],[2153.931644,0.002662214398],[2214.610751,0.002555585032],[2277.082494,0.002453076573],[2341.399835,0.002352652374],[2407.617296,0.002258721773],[2475.791014,0.002167028802],[2545.978781,0.002071918129],[2618.240099,0.001982530794],[2692.636226,0.001827513852],[2769.23023,0.001654335166],[2848.087044,0.001557181758],[2929.273518,0.001475885416],[3000.0,0.001404413745],[3012.858475,0.001324901948],[3098.912776,0.001209954909],[3187.50937,0.001150836942],[3278.723364,0.001102837171],[3372.632085,0.001056969699],[3469.315143,0.001013909179],[3568.854499,0.0009711811475],[3671.334536,0.0009292691238],[3776.842132,0.0008861020623],[3885.466728,0.0008432030897],[3997.30041,0.0008002719606],[4000.0,0.0007970897001],[4112.437985,0.0006968957549],[4230.977057,0.0006570482567],[4353.018118,0.0006305099704],[4478.664627,0.000606438629],[4608.023098,0.0005824639186],[4741.203195,0.0005565383667],[4878.317818,0.0005301953389],[5000.0,0.0005052560115],[5019.483205,0.000486354456],[5164.819028,0.0004516924399],[5314.448494,0.0004353696053],[5468.498448,0.0004221730561],[5627.099485,0.0004094727323],[5790.386058,0.000396649381],[5958.496591,0.0003581657035],[6000.0,0.0003347969001],[6131.573597,0.0002522213931],[6309.7638,0.0002323009184],[6493.218259,0.0002223676447],[6682.092497,0.0002145344636],[6876.546627,0.0002083459217],[7076.745498,0.0002021416605],[7282.858824,0.0001959665131],[7495.061337,0.0001896124586],[7713.532929,0.0001836047234],[7938.458806,0.0001771345807],[8000.0,0.0001735746634],[8170.029647,0.0001372514255],[8408.441763,0.0001282020757],[8653.897265,0.0001240588997],[8906.604236,0.0001210484061],[9166.776905,0.0001181717116],[9434.63583,0.0001152293486],[9710.408086,0.0001113690873],[9994.327455,0.0001084410362],[10000.0,0.0001081574945],[10286.63463,9.672347116e-05],[10587.5774,9.434955067e-05],[10897.4109,9.419594675e-05],[11216.39778,9.448250379e-05],[11544.80846,9.500421131e-05],[11882.92134,9.521806192e-05],[12000.0,9.558813959e-05],[12231.02307,9.700494218e-05],[12589.40872,0.0001009201546],[12958.38213,0.0001056340511],[13338.25609,7.345081262e-05],[13729.35263,5.347864279e-05],[14132.00329,4.976881928e-05],[14546.54943,4.778533925e-05],[14973.34246,4.600512483e-05],[15000.0,4.517678632e-05],[15412.74419,4.231269917e-05],[15865.12713,4.067319762e-05],[16330.87478,3.953606089e-05],[16810.38197,3.864465231e-05],[17304.05519,3.716560085e-05],[17812.31295,3.64021386e-05],[18000.0,3.532682846e-05],[18335.58612,3.555305534e-05],[18874.3183,3.480420165e-05],[19428.9662,3.505756878e-05],[20000.0,3.512171528e-05]]};
  const NS = "http://www.w3.org/2000/svg";
  const palette = {AB: "#176279", TS: "#a14717", PIC: "#26343c"};
  const models = ["AB", "TS", "PIC"];
  const modelName = {
    AB: ["Analytical baseline (AB)", "解析基准模型（AB）"],
    TS: ["Trajectory-corrected semi-analytical model (TS)", "轨道修正半解析模型（TS）"],
    PIC: ["Three-dimensional PIC", "三维 PIC 模拟"]
  };
  const quantities = {
    "wall-flux": {
      total: ["All positive ions", "全部正离子"], p: ["H⁺", "H⁺"],
      m: ["H₂⁺", "H₂⁺"], h: ["H₃⁺", "H₃⁺"]
    },
    "mask-voltage": {
      wall: ["Mask-to-reference voltage", "掩模至参考点势差"],
      gas: ["Gas-to-gas voltage in the paper", "论文中的两气相格心势差"],
      current: ["Local charging current density", "局地充电电流密度"]
    },
    "triatomic-fraction": {
      profile: ["Fraction vs. height", "占比随高度"],
      history: ["Fraction vs. time", "占比随时间"]
    }
  };
  const text = (en, zh) => (document.documentElement.dataset.apLang ||
    document.documentElement.lang || "en").toLowerCase().startsWith("zh") ? zh : en;
  const near = (a, v) => a.reduce((best, x, i) => Math.abs(x-v)<Math.abs(a[best]-v) ? i : best, 0);
  const format = x => !Number.isFinite(x) ? "—" : x === 0 ? "0" :
    (Math.abs(x)>=1e6 || Math.abs(x)<.001 ? x.toExponential(3) : String(Number(x.toPrecision(5))));
  function element(tag, content, className) {
    const e = document.createElement(tag);
    if (content != null) e.textContent = content;
    if (className) e.className = className;
    return e;
  }
  function svg(tag, attrs, label) {
    const e = document.createElementNS(NS, tag);
    for (const [key, val] of Object.entries(attrs)) e.setAttribute(key, val);
    if (label != null) e.textContent = label;
    return e;
  }
  const waiting = new Map();
  function caseData(base) {
    if (globalThis.L01_CASES?.paper) return Promise.resolve(globalThis.L01_CASES.paper);
    const url = new URL("case-paper.js", base).href;
    if (!waiting.has(url)) {
      const promise = new Promise((resolve, reject) => {
        const script = element("script");
        script.onload = () => globalThis.L01_CASES?.paper ? resolve(globalThis.L01_CASES.paper) : reject(Error("case-paper"));
        script.onerror = () => reject(Error("case-paper"));
        script.src = url;
        document.head.append(script);
      });
      waiting.set(url, promise);
      promise.catch(() => waiting.delete(url));
    }
    return waiting.get(url);
  }
  function incidence(field) {
    const i = ["p","m","h"].indexOf(field);
    const data = archive.windows.map(([lo, hi, ...flux]) => {
      const total = n => i < 0 ? flux[n]+flux[n+1]+flux[n+2] : flux[n+i];
      return {x:(lo+hi)/2, lo, hi, TS:total(0)*1e-18, PIC:total(3)*1e-18};
    });
    return {data, unit:"10¹⁸ m⁻² s⁻¹", models:["TS","PIC"], name: text("Inward ion flux", "离子入壁通量"),
      note: text("Figure 6. Each horizontal segment is a 50 ns mean over the central 4.167 × 20 mm² aperture. TS integrates the first-hit and scattered supply on the same time window as PIC. AB wall incidences are not tabulated in the paper benchmark.",
                 "图 6。每条横线是中央 4.167 × 20 mm² 窗口的 50 ns 入壁通量平均值。TS 在与 PIC 相同的时窗内积分首次触壁与散射补给。论文基准归档中没有 AB 的逐窗入壁通量。"),
      source:"benchmark-checks.npz · wall_bins_ns, wall_flux_m2s, pic_hit_weight, wall_area_m2"};
  }
  function voltage(field, paper) {
    if (field==="wall" || field==="current") {
      const isWall = field==="wall";
      const data = isWall ? archive.mask : archive.current.map(([x,TS]) => ({x,TS}));
      return {data, logX:true, models:isWall ? models : ["TS"], breakAtSwitch:isWall, unit:isWall ? "V" : "A m⁻²",
        name:isWall ? "φ(0) − φ(9.842 mm)" : "e(Gᵢ − Gₑ)",
        note:isWall ? text("The mask and reference gas cell (9.8416 mm) are sampled at the same instant. PIC dots use the archived conductor-to-cell differences. Illumination uses the current AB and TS fields; TS afterglow uses the archived wall node. At 300 ns the wall difference is −6.73 V in TS and −6.28 V in PIC. AB provides no negative-sheath wall value.",
                           "掩模和 9.8416 mm 参考格心取自同一时刻。PIC 点为存档中真实导体至格心的电势差。开光用当前 AB、TS 驱动势求差，TS 余辉取存档壁节点。300 ns 时 TS 为 −6.73 V，PIC 为 −6.28 V。AB 没有余辉负鞘壁压。") :
                      text("TS feedback steps after ion response. Multiply the difference of one-way incident ion and electron fluxes by the elementary charge. Positive values charge the local mask element positively. Matched AB and PIC current-density series are unavailable in this archive.",
                           "TS 离子响应后的反馈步。用元电荷乘单向入壁离子通量与电子通量之差；正值表示该掩模面元得到正电。归档中没有同位置、同定义的 AB 和 PIC 充电流密度时序。"),
        source:isWall ? text("PIC: archived mask-voltage panels (conductor minus central-column reference); illumination: Illumination.electrons / force; TS afterglow: benchmarks.npz, diag_phiP_node_V", "PIC：专题首脉冲掩膜电位与电流的公式溯源 · 金属相对体区的电位；开光：Illumination.electrons / force；TS 余辉：benchmarks.npz · diag_phiP_node_V") :
                        "feedback-checks.npz · ion_wall_m2s, electron_wall_m2s, time_ns"};
    }
    const j = near(paper.z_mm, 1.335);
    const data = paper.t_ns.map((x,i) => {
      const row = {x};
      for (const m of models) row[m] = (m==="AB" && x>100) ? null : paper[m].phi[i][j];
      return row;
    });
    return {data, logX:true, models, unit:"V", name:"φ(1.335 mm) − φ(9.842 mm)",
      note:text("The paper’s voltage diagnostic uses two gas-cell centers. At 300 ns TS gives about −1.98 V and PIC −1.95 V. This selection measures neither the wall potential nor the mask-to-ground voltage. AB has no resolved afterglow sheath voltage.",
                "论文的局地势差取两个气相格心。300 ns 时，TS 约为 −1.98 V，PIC 约为 −1.95 V。这个选项不使用壁节点。AB 在余辉没有独立的鞘层电势闭合。"),
      source:"case-paper.js · AB.phi, TS.phi, PIC.phi"};
  }
  function fraction(field, paper, sample) {
    const profile = field==="profile";
    const data = (profile ? paper.z_mm : paper.t_ns).map((x,i) => {
      const row = {x};
      for(const m of models) {
        const numbers = ["nHp","nH2","nH3"].map(k => paper[m][k][profile ? sample : i][profile ? i : sample]);
        const total = numbers.reduce((a,b)=>a+b,0);
        row[m] = numbers.every(a => Number.isFinite(a) && a>=0) && total>0 ? 100*numbers[2]/total : null;
      }
      return row;
    });
    return {data, models, logX:!profile, profile, unit:"%", name:"100 n(H₃⁺) / nᵢ",
      note:text("At the same cell and time, divide the H₃⁺ density by the sum for H⁺, H₂⁺ and H₃⁺. An empty cell or missing species leaves a gap. In the calculation particles can cross 20 mm; PIC has a grounded wall there.",
                "在同一格心、同一时刻，以 H₃⁺ 密度除以 H⁺、H₂⁺、H₃⁺ 密度之和。总数为零或任一物种未采样处留空。理论中粒子可穿过 20 mm，PIC 在该处设接地壁。"),
      source:"case-paper.js · nHp, nH2, nH3"};
  }
  function choice(label, entries, selected, callback) {
    const wrap=element("label"); wrap.append(label+" ");
    const select=element("select");
    entries.forEach(([key, label]) => {const opt=element("option", label);opt.value=key;select.append(opt);});
    select.value=selected;
    select.addEventListener("change", () => callback(select.value));
    wrap.append(select); return wrap;
  }

  function draw(cfg, shown, hover, small) {
    const W=small?440:760, H=small?255:275, L=small?62:76, R=18,T=32,B=51;
    const pw=W-L-R, ph=H-T-B;
    const xLabel=cfg.profile?"z (mm)":text("Time from turn-on (ns)","开光后时间（ns）");
    const unit=cfg.unit;
    const out=svg("svg",{viewBox:[0,0,W,H].join(" "),role:"img","aria-label":cfg.name+", "+unit+", "+xLabel});
    out.append(svg("title",{},cfg.name+" · "+unit));
    out.setAttribute("style","display:block;width:100%;height:auto;font:14px system-ui,sans-serif;color:#24343e;margin:0.25rem 0");
    const vals=cfg.data.flatMap(r=>shown.map(m=>r[m])).filter(Number.isFinite);
    if(!vals.length) {out.append(svg("text",{x:W/2,y:H/2,"text-anchor":"middle"},text("No valid samples for this selection.","当前选择没有有效样本。")));return out;}
    const lowX=cfg.profile?0:cfg.data[0].lo??cfg.data[0].x, highX=cfg.profile?20:cfg.data.at(-1).hi??cfg.data.at(-1).x;
    const lowY=Math.min(...vals,0), highY=Math.max(...vals,0);
    const span=Math.max(1e-12,highY-lowY);
    const minY=lowY-(lowY<0 ? span*.04 : 0), maxY=highY+(highY>0 || lowY===0 ? span*.07 : 0);
    const tx=cfg.logX ? (x=>Math.log1p(x)): (x=>x);
    const X=x=>L+(tx(x)-tx(lowX))*pw/(tx(highX)-tx(lowX));
    const Y=y=>T+(maxY-y)*ph/(maxY-minY);
    const tickText=(x,y,s,anchor="middle")=>svg("text",{x,y,fill:"#384e59","text-anchor":anchor},s);
    const rule=(x1,y1,x2,y2,color)=>svg("line",{x1,y1,x2,y2,stroke:color,"stroke-width":1});
    for(let i=0;i<=4;i++){
      const v=minY+(maxY-minY)*i/4,y=Y(v);
      out.append(rule(L,y,W-R,y,"#dce3e5"),tickText(L-8,y+5,String(Number(v.toPrecision(3))),"end"));
    }
    const ticks=cfg.logX ? (lowX>0 ? [lowX,300,1000,3000,10000,20000] : [0,1,10,100,1000,10000,20000]) :
      Array.from({length:5},(_,i)=>lowX+(highX-lowX)*i/4);
    let last=-Infinity;
    for(const n of ticks.filter(n=>n>=lowX && n<=highX)) {
      const x=X(n);
      if(x-last<(small?46:48))continue;
      last=x;out.append(rule(x,H-B,x,H-B+4,"#65747b"),tickText(x,H-B+21,format(n)));
    }
    out.append(rule(L,T,L,H-B,"#65747b"),rule(L,H-B,W-R,H-B,"#65747b"),tickText(L,18,unit,"start"),
      tickText(L+pw/2,H-4,xLabel+(cfg.logX ? text(" · log(1+t/ns) scale"," · log(1+t/ns) 刻度") : "")));
    for(const m of shown) {
      const color=palette[m];let points=[], previous=null;
      const emit=()=>{if(points.length>1 && m!=="PIC")out.append(svg("polyline",{points:points.join(" "),fill:"none",stroke:color,"stroke-width":2.1,"stroke-dasharray":m==="AB"?"6 3":"none"}));points=[];};
      for(const r of cfg.data){
        if(cfg.breakAtSwitch && previous!==null && previous<=100 && r.x>100)emit();
        previous=r.x;
        const value=r[m];if(!Number.isFinite(value)){emit();continue;}
        const x=X(r.x), y=Y(value);
        if(r.lo!==undefined)out.append(svg("line",{x1:X(r.lo),x2:X(r.hi),y1:y,y2:y,stroke:color,"stroke-width":2.1,"stroke-dasharray":m==="TS"?"5 2":"none"}));
        else points.push(x+","+y);
        const dot=svg("circle",{cx:x,cy:y,r:m==="PIC"||r.lo!==undefined?3:1.55,fill:m==="PIC"?"white":color,stroke:color,"stroke-width":1.2});
        dot.append(svg("title",{},m+" · "+format(r.x)+" · "+format(value)+" "+unit));
        out.append(dot);
      }
      emit();
    }
    out.addEventListener("pointermove",evt=>{
      const box=out.getBoundingClientRect();
      if(!box.width)return;
      const p=(evt.clientX-box.left)*W/box.width;
      const r=cfg.data.reduce((a,b)=>Math.abs(X(b.x)-p)<Math.abs(X(a.x)-p)?b:a);
      hover(r);
    });
    return out;
  }
  function attach(mount) {
    const topic=mount.dataset.topic, keys=quantities[topic];
    if (!keys || mount.dataset.specialReady) return;
    mount.dataset.specialReady="true";
    const base=new URL(mount.dataset.base,document.baseURI);
    const timeParam = new URLSearchParams(location.search).get("l01-t-ns");
    const requestedTime = timeParam && Number.isFinite(Number(timeParam)) ? Number(timeParam) : null;
    const shown=new Set(models);
    let paper, pending=false, failed=false, field=Object.keys(keys)[0];
    let tIdx, zIdx, selected=-1;
    const render=()=>{
      mount.replaceChildren();
      const choose=choice(text("Diagnostic","诊断量"),Object.entries(keys).map(([k,v])=>[k,text(...v)]),field,v=>{
        field=v;selected=-1;render();
      });
      const controls=element("div");controls.style.cssText="display:flex;flex-wrap:wrap;align-items:center;gap:.6rem 1.2rem;margin:.5rem 0";
      controls.append(choose);mount.append(controls);
      const needCase=topic==="triatomic-fraction"||(topic==="mask-voltage"&&field==="gas");
      if(needCase&&!paper){
        if(!failed&&!pending){
          pending=true;
          caseData(base).then(d=>{paper=d;tIdx=near(d.t_ns,requestedTime ?? 100);zIdx=near(d.z_mm,1.335);pending=false;render();},
            ()=>{failed=true;pending=false;render();});
        }
        const status=element("p",failed?text("The local paper preset could not be loaded.","未能载入本地论文算例。"):text("Loading paper profiles…","正在载入论文剖面…"));
        status.setAttribute("role","status");mount.append(status);
        if(failed){const retry=element("button",text("Retry","重试"));retry.onclick=()=>{failed=false;render();};mount.append(retry);}
        return;
      }
      if(topic==="triatomic-fraction"){
        const isProfile=field==="profile", axis=isProfile?paper.t_ns:paper.z_mm;
        controls.append(choice(isProfile?text("Time","时刻"):text("Height","高度"),axis.map((v,i)=>[String(i),format(v)+(isProfile?" ns":" mm")]),
          String(isProfile?tIdx:zIdx),key=>{if(isProfile)tIdx=Number(key);else zIdx=Number(key);selected=-1;render();}));
      }
      const cfg=topic==="wall-flux"?incidence(field):topic==="mask-voltage"?voltage(field,paper):
        fraction(field,paper,field==="profile"?tIdx:zIdx);
      const legends=element("div");legends.style.cssText="display:flex;flex-wrap:wrap;gap:.25rem .9rem;";
      for(const m of cfg.models){
        const label=element("label");
        const check=element("input");check.type="checkbox";check.checked=shown.has(m);
        check.onchange=()=>{if(check.checked)shown.add(m);else shown.delete(m);render();};
        label.style.cssText="font-size:.87rem;cursor:pointer;color:"+palette[m];
        label.append(check," "+text(...modelName[m]));legends.append(label);
      }
      mount.append(legends);
      const series=cfg.models.filter(m=>shown.has(m));
      const read=element("output");read.style.cssText="display:block;font-variant-numeric:tabular-nums;margin:.3rem 0;font-size:.9rem";
      const unitX=cfg.profile?" mm":" ns";
      const sampleLabel=r=>r.lo==null ? format(r.x)+unitX : format(r.lo)+"–"+format(r.hi)+unitX;
      const hover=r=>{read.textContent=sampleLabel(r)+"   ·   "+series.map(m=>m+" "+format(r[m])+(Number.isFinite(r[m])?" "+cfg.unit:"")).join("   ·   ");};
      if (selected < 0) {
        // For a temporal window use the bin containing the requested time.
        // At a shared boundary the newer bin starts there.
        const times = cfg.data.map(row => row.x);
        if (cfg.profile) selected = near(times, 1.335);
        else if (requestedTime !== null) {
          const bin = cfg.data.findIndex(row =>
            row.lo != null && row.lo <= requestedTime && requestedTime < row.hi);
          selected = bin >= 0 ? bin : near(times, requestedTime);
        } else if (topic === "wall-flux") selected = 0;
        else selected = near(times, topic === "mask-voltage" ? 300 : 100);
      }
      const selectSample=choice(text("Read sample","读取样本"),cfg.data.map((r,i)=>[String(i),sampleLabel(r)]),String(selected),key=>{selected=Number(key);hover(cfg.data[selected]);});
      const graph=draw(cfg,series,row=>{selected=cfg.data.indexOf(row);selectSample.querySelector("select").value=String(selected);hover(row);},window.matchMedia("(max-width:600px)").matches);
      const title=element("strong",cfg.name);title.style.cssText="display:block;margin:.55rem 0 0";
      hover(cfg.data[selected]);mount.append(title,graph,selectSample,read);
      const foot=element("p",cfg.note);
      const source=element("small",text("Source · ","数据来源 · ")+cfg.source+" · ");
      const link=element("a",text("Model checks against PIC","模型与 PIC 对照检验"));link.href=mount.dataset.diagnostics || "../diagnostics.html";
      source.append(link);mount.append(foot,source);
    };
    new MutationObserver(render).observe(document.documentElement,{attributes:true,attributeFilter:["data-ap-lang","lang"]});
    render();
  }
  document.querySelectorAll(".l01-special-plot").forEach(attach);
})();
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 20:12 +0800

// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 20:26 +0800

// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 13:53 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:37 +0800
// Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800

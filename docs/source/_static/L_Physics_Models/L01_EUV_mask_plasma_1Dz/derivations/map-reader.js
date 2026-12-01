/* Original authored node positions, with a shared keyboard-accessible reader. */
(() => {
  "use strict";
  const source = document.querySelector("script.l01-map-data");
  if (!source) return;
  const payload = JSON.parse(source.textContent);
  const frame = document.querySelector(".l01-map-frame");
  const svg = frame.querySelector("svg");
  const ns = "http://www.w3.org/2000/svg";
  const make = (name, attrs) => {
    const el = document.createElementNS(ns,name);
    for (const [key,val] of Object.entries(attrs)) el.setAttribute(key,String(val));
    return el;
  };
  const english = () => document.documentElement.dataset.apLang === "en";
  const titles = {
    "电子密度": "Electron density",
    "AB · 电子密度解析式": "AB · Analytical electron density",
    "气相电子背景": "Gas electron background",
    "正离子的来源": "Sources of positive ions",
    "直接光电离": "Direct photoionization",
    "离子出生的可达时长": "Accessible ion birth times",
    "光电离截面": "Photoionization cross section",
    "气相光通量与靶密度": "Photon flux and target density",
    "抵达掩膜的光子通量": "Photon flux at the mask",
    "每个光子的能量": "Photon energy",
    "入射光在气体中衰减": "Photon attenuation in hydrogen",
    "首次碰撞电离": "First-impact ionization",
    "首碰的年龄与可达方向": "Collision age and accessible directions",
    "碰撞频率和分支比": "Collision rate and branching fractions",
    "三种离子的连续性方程": "Continuity of the three ion species",
    "掩膜发射的电子": "Electrons emitted by the mask",
    "从速度分布求密度": "Density from velocity space",
    "到达该高度的速度下限": "Minimum speed to reach z",
    "自由输运方程": "Free transport equation",
    "初始真空与壁面发射": "Initial vacuum and wall emission",
    "半空间发射分布": "Half-space emission distribution",
    "表面光电子产额": "Surface photoelectron yield",
    "发射电子的热速度": "Thermal speed of emitted electrons",
    "互补误差函数": "Complementary error function",
    "自由飞行到何时": "End of free flight",
    "壁面电场积累的冲量": "Impulse from the wall field",
    "表面充电与高斯定律": "Surface charging and Gauss's law",
    "TS · 气相快电子与壁射电子": "TS · Gas and wall electrons",
    "气相的零碰撞支": "Collision-free gas electrons",
    "法向可达年龄": "Age accessible along the normal",
    "两模型共用的壁射密度": "Shared wall-electron density",
    "AB · 准稳反鞘中的电子密度": "AB · Quasi-steady inverse sheath",
    "局地气相背景": "Local gas background",
    "两类电离贡献": "Two ionization sources",
    "出生速度与可达时间": "Birth velocity and flight time",
    "局地光电离率": "Local photoionization rate",
    "首碰产生的离子": "Ions born at first impact",
    "壁射电子的密度增量": "Wall-electron density increment",
    "出射与折返两群": "Outgoing and returning populations",
    "轨道能量与速度分布": "Orbit energy and velocity distribution",
    "壁面发射边界": "Emitting wall boundary",
    "入射到掩膜的光子": "Photons incident on the mask",
    "高度如何决定电势": "Potential as a function of height",
    "泊松方程的一次积分": "First integral of Poisson's equation",
    "净电荷产生电场": "Field from net charge",
    "鞘缘密度匹配": "Density matching at the sheath edge",
    "何时使用准稳分支": "Quasi-steady onset criterion",
    "TS · 准稳反鞘中的密度": "TS · Quasi-steady sheath density",
    "出射与入射两支": "Outgoing and incoming branches",
    "由整块金属确定比例": "Amplitude from the whole conductor",
    "用新密度重建反鞘势": "Reconstructing the inverse-sheath potential",
    "两次横穿与位移电流判据": "Two transits and displacement current",
    "浮置掩膜的对地电位与净电流": "Floating-mask voltage and net current",
    "AB · 掩膜的电位与充电电流": "AB · Mask voltage and charging current",
    "单位电位的辅助场": "Unit-potential weighting field",
    "几何电容": "Geometric capacitance",
    "气体的感应贡献": "Charge induced by the gas",
    "粒子净充电": "Net collected charge",
    "按窗口计算平均净电流": "Window-averaged net current",
    "电流与电位变化率": "Current and voltage derivative",
    "全金属对地电位": "Conductor voltage relative to ground",
    "TS · 由局部表面场确定充电响应": "TS · Charging from the surface field",
    "金属到同一体区格心": "Mask to a common bulk cell",
    "近壁位移电流密度": "Near-wall displacement current density",
    "全装置的加权感应电荷": "Induced charge across the device",
    "全表面的出入事件": "Particle crossings over the whole surface",
    "电子标量温度": "Scalar electron temperature",
    "AB · 余辉电子温度": "AB · Afterglow electron temperature",
    "热能经两个端面流失": "Heat loss through both ends",
    "零电流热库的能量损失": "Energy loss from a zero-current reservoir",
    "两个端面的温度方程": "Two-ended cooling equation",
    "温度平方根的倒数": "Inverse square root of temperature",
    "同高度、同口径的温度": "Common height and sampling volume",
    "TS · 局地势垒筛选后的标量温度": "TS · Barrier-filtered temperature",
    "损失锥中的方向和速度": "Directions and speeds in the loss cone",
    "关光时的理论能谱": "Theoretical spectrum at switch-off",
    "超越势垒的电子优先逃逸": "Preferential escape over the barrier",
    "体区热库的能量收支": "Bulk reservoir energy balance",
    "离子响应前的温度接续": "Temperature before ion response",
    "电子法向速度": "Normal electron velocity",
    "AB · 余辉中电子的法向速度": "AB · Afterglow electron velocity",
    "余辉起点的定向通量": "Initial directed afterglow flux",
    "哪些出生轨道能够抵达": "Accessible birth trajectories",
    "当前总离子库存的空间梯度": "Total ion density gradient",
    "余辉扩散如何建立": "Onset of afterglow diffusion",
    "准中性与响应时间": "Quasineutrality and response time",
    "体区与首格的偏差": "Bulk and first-cell deviations",
    "TS · 由总电流约束求电子流": "TS · Electron flux from total current",
    "浮置代表柱中的总电流": "Total current in the floating column",
    "从同一对场剖面求时间项": "Time derivative from two field profiles",
    "反馈中的离子通量": "Ion flux in field feedback",
    "关光初期保留开光末的电流": "Current inherited at switch-off",
    "余辉体区的电势与法向电场": "Afterglow bulk potential and field",
    "AB · 等温体区的电势和场": "AB · Isothermal bulk field and potential",
    "电子法向动量": "Normal electron momentum",
    "鞘内与关光最初阶段": "Inside the sheath and just after switch-off",
    "关光后的电子与三种正离子": "Afterglow electrons and positive ions",
    "AB 的余辉冷却": "AB afterglow cooling",
    "两个格心的势差": "Potential between two cell centers",
    "相邻格心平均电场": "Mean field between adjacent centers",
    "TS · 余辉电场与相对电势": "TS · Afterglow field and relative potential",
    "正反鞘消退与负鞘形成": "Inverse-sheath decay and negative sheath",
    "物理格上的泊松方程": "Poisson equation on the physical grid",
    "局部浮置面充电": "Local floating-surface charging",
    "迭代整段余辉历程": "Iterating the afterglow waveform",
    "总正离子密度": "Total positive-ion density",
    "AB · 关光后的总正离子密度": "AB · Afterglow total ion density",
    "反冲质子的贡献": "Contribution of recoil protons",
    "关光时的反冲分布": "Recoil distribution at switch-off",
    "反冲速度的衰减": "Decay of recoil speed",
    "分子支与慢质子的贡献": "Molecular ions and slow protons",
    "开光末的两项库存": "Populations at the end of illumination",
    "光停后仍可发生首碰": "First impacts after switch-off",
    "开光末的法向通量": "Normal flux at switch-off",
    "按物种计数": "Counting by species",
    "电荷交换与分子转化": "Charge exchange and molecular conversion",
    "共享的空间传播": "Shared spatial propagation",
    "掩膜处的吸收核": "Absorbing kernel at the mask",
    "首排格心与壁面条件": "First cell and wall boundary",
    "展宽后的中央柱平均": "Broadened central-column average",
    "累计双极扩散面积": "Integrated ambipolar diffusivity",
    "电子冷却与离子热能": "Electron cooling and ion thermal energy",
    "TS · 总正离子密度": "TS · Total ion density",
    "定向轨道、随机化离子与余辉新生源": "Directed ions, scattered ions and new births",
    "100 ns 时每个离子群的初值": "Populations inherited at switch-off",
    "早期鞘场与随后的反馈": "Early sheath and later field feedback",
    "从物理库存投影到 PIC 格心": "Projection onto PIC cell centers",
    "负鞘内的分子离子库存更新": "Molecular-ion update inside the sheath",
    "H₂⁺ 与 H₃⁺ 的密度": "H₂⁺ and H₃⁺ density",
    "AB · 关光后的两种分子离子密度": "AB · Afterglow molecular-ion densities",
    "传播关光时的分布": "Propagation of the switch-off profile",
    "两个开光末初值": "Two inherited populations",
    "从 H₂⁺ 到 H₃⁺": "H₂⁺ to H₃⁺ conversion",
    "开光末留下的法向流": "Normal flow inherited at switch-off",
    "反冲质子转成的分子离子": "Molecular ions from recoil protons",
    "先电荷交换，再分子转化": "Charge exchange, then conversion",
    "减速、位移与电荷交换率": "Slowing, displacement and charge exchange",
    "关光时的反冲群": "Recoil population at switch-off",
    "关光后的新生分子离子": "New molecular ions in the afterglow",
    "首碰的年龄区间": "First-impact age interval",
    "两种分子离子共享的空间传播": "Shared transport of the molecular ions",
    "法向传播核与掩膜": "Normal propagation kernel and mask",
    "近掩膜的延拓标记": "Near-mask extrapolation flag",
    "余辉积累的扩散宽度": "Accumulated diffusion width",
    "TS · H₂⁺ 和 H₃⁺ 的密度": "TS · H₂⁺ and H₃⁺ densities",
    "分子离子标量温度": "Scalar molecular-ion temperature",
    "AB · 温度矩条件": "AB · Required temperature moments",
    "标量温度所需的三个方向": "Three velocity components",
    "TS · 两种分子离子的标量温度": "TS · Molecular-ion temperatures",
    "每一方向扣去漂移": "Drift subtraction in each direction",
    "PIC 的标量温度": "PIC scalar temperature",
    "TS 已保存的离子矩": "Ion moments available in TS",
    "分子离子法向速度": "Normal molecular-ion velocity",
    "AB · 余辉中两种分子离子的法向速度": "AB · Afterglow molecular velocities",
    "原分子群的净通量": "Net flux of inherited molecular ions",
    "分子转化矩阵": "Molecular conversion matrix",
    "反冲群转移的正电荷": "Positive charge transferred by recoils",
    "吸收壁与镜像传播": "Absorbing wall and image kernel",
    "近壁速度为何失准": "Near-wall velocity error",
    "TS · 分子离子法向速度": "TS · Normal molecular-ion velocity",
    "AB · 余辉中的电子密度": "AB · Afterglow electron density",
    "总正离子库存": "Total positive-ion inventory",
    "反冲质子及其后代": "Recoil protons and their descendants",
    "碰撞减速的位移": "Displacement during collisional slowing",
    "反冲质子的关光初值": "Recoil protons at switch-off",
    "反应保留一份正电": "Unit charge conserved through reactions",
    "中央柱中的传播": "Propagation in the central column",
    "掩膜吸收的半空间核": "Absorbing half-space kernel",
    "横向光斑与中央柱": "Beam footprint and central column",
    "双极扩散的累计展宽": "Cumulative ambipolar spreading",
    "分子支与慢质子": "Molecular branch and slow protons",
    "开光末的密度和通量": "Density and flux at switch-off",
    "关光后的剩余首碰": "Residual first collisions",
    "准中性闭合": "Quasineutral closure",
    "体区使用条件": "Conditions for bulk closure",
    "关光端点与近壁延拓": "Switch-off matching and wall extrapolation",
    "TS · 由壁电子断流过渡到负鞘": "TS · Emission cutoff to negative sheath",
    "关光初期如何接续": "Matching just after switch-off",
    "允许抵达当地的能量和方向": "Locally accessible energies and angles",
    "高于热库电势的格心": "Cells above reservoir potential",
    "电荷、电场与浮置边界": "Charge, field and floating boundary",
    "质子密度": "Proton density",
    "AB · 关光后的质子密度": "AB · Afterglow proton density",
    "直接光生反冲质子的存留量": "Surviving photorecoil protons",
    "关光时的反冲库存": "Recoil inventory at switch-off",
    "电荷交换后还剩多少 H⁺": "Protons surviving charge exchange",
    "反冲位移与瞬时能量": "Recoil displacement and energy",
    "首次碰撞产生的慢质子": "Slow protons from first collisions",
    "关光前已经出生的慢质子": "Slow protons born during illumination",
    "快电子首碰的年龄密度": "Fast-electron first-collision age density",
    "余辉中的剩余首碰源": "Residual first-collision source",
    "两群共同的空间输运": "Transport shared by both populations",
    "掩膜处的吸收与向高处的扩散": "Mask absorption and outward diffusion",
    "掩膜附近的适用范围": "Validity near the mask",
    "粒子能扩散多远": "Diffusion distance",
    "随时间比较同一格心": "A cell center followed through time",
    "TS · 质子密度": "TS · Proton density",
    "电荷交换与质子的定向存活": "Charge exchange and directional survival",
    "质子标量温度": "Scalar proton temperature",
    "AB · 质子标量温度": "AB · Scalar proton temperature",
    "每个速度组的能量弛豫": "Energy relaxation by velocity group",
    "空间传播与电荷交换": "Spatial transport and charge exchange",
    "动量转移率": "Momentum-transfer rate",
    "衰减后的一阶矩": "First moment after relaxation",
    "关光初值与剩余电子首碰": "Initial state and residual first impacts",
    "氢气热浴": "Hydrogen thermal bath",
    "TS · 余辉质子标量温度": "TS · Afterglow proton temperature",
    "反冲能群的三向中心矩": "Central moments of recoil energy groups",
    "鞘入口的正速束": "Positive-velocity beam at sheath entry",
    "单次飞行的动量与能量变化": "Momentum and energy per flight",
    "慢下来的束在格内权重较大": "Residence weighting of slower beams",
    "质子法向速度": "Normal proton velocity",
    "AB · 余辉质子的法向速度": "AB · Afterglow proton velocity",
    "仍为 H⁺ 的反冲组": "Recoil groups surviving as H⁺",
    "单个反冲组的运动": "Motion of a recoil group",
    "全部质子的扩散通量": "Diffusive flux of all protons",
    "TS · 质子法向速度": "TS · Normal proton velocity",
    "AB · 开光电子温度": "AB · Illuminated electron temperature",
    "掩膜发射的热速度": "Thermal speed at emission",
    "出射方向与谱宽": "Emission direction and spectral width",
    "同一尺度推广到所有高度": "Extending one temperature to all heights",
    "PIC 怎样读取标量温度": "How PIC measures scalar temperature",
    "初始真空与统计阈值": "Initial vacuum and counting threshold",
    "TS · 两源热矩与建立期的热量差": "TS · Two sources and thermal memory",
    "从速度矩扣除定向漂移": "Subtracting drift from velocity moments",
    "气相电子的速度矩": "Moments of gas-born electrons",
    "穿过时变反鞘的发射电子": "Emission through a changing inverse sheath",
    "保留鞘建立时的热矩": "Thermal moment at sheath onset",
    "散射、逃出光斑与热量损失": "Scattering, transverse escape and heat loss",
    "AB · 开光时电子的法向速度": "AB · Illuminated electron velocity",
    "最初的单向发射": "Initial one-way emission",
    "两个响应时间": "Two response times",
    "反鞘形成与准稳段": "Formation and mature inverse sheath",
    "准稳反鞘中的增量": "Quasi-steady density increment",
    "随离子取值的背景流": "Background flux tied to ions",
    "10 ns 时的速度反向": "Velocity reversal at 10 ns",
    "TS · 电子的有符号法向速度": "TS · Signed normal electron velocity",
    "自由飞行与反鞘建立": "Free flight and sheath formation",
    "鞘建立后的双向通量": "Bidirectional flux after onset",
    "两个幅值如何确定": "Determining both amplitudes",
    "成熟反鞘外的横向回流": "Transverse return outside the sheath",
    "开关分支时延续已有通量": "Preserving current across branches",
    "开光时的电势与法向电场": "Illuminated potential and normal field",
    "AB · 掩膜上方的法向场与势差": "AB · Field and potential above the mask",
    "泊松方程与远处边界": "Poisson equation and far boundary",
    "开光电荷分离": "Charge separation after turn-on",
    "自由飞行的电子云": "Freely streaming electron cloud",
    "从有限抵达进入准稳反鞘": "Finite flight to a steady inverse sheath",
    "反鞘第一积分": "Inverse-sheath first integral",
    "怎样比较法向场": "Comparing the normal field",
    "TS · 开光反鞘与离子驱动场": "TS · Inverse sheath and ion-driving field",
    "有限充电时间": "Finite charging time",
    "掩膜的发射速率与速度": "Emission rate and speed",
    "泊松第一积分": "Poisson first integral",
    "对比同一区间的势差": "Voltage over a common interval",
    "AB · 开光时的总正离子密度": "AB · Illuminated total ion density",
    "光子直接产生的正离子": "Ions produced directly by photons",
    "沿出生轨道累计时长": "Accumulating age along birth trajectories",
    "从特征线回溯出生点": "Tracing a characteristic to birth",
    "通道的法向出生速度": "Normal birth speed by channel",
    "光吸收截面与产额": "Absorption cross sections and yields",
    "快电子首次碰撞电离": "First ionizing impact of fast electrons",
    "对电子出生和碰撞年龄积分": "Integrating birth and collision ages",
    "气相快电子的可达方向": "Accessible fast-electron directions",
    "首次碰撞的等待时间": "First-collision waiting time",
    "碰撞概率与产物分支": "Collision probability and product branches",
    "两项共用的局地光子通量": "Local photon flux shared by both sources",
    "由脉冲能量确定壁面通量": "Wall flux from pulse energy",
    "初值与输运假设": "Initial state and transport assumptions",
    "离子从出生点飞到哪里": "Birth-to-observation ion trajectories",
    "从壁射电子得到开光反鞘场": "Field of wall-emitted electrons",
    "同一批存活离子的格心数目和通量": "Cell density and flux of surviving ions",
    "光解离、分子光电离与电子首碰": "Dissociation, ionization and first impacts",
    "H₂⁺ 转为 H₃⁺ 时的速度": "Velocity at H₂⁺ to H₃⁺ conversion",
    "AB · 开光时的两种分子离子密度": "AB · Illuminated molecular-ion densities",
    "直接出生的分子离子": "Directly born molecular ions",
    "沿法向回溯到出生点": "Tracing normal motion to birth",
    "对出生速度谱求平均": "Averaging the birth velocity spectrum",
    "每秒直接出生多少 H₂⁺": "Direct H₂⁺ production rate",
    "抵达中央柱的入射光": "Light reaching the central column",
    "首次碰撞出生的分子离子": "Molecular ions from first impact",
    "首次碰撞的概率密度": "First-collision probability density",
    "哪些电子方向可达格心": "Electron directions reaching a cell",
    "首碰积分的解析求值": "Analytical first-collision integral",
    "积累离子年龄": "Accumulating ion ages",
    "H₂⁺ 转化为 H₃⁺": "Conversion of H₂⁺ into H₃⁺",
    "开光初值与输运条件": "Turn-on and transport conditions",
    "AB · 开光时两种分子离子的法向速度": "AB · Illuminated molecular velocities",
    "直接光生群的通量": "Flux of direct photoions",
    "受照氢气中的出生率": "Birth rate in illuminated hydrogen",
    "由 H₂⁺ 转化成 H₃⁺": "H₃⁺ from H₂⁺ conversion",
    "带入直接与首碰分量": "Combining direct and impact sources",
    "速度的方向和零密度极限": "Velocity sign and zero-density limit",
    "AB · 开光时的质子密度": "AB · Illuminated proton density",
    "光解离产生的反冲质子": "Protons from photodissociation",
    "两条光解离通道": "Two photodissociation channels",
    "反冲质子的可达时长": "Accessible recoil flight times",
    "两个质子出生谱": "Two proton birth spectra",
    "沿直线轨道回溯出生点": "Tracing straight trajectories to birth",
    "从电子出生到质子产生": "From electron birth to proton production",
    "哪些飞行方向能够抵达": "Accessible flight directions",
    "首次碰撞进入质子通道的概率": "Proton yield at first impact",
    "质子两群共用的光源": "Photon source shared by both groups",
    "入射到掩膜的光子通量": "Photon flux incident on the mask",
    "脉冲初值与质子损失": "Initial state and proton loss",
    "两条直接解离与慢质子源": "Two dissociation channels and slow protons",
    "AB · 共同的出生速度矩": "AB · Shared birth velocity moments",
    "直接光解离质子": "Direct photodissociation protons",
    "能到达观测点的年龄": "Ages reaching the observation point",
    "气相电子首次碰撞出生": "Gas-electron first-impact source",
    "允许的首碰年龄": "Allowed first-collision ages",
    "三个方向的平均定向速度": "Mean drift in three directions",
    "PIC 标量温度": "PIC scalar temperature",
    "TS · 开光质子标量温度": "TS · Illuminated proton temperature",
    "出生动能与慢源热能": "Recoil energy and slow-source heat",
    "反冲群的出生权重": "Birth weights of recoil groups",
    "共同的出生漂移": "Shared birth drift",
    "AB · 开光时质子的法向速度": "AB · Illuminated proton velocity",
    "反冲质子的净通量": "Net recoil-proton flux",
    "反冲群与慢质子的库存": "Recoil and slow-proton inventories",
    "碰撞何时能发生": "When collisions can occur",
    "AB · 开光过渡的电子密度": "AB · Transitional electron density",
    "当地气相背景": "Local gas background",
    "三个直接出生通道": "Three direct production channels",
    "离子的出生可达域": "Accessible ion birth region",
    "从脉冲能量到入射通量": "Incident flux from pulse energy",
    "快电子首次碰撞产生离子": "Ions from fast-electron first impact",
    "首碰分支与可达角": "First-impact branching and angles",
    "比较两种壁射增量": "Two wall-emission increments",
    "无场的壁射密度": "Field-free wall-electron density",
    "自由输运的特征线": "Free-streaming characteristics",
    "半 Maxwell 发射边界": "Half-Maxwellian emission boundary",
    "准稳反鞘候选": "Quasi-steady inverse-sheath candidate",
    "由势形确定局部 y": "Local y from the potential profile",
    "泊松方程与鞘缘条件": "Poisson equation and sheath edge",
    "壁面幅度与鞘缘匹配": "Wall amplitude and edge matching",
    "法向能量与折返速度": "Normal energy and turning speed",
    "过渡期的两个时间尺度": "Two transition timescales",
    "自由飞行的终点": "End of free flight",
    "准稳响应的起点": "Onset of quasi-steady response",
    "TS · 按位置选择电子密度支": "TS · Spatial density-branch selection",
    "形成中的带电层": "Developing charge layer",
    "由未返回的电荷定壁场": "Wall field from unreturned charge",
    "未碰撞、一次与两次碰撞": "Zero, one and two collisions",
    "仍使用 AB 的格心": "Cells retaining the AB branch",
    "H₃⁺ 占总正离子的比例": "H₃⁺ fraction of all positive ions",
    "AB · H₃⁺ 占总正离子的比例": "AB · H₃⁺ fraction",
    "开光时生成多少 H₃⁺": "H₃⁺ produced during illumination",
    "母离子的转化概率": "Parent-ion conversion probability",
    "从年龄求有效累积时间": "Effective accumulation time from age",
    "余辉中的 H₃⁺": "H₃⁺ in the afterglow",
    "从格心库存得到百分数": "Percentage from cell inventories",
    "真空与零占比": "Vacuum and zero fraction",
    "TS · H₃⁺ 占总正离子的比例": "TS · H₃⁺ fraction",
    "各物种打到掩膜上的数通量": "Species-resolved flux onto the mask",
    "AB · 真正打到掩膜的粒子": "AB · Particles reaching the mask",
    "有符号粒子流": "Signed particle flux",
    "电子入射和再发射": "Electron incidence and re-emission",
    "开光吸收壁的 AB 派生式": "AB illuminated absorbing-wall limit",
    "解离产生的质子": "Dissociation protons",
    "H₂⁺ 的存留与 H₃⁺ 的生成": "Surviving H₂⁺ and newly formed H₃⁺",
    "从撞壁事件得到 PIC 通量": "PIC flux from wall-hit events",
    "余辉离子到壁通量": "Afterglow ion flux to the wall",
    "TS · 按物种计数实际进入金属的粒子": "TS · Species collected at the metal",
    "光照期的离子首次撞壁": "First ion hits during illumination",
    "直接抵壁与近壁层补给": "Direct hits and near-wall supply",
    "累计事件的同窗差分": "Windowed differences of cumulative hits",
    "反射、再发射与重复入射": "Reflection, re-emission and repeat hits",
    "逃逸电子的一侧通量": "One-sided escaping electron flux"
};
  const label = node => english() ? (titles[node.label] || node.label) : node.label;
  const rows = new Map(payload.nodes.map(v => [v.id,v]));
  const root = rows.get("root") || payload.nodes[0];
  const lo = Math.min(...payload.nodes.map(v=>v.x)) - 125;
  const top = Math.min(...payload.nodes.map(v=>v.y)) - 50;
  const mapWidth = Math.max(...payload.nodes.map(v=>v.x)) - lo + 125;
  const mapHeight = Math.max(...payload.nodes.map(v=>v.y)) - top + 50;
  const width = 208, height = 54;
  svg.setAttribute("viewBox",[lo,top,mapWidth,mapHeight].join(" "));
  function labelLines(s) {
    if (english()) {
      const words=s.split(/ +/);
      let first=words.shift()||"";
      while(words.length && first.length+words[0].length<26) first+=" "+words.shift();
      const rest=words.join(" ");
      return rest ? [first,rest.length>28?rest.slice(0,27)+"…":rest] : [first];
    }
    const chars=Array.from(s);
    if(chars.length<15)return [s];
    return [chars.slice(0,14).join(""),chars.slice(14,28).join("")+(chars.length>28?"…":"")];
  }
  for (const [from,to] of payload.edges) {
    const a=rows.get(from),b=rows.get(to);
    if (!a||!b)continue;
    const mid=(a.x+b.x)/2;
    svg.append(make("path",{d:"M "+a.x+" "+a.y+" C "+mid+" "+a.y+" "+mid+" "+b.y+" "+b.x+" "+b.y,
                            fill:"none",stroke:"#98aba7","stroke-width":2}));
  }
  const status=frame.querySelector(".l01-read-formula");
  const pane=frame.querySelector(".l01-map-viewport");
  let selected;
  function select(node) {
    selected=node;
    const drawer=frame.querySelector(".l01-node-content");
    drawer.replaceChildren();
    const detail=document.getElementById("orig-"+node.id);
    const title=document.createElement("strong"); title.textContent=label(node);drawer.append(title);
    if (detail && english()) {
      const equation=detail.querySelector(":scope > .l01-old-eq");
      if (equation) drawer.append(equation.cloneNode(true));
    } else if (detail) {
      for (const part of detail.children) {
        if (part.tagName==="SUMMARY"||part.tagName==="DETAILS"||part.classList.contains("l01-old-eq"))continue;
        const clone=part.cloneNode(true);
        clone.querySelectorAll("details").forEach(el=>el.remove());
        drawer.append(clone);
      }
      if (!drawer.querySelector("math")) {
        const eq=detail.querySelector(":scope > .l01-old-eq");
        if(eq)drawer.append(eq.cloneNode(true));
      }
    } else {
      const note=document.createElement("p");note.textContent=english() ? document.querySelector(".ap-lang-en p")?.textContent || label(node) : payload.note;drawer.append(note);
    }
    status.hidden=!detail;status.href=detail?"#"+detail.id:"#";
    svg.querySelectorAll("[aria-pressed]").forEach(el=>el.setAttribute("aria-pressed",String(el.dataset.node===node.id)));
  }
  status.onclick=()=>{const d=document.getElementById("orig-"+selected.id);for(let el=d;el;el=el.parentElement){if(el.tagName==="DETAILS")el.open=true;}};
  for(const v of payload.nodes) {
    const g=make("g",{transform:"translate("+v.x+" "+v.y+")",tabindex:0,role:"button","aria-label":label(v),"aria-pressed":"false"});
    g.dataset.node=v.id;
    g.append(make("rect",{x:-width/2,y:-height/2,width,height,rx:6,fill:v===root?"#204b49":v.branch==="TS"?"#fbefe6":"#edf4f1",stroke:v.branch==="TS"?"#a56236":"#44716c"}));
    g.onclick=()=>select(v);
    g.onkeydown=e=>{if(e.key===" "||e.key==="Enter"){e.preventDefault();select(v);}};
    svg.append(g);
  }
  function switchLanguage() {
    for(const g of svg.querySelectorAll("g[data-node]")) {
      const node=rows.get(g.dataset.node);
      g.setAttribute("aria-label",label(node));
      g.querySelectorAll("text").forEach(el=>el.remove());
      const lines=labelLines(label(node));
      lines.forEach((line,i)=>{
        const t=make("text",{x:0,y:lines.length===1?5:i?17:-5,"text-anchor":"middle",fill:node===root?"white":"#183637","font-size":14});
        t.textContent=line;g.append(t);
      });
    }
    select(selected || root);
  }
  const toolbar = frame.querySelector(".l01-map-bar");
  const zoomIn = toolbar.querySelector(".l01-zoom-in");
  const zoomOut = toolbar.querySelector(".l01-zoom-out");
  const fullscreen = document.createElement("button");
  fullscreen.type = "button";
  fullscreen.className = "l01-fullscreen";
  toolbar.append(fullscreen);
  const hint = document.createElement("span");
  hint.className = "l01-map-hint";
  toolbar.querySelector("strong").after(hint);

  const surface = document.createElement("div");
  surface.className = "l01-map-surface";
  pane.insertBefore(surface, svg);
  surface.append(svg);
  const minZoom = 0.2;
  const maxZoom = 4;
  let zoom = 0.92;
  let dialog;

  function expanded() {
    return document.fullscreenElement === frame || Boolean(dialog?.open);
  }

  function updateControls() {
    const active = expanded();
    hint.textContent = english() ? "Drag to pan · Scroll to zoom" : "拖动平移 · 滚轮缩放";
    fullscreen.textContent = english()
      ? (active ? "Exit fullscreen" : "Fullscreen")
      : (active ? "退出全屏" : "全屏");
    fullscreen.setAttribute("aria-pressed", String(active));
    zoomIn.disabled = zoom >= maxZoom;
    zoomOut.disabled = zoom <= minZoom;
  }

  // Half a viewport of margin lets any node, including an outer leaf, be centered.
  function sizeSurface() {
    const w = pane.clientWidth;
    const h = pane.clientHeight;
    surface.style.width = (mapWidth * zoom + w) + "px";
    surface.style.height = (mapHeight * zoom + h) + "px";
    svg.style.width = (mapWidth * zoom) + "px";
    svg.style.height = (mapHeight * zoom) + "px";
    svg.style.left = (w / 2) + "px";
    svg.style.top = (h / 2) + "px";
  }

  function zoomAt(value, x = pane.clientWidth / 2, y = pane.clientHeight / 2) {
    const next = Math.max(minZoom, Math.min(maxZoom, value));
    if (next === zoom) return;
    // Preserve the point of the map directly below the cursor.
    const dx = x - pane.clientWidth / 2;
    const dy = y - pane.clientHeight / 2;
    const worldX = (pane.scrollLeft + dx) / zoom;
    const worldY = (pane.scrollTop + dy) / zoom;
    zoom = next;
    sizeSurface();
    pane.scrollLeft = worldX * zoom - dx;
    pane.scrollTop = worldY * zoom - dy;
    updateControls();
  }

  function centerRoot() {
    zoom = 0.92;
    sizeSurface();
    pane.scrollLeft = (root.x - lo) * zoom;
    pane.scrollTop = (root.y - top) * zoom;
    updateControls();
  }

  zoomIn.onclick = () => zoomAt(zoom * 1.25);
  zoomOut.onclick = () => zoomAt(zoom / 1.25);
  toolbar.querySelector(".l01-center").onclick = centerRoot;
  pane.addEventListener("wheel", event => {
    if (!event.deltaY) return;
    event.preventDefault();
    const unit = event.deltaMode === 1 ? 16 : event.deltaMode === 2 ? pane.clientHeight : 1;
    const step = Math.max(-0.7, Math.min(0.7, -event.deltaY * unit * 0.002));
    const bounds = pane.getBoundingClientRect();
    zoomAt(zoom * Math.exp(step), event.clientX - bounds.left - pane.clientLeft,
           event.clientY - bounds.top - pane.clientTop);
  }, {passive: false});

  let drag;
  let suppressClick = false;
  pane.addEventListener("pointerdown", event => {
    suppressClick = false;
    if (!event.isPrimary || event.button !== 0 || event.pointerType === "touch") return;
    const bounds = pane.getBoundingClientRect();
    if (event.clientX >= bounds.left + pane.clientLeft + pane.clientWidth ||
        event.clientY >= bounds.top + pane.clientTop + pane.clientHeight) return;
    drag = {id: event.pointerId, x: event.clientX, y: event.clientY,
            left: pane.scrollLeft, top: pane.scrollTop, moved: false};
  });

  window.addEventListener("pointermove", event => {
    if (!drag || event.pointerId !== drag.id) return;
    if (!(event.buttons & 1)) {
      finishDrag();
      return;
    }
    const dx = event.clientX - drag.x;
    const dy = event.clientY - drag.y;
    if (!drag.moved && Math.hypot(dx, dy) < 4) return;
    if (!drag.moved) {
      drag.moved = true;
      pane.setPointerCapture(event.pointerId);
      pane.classList.add("l01-dragging");
    }
    pane.scrollLeft = drag.left - dx;
    pane.scrollTop = drag.top - dy;
  });

  function finishDrag(event) {
    if (!drag || (event?.pointerId !== undefined && event.pointerId !== drag.id)) return;
    suppressClick = drag.moved;
    const id = drag.id;
    drag = null;
    pane.classList.remove("l01-dragging");
    if (pane.hasPointerCapture(id)) pane.releasePointerCapture(id);
  }
  window.addEventListener("pointerup", finishDrag);
  window.addEventListener("pointercancel", finishDrag);
  window.addEventListener("blur", finishDrag);
  pane.addEventListener("lostpointercapture", finishDrag);
  pane.addEventListener("click", event => {
    if (suppressClick && event.detail > 0) {
      event.preventDefault();
      event.stopPropagation();
    }
  }, true);

  // Embedded browsers may decline native fullscreen. A modal then fills the app viewport.
  function openDialog() {
    const marker = document.createComment("derivation map");
    frame.before(marker);
    dialog = document.createElement("dialog");
    dialog.className = "l01-map-dialog";
    dialog.setAttribute("aria-label", english() ? "Derivation map" : "公式推导图");
    document.body.append(dialog);
    dialog.append(frame);
    dialog.addEventListener("close", () => {
      marker.replaceWith(frame);
      dialog.remove();
      dialog = undefined;
      sizeSurface();
      updateControls();
      fullscreen.focus({preventScroll: true});
    }, {once: true});
    dialog.showModal();
    fullscreen.focus({preventScroll: true});
    sizeSurface();
    updateControls();
  }
  async function exitExpanded() {
    if (dialog?.open) {
      const closed = new Promise(resolve => dialog.addEventListener("close", resolve, {once: true}));
      dialog.close();
      await closed;
    } else if (document.fullscreenElement === frame) {
      await document.exitFullscreen();
    }
  }
  fullscreen.addEventListener("click", async () => {
    if (expanded()) {
      await exitExpanded();
      return;
    }
    if (document.fullscreenEnabled && frame.requestFullscreen) {
      try {
        await frame.requestFullscreen();
        return;
      } catch {
        // The host may disallow fullscreen for embedded content.
      }
    }
    openDialog();
  });
  document.addEventListener("fullscreenchange", () => {
    sizeSurface();
    updateControls();
  });
  status.addEventListener("click", async event => {
    if (!expanded()) return;
    event.preventDefault();
    const target = document.getElementById("orig-" + selected.id);
    await exitExpanded();
    if (target) {
      location.hash = target.id;
      target.scrollIntoView();
    }
  });
  new ResizeObserver(sizeSurface).observe(pane);
  new MutationObserver(() => {
    switchLanguage();
    updateControls();
  }).observe(document.documentElement, {attributes: true, attributeFilter: ["data-ap-lang"]});
  centerRoot();
  switchLanguage();
})();

// Contributor: OpenAI Codex 2026-12-01 08:53 +0800
// Contributor: OpenAI Codex 2026-12-01 09:46 +0800
// Contributor: OpenAI Codex 2026-12-01 13:54 +0800

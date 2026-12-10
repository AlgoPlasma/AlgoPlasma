(() => {
  'use strict';
  const $ = id => document.getElementById(id);
  const slides = [...document.querySelectorAll('.lab-slide')];
  const parts = slides.map(slide => [...slide.querySelectorAll('.build-block')]);
  const figure = window.WaveLessonFigure;
  const reduced = matchMedia('(prefers-reduced-motion: reduce)');
  let page = 0, step = 0, language, state, playing = false, frameId, previousTime;
  const section = () => slides[page];
  const scene = () => section().querySelector('.scene');
  const words = (zh,en) => language === 'en' ? en : zh;
  function stop() {
    playing = false;
    cancelAnimationFrame(frameId);
    previousTime = undefined;
  }
  function resetState() {
    stop();
    const kind = scene()?.dataset.kind;
    state = {probeK:16, time:0, energy:2, k:10, omega:kind==='frequency'?4:8,
      gamma:kind==='frequency'?0:-0.3, amplitude:0.5, overlay:false, ...figure?.defaults};
  }
  function syncFigure() {
    const fig = scene();
    if (!fig) return;
    const kind = fig.dataset.kind;
    const units = {energy:'eV', k:'rad/m', probeK:'rad/m', time:'s', omega:'rad/s', gamma:'s⁻¹', amplitude:'V/m'};
    for (const input of section().querySelectorAll('[data-param]')) {
      const key = input.dataset.param;
      if (input.type==='checkbox') {input.checked=state[key];continue;}
      input.value=state[key];
      let display=figure ? figure.valueText(key,state[key],kind) : Number(state[key].toFixed(2))+' '+units[key];
      if (kind==='pressure' && key==='time') display=Math.round(100*state.time/4)+'%';
      if (kind==='field' && key==='time') display=(Math.round(state.time*31/4)*WaveLabModel.dt*1e9).toFixed(1)+' ns';
      const output=section().querySelector('[data-value="'+key+'"]');
      if (output) output.textContent=display;
      input.setAttribute('aria-valuetext',display);
    }
    const motion=section().querySelector('.motion');
    if (motion) {
      motion.textContent=playing?words('暂停','Pause'):words('播放','Play');
      motion.setAttribute('aria-pressed',String(playing));
    }
    const readout=section().querySelector('.reading');
    if (figure) readout.textContent=figure.reading(kind,state,language==='en');
    else if (kind==='dispersion') {
      const w=WaveLabModel.warmOmega(state.k,state.energy)/1e8;
      readout.textContent=words('冷模型 1.0000，温模型 ','Cold 1.0000, warm ')+w.toFixed(4)+'  (10⁸ rad/s)';
    } else if (kind==='pair') {
      const peak=WaveLabPlots.peakAt('pair',state.amplitude,20);
      readout.textContent=words('第二个峰相对第一个峰','Second peak relative to first')+'  '+(peak.db < -40?'≤ −40':peak.db.toFixed(1))+' dB';
    } else if (kind==='overlay') {
      const peak=WaveLabPlots.peakAt('band',1,state.probeK);
      const theory=WaveLabModel.warmOmega(state.probeK,4);
      readout.textContent=peak.db < -40 ? words('这一列低于显示下限。','This column is below the color scale.') :
        words('白圈处的谱峰 ','Peak at the white circle ')+(peak.frequency/1e8).toFixed(4)+' × 10⁸ rad/s';
      if (state.overlay) {
        readout.textContent+=words(' · 理论 ',' · Theory ')+(theory/1e8).toFixed(4)+' × 10⁸ rad/s';
        if (peak.db>=-40) readout.textContent+=words(' · 相差 ',' · Difference ')+(Math.abs(theory-peak.frequency)/WaveLabModel.dw).toFixed(2)+words(' 格',' bins');
      }
    } else if (['frequency','growth','damped'].includes(kind)) {
      readout.textContent='ωᵣ = '+state.omega+' rad/s  ·  γ = '+state.gamma.toFixed(2)+' s⁻¹  ·  A(t) = '+Math.exp(state.gamma*state.time).toFixed(2)+' V/m';
    }
    const canvas=fig.querySelector('canvas');
    canvas.setAttribute('aria-label',fig.querySelector('figcaption .'+language).textContent);
    const supported=!!canvas.getContext('2d');
    fig.querySelector('.canvas-fallback').hidden=supported;
    canvas.hidden=!supported;
    if (supported) (figure || WaveLabPlots).draw(canvas,kind,state);
  }
  function animate(now) {
    if (!playing) return;
    const dt = previousTime===undefined ? 0 : Math.min(0.1,(now-previousTime)/1000);
    previousTime=now;
    state.time=Math.min(4,state.time+dt);
    if (state.time>=4) stop();
    syncFigure();
    if (playing) frameId=requestAnimationFrame(animate);
  }
  function togglePlay() {
    if (!section().querySelector('.motion')) return;
    if (playing) stop();
    else {
      if (state.time>=4) state.time=0;
      playing=true;frameId=requestAnimationFrame(animate);
    }
    syncFigure();
  }
  function bindPreviews() {
    const lesson = $('lesson');
    if (!(Number(lesson.dataset.page) >= 11)) return;
    const links = lesson.querySelectorAll('a.eq-ref[href^="#eq-"], a.source-ref');
    if (!links.length) return;

    const box = document.createElement('div');
    box.className = 'equation-preview';
    box.id = 'equation-preview';
    box.setAttribute('role', 'tooltip');
    box.hidden = true;
    box.innerHTML = '<div class="preview-heading"><span class="preview-title"></span><span class="preview-number"></span></div><div class="preview-body"></div><div class="preview-hint" hidden></div>';
    lesson.append(box);
    const title = box.querySelector('.preview-title');
    const number = box.querySelector('.preview-number');
    const body = box.querySelector('.preview-body');
    const hint = box.querySelector('.preview-hint');
    let anchor, hideTimer, touchLink;

    function close() {
      clearTimeout(hideTimer);
      anchor?.removeAttribute('aria-describedby');
      anchor = null;
      hint.hidden = true;
      box.hidden = true;
    }
    function position() {
      if (!anchor) return;
      const rect = anchor.getBoundingClientRect();
      if (!rect.width || rect.bottom <= 0 || rect.top >= innerHeight) return close();
      const gutter = 12, gap = 6;
      if (body.className === 'citation-text') {
        const room = Math.max(rect.top, innerHeight - rect.bottom) - gutter - gap;
        box.style.maxHeight = Math.max(0, Math.floor(room)) + 'px';
      } else {
        box.style.removeProperty('max-height');
      }
      const left = rect.left + (rect.width - box.offsetWidth) / 2;
      const above = rect.top - gap - box.offsetHeight;
      const top = above >= gutter ? above : rect.bottom + gap;
      box.style.left = Math.max(gutter, Math.min(left, document.documentElement.clientWidth - box.offsetWidth - gutter)) + 'px';
      box.style.top = Math.max(gutter, Math.min(top, innerHeight - box.offsetHeight - gutter)) + 'px';
    }
    function open(link, fromTouch = false) {
      close();
      if (link.classList.contains('source-ref')) {
        const sources = section().querySelector('.slide-sources.is-compact');
        const row = sources && [...sources.querySelectorAll('li')].find(item => item.querySelector('a').href === link.href);
        if (!row) return;
        title.textContent = words('参考文献', 'Reference');
        number.textContent = row.querySelector('.source-number').textContent;
        body.className = 'citation-text';
        body.lang = 'en';
        body.textContent = row.lastElementChild.textContent;
        hint.hidden = !fromTouch;
        if (fromTouch) hint.textContent = words('再次轻点引用可打开原文。', 'Tap the citation again to open the source.');
      } else {
        const row = $(link.hash.slice(1));
        const formula = row?.querySelector('.eq-body');
        if (!formula || row.getClientRects().length) return;
        const copies = section().querySelectorAll('.eq-row a.eq-tag');
        if ([...copies].some(tag => tag.hash === link.hash && tag.getClientRects().length)) return;
        const sourceHeading = row.closest('.lab-slide').querySelector('h1 .' + language);
        title.textContent = words(row.dataset.titleZh, row.dataset.titleEn) || sourceHeading?.textContent || words('公式', 'Equation');
        number.textContent = row.querySelector('.eq-tag').textContent;
        body.className = 'math';
        body.removeAttribute('lang');
        body.replaceChildren(formula.cloneNode(true));
      }
      anchor = link;
      box.hidden = false;
      link.setAttribute('aria-describedby', box.id);
      position();
    }
    function queueClose() {
      clearTimeout(hideTimer);
      hideTimer = setTimeout(() => {
        if (hint.hidden && anchor !== document.activeElement && !anchor?.matches(':hover') && !box.matches(':hover')) close();
      }, 150);
    }
    for (const link of links) {
      link.addEventListener('pointerenter', event => { if (event.pointerType !== 'touch') open(link); });
      link.addEventListener('pointerleave', queueClose);
      link.addEventListener('focus', () => { if (anchor !== link) open(link); });
      if (link.classList.contains('source-ref')) {
        link.addEventListener('pointerdown', event => { touchLink = event.pointerType === 'touch' ? link : null; });
        link.addEventListener('click', event => {
          const tapped = touchLink === link && event.detail !== 0;
          touchLink = null;
          if (!tapped || (anchor === link && !hint.hidden)) return;
          open(link, true);
          if (anchor === link) event.preventDefault();
        });
      }
      link.addEventListener('blur', queueClose);
    }
    document.addEventListener('pointerdown', event => {
      if (anchor && !anchor.contains(event.target) && !box.contains(event.target)) close();
    });
    document.addEventListener('focusin', event => {
      if (anchor && !hint.hidden && event.target !== anchor) close();
    });
    box.addEventListener('pointerenter', () => clearTimeout(hideTimer));
    box.addEventListener('pointerleave', queueClose);
    document.addEventListener('keydown', event => { if (event.key === 'Escape') close(); });
    window.addEventListener('scroll', position, { passive: true });
    window.addEventListener('resize', position);
    return close;
  }
  for (const viewport of document.querySelectorAll('.plot-viewport')) {
    const toggle = viewport.closest('figure').querySelector('.plot-zoom input');
    let drag;

    function releaseDrag() {
      if (drag && viewport.hasPointerCapture(drag.id)) viewport.releasePointerCapture(drag.id);
      drag = null;
      viewport.classList.remove('is-dragging');
    }
    viewport.addEventListener('pointerdown', event => {
      if (!toggle.checked || event.pointerType !== 'mouse' || event.button !== 0 ||
          !event.target.closest('img')) return;
      event.preventDefault();
      viewport.focus({preventScroll: true});
      viewport.setPointerCapture(event.pointerId);
      drag = {id: event.pointerId, x: event.clientX, y: event.clientY,
              left: viewport.scrollLeft, top: viewport.scrollTop};
      viewport.classList.add('is-dragging');
    });
    viewport.addEventListener('pointermove', event => {
      if (!drag || event.pointerId !== drag.id) return;
      viewport.scrollLeft = drag.left + drag.x - event.clientX;
      viewport.scrollTop = drag.top + drag.y - event.clientY;
    });
    viewport.addEventListener('lostpointercapture', releaseDrag);
    window.addEventListener('blur', releaseDrag);
    toggle.addEventListener('change', () => {
      if (!toggle.checked) {
        releaseDrag();
        viewport.scrollTo(0, 0);
      }
    });
  }
  const closePreview = bindPreviews();
  function fitSlideSources() {
    const sources = section().querySelector('.slide-sources');
    if (!sources) return;
    const wasCompact = sources.classList.contains('is-compact');
    sources.classList.remove('is-compact');
    if (!sources.getClientRects().length) return;
    // Compare the complete step at the top of the page, independently of the reader's scroll position.
    const bottom = sources.getBoundingClientRect().bottom + window.scrollY;
    const padding = parseFloat(getComputedStyle(sources.closest('main')).paddingBottom);
    const controls = document.querySelector('footer.controls').offsetHeight;
    const compact = bottom + padding + controls > document.documentElement.clientHeight + 1;
    sources.classList.toggle('is-compact', compact);
    if (wasCompact && !compact) closePreview?.();
  }
  function showPosition(reason,referenceHash) {
    closePreview?.();
    const current=section(), blocks=parts[page];
    slides.forEach((node,i)=>{node.hidden=i!==page;});
    blocks.forEach((block,i)=>{block.hidden=i>step;});
    $('lesson').dataset.slide=page+1;$('lesson').dataset.build=step+1;
    const more=step+1<blocks.length, next=page+1<slides.length;
    $('advance-kind').textContent=more?words('下一步','Next step'):next?words('下一页','Next slide'):words('从头回顾','Replay lesson');
    $('advance-text').textContent=!more && next?slides[page+1].querySelector('h1 .'+language).textContent:'';
    $('back').hidden=page===0 && step===0;
    $('back').textContent=step?words('上一步','Back a step'):words('上一页','Previous slide');
    $('stage-count').textContent=words('幻灯片 ','Slide ')+(page+1)+' / '+slides.length;
    $('build-count').textContent=words('本页 ','Step ')+(step+1)+' / '+blocks.length;
    $('progress').replaceChildren(...blocks.map((_,i)=>{
      const bar=document.createElement('i');bar.classList.toggle('filled',i<=step);return bar;
    }));
    $('status').textContent=$('stage-count').textContent+' · '+$('build-count').textContent;
    const url=new URL(location.href);
    url.searchParams.set('lang',language);
    url.hash=referenceHash || 'slide-'+(page+1)+'-step-'+(step+1);
    try {history.replaceState(null,'',url);} catch (_) {}
    if (reason==='reveal') {
      const block=blocks[step];
      if (!reduced.matches) block.animate([{opacity:0,transform:'translateY(6px)'},{opacity:1,transform:'none'}],{duration:850,easing:'ease-out'});
      const edge=getComputedStyle(document.querySelector('footer')).position==='sticky'
        ? document.querySelector('footer').getBoundingClientRect().top : innerHeight;
      if (block.getBoundingClientRect().bottom>edge) block.scrollIntoView({block:'start'});
    } else if (reason==='page') {
      window.scrollTo(0,0);
      current.querySelector('h1').focus({preventScroll:true});
      if (!reduced.matches) {
        for (const node of current.querySelectorAll('h1,.narration,.build-block:not([hidden])')) {
          node.animate([{opacity:0},{opacity:1}],{duration:700,easing:'ease-out'});
        }
      }
    } else if (reason==='back' || reason==='reset') window.scrollTo(0,0);
    syncFigure();
    fitSlideSources();
  }
  function enter(p,s,reason,referenceHash) {
    const changed=p!==page;
    page=p;step=s;
    if (changed || reason==='reset' || reason==='hash') resetState();
    showPosition(changed?'page':reason,referenceHash);
  }
  function readHash() {
    const target=document.getElementById(location.hash.slice(1));
    if (target?.classList.contains('eq-row')) {
      const p=slides.indexOf(target.closest('.lab-slide'));
      const s=parts[p]?.indexOf(target.closest('.build-block'));
      if (p>=0 && s>=0) {
        enter(p,s,'hash',location.hash);
        target.focus({preventScroll:true});
        target.scrollIntoView({block:'center'});
        return;
      }
    }
    const m=/^#slide-(\d+)(?:-step-(\d+))?$/.exec(location.hash);
    const p=Math.max(0,Math.min(slides.length-1,Number(m?.[1]||1)-1));
    enter(p,Math.max(0,Math.min(parts[p].length-1,Number(m?.[2]||1)-1)),'hash');
  }
  function useLanguage(value,save) {
    language=value==='en'?'en':'zh';
    document.documentElement.lang=words('zh-CN','en');
    if (save) {try{localStorage.setItem('ap-doc-language',language);}catch(_){}}
    PlasmaNavigation.setLanguage(language);
    document.title=$('slide-label').querySelector('.'+language).textContent+' | AlgoPlasma';
    $('language-switch').setAttribute('aria-label',words('选择语言','Select language'));
    document.querySelectorAll('[data-language]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.language===language)));
  }
  $('advance').addEventListener('click',()=>{
    if (step+1<parts[page].length) enter(page,step+1,'reveal');
    else enter((page+1)%slides.length,0,'page');
  });
  $('back').addEventListener('click',()=>{
    if (step>0) enter(page,step-1,'back');
    else if (page>0) enter(page-1,parts[page-1].length-1,'page');
  });
  $('restart-slide').addEventListener('click',()=>enter(page,0,'reset'));
  $('restart-lesson').addEventListener('click',()=>enter(0,0,'reset'));
  for (const button of document.querySelectorAll('[data-language]')) button.addEventListener('click',()=>{
    useLanguage(button.dataset.language,true);showPosition('language',location.hash);
  });
  for (const button of document.querySelectorAll('.motion')) button.addEventListener('click',togglePlay);
  document.addEventListener('input',event=>{
    const key=event.target.dataset.param;
    if (!key) return;
    if (key==='time') stop();
    state[key]=event.target.type==='checkbox'?event.target.checked:Number(event.target.value);
    syncFigure();
  });
  document.addEventListener('keydown',async event=>{
    if (event.ctrlKey || event.altKey || event.metaKey || event.shiftKey || event.repeat || event.target.closest('input,select,textarea,[contenteditable]')) return;
    if (event.key.toLowerCase()==='p') togglePlay();
    if (event.key.toLowerCase()==='f') {
      try {if(document.fullscreenElement) await document.exitFullscreen();else await document.documentElement.requestFullscreen();}
      catch (_) {$('status').textContent=words('当前预览不能全屏。','Fullscreen is unavailable in this view.');}
    }
  });
  reduced.addEventListener('change',()=>{if(reduced.matches){stop();syncFigure();}});
  document.addEventListener('visibilitychange',()=>{if(document.hidden){stop();syncFigure();}});
  const sourceLists = document.querySelectorAll('.slide-sources');
  if (sourceLists.length) {
    const resizeSources = new ResizeObserver(entries => {
      if (entries.some(({target}) => !target.closest('.lab-slide') || section().contains(target))) fitSlideSources();
    });
    for (const list of sourceLists) resizeSources.observe(list.closest('.lab-slide').querySelector('.slide-layout'));
    resizeSources.observe(document.querySelector('footer.controls'));
    resizeSources.observe(document.querySelector('header.masthead'));
    window.addEventListener('resize', fitSlideSources);
  }
  window.addEventListener('hashchange',readHash);
  let initial=new URLSearchParams(location.search).get('lang');
  if (!['zh','en'].includes(initial)) {try {initial=localStorage.getItem('ap-doc-language');}catch(_){}}
  useLanguage(initial,false);
  readHash();
  const resize=new ResizeObserver(entries=>{
    if (entries.some(entry=>entry.target===scene()?.querySelector('canvas'))) syncFigure();
  });
  document.querySelectorAll('canvas').forEach(node=>resize.observe(node));
})();

/* Plasma-wave contribution history (Git author dates; edit time includes timezone).
 * 2026-11-19 15:26 +08:00 | Yinjian Zhao | git b9e33596c00f
 * 2026-11-19 16:28 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-04 10:13 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-04 13:53 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-07 09:09 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-07 09:20 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-08 09:19 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-08 12:45 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 * 2026-12-10 13:33 +08:00 | Yinjian Zhao | edit (Codex-assisted)
 */

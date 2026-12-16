// Hair We Go! v5.1 — increased falling-hair challenge; C++ gameplay core.
// If compiled files aren't present, a local JavaScript preview is used (clearly marked).
(() => {
  'use strict';
  const $ = id => document.getElementById(id);
  const svg = $('head'), arena = $('arena'), hairLayer = $('hairLayer'), fallLayer = $('fallLayer');
  const NS = 'http://www.w3.org/2000/svg';
  const polygon = [[222,427],[226,384],[241,359],[268,334],[294,314],[331,295],[368,283],[407,278],[450,287],[484,305],[517,328],[545,360],[566,394],[577,435],[576,459],[562,470],[538,467],[505,454],[468,434],[431,426],[400,429],[360,440],[327,460],[291,477],[251,482],[224,472]];

  const LOSS_INTERVAL=1.2, INITIAL_GRACE=3, PHASE_GRACE=1;
  class PreviewGame {
    constructor() { this.rev=0; this.reset(); }
    reset() { this.hairs=[];this.clicks=[];this.drops=[];this.left=60;this.elapsed=0;this.phaseStarted=0;this.slow=0;this.state=0;this.phaseIndex=0;this.nextId=1;this.planted=0;this.lost=0;this.seq=0;this.eventKind=0;this.eventCount=0;this.rev++; }
    start() { this.reset(); this.state=1; }
    count() { return this.hairs.length; }
    id(i) { return this.hairs[i]?.id ?? -1; }
    x(i) { return this.hairs[i]?.x ?? -1; }
    y(i) { return this.hairs[i]?.y ?? -1; }
    revision() { return this.rev; }
    recent() { return this.clicks.length; }
    goal() { return [6,8,10,12][this.phaseIndex]; }
    phase() { return this.phaseIndex; }
    grace() { return this.elapsed < INITIAL_GRACE || this.elapsed-this.phaseStarted < PHASE_GRACE; }
    slowWarning() { return this.state === 1 && !this.grace() && this.recent() < this.goal(); }
    slowProgress() { return Math.min(1,this.slow/LOSS_INTERVAL); }
    totalPlanted() { return this.planted; }
    totalDropped() { return this.lost; }
    dropCount() { return this.drops.length; }
    dropX(i) { return this.drops[i]?.x ?? -1; }
    dropY(i) { return this.drops[i]?.y ?? -1; }
    clearDrops() { this.drops=[]; }
    eventSequence() { return this.seq; }
    eventType() { return this.eventKind; }
    eventLoss() { return this.eventCount; }
    valid(x,y) {
      if(!Number.isFinite(x)||!Number.isFinite(y))return false;
      let inside=false;
      for(let i=0,j=polygon.length-1;i<polygon.length;j=i++){
        const [xi,yi]=polygon[i], [xj,yj]=polygon[j];
        if((yi>y)!==(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;
      }
      return inside;
    }
    removeAt(i) { const [h]=this.hairs.splice(i,1);if(!h)return;this.drops.push({x:h.x,y:h.y});this.lost++;this.rev++; }
    slowPenalty() {
      let removed=0;
      for(let i=0;i<5+this.phaseIndex&&this.hairs.length;i++){
        const index=(this.lost*17+this.hairs.length*5)%this.hairs.length;
        this.removeAt(index);removed++;
      }
      if(removed){this.seq++;this.eventKind=1;this.eventCount=removed;}
    }
    plant(x,y) {
      if(this.state!==1||!this.valid(x,y))return 0;
      this.hairs.push({id:this.nextId++,x,y});this.clicks.push(this.elapsed);this.planted++;this.rev++;
      // No repeated-position / density penalty in v5.
      return 1;
    }
    tick(dt) {
      if(this.state!==1||!Number.isFinite(dt)||dt<=0)return;
      while(dt>1e-9&&this.state===1){
        const step=Math.min(.1,dt);dt-=step;this.elapsed+=step;this.left=Math.max(0,60-this.elapsed);
        this.clicks=this.clicks.filter(t=>t>this.elapsed-4);
        if(this.left<=1e-9){this.left=0;this.state=2;break;}
        const phase=this.left>45.0000001?0:this.left>30.0000001?1:this.left>15.0000001?2:3;
        if(phase!==this.phaseIndex){this.phaseIndex=phase;this.phaseStarted=this.elapsed;this.slow=0;}
        if(this.grace()){this.slow=0;}
        else if(this.recent()<this.goal()){
          this.slow+=step;
          if(this.slow>=LOSS_INTERVAL-1e-7){this.slow-=LOSS_INTERVAL;this.slowPenalty();}
        }else this.slow=0;
      }
    }
  }
  let logic=new PreviewGame(),lastFrame=0,lastRevision=-1,lastSequence=0,finished=false;
  const strands=new Map();let toastTimer;
  const rand=(n,s)=>{const x=Math.sin(n*91.71+s*173.17)*43758.5453;return x-Math.floor(x);};
  const fmt=n=>n.toFixed(2);
  function hairShape(x,y,id){
    // The click point is always the root. Thickness is constant across ALL hairs.
    // Length, local flow, direction and curvature vary deterministically per hair ID.
    const length=22+rand(id,1)*52;
    const flow=Math.max(-1,Math.min(1,(x-398)/195));
    const angle=flow*.36+(rand(id,2)-.5)*1.75;
    const side=Math.sin(angle)*length*.85;
    const bend=(rand(id,3)-.5)*length*.8;
    const endX=x+side, endY=y-length*(.76+.2*rand(id,4));
    const c1x=x+side*.24+bend*.42;
    const c1y=y-length*.35;
    const c2x=x+side*.76-bend*.58;
    const c2y=y-length*.76;
    return `M${fmt(x)} ${fmt(y)} C${fmt(c1x)} ${fmt(c1y)} ${fmt(c2x)} ${fmt(c2y)} ${fmt(endX)} ${fmt(endY)}`;
  }
  function createHair(x,y,id){
    const p=document.createElementNS(NS,'path');
    p.setAttribute('d',hairShape(x,y,id));
    p.setAttribute('stroke','#292020');
    p.setAttribute('stroke-width','2.5');
    p.setAttribute('stroke-linecap','round');
    p.setAttribute('fill','none');
    p.style.pointerEvents='none';
    return p;
  }
  function syncHair(){
    const rev=logic.revision();if(rev===lastRevision)return;
    const keep=new Set();
    for(let i=0;i<logic.count();i++){
      const id=logic.id(i);keep.add(id);
      if(!strands.has(id)){
        const p=createHair(logic.x(i),logic.y(i),id);strands.set(id,p);hairLayer.appendChild(p);
        if(!matchMedia('(prefers-reduced-motion: reduce)').matches) p.animate([{opacity:0},{opacity:1}],{duration:135,easing:'ease-out'});
      }
    }
    for(const [id,p] of strands){if(!keep.has(id)){p.remove();strands.delete(id);}}
    lastRevision=rev;
  }
  function animateDrop(x,y,id){
    const p=createHair(x,y,id);fallLayer.appendChild(p);
    if(matchMedia('(prefers-reduced-motion: reduce)').matches){p.remove();return;}
    const shift=(id%2?1:-1)*(55+(id*23)%63);
    const a=p.animate([{transform:'translate(0px,0px) rotate(0deg)',opacity:1},{transform:`translate(${shift}px,370px) rotate(${id%2?90:-90}deg)`,opacity:0}],{duration:640,easing:'ease-in',fill:'forwards'});
    a.finished.then(()=>p.remove()).catch(()=>p.remove());
  }
  function consumeDrops(){const n=logic.dropCount();for(let i=0;i<n;i++)animateDrop(logic.dropX(i),logic.dropY(i),i+logic.eventSequence()*13);if(n)logic.clearDrops();}
  function toast(message){$('toast').textContent=message;$('toast').classList.add('show');clearTimeout(toastTimer);toastTimer=setTimeout(()=>$('toast').classList.remove('show'),1100);}
  function render(){
    const left=Math.max(0,logic.left),state=logic.state;
    $('count').textContent=logic.count();
    $('clock').textContent=`${left.toFixed(1)} 秒`;
    $('timeBar').style.width=(left/60*100)+'%';
    arena.classList.toggle('critical',state===1&&left<=15);
    arena.classList.toggle('low-speed',state===1&&logic.slowWarning()&&left>15);
    syncHair();consumeDrops();
    if(logic.eventSequence()!==lastSequence){lastSequence=logic.eventSequence();toast(`速度不足，掉落 ${logic.eventLoss()} 根`);}
    if(state===2&&!finished){finished=true;$('finalCount').textContent=logic.count();$('overlay').classList.add('show');}
  }
  function clearView(){strands.clear();hairLayer.replaceChildren();fallLayer.replaceChildren();lastRevision=-1;lastSequence=0;finished=false;$('overlay').classList.remove('show');$('toast').classList.remove('show');document.querySelectorAll('.pop').forEach(p=>p.remove());}
  function start(){logic.start();clearView();arena.classList.add('playing');$('start').textContent='重新開始';render();}
  function reset(){logic.reset();clearView();arena.classList.remove('playing','critical','low-speed');$('start').textContent='▶ 開始挑戰';render();}
  function click(e){
    if(logic.state!==1)return;
    e.preventDefault();
    const pt=svg.createSVGPoint();pt.x=e.clientX;pt.y=e.clientY;
    const ctm=svg.getScreenCTM();if(!ctm)return;
    const p=pt.matrixTransform(ctm.inverse());
    if(logic.plant(p.x,p.y)){
      render();
      const pop=document.createElement('div');pop.className='pop';pop.textContent='+1';
      const r=arena.getBoundingClientRect();pop.style.left=(e.clientX-r.left)+'px';pop.style.top=(e.clientY-r.top)+'px';arena.appendChild(pop);
      setTimeout(()=>pop.remove(),550);
    }
  }
  svg.addEventListener('pointerdown',click);
  $('start').addEventListener('click',start);$('again').addEventListener('click',start);$('reset').addEventListener('click',reset);
  function frame(t){if(lastFrame)logic.tick((t-lastFrame)/1000);lastFrame=t;render();requestAnimationFrame(frame);}
  requestAnimationFrame(frame);
  function useWasm(mod){
    const c=(name,r,a)=>mod.cwrap(name,r,a);
    const f={
      start:c('game_start',null,[]),reset:c('game_reset',null,[]),tick:c('game_tick',null,['number']),
      plant:c('game_plant','number',['number','number']),count:c('game_count','number',[]),
      left:c('game_time_left','number',[]),state:c('game_status','number',[]),
      id:c('game_hair_id','number',['number']),x:c('game_hair_x','number',['number']),y:c('game_hair_y','number',['number']),
      revision:c('game_revision','number',[]),recent:c('game_recent_clicks','number',[]),goal:c('game_required_clicks','number',[]),
      phase:c('game_phase','number',[]),grace:c('game_in_grace','number',[]),
      slowWarning:c('game_slow_warning','number',[]),slowProgress:c('game_slow_progress','number',[]),
      totalPlanted:c('game_total_planted','number',[]),totalDropped:c('game_total_dropped','number',[]),
      dropCount:c('game_dropped_count','number',[]),dropX:c('game_dropped_x','number',['number']),dropY:c('game_dropped_y','number',['number']),
      clearDrops:c('game_clear_drops',null,[]),eventSequence:c('game_event_sequence','number',[]),
      eventType:c('game_event_type','number',[]),eventLoss:c('game_event_loss','number',[])
    };
    logic={
      start:f.start,reset:f.reset,tick:f.tick,plant:f.plant,count:f.count,id:f.id,x:f.x,y:f.y,
      revision:f.revision,recent:f.recent,goal:f.goal,phase:f.phase,grace:f.grace,
      slowWarning:f.slowWarning,slowProgress:f.slowProgress,totalPlanted:f.totalPlanted,totalDropped:f.totalDropped,
      dropCount:f.dropCount,dropX:f.dropX,dropY:f.dropY,clearDrops:f.clearDrops,
      eventSequence:f.eventSequence,eventType:f.eventType,eventLoss:f.eventLoss,
      get left(){return f.left();},get state(){return f.state();}
    };
    $('engine').textContent='C++ / WebAssembly';$('start').disabled=false;reset();
  }
  if(typeof createHairGameModule==='function'){
    $('start').disabled=true;$('engine').textContent='載入 C++…';
    createHairGameModule().then(useWasm).catch(e=>{console.error(e);$('engine').textContent='JavaScript 預覽（非 C++）';$('start').disabled=false;});
  }else $('engine').textContent='JavaScript 預覽（非 C++）';
})();

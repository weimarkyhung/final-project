// Hair We Go! v8 HD — 20 user-provided hair stages, registered to one canvas.
// C++ computes rules and scores; JavaScript only handles interaction/graphics.
(() => {
  'use strict';
  const $ = id => document.getElementById(id);
  const svg=$('head'), arena=$('arena'), sparkLayer=$('sparkLayer'), NS='http://www.w3.org/2000/svg';
  const polygon=[[222,427],[226,384],[241,359],[268,334],[294,314],[331,295],[368,283],[407,278],[450,287],[484,305],[517,328],[545,360],[566,394],[577,435],[576,459],[562,470],[538,467],[505,454],[468,434],[431,426],[400,429],[360,440],[327,460],[291,477],[251,482],[224,472]];
  const tiers=[0,10,30,50,100,150,200,300,400,500,600,700,800,900,1000,1500,2000,3000,3500,4000,4500];
  const stagePath=n=>'assets/stage_'+String(n).padStart(4,'0')+'.webp?v=8hd';
  for(const n of tiers){const image=new Image();image.src=stagePath(n);} // cache stages
  const clamp=(v,min,max)=>Math.max(min,Math.min(max,v));
  function valid(x,y){let inside=false;for(let i=0,j=polygon.length-1;i<polygon.length;j=i++){
    const [xi,yi]=polygon[i], [xj,yj]=polygon[j];
    if((yi>y)!==(yj>y) && x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;
  }return inside;}
  class PreviewGame {
    constructor(){this.reset();}
    reset(){this.hairs=[];this.clicks=[];this.drops=[];this.left=60;this.elapsed=0;this.state=0;this.nextCheck=21;this.nextId=1;this.rev=(this.rev||0)+1;this.planted=0;this.lost=0;this.serial=0;this.lastLoss=0;this.seed=12345;}
    start(){this.reset();this.state=1;}
    rng(){this.seed=(Math.imul(this.seed,1664525)+1013904223)>>>0;return this.seed/4294967296;}
    goalAt(t){return t<20?0:t<40?4:t<50?5:6;}
    goal(){return this.goalAt(this.elapsed);}
    phase(){return this.elapsed<20?0:this.elapsed<40?1:this.elapsed<50?2:3;}
    grace(){return this.elapsed<20?1:0;}
    recent(){return this.clicks.filter(t=>t>=this.elapsed-1 && t<=this.elapsed+1e-7).length;}
    slowWarning(){return this.state===1&&this.goal()>0&&this.recent()<this.goal();}
    slowProgress(){return this.elapsed-Math.floor(this.elapsed);}
    plant(x,y){if(this.state!==1||!valid(x,y))return 0;
      for(let i=0;i<10;i++){
        let hx=x,hy=y;
        for(let tries=0;tries<12;tries++){
          const a=this.rng()*Math.PI*2,r=6+Math.sqrt(this.rng())*22;
          const px=x+Math.cos(a)*r,py=y+Math.sin(a)*r;
          if(valid(px,py)){hx=px;hy=py;break;}
        }
        this.hairs.push({id:this.nextId++,x:hx,y:hy});
      }
      this.clicks.push(this.elapsed);this.planted+=10;this.rev++;return 1;
    }
    count(){return this.hairs.length;}
    id(i){return this.hairs[i]?.id??-1;}
    x(i){return this.hairs[i]?.x??-1;}
    y(i){return this.hairs[i]?.y??-1;}
    revision(){return this.rev;}
    totalPlanted(){return this.planted;}
    totalDropped(){return this.lost;}
    dropCount(){return this.drops.length;}
    dropX(i){return this.drops[i]?.x??-1;}
    dropY(i){return this.drops[i]?.y??-1;}
    clearDrops(){this.drops=[];}
    eventSequence(){return this.serial;}
    eventType(){return 1;}
    eventLoss(){return this.lastLoss;}
    removeThirty(){let removed=0;for(let i=0;i<30&&this.hairs.length;i++){
      const k=Math.floor(this.rng()*this.hairs.length);
      this.drops.push({x:this.hairs[k].x,y:this.hairs[k].y});
      this.hairs[k]=this.hairs[this.hairs.length-1];this.hairs.pop();removed++;
    }
    if(removed){this.lost+=removed;this.rev++;this.serial++;this.lastLoss=removed;}
    }
    tick(dt){if(this.state!==1||!Number.isFinite(dt)||dt<=0)return;
      const target=Math.min(60,this.elapsed+dt);
      while(this.nextCheck<=60 && target>=this.nextCheck-1e-9){
        const start=this.nextCheck-1,need=this.goalAt(start);
        const hits=this.clicks.filter(t=>t>=start&&t<this.nextCheck).length;
        if(need>0&&hits<need)this.removeThirty();
        this.nextCheck++;
      }
      this.elapsed=target;this.left=Math.max(0,60-this.elapsed);
      this.clicks=this.clicks.filter(t=>t>=this.elapsed-2);
      if(this.left<1e-9){this.left=0;this.state=2;}
    }
  }
  let logic=new PreviewGame(), lastT=0, lastEvent=0, isFinished=false, lastArtCount=-1;
  let toastTimer;
  function toast(s){const e=$('toast');e.textContent=s;e.classList.add('show');clearTimeout(toastTimer);toastTimer=setTimeout(()=>e.classList.remove('show'),800);}
  function updateArt(n){
    if(lastArtCount===n)return;lastArtCount=n;
    let j=0;while(j+1<tiers.length&&n>=tiers[j+1])j++;
    const bottom=tiers[j],top=tiers[Math.min(j+1,tiers.length-1)];
    const opacity=top===bottom?0:clamp((n-bottom)/(top-bottom),0,1);
    const a=$('stageBase'),b=$('stageBlend');
    const aPath=stagePath(bottom),bPath=stagePath(top);
    if(a.getAttribute('href')!==aPath)a.setAttribute('href',aPath);
    if(b.getAttribute('href')!==bPath)b.setAttribute('href',bPath);
    b.setAttribute('opacity',String(opacity));
  }
  function popText(s,x,y){const p=document.createElement('div');p.className='pop';p.textContent=s;
    const rect=arena.getBoundingClientRect();p.style.left=(x-rect.left)+'px';p.style.top=(y-rect.top)+'px';
    arena.appendChild(p);setTimeout(()=>p.remove(),520);
  }
  function burstAt(x,y){
    // Ten temporary strokes around actual C++-generated roots. Art then blends between stage illustrations.
    const first=logic.count()-10;
    for(let i=first;i<logic.count();i++){
      const hx=logic.x(i),hy=logic.y(i),id=logic.id(i);
      const sway=Math.sin(id*6.2)*12, len=12+(id%5)*4;
      const p=document.createElementNS(NS,'path');
      p.setAttribute('d',`M ${hx.toFixed(2)} ${hy.toFixed(2)} q ${sway.toFixed(2)} ${(-len*.8).toFixed(2)} ${(sway*.7).toFixed(2)} ${(-len).toFixed(2)}`);
      p.setAttribute('stroke','#261519');p.setAttribute('stroke-width','2.2');p.setAttribute('fill','none');p.setAttribute('stroke-linecap','round');
      sparkLayer.appendChild(p);
      if(!window.matchMedia('(prefers-reduced-motion: reduce)').matches){
        const anim=p.animate([{opacity:.95},{opacity:0}],{duration:540,easing:'ease-out'});
        anim.finished.then(()=>p.remove()).catch(()=>p.remove());
      }else setTimeout(()=>p.remove(),200);
    }
  }
  function showFalling(){
    const n=logic.dropCount();
    // Keep the graphic effect lightweight even though exactly 30 real hairs are removed by C++.
    for(let i=0;i<Math.min(n,9);i++){
      const x=logic.dropX(i),y=logic.dropY(i);
      const p=document.createElementNS(NS,'path');
      p.setAttribute('d',`M ${x} ${y} q ${i%2?9:-9} -15 ${i%2?14:-14} -27`);
      p.setAttribute('fill','none');p.setAttribute('stroke','#201319');p.setAttribute('stroke-width','2');
      sparkLayer.appendChild(p);
      if(!window.matchMedia('(prefers-reduced-motion: reduce)').matches){
        const anim=p.animate([{opacity:1,transform:'translateY(0px)'},{opacity:0,transform:'translateY(180px)'}],{duration:780,fill:'forwards'});
        anim.finished.then(()=>p.remove()).catch(()=>p.remove());
      }else p.remove();
    }
    if(n)logic.clearDrops();
  }
  function render(){
    const n=logic.count(), left=Math.max(0,logic.left);
    $('count').textContent=n.toLocaleString('zh-TW');
    $('clock').textContent=left.toFixed(1)+' 秒';
    $('timeBar').style.width=(left/60*100)+'%';
    arena.classList.toggle('low-speed',logic.state===1&&logic.slowWarning());
    updateArt(n);showFalling();
    if(logic.eventSequence()!==lastEvent){lastEvent=logic.eventSequence();toast(`速度不足 −${logic.eventLoss()} 根`);}
    if(logic.state===2&&!isFinished){
      isFinished=true;
      $('finalCount').textContent=n.toLocaleString('zh-TW')+' 根';
      $('finalDetails').textContent=`累計植入 ${logic.totalPlanted().toLocaleString('zh-TW')} 根・掉落 ${logic.totalDropped().toLocaleString('zh-TW')} 根`;
      $('overlay').classList.add('show');
    }
  }
  function clearView(){sparkLayer.replaceChildren();document.querySelectorAll('.pop').forEach(p=>p.remove());lastArtCount=-1;lastEvent=0;isFinished=false;$('overlay').classList.remove('show');$('toast').classList.remove('show');}
  function start(){logic.start();clearView();arena.classList.add('playing');$('start').textContent='重新開始';render();}
  function reset(){logic.reset();clearView();arena.classList.remove('playing','low-speed');$('start').textContent='▶ 開始挑戰';render();}
  function click(e){if(logic.state!==1)return;e.preventDefault();
    const p=svg.createSVGPoint();p.x=e.clientX;p.y=e.clientY;
    const matrix=svg.getScreenCTM();if(!matrix)return;
    const point=p.matrixTransform(matrix.inverse());
    if(logic.plant(point.x,point.y)){burstAt(point.x,point.y);popText('+10',e.clientX,e.clientY);render();}
  }
  svg.addEventListener('pointerdown',click);
  $('start').addEventListener('click',start);$('reset').addEventListener('click',reset);$('again').addEventListener('click',start);
  function frame(now){if(lastT)logic.tick((now-lastT)/1000);lastT=now;render();requestAnimationFrame(frame);}requestAnimationFrame(frame);
  function useWasm(mod){
    const c=(name,ret,args)=>mod.cwrap(name,ret,args);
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
    createHairGameModule().then(useWasm).catch(err=>{console.error(err);$('engine').textContent='JavaScript 預覽模式（非 C++）';$('start').disabled=false;});
  }else $('engine').textContent='JavaScript 預覽模式（非 C++）';
})();

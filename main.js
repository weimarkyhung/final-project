// Hair We Go! v8 HD — uses the original index.html and artwork.
(() => {
  'use strict';
  const $ = id => document.getElementById(id);
  const svg=$('head'), arena=$('arena'), sparkLayer=$('sparkLayer'), NS='http://www.w3.org/2000/svg';
  const polygon=[[222,427],[226,384],[241,359],[268,334],[294,314],[331,295],[368,283],[407,278],[450,287],[484,305],[517,328],[545,360],[566,394],[577,435],[576,459],[562,470],[538,467],[505,454],[468,434],[431,426],[400,429],[360,440],[327,460],[291,477],[251,482],[224,472]];
  const tiers=[0,10,30,50,100,150,200,300,400,500,600,700,800,900,1000,1500,2000,3000,3500,4000,4500];
  const stagePath=n=>'assets/stage_'+String(n).padStart(4,'0')+'.webp?v=8hd';
  for(const n of tiers){const image=new Image();image.src=stagePath(n);}
  const clamp=(v,min,max)=>Math.max(min,Math.min(max,v));
  function valid(x,y){let inside=false;for(let i=0,j=polygon.length-1;i<polygon.length;j=i++){
    const [xi,yi]=polygon[i], [xj,yj]=polygon[j];
    if((yi>y)!==(yj>y) && x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;
  }return inside;}

  // Only used when the WebAssembly module is unavailable.
  class PreviewGame {
    constructor(){this.reset();}
    reset(){
      this.hairs=[];this.hits=0;this.drops=[];this.left=60;this.elapsed=0;
      this.state=0;this.second=0;this.nextId=1;this.planted=0;this.lost=0;
      this.serial=0;this.lastLoss=0;this.seed=12345;
    }
    start(){this.reset();this.state=1;}
    rng(){this.seed=(Math.imul(this.seed,1664525)+1013904223)>>>0;return this.seed/4294967296;}
    goalAt(t){return t<20?0:t<40?4:t<50?5:7;}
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
      this.hits++;this.planted+=10;return 1;
    }
    count(){return this.hairs.length;}
    id(i){return this.hairs[i]?.id??-1;}
    x(i){return this.hairs[i]?.x??-1;}
    y(i){return this.hairs[i]?.y??-1;}
    totalPlanted(){return this.planted;}
    totalDropped(){return this.lost;}
    dropCount(){return this.drops.length;}
    dropX(i){return this.drops[i]?.x??-1;}
    dropY(i){return this.drops[i]?.y??-1;}
    clearDrops(){this.drops=[];}
    eventSequence(){return this.serial;}
    eventLoss(){return this.lastLoss;}
    removeHairs(limit){
      let removed=0;
      while(removed<limit&&this.hairs.length){
        const k=Math.floor(this.rng()*this.hairs.length);
        this.drops.push(this.hairs[k]);
        this.hairs[k]=this.hairs[this.hairs.length-1];this.hairs.pop();removed++;
      }
      if(removed){this.lost+=removed;this.serial++;this.lastLoss=removed;}
    }
    tick(dt){
      if(this.state!==1||!Number.isFinite(dt)||dt<=0)return;
      this.elapsed=Math.min(60,this.elapsed+dt);
      if(Math.abs(this.elapsed-Math.round(this.elapsed))<1e-9)this.elapsed=Math.round(this.elapsed);
      while(this.second+1<=this.elapsed){
        if(this.hits<this.goalAt(this.second))this.removeHairs(this.second>=50?50:30);
        this.second++;this.hits=0;
      }
      this.left=60-this.elapsed;
      if(this.left===0)this.state=2;
    }
  }

  // Add one compact row only inside the existing results card.
  // Reference speeds (km/h), rounded from Texas Parks and Wildlife:
  // https://tpwd.texas.gov/publications/nonpwdpubs/young_naturalist/animals/animal_speeds/
  const animals=[
    ['🐢 烏龜',0.16],['🐿️ 松鼠',18],['🦇 蝙蝠',23],['🐘 大象',40],
    ['🐻 灰熊',52],['🐇 長耳野兔',68],['🐎 馬',76],['🦌 叉角羚',92],['🐆 獵豹',108]
  ];
  function showSpeed(){
    // The game plants ten roots per valid click. Losses never reduce this total.
    const clicks=logic.totalPlanted()/10;
    const cps=clicks/60;
    const kmh=cps*4*3.6;
    const nearest=animals.reduce((a,b)=>Math.abs(b[1]-kmh)<Math.abs(a[1]-kmh)?b:a);
    let box=$('speedResult');
    if(!box){
      box=document.createElement('div');
      box.id='speedResult';
      box.style.cssText='border-top:1px solid #ffd98740;padding-top:8px;color:var(--gold);font-size:17px;font-weight:850';
      $('finalDetails').after(box);
    }
    box.textContent=clicks?nearest[0]+'級手速 · '+kmh.toFixed(1)+' km/h':'💤 本局沒有有效點擊';
    const detail=document.createElement('small');
    detail.style.cssText='font-weight:500;margin:3px 0 10px';
    detail.textContent='有效點擊 '+clicks+' 次 · 平均 '+cps.toFixed(2)+' 次／秒';
    if(clicks){
      detail.append(document.createElement('br'),'遊戲換算每次 4 公尺 · 參考時速約 '+nearest[1]+' km/h');
    }
    box.append(detail);
    $('again').focus({preventScroll:true});
    const card=$('finalDetails').parentElement;
    card.scrollTop=0;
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
    updateArt(n);showFalling();
    if(logic.eventSequence()!==lastEvent){
      lastEvent=logic.eventSequence();toast('掉落 −'+logic.eventLoss()+' 根');
    }
    if(logic.state===2&&!isFinished){
      isFinished=true;
      arena.classList.remove('playing');
      $('finalCount').textContent=n.toLocaleString('zh-TW')+' 根';
      $('finalDetails').textContent='累計植入 '+logic.totalPlanted().toLocaleString('zh-TW')+' 根・掉落 '+logic.totalDropped().toLocaleString('zh-TW')+' 根';
      $('overlay').classList.add('show');
      showSpeed();
    }
  }
  function clearView(){
    sparkLayer.replaceChildren();document.querySelectorAll('.pop').forEach(p=>p.remove());
    lastArtCount=-1;lastEvent=0;isFinished=false;
    $('overlay').classList.remove('show');$('toast').classList.remove('show');
    clearTimeout(toastTimer);
  }
  function start(){
    logic.start();clearView();arena.classList.add('playing');
    $('start').textContent='重新開始';lastT=performance.now();render();
  }
  function reset(){
    logic.reset();clearView();arena.classList.remove('playing','low-speed');
    $('start').textContent='▶ 開始挑戰';render();
  }
  // Use a shared clock so clicks on a second boundary enter the correct interval.
  function advance(){
    const now=performance.now();
    logic.tick((now-lastT)/1000);lastT=now;
  }
  function click(e){
    if(logic.state!==1)return;
    e.preventDefault();advance();
    if(logic.state!==1){render();return;}
    const p=svg.createSVGPoint();p.x=e.clientX;p.y=e.clientY;
    const matrix=svg.getScreenCTM();if(!matrix)return;
    const point=p.matrixTransform(matrix.inverse());
    if(logic.plant(point.x,point.y)){burstAt(point.x,point.y);popText('+10',e.clientX,e.clientY);}
    render();
  }
  svg.addEventListener('pointerdown',click);
  $('start').addEventListener('click',start);
  $('reset').addEventListener('click',reset);
  $('again').addEventListener('click',start);
  function frame(){
    if(logic.state===1){advance();render();}
    requestAnimationFrame(frame);
  }
  requestAnimationFrame(frame);
  function useWasm(mod){
    const c=(name,ret,args)=>mod.cwrap(name,ret,args);
    const state=c('game_status','number',[]),left=c('game_time_left','number',[]);
    logic={
      start:c('game_start',null,[]),reset:c('game_reset',null,[]),tick:c('game_tick',null,['number']),
      plant:c('game_plant','number',['number','number']),count:c('game_count','number',[]),
      id:c('game_hair_id','number',['number']),x:c('game_hair_x','number',['number']),y:c('game_hair_y','number',['number']),
      totalPlanted:c('game_total_planted','number',[]),totalDropped:c('game_total_dropped','number',[]),
      dropCount:c('game_dropped_count','number',[]),dropX:c('game_dropped_x','number',['number']),dropY:c('game_dropped_y','number',['number']),
      clearDrops:c('game_clear_drops',null,[]),eventSequence:c('game_event_sequence','number',[]),
      eventLoss:c('game_event_loss','number',[]),
      get left(){return left();},get state(){return state();}
    };
    $('engine').textContent='C++ / WebAssembly';$('start').disabled=false;reset();
  }
  if(typeof createHairGameModule==='function'){
    $('start').disabled=true;$('engine').textContent='載入 C++…';
    createHairGameModule().then(useWasm).catch(err=>{
      console.error(err);logic=new PreviewGame();reset();
      $('engine').textContent='JavaScript 預覽模式（非 C++）';$('start').disabled=false;
    });
  }else $('engine').textContent='JavaScript 預覽模式（非 C++）';
})();

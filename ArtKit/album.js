'use strict';
(() => {
  const $ = id => document.getElementById(id);
  const atlas = window.POST_ATLAS;
  const warn = message => { $('warning').hidden = false; $('warning').textContent = message; };
  if (!atlas) {
    warn('没有读到清单。请完整解压 ArtKit，把 atlas.js 留在本页旁边。');
    return;
  }
  const pages = ['motion', 'postcards', 'covers', 'files'];
  const labels = ['主封面', '横幅', '小横幅', '竖幅', '库封面', '山谷长卷', '透明标志'];
  const covers = atlas.images.filter(a => a.file.startsWith('covers/'));
  const names = ['栈桥', '车厢', '透明'];
  const actions = [...atlas.poses, '骑车'];
  const notes = [
    '帽檐和肩膀随呼吸上下移动。留意尾巴梢，它落下的时间稍晚一些。',
    '两脚轮流落地。看小栗的邮包，它和向前迈的那只脚朝着不同的方向。',
    '信封的右上角贴了张小邮票，颜色随制服一起换。',
    '小栗把信捧在身前。试试换一套制服，看看帽徽和围巾的变化。',
    '接信和投递用同一套伸手姿势。在车厢里，小栗面向绿色收件箱，往后收信。',
    '小栗转身，把信递向红色邮筒。点一下「向右看」可以切换方向。',
    '一轮八格里有两次轻跳，双脚离开地面时影子还留在木板上。',
    '小栗把爪子抵在脸旁。试着切到透明底，检查耳朵和帽檐的轮廓。',
    '信寄到了！小栗笑得眯起眼。这个表情会保留在两套眼睛图里。',
    '这一袋得重新分。小栗低下头，闭上眼，连嘴角也垂了下来。',
    '信举高了一点，小栗低头看着信封。晨湾的最后一封信要留到天亮再拆。',
    '一圈脚踏分成十六格。两只脚始终踩在相对的踏板上，车轮转过两圈。'
  ];
  const pad = n => String(n).padStart(2,'0');
  const mod = (i,n) => ((i%n)+n)%n;
  const elem = (type, text) => {
    const node = document.createElement(type);
    if (text !== undefined) node.textContent = text;
    return node;
  };
  const canvas = (w,h) => {
    const el = elem('canvas');
    el.width = w; el.height = h;
    return el;
  };
  const data = new Map(atlas.images.map(asset => [asset.file,asset]));
  const bitmaps = new Map();
  let queued = false;
  function requestPaint() {
    if (!queued) requestAnimationFrame(() => { queued = false; paint(); });
    queued = true;
  }
  function bitmap(filename) {
    let img = bitmaps.get(filename);
    if (!img) {
      if (!data.has(filename)) throw Error('Unknown image ' + filename);
      img = new Image();
      img.onload = requestPaint;
      img.onerror = () => warn('无法读取 ' + filename + '。请完整解压美术包后重试。');
      img.src = filename;
      bitmaps.set(filename,img);
    }
    return img.complete && img.naturalWidth ? img : null;
  }
  function drawTile(ctx, filename, index, x=0, y=0, zoom=1, flip=false) {
    const img = bitmap(filename);
    if (!img) return;
    const {tileWidth:w, tileHeight:h, columns:c} = data.get(filename);
    ctx.save();
    ctx.imageSmoothingEnabled = false;
    ctx.translate(x+(flip?w*zoom:0),y);
    if (flip) ctx.scale(-1,1);
    ctx.drawImage(img,index%c*w,Math.floor(index/c)*h,w,h,0,0,w*zoom,h*zoom);
    ctx.restore();
  }
  function tilePreview(out,path,idx,flip=false) {
    const ctx = out.getContext('2d');
    ctx.clearRect(0,0,out.width,out.height);
    drawTile(ctx,path,idx,0,0,1,flip);
  }
  // Use real buttons for every cell so the strip also works from the keyboard.
  function buttons(id, choices, onPick, decorate) {
    const box = $(id);
    box.replaceChildren();
    choices.forEach((label,index) => {
      const b = elem('button',label);
      b.setAttribute('aria-label',label);
      b.addEventListener('click',() => onPick(index));
      if (decorate) decorate(b,index);
      box.append(b);
    });
  }
  function selected(id,choice) {
    [...$(id).children].forEach((e,i) => {
      const state = String(choice === i);
      if (e.getAttribute('aria-pressed') !== state) e.setAttribute('aria-pressed',state);
    });
  }
  const state = {
    page:'motion', station:0, suit:0, pose:3, frame:0, tick:0, pixels:0, fps:12, flip:false,
    running:!matchMedia('(prefers-reduced-motion: reduce)').matches, eyes:'auto',
    mode:0, view:0, cover:0, folder:0
  };
  const cycling = () => state.pose===11;
  const count = () => cycling()?16:8;
  const number = () => pad(state.station+1);
  const current = () => atlas.stations[state.station];
  const sheet = (which,suit=state.suit) => `characters/${which}-${pad(suit+1)}.png`;
  const layer = (name) => `layers/${name}-${number()}.png`;
  const scene = (name) => `scenery/${name}-${number()}.png`;
  const poseIndex = n => cycling()?n:state.pose*8+n;
  function poseSheet(autoBlink) {
    if (cycling()) return sheet('bicycle');
    const shut = state.eyes === 'closed' ||
      (state.eyes==='auto' && autoBlink && mod(state.tick,48)>=46);
    return sheet(shut?'blink':'courier');
  }
  function filmStrip() {
    const cells = Array.from({length:count()},(_,i) => '第 '+(i+1)+' 帧');
    $('strip').classList.toggle('bike',cycling());
    buttons('strip',cells,i=>{ play(false); advance(i-state.frame); }, (btn,i) => {
      btn.title = cells[i];
      btn.replaceChildren(cycling()?canvas(100,96):canvas(70,65));
    });
  }
  function repeat(ctx,filename,x) {
    const pic = bitmap(filename);
    if (!pic) return;
    const origin = mod(Math.round(x),pic.naturalWidth);
    for(let a=origin-pic.naturalWidth; a<312; a+=pic.naturalWidth) ctx.drawImage(pic,a,0);
  }
  function landscape(ctx) {
    const distance = state.pixels;
    const sky = bitmap(layer('sky'));
    if (sky) ctx.drawImage(sky,0,0);
    repeat(ctx,layer('peaks'),-16+distance*.042);
    repeat(ctx,layer('town'),-23+distance*.12);
    repeat(ctx,layer('pines'),-88+distance*.39);
    repeat(ctx,'layers/trestle.png',distance+49);
  }
  function drawFrame() {
    const ctx = $('film').getContext('2d');
    ctx.imageSmoothingEnabled=false;
    ctx.clearRect(0,0,312,176);
    const bike=cycling(), matte=state.mode===2;
    if (state.mode===0) landscape(ctx);
    if (state.mode===1) {
      const car=bitmap(scene('cabin'));
      if (car) ctx.drawImage(car,0,-16);
      if (!bike) {
        drawTile(ctx,'items/arrival.png',0,12,66);
        drawTile(ctx,'items/departure.png',0,244,66);
      }
    }
    const zoom=matte&&!bike?2:1;
    const w=bike?100:70;
    const foot=bike?90:62;
    const ground=matte?(bike?128:147):state.mode===0?142:154;
    let x=156-w*zoom/2;
    if(state.mode===1 && [4,5].includes(state.pose)){
      const reach = [0,1,5,10,14,14,11,4][state.pose===4?state.frame:7-state.frame];
      x = state.flip ? 179-reach : 63+reach;
    }
    if(!matte){
      const center=x+w/2+(state.flip?1:-1)*(bike?7:8);
      ctx.fillStyle='#241329a0';
      ctx.fillRect(center-(bike?34:21),ground-1,bike?68:42,4);
      ctx.fillRect(center-(bike?28:17),ground-2,bike?56:34,6);
    }
    drawTile(ctx,poseSheet(true),poseIndex(state.frame),x,ground-foot*zoom,zoom,state.flip);
    if (state.mode===0) repeat(ctx,'layers/wildflowers.png',state.pixels*1.32);
    $('counter').textContent=pad(state.frame+1)+' / '+pad(count());
    selected('strip',state.frame);
  }
  function drawPreviews() {
    [...$('suits').children].forEach((b,i) => {
      const img = bitmap(sheet('courier',i));
      const ctx = b.firstChild.getContext('2d');
      ctx.clearRect(0,0,42,35);
      if (img) ctx.drawImage(img,4,5,42,35,0,0,42,35);
    });
    [...$('strip').children].forEach((b,i) =>
      tilePreview(b.firstChild,poseSheet(false),poseIndex(i),state.flip));
  }
  let previous=null, nextTick=0;
  function schedule() {
    if(state.running && state.page==='motion' && !document.hidden) {
      if(!nextTick) nextTick=requestAnimationFrame(clock);
    } else {
      if(nextTick)cancelAnimationFrame(nextTick);
      nextTick=0;previous=null;
    }
  }
  function play(enable) {
    state.running=enable;
    previous=null;
    $('play').textContent=enable?'暂停':'播放';
    $('play').title=(enable?'暂停':'播放')+'（空格）';
    schedule();
  }
  function advance(delta) {
    state.tick+=delta;
    state.frame=mod(state.frame+delta,count());
    const stride=cycling()?3*Math.PI:[1,3].includes(state.pose)?2.5:0;
    state.pixels+=delta*stride*(state.flip?-1:1);
    drawFrame();
  }
  function clock(now){
    nextTick=0;
    if (state.running && state.page==='motion' && !document.hidden) {
      if(previous===null)previous=now;
      const elapsed=(now-previous)*state.fps/1000;
      if (elapsed>=1) {
        const n=Math.floor(elapsed);
        previous+=n*1000/state.fps;
        advance(Math.min(4,n));
      }
    } else previous=null;
    schedule();
  }
  document.addEventListener('visibilitychange',schedule);
  function describe(){
    selected('suits',state.suit); selected('poses',state.pose); selected('modes',state.mode);
    $('suitNum').textContent=pad(state.suit+1)+' / 08';
    $('uniform').textContent=atlas.uniforms[state.suit];
    $('size').textContent=cycling()?'100 × 96 · 16 帧':'70 × 65 · 8 帧';
    $('sheet').href=poseSheet(false);
    $('note').textContent=notes[state.pose];
    $('mirror').setAttribute('aria-pressed',String(state.flip));
    $('eyes').disabled=cycling()||[8,9].includes(state.pose);
    $('eyes').value=cycling()?'open':state.pose===9?'closed':state.pose===8?'auto':state.eyes;
    $('film').parentElement.classList.toggle('clear',state.mode===2);
    $('film').setAttribute('aria-label',`${current().name} · ${names[state.mode]} · ${atlas.uniforms[state.suit]} · ${actions[state.pose]}`);
    $('station').value=String(state.station);
    $('time').textContent=current().time;
    $('still').href=state.mode===2?poseSheet(false):scene(state.mode===1?'cabin':'horizon');
    $('still').textContent=state.mode===2?'角色原图 ↗':state.mode===1?'车厢原图 ↗':'沿线远景 ↗';
    requestPaint();
  }
  $('prev').onclick=()=>{play(false);advance(-1);};
  $('next').onclick=()=>{play(false);advance(1);};
  $('play').onclick=()=>play(!state.running);
  $('fps').onchange=e=>{state.fps=Number(e.target.value);previous=null;};
  $('mirror').onclick=()=>{state.flip=!state.flip;describe();};
  $('eyes').onchange=e=>{state.eyes=e.target.value;describe();};
  atlas.stations.forEach((s,i)=>$('station').add(new Option(pad(i+1)+'  '+s.name,String(i))));
  $('station').onchange=e=>moveTo(Number(e.target.value));
  buttons('modes',names, i=>{state.mode=i;describe();});
  buttons('poses',actions, i=>{
    state.frame=state.tick=0;state.pose=i;previous=null;
    if(cycling()&&state.mode===1)state.mode=0;
    if(i===4||i===5){
      if(state.mode!==2)state.mode=1;
      state.flip=i===5;
    }
    filmStrip();describe();
  });
  buttons('suits',atlas.uniforms,i=>{state.suit=i;describe();},(b,i)=>{
    b.replaceChildren(canvas(42,35)); b.title=atlas.uniforms[i];
  });
// Station photographs use the same greeting and memento as the game.
  function moveTo(index) {
    state.station=mod(index,atlas.stations.length);
    if(state.page==='postcards') postcard();
    else describe();
  }
  function postcard(){
    const s=current();
    const path=scene(['platform','cabin','horizon','props'][state.view]);
    $('land').src=$('piclink').href=path;
    $('land').alt=s.name+' · '+['站台','车厢','窗景','道具'][state.view];
    $('board').hidden=state.view!==0;
    $('board').textContent=s.name;
    $('photoName').textContent=number()+'   '+s.name;
    $('arrival').textContent=s.time;
    $('topic').textContent=s.topic;
    $('speaker').textContent=s.speaker;
    $('message').textContent=s.greeting;
    $('keepsake').textContent=s.memento;
    selected('stamps',state.station);selected('views',state.view);
    requestPaint();
  }
  buttons('stamps',atlas.stations.map(s=>s.name),moveTo,(b,i)=>{
    b.prepend(canvas(44,50));b.title=numberFor(i);
  });
  function numberFor(i){return pad(i+1)+' · '+atlas.stations[i].name;}
  buttons('views',['站台','车厢','窗景','道具'],i=>{state.view=i;postcard();});
  function postalArt() {
    [...$('stamps').children].forEach((b,i)=>tilePreview(b.firstChild,'items/postage.png',i));
    tilePreview($('pin'),'items/charms.png',state.station);
    tilePreview($('mark'),'items/postage.png',state.station);
    tilePreview($('guest'),'characters/portraits.png',current().person);
  }
  function proof(index) {
    state.cover=mod(index,covers.length);
    const pic=covers[state.cover];
    $('zoom').href=$('fullsize').href=$('print').src=pic.file;
    $('print').alt=labels[state.cover];
    $('zoom').classList.toggle('clear',pic.transparent);
    $('edition').textContent=pad(state.cover+1)+' / '+pad(covers.length);
    selected('gallery',state.cover);
  }
  buttons('gallery',labels,proof,(b,i)=>{
    const pic=covers[i],sample=new Image(),caption=elem('span',labels[i]);
    sample.loading='lazy'; sample.alt=''; sample.src=pic.file;
    caption.append(elem('small',pic.width+' × '+pic.height));
    b.replaceChildren(sample,caption);
  });
  const groups = ['characters','scenery','layers','items','covers'];
  const sections = ['角色','沿线','图层','物件','封面'];
  const fileNames = {
    blink:'闭眼',courier:'常规动作',bicycle:'骑车',guests:'站台同伴',portraits:'角色头像',
    platform:'合影', cabin:'车厢', horizon:'窗景', props:'道具', sky:'天空', peaks:'群山',
    town:'小镇',pines:'近岸树林',trestle:'木栈桥',wildflowers:'野花',
    valley:'山谷',carriage:'车厢框',embankment:'河岸',bridge:'拱桥',map:'线路图',
    postage:'沿途邮票',charms:'纪念挂件',arrival:'收件箱',departure:'寄件箱',stack:'木托盘',
    train:'夜邮列车',wordmark:'中文标题',panda:'小栗头像',envelope:'信封',parcel:'包裹'
  };
  function directory(index){
    state.folder=index;selected('folders',index);
    const dir=groups[index];
    $('contact').replaceChildren();
    const files=atlas.images.filter(a=>a.file.startsWith(dir+'/'));
    files.forEach((p,i)=>{
      const slug=p.file.split('/')[1].split('.')[0];
      const [id,no]=slug.split('-');
      let label=dir==='covers'?labels[i]:fileNames[id];
      if (no && dir!=='covers') label=(dir==='characters'?atlas.uniforms[Number(no)-1]:atlas.stations[Number(no)-1].name)+' · '+label;
      const card=elem('a'),wrapper=elem('span'),icon=new Image();
      card.href=p.file;card.target='_blank';card.rel='noopener';card.title=p.file;
      wrapper.className='swatch';
      icon.loading='lazy';icon.alt='';icon.src=p.file;
      icon.onerror=()=>warn('找不到 '+p.file);
      if(dir==='covers')icon.style.imageRendering='auto';
      wrapper.append(icon);
      card.append(wrapper,elem('b',label),elem('small',slug+' · '+p.width+'×'+p.height));
      $('contact').append(card);
    });
  }
  buttons('folders',sections.map((s,i)=>s+' '+atlas.images.filter(p=>p.file.startsWith(groups[i]+'/')).length),directory);
  function paint(){
    if(state.page==='motion'){drawPreviews();drawFrame();}
    if(state.page==='postcards')postalArt();
  }
  function page(){
    let hash=location.hash.slice(1);
    if(!pages.includes(hash))hash=pages[0];
    state.page=hash;
    for (const id of pages) $(id).hidden=id!==hash;
    document.querySelectorAll('nav a').forEach(a=>{
      if(a.hash.slice(1)===hash)a.setAttribute('aria-current','page');
      else a.removeAttribute('aria-current');
    });
    previous=null;
    if(hash==='motion')describe();
    if(hash==='postcards')postcard();
    if(hash==='covers')proof(state.cover);
    if(hash==='files')directory(state.folder);
    schedule();
    window.scrollTo(0,0);
  }
  document.addEventListener('keydown',e=>{
    if(e.ctrlKey||e.metaKey||e.altKey||e.target.tagName==='SELECT'||e.isComposing)return;
    const key=e.key.toLowerCase(),arrow=key==='arrowleft'?-1:key==='arrowright'?1:0;
    if(state.page==='motion') {
      if(key===' '){
        if(e.target.closest('button,a'))return;
        if(!e.repeat)play(!state.running);
      }else if(arrow){play(false);advance(arrow);}
      else if(key==='a'||key==='d') moveTo(state.station+(key==='a'?-1:1));
      else return;
    }else if(state.page==='postcards'&&arrow)moveTo(state.station+arrow);
    else if(state.page==='covers'&&arrow)proof(state.cover+arrow);
    else return;
    e.preventDefault();
  });
  // A pointer selection must not leave space bound to the last selected pose.
  document.addEventListener('click',e=>{
    const button=e.target.closest('button');
    if(e.detail && button && button===document.activeElement)button.blur();
  });
  window.addEventListener('hashchange',page);
  filmStrip();play(state.running);page();
})();

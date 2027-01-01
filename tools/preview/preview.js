'use strict';
const $=s=>document.querySelector(s);
const settings=[
  ['button','Button · % of screen',0,11,27,.001],
  ['gap','Edge gap · % of screen',0,.4,5,.001],
  ['exponent','Compact button exponent',0,0,1.2,.01],
  ['icon','Icon · % of button',0,30,90,.001],
  ['house','House · % of button',0,30,90,.001],
  ['count','Ring buttons',9,3,11,1],
  ['lamps','Lights',6,2,14,1]
];
const state={};
let engine, focus=0, scaleMode='real', correction=1;
const panels=[];
const iconBase=48; // First icon index in the shared inspector buffer.
function loadCalibration(){
  try{const c=Number(localStorage.getItem('dial-scale-'+screen.width));return c>.1 && c<6?c:1;}catch{return 1;}
}
correction=loadCalibration();
const id=i=>document.getElementById(i);
function progress(el){el.style.setProperty('--pct',100*(+el.value-el.min)/(el.max-el.min)+'%');}
function view(){
  const main=id('screen').selectedOptions[0];
  return main.dataset.key==='Settings'?id('settingView').selectedOptions[0]:main;
}
function page(){return Number(view().dataset.id);}
function layout(){return view().dataset.layout;}
function viewName(){return view().dataset.key;}
function hasRing(){return ['ring','lamps'].includes(layout());}
function units(){
  const mode=id('units').value;
  return mode==='auto'?(hasRing()?'disk':'screen'):mode;
}
function origin(p,mode=units()){
  return mode==='disk'?[p.side/2,p.m[4]/2]:[0,p.side];
}
function relative(p,value,mode=units()){
  if(mode==='px')return value;
  const [zero,span]=origin(p,mode);
  return rounded((value-zero)*100/span,3);
}
// A gap is a length. Never subtract the coordinate origin from it.
function distanceLabel(p,px,mode=units()){
  if(mode==='px')return rounded(px)+' px';
  return rounded(100*px/origin(p,mode)[1])+'%';
}
function sizeSpan(p,unit){return unit==='diameter'?p.m[4]:p.side;}
function resolve(p,value){
  if(typeof value==='number')return value;
  if(value.sizeUnit)return Math.max(4,Math.min(320,Math.round(value.value*sizeSpan(p,value.sizeUnit)/100)));
  const [zero,span]=origin(p,value.unit);
  return Math.max(0,Math.min(p.side-1,Math.round(zero+value.value*span/100)));
}
function displayed(p,d,j){
  if(!j){
    const unit=id('sizes').value,edit=p.edits[p.key]?.[d.i]?.[0];
    if(unit==='px')return d.size;
    return edit?.sizeUnit===unit?edit.value:rounded(d.size*100/sizeSpan(p,unit),3);
  }
  const edit=p.edits[p.key]?.[d.i]?.[j];
  if(edit?.unit===units())return edit.value;
  const xy=j===1?d.x:d.y;
  if(units()==='disk' && j===2 && d.i<iconBase && Math.abs(xy-p.side/2)===p.m[25] &&
     p.m[25]===Math.round(p.m[4]*.21))return xy>p.side/2?42:-42;
  return rounded(relative(p,xy),2);
}
function setPosition(p,d,coords){
  const mode=units();
  for(const q of panels){
    if(q!==p && (!id('link').checked || !q.m || !q.rows.some(r=>r.i===d.i && r.text===d.text)))continue;
    const a=(q.edits[q.key]??={})[d.i]??=[-1,-1,-1];
    coords.forEach((value,i)=>{
      if(value!=null)a[i+1]=mode==='px'?Math.min(q.side-1,value):{unit:mode,value};
    });
    paint(q);
  }
}
function updateUnits(){
  id('instructions').textContent=({
    disk:'Center = 0, 0. Positions and gaps use the inner radius (100%).',
    screen:'Top left = 0%, 0%. Center = 50%, 50%. Gaps use the screen diameter.',
    px:'Positions use native pixels from the top left. Drag a label or icon to measure its spacing.'
  })[units()];
}
// A complete drag or slider gesture is a single undo step. Keep this in
// memory only. The editor has no connection to the real profile.
const undoStack=[];
let lastInput;
function snapshot(){
  return JSON.stringify({state,focus,scaleMode,correction,
    fields:Object.fromEntries(['screen','settingView','theme','units','sizes','mark','accent','zoom','link','guides'].map(k=>[k,id(k).type==='checkbox'?id(k).checked:id(k).value])),
    panels:panels.map(p=>({side:p.side,inch:p.inch,press:p.press,palette:p.palette,tune:p.tune,grey:p.grey,edits:p.edits,
      preset:p.root.querySelector('.preset').selectedIndex,tab:p.tab}))});
}
function remember(el=null){
  if(el && el===lastInput)return;
  lastInput=el;
  const before=snapshot();
  if(undoStack.at(-1)!==before)undoStack.push(before);
  if(undoStack.length>80)undoStack.shift();
  id('undo').disabled=false;
}
function undo(){
  const current=snapshot();
  let snap=undoStack.pop();
  if(snap===current)snap=undoStack.pop();
  id('undo').disabled=!undoStack.length;
  if(!snap)return;
  restore(JSON.parse(snap));
}
function restore(data){
  lastInput=null;
  Object.assign(state,data.state);focus=data.focus;scaleMode=data.scaleMode;correction=data.correction;
  for(const [k,val] of Object.entries(data.fields))id(k)[typeof val==='boolean'?'checked':'value']=val;
  data.panels.forEach(({preset,...cfg},i)=>{
    const p=panels[i];
    Object.assign(p,cfg);p.root.querySelector('.preset').selectedIndex=preset;
    p.root.querySelector('.side').value=p.side;p.root.querySelector('.inch').value=p.inch;
    p.table.replaceChildren();
    Array.from(p.root.querySelectorAll('.tabs button:not(.clear)')).forEach((t,j)=>t.classList.toggle('on',p.tab===j));
  });
  updateShared();draw();
}

function updateShared(){
  id('settingExample').hidden=id('screen').value!=='Settings';
  updateUnits();
  for(const [key,label,value,min,max,step] of settings){
    const control=id(key),range=id(key+'Range');
    control.value=range.value=rounded(state[key],3);progress(range);
    control.parentNode.hidden=(key==='lamps' && layout()!=='lamps')||(key==='count' && layout()!=='ring');
    control.parentNode.style.display=control.parentNode.hidden?'none':'';
  }
}
function defaults(){

  for(const [key,label,value] of settings)state[key]=value;
  id('mark').selectedIndex=0;id('accent').value='#e13e4c';updateShared();
}
function setup(){
  // Read firmware defaults before creating the controls. Round only
  // the displayed percentages, keeping exact fractions for the renderer.
  for(let i=0;i<5;i++)settings[i][2]=engine.defaultRatio(i)*(i===2?1:100);
  for(const [key,label,value,min,max,step] of settings){
    const row=document.createElement('div');row.className='tune';
    row.innerHTML='<label for="'+key+'">'+label+'</label><input type="number" id="'+key+'"><input type="range" aria-label="'+label+' slider" id="'+key+'Range">';
    id('controls').append(row);
    for(const input of row.querySelectorAll('input')){
      Object.assign(input,{min,max,step,value});
      input.oninput=()=>{
        if(!input.checkValidity() || !input.value)return;
        remember(input);state[key]=+input.value;
        if(input.type==='range')id(key).value=input.value;
        else id(key+'Range').value=input.value;
        progress(id(key+'Range'));draw();
      };
      input.onchange=()=>{input.value=rounded(state[key],3);};
    }
  }
  defaults();
}
const scalePPI=()=>Math.hypot(3840,2160)/27*(screen.width||3840)/3840*correction;
const mm=(n,s)=>n*s.inch*25.4/s.side;
const rounded=(n,d=2)=>Number(n.toFixed(d));
const decoder=new TextDecoder();
// Render an edited view independently of which page is open on screen.
function renderRows(p){
  const side=p.side;
  const [viewId,step,ringCount,lightCount]=p.key.split('/').map(Number);
  const {button,gap,exponent,icon,house}=state;
  const count=ringCount||state.count, lamps=lightCount||state.lamps;
  // Leave untouched controls at the firmware defaults for each panel.
  const compact=Math.round(side*button/100+1e-9)*p.inch*25.4+1e-9<engine.defaultRatio(5)*side;
  const ratio=(v,i)=>compact && v===settings[i][2]?engine.defaultRatio(i+3):v/100;
  p.iconRatio=ratio(icon,3);p.houseRatio=ratio(house,4);
  const render=()=>engine.render(side,p.inch,button/100,gap/100,exponent,p.iconRatio,p.houseRatio,count,lamps,viewId,step,
    id('theme').selectedIndex,p.press,p.tune,p.grey,id('mark').selectedIndex,parseInt(id('accent').value.slice(1),16),
    p.palette.black??-1,p.palette.grey??-1,p.palette.level??-1);
  let changes=new Int32Array(engine.memory.buffer,engine.changes(),iconBase*6);
  changes.fill(-1);
  const overrides=Object.entries(p.edits[p.key]||{});
  const shape=[side,p.inch,button,gap,exponent,lamps,viewId,count].join('/');
  if(overrides.length && (!p.m || shape!==p.shape)){
    if(!render())return 0;
    p.m=Array.from(new Int32Array(engine.memory.buffer,engine.stats(),32));p.m[3]/=2;
    changes=new Int32Array(engine.memory.buffer,engine.changes(),iconBase*6);
  }
  p.shape=shape;
  for(const [i,edit] of overrides)changes.set(edit.map(v=>resolve(p,v)),+i*3);
  const ptr=render();
  if(!ptr)return 0;
  const memory=engine.memory.buffer;
  const m=p.m=Array.from(new Int32Array(memory,engine.stats(),32));m[3]/=2;
  const base=engine.lines(),rows=[];
  for(let i=0;i<2*iconBase;i++){
    if(i<iconBase?i>=m[14]:i-iconBase>=m[20])continue;
    const offset=base+96*i;
    const [size,x,y,width,advance,original,ox,oy]=new Int32Array(memory,offset,8);
    const text=decoder.decode(new Uint8Array(memory,offset+32,64)).split('\0')[0];
    let box=Array.from(new Int32Array(memory,engine.bounds()+20*i,5));
    if(box[2]<=box[0])box=[x-advance/2,y-size/2,x+advance/2,y+size/2,0];
    rows.push({i,text,size,x,y,width,advance,original,ox,oy,box});
  }
  p.rows=rows;
  return ptr;
}
function paint(p){
  const ptr=renderRows(p);
  p.wrap.hidden=!ptr;
  if(!ptr){
    p.note.textContent='The buttons leave too little space. Reduce the diameter or gap.';
    p.dimensions.replaceChildren();p.table.replaceChildren();p.m=null;p.rows=[];return;
  }
  const {side,m,rows}=p, memory=engine.memory.buffer, count=state.count;
  p.fits=Array.from({length:m[21]},(_,i)=>{
    const ptr=engine.fitting()+64*i;
    const [preferred,minimum,width,widest,result]=new Int32Array(memory,ptr,5);
    const text=decoder.decode(new Uint8Array(memory,ptr+20,44)).split(String.fromCharCode(0))[0];
    return {preferred,minimum,width,widest,result,text};
  });
  if(p.canvas.width!==side || p.canvas.height!==side)p.canvas.width=p.canvas.height=side;
  const ctx=p.canvas.getContext('2d'),image=ctx.createImageData(side,side),rgba=image.data;
  const bytes=new Uint8Array(memory,ptr,side*side*2);
  for(let i=0,j=0;i<bytes.length;i+=2,j+=4){
    const value=(bytes[i]<<8)|bytes[i+1];
    const red=value>>11,green=value>>5&63,blue=value&31;
    rgba[j]=(red<<3)|(red>>2);rgba[j+1]=(green<<2)|(green>>4);rgba[j+2]=(blue<<3)|(blue>>2);rgba[j+3]=255;
  }
  ctx.putImageData(image,0,0);
  const [n,b,g,r,d,ic,h,cap,reading,limit,total,touch,closest,compact]=m;
  const lights=layout()==='lamps' && !compact;
  const ring=hasRing() && (!compact||page()===0);
  const disk=compact && page()===0?2*m[18]:d;
  const scale=mm(1,p);
  const keyData=[
    ['Screen', n+' × '+n+' px'],['Active diameter',rounded(p.inch*25.4)+' mm'],
    ['Button diameter',b+' px'],['Button center radius',r+' px'],['Edge gap',g+' px'],
    [compact?'Full view disk':'Inner disk',d+' px'],['Regular icon',ic+' px'],['House icon',h+' px'],
    ['Caption minimum',cap+' px'],['Reading size',reading+' px'],['Main ring capacity',limit+' buttons']
  ];
  if(ring)keyData.push(['Buttons on this ring',total],['Narrowest gap',rounded(Math.sqrt(closest)-b)+' px'],
    ['Touch diameter',rounded(Math.sqrt(touch))+' px · '+rounded(Math.sqrt(touch)*scale)+' mm']);
  if(lights)keyData.push(['Lamp icon',m[16]+' px'],['Lamp label',m[17]+' px'],['Back and All off',m[19]+' px']);
  p.metrics=keyData;
  const summary=[['Button',b],[compact && page()===0?'Center space':'Inner disk',disk],['Edge gap',g]];
  p.dimensions.innerHTML=summary.map(([label,q])=>'<div><span>'+label+'</span><b>'+q+' px</b><span>'+mm(q,p).toFixed(2)+' mm</span></div>').join('');
  let message='';
  if(ring && !lights && total!==count)message='Fits '+total+' of '+count+' shortcuts at this size.';
  if(compact && ['ClockUnit','ClockEdit','ClockRange','ClockRangeEdit'].includes(viewName()))message='Compact layout hides this shortcut.';
  if(compact && layout()==='lamps')message='Full-page picker keeps small buttons off the ring.';
  if(lights)message=total+' buttons including Back and All off';
  if(m[30]!==m[31])message='This example is unavailable on this display.';
  p.note.textContent=message;
  p.root.querySelector('.ppi').textContent=rounded(side/p.inch,1)+' ppi'+(compact?' · Compact':'');
  p.root.querySelector('.physical').textContent=rounded(25.4*p.inch)+' mm';
  table(p);overlay(p);
}
function formulas(p){
  const m=p.m,n=p.side,inch=p.inch,mid=n/2,r=m[4]/2;
  const readingFormula=(m[13]?'round('+n+'/'+inch+' × 32/326)':'round('+n+' × 11/240)')+' = '+m[8]+' px';
  const compact=m[13],lightPage=layout()==='lamps' && !compact,clock=layout()==='clock';
  const scaled=ratio=>Math.round(ratio*n);
  const result=[];
  const add=(title,detail)=>result.push([title,detail]);
  const heading=t=>add(t,'');
  heading('Panel and buttons');
  add('Density',n+' ÷ '+inch+' = '+rounded(n/inch)+' ppi');
  add('One pixel','25.4 × '+inch+' ÷ '+n+' = '+rounded(mm(1,p),4)+' mm');
  const candidate=Math.round(n*state.button/100+1e-9),minimum=engine.defaultRatio(5);
  const separate=mm(candidate,p)+1e-9/n<minimum;
  add('Standard button','round('+n+' × '+rounded(state.button,4)+'%) = '+candidate+' px · '+rounded(mm(candidate,p),3)+' mm');
  add('Layout',separate?'Below '+minimum+' mm · separate control screen':'At least '+minimum+' mm · center disk with shortcuts');
  if(separate)add('Compact button','round('+n+' × '+rounded(state.button,4)+'% × (2.1/'+inch+')^'+state.exponent+') = '+m[26]+' px');
  if(!separate && compact)add('Lights','The grouped buttons would fall below '+minimum+' mm. Use a full-page picker.');
  add('Main gap','round('+n+' × '+rounded(state.gap,4)+'%) = '+m[27]+' px');
  if(lightPage && m[10]>m[9]){
    add('Lamp fallback','Start at '+n+'/6. Fit '+m[10]+' buttons with 7–10% clearance, moving outward before reducing the diameter by 1 px. Result '+m[1]+' px with '+m[2]+' px clearance.');
  }
  add('Orbit radius',mid+' − '+m[1]/2+' − '+m[2]+' = '+m[3]+' px');
  add(compact?'Center space':'Inner diameter','4 × '+m[3]+' − '+n+' = '+2*m[18]+' px');
  if(compact)add('Separate disk',n+' − 2 = '+m[4]+' px');
  add('Icon box','round('+m[1]+' × '+(lightPage?42.5:rounded(100*p.iconRatio,4))+'%) = '+(lightPage?m[16]:m[5])+' px');
  if(!lightPage)add('House box','round('+m[1]+' × '+rounded(100*p.houseRatio,4)+'%) = '+m[6]+' px');
  add('Rounding','Round final diameters, icons and type to one pixel. Radius and orbit can use half pixels.');
  heading('Typography');
  if(hasRing() && !(compact && view().dataset.page==='Ring')){
    add('Dot inset','round('+m[4]+' × 18/264) = '+m[28]+' px from the disk edge to the dot centers.');
    add('Text limit',r+' − '+m[28]+' = '+(r-m[28])+' px from center. Each line fits the circle at its farthest row of painted pixels.');
  }
  if(clock){
    const time=p.rows.find(d=>d.text==='10:08'),date=p.rows.find(d=>d.text.includes('May'));
    const range=p.rows.find(d=>d.text.startsWith('Low '));
    const master=engine.clockMaster();
    const design=v=>Math.round(v*master/174);
    const describe=(v,actual)=>'round('+v+' × '+n+'/480) = '+scaled(v/480)+' px'+
      (actual!=null && actual!==scaled(v/480)?' → '+actual+' px to clear the upper button':'');
    add('Clock scale',master+' / 174 on the 480 px design. Round each measurement, then scale to this display.');
    add('Time',describe(master,time?.original));
    add('Date and readings',describe(design(40),date?.original));
    add('Clock center Y',describe(240));
    add('Date Y',describe(240+design(104)-(master<174),date?.oy));
    if(range){
      const current=p.rows.find(d=>d.i<iconBase && d.oy<range.oy);
      add('Current weather Y',describe(240-design(150),current?.oy));
      add('Low and high',describe(design(30),range.original)+' at Y = '+range.oy+' px');
      if(time && date)add('Visible gaps',(time.box[1]-range.box[3])+' px above the time · '+(date.box[1]-time.box[3])+' px below');
    }else if(viewName()!=='ClockBare'){
      const current=p.rows.find(d=>d.text==='16°'),inline=p.rows.find(d=>d.text.startsWith('L '));
      add('Reading Y',describe(240-design(104),current?.oy));
      if(inline)add('Low and high',describe(design(26),inline.original)+' · Low and high flank the centered weather, separated by dots.');
    }
  }else if(view().dataset.page==='Mac' && viewName()!=='NoMac'){
    add('Cover diameter','2 × '+m[18]+' = '+2*m[18]+' px inside the buttons');
    const stroke=scaled(6/480),size=scaled(26/480);
    if(viewName()!=='Lists')
      add('Volume arc and title gap','round(6 × '+n+'/480) = '+stroke+' px each');
    add('Song and playlist titles','round(26 × '+n+'/480) = '+size+' px on the same 135° curve.');
    add('Title radius',m[18]+' − 2 × '+stroke+' − ceil('+size+'/2) = '+Math.max(1,m[18]-2*stroke-Math.ceil(size/2))+' px');
    add('Play and Pause','60% opacity · 40% transparent');
  }else if(view().dataset.page==='Cameras'){
    const h=Math.round(n*9/16),top=Math.floor((n-h)/2),bottom=top+h;
    const diameter=Math.min(m[1],2*(Math.floor((n-bottom-1)/2)-m[2]));
    add('Camera image',n+' × '+h+' px, centered with '+top+' px above and '+(n-bottom)+' px below.');
    add('Camera Back',diameter+' px diameter, centered at Y = '+Math.floor((bottom+n)/2)+' px. Keep at least '+m[2]+' px clear on both sides.');
  }else if(page()===7){
    add('Forecast row centers','33.3333% and 61.25% of '+n+' = '+scaled(1/3)+' and '+scaled(49/80)+' px');
  }else if(!hasRing()){
    add('Full screen','Positions are measured from the top left of this display.');
  }else if(view().dataset.page!=='Ring' || ['LampOn','LampOff','UnitOff'].includes(viewName())){
    add('Upper · middle · lower', 'round(['+(compact?'24, 34, 18] × '+n+'/240':'28, 38, 24] × '+n+'/480')+') = '+m.slice(22,25).join(' / ')+' px. Words and numbers use the same type.');
    add('Row centers',mid+' ± '+m[25]+' → '+[mid-m[25],mid,mid+m[25]].join(' / ')+' px. Long names scroll once, then end in an ellipsis.');
  }else if(compact){
    add('Shortcut name','10% of '+n+' = '+scaled(.1)+' px');
  }else{
    const em=Math.min((n*.15+m[4]*3/11)/2,.3*m[4]);
    add('Value size','Average 15% of screen width and 27.2727% of disk diameter. Limit to 30% of disk diameter. Result '+rounded(em,3)+' px before pixel rounding.');
    add('Heading · value · hint','round([41.6667%, 100%, 36.1111%] × '+rounded(em,3)+') = '+m.slice(22,25).join(' / ')+' px before fitting.');
    if(page()===0)add('Main ring hint',readingFormula);
    add('Vertical offset','max(round('+r+' × 0.42), ceil('+m[23]+' × 0.75)) = '+m[25]+' px');
    add('Row centers',mid+' − '+m[25]+', '+mid+', '+mid+' + '+m[25]+' → '+[mid-m[25],mid,mid+m[25]].join(' / ')+' px');
  }
  add('Caption floor',(compact?'ceil('+n+'/'+inch+' × max(24/326, 33/460))':'round('+n+' × 17/480)')+' = '+m[7]+' px');
  if(p.fits.length){
    heading('Roboto fit checks');
    add('Rule','Keep the starting size if it fits. Otherwise round the width limit down to whole pixels, respecting the row minimum. Each calculation uses the widest sample in that check.');
    for(const f of p.fits){
      const budget=f.width*m[29]/f.widest;
      add('“'+f.text+'” · '+f.preferred+' → '+f.result+' px', f.width+' × '+m[29]+' ÷ '+f.widest+' = '+rounded(budget)+' px available. Minimum '+f.minimum+' px.');
    }
  }
  heading('Relative positions');
  const sizeUnit=id('sizes').value;
  if(sizeUnit!=='px')add('Size','round(percent × '+sizeSpan(p,sizeUnit)+' ÷ 100), using the '+(sizeUnit==='screen'?'screen width':'disk diameter')+'.');
  add('X and Y',units()==='disk'?'round('+mid+' + percent × '+r+' ÷ 100). The disk center is 0, 0.':'round(percent × '+n+' ÷ 100). The screen center is 50%, 50%.');
  heading('Rendered text');
  for(const d of p.rows.filter(d=>d.i<iconBase))add(d.text,d.original+' px at ('+d.ox+', '+d.oy+') · '+[d.x,d.y].map(v=>relative(p,v,units()==='disk'?'disk':'screen')+'%').join(' / ')+
    (d.size===d.original&&d.x===d.ox&&d.y===d.oy?'':' → override '+d.size+' px at ('+d.x+', '+d.y+')'));
  return result;
}

function table(p){
  if(p.tab===3 && p.m){
    p.table.replaceChildren();
    for(const [title,detail] of formulas(p)){
      const label=document.createElement(detail?'b':'h3');label.textContent=title;p.table.append(label);
      if(detail){const text=document.createElement('p');text.textContent=detail;p.table.append(text);}
    }
    return;
  }
  if(!p.m)return;
  if(p.tab===2){
    p.table.innerHTML=p.metrics.map(([name,value])=>'<div class="key-values"><span>'+name+'</span><b>'+value+'</b></div>').join('');
    return;
  }
  const rows=p.rows.filter(d=>(d.i>=iconBase)===Boolean(p.tab));
  const targets=Array.from(p.table.querySelectorAll('.entry'));
  const sizeUnit=id('sizes').value;
  if(p.table.dataset.unit!==units() || p.table.dataset.sizes!==sizeUnit || rows.length!==targets.length || rows.some((d,j)=>targets[j].dataset.i!=d.i)){
    p.table.dataset.unit=units();p.table.dataset.sizes=sizeUnit;
    const unit=units()==='px'?'px':'%';
    p.table.innerHTML='<div class="line labels"><span>'+(p.tab?'Icon':'Text')+'</span><span>Size '+(sizeUnit==='px'?'px':'%')+'</span><span>X '+unit+'</span><span>Y '+unit+'</span></div>';
    for(const d of rows){
      const line=document.createElement('div');line.className='line entry';line.dataset.i=d.i;
      line.innerHTML='<span></span><div class="cell"><input type="number"><small></small></div><div class="cell"><input type="number"><small></small></div><div class="cell"><input type="number"><small></small></div><button aria-label="Reset row">↺</button>';
      line.querySelectorAll('input').forEach((el,j)=>{
        el.step=(j?unit==='%' : sizeUnit!=='px')?'any':'1';
        el.oninput=()=>{
          if(!el.checkValidity() || el.value==='')return;
          remember(el);
          if(j===0){
            for(const q of panels){
              if(q!==p && (!id('link').checked || !q.m || !q.rows.some(r=>r.i===d.i && r.text===d.text)))continue;
              const edit=(q.edits[q.key]??={})[d.i]??=[-1,-1,-1];
              edit[0]=sizeUnit==='px'?+el.value:{sizeUnit,value:+el.value};
              paint(q);
            }
          }else setPosition(p,p.rows.find(r=>r.i===d.i),j===1?[+el.value,null]:[null,+el.value]);
        };
        el.onchange=()=>{if(!el.checkValidity() || !el.value){el.blur();paint(p);}};
        el.onfocus=()=>{p.hot=d.i;overlay(p);};el.onblur=()=>{p.hot=-1;overlay(p);};
      });
      line.querySelector('button').onclick=()=>{remember();delete (p.edits[p.key]||{})[d.i];paint(p);};
      line.onmouseenter=()=>{p.hot=d.i;overlay(p);};line.onmouseleave=()=>{p.hot=-1;overlay(p);};
      p.table.append(line);
    }
  }
  for(const d of rows){
    const line=p.table.querySelector('[data-i="'+d.i+'"]'),title=line.firstElementChild;
    title.textContent=d.text;
    const clipped=d.width>0 && d.advance>d.width;
    const bounds=d.x-d.advance/2<0 || d.x+d.advance/2>p.side || d.y-d.size/2<0 || d.y+d.size/2>p.side;
    title.classList.toggle('warning',clipped||bounds);
    title.title=d.text+' · '+d.advance+' px wide'+(clipped?' · exceeds '+d.width+' px available':'')+(bounds?' · outside bounds':'');
    const edits=p.edits[p.key]?.[d.i]||[-1,-1,-1];
    line.querySelectorAll('input').forEach((el,j)=>{
      const factor=sizeUnit==="px"?1:100/sizeSpan(p,sizeUnit);
      el.min=j===0?Math.floor(4000*factor)/1000:relative(p,0);
      el.max=j===0?Math.ceil(320000*factor)/1000:relative(p,d.width===-2?p.side/2-1:p.side-1);
      el.disabled=j===1 && d.width===-2;
      if(el!==document.activeElement)el.value=displayed(p,d,j);
      el.nextElementSibling.textContent=j===0?d.size+' px':units()==='px'?relative(p,[d.x,d.y][j-1],'screen')+'%':[d.x,d.y][j-1]+' px';
      el.setAttribute('aria-label',d.text+' '+['size','x','y'][j]);
      el.classList.toggle('tuned',edits[j]!==-1);
      el.title='Automatic · '+[d.original,d.ox,d.oy][j]+' px';
    });
    line.lastElementChild.disabled=edits.every(n=>n===-1);
  }
}
// Measure the unoccluded ink bounds of the firmware glyphs. Distances are
// native display pixels, independent of browser zoom and monitor calibration.
function distances(p,d){
  const [l,t,r,b,extreme]=d.box;
  const cx=(l+r)/2,cy=(t+b)/2;
  const gaps={};
  const add=(dir,gap,x1,y1,x2,y2,name)=>{
    if(!gaps[dir]||gap<gaps[dir].gap)gaps[dir]={dir,gap,x1,y1,x2,y2,name};
  };
  let overlaps=0;
  for(const other of p.rows){
    if(other===d)continue;
    const [a,e,f,g]=other.box;
    const left=Math.max(l,a),right=Math.min(r,f),top=Math.max(t,e),bottom=Math.min(b,g);
    const x=(left+right)/2,y=(top+bottom)/2;
    if(left<right && top<bottom){overlaps++;continue;}
    if(left<right){
      if(g<=t)add('↑',t-g,x,g,x,t,other.text);
      if(e>=b)add('↓',e-b,x,b,x,e,other.text);
    }
    if(top<bottom){
      if(f<=l)add('←',l-f,f,y,l,y,other.text);
      if(a>=r)add('→',a-r,r,y,a,y,other.text);
    }
  }
  return {gaps:Object.values(gaps),overlaps,edge:p.side/2-extreme,disk:p.m[4]/2-extreme};
}
function measure(p,root){
  const note=p.root.querySelector('.measure');
  const d=p.rows.find(d=>d.i===p.hot);
  note.textContent='';
  if(!d || !p.m)return;
  const metrics=distances(p,d);
  const [l,t,r,b]=d.box;
  const length=px=>distanceLabel(p,px);
  const sizeUnit=id('sizes').value;
  const size=px=>sizeUnit==='px'?rounded(px)+' px':rounded(px*100/sizeSpan(p,sizeUnit))+'%';
  const pos=v=>relative(p,v)+(units()==='px'?' px':'%');
  const parts=[d.text+' · '+size(r-l)+' × '+size(b-t),'X '+pos(d.x)+' · Y '+pos(d.y)];
  const svg=document.createElementNS('http://www.w3.org/2000/svg','svg');
  svg.setAttribute('viewBox','0 0 '+p.side+' '+p.side);
  const k=p.side/(p.wrap.getBoundingClientRect().width||p.side);
  for(const {dir,gap,x1,y1,x2,y2,name} of metrics.gaps){
    parts.push(dir+' '+length(gap)+' '+name);
    const x=(x1+x2)/2+(x1===x2?24*k:0),y=(y1+y2)/2-(y1===y2?10*k:0);
    svg.insertAdjacentHTML('beforeend','<line stroke="#95ffe2" stroke-width="'+1.2*k+'" x1="'+x1+'" x2="'+x2+'" y1="'+y1+'" y2="'+y2+'"/><text font-size="'+11*k+'" fill="white" stroke="#162222" stroke-width="'+3*k+'" paint-order="stroke" font-weight="600" text-anchor="middle" dominant-baseline="central" x="'+x+'" y="'+y+'">'+length(gap)+'</text>');
  }
  root.append(svg);
  if(metrics.overlaps)parts.push(metrics.overlaps+' overlapping boxes');
  parts.push('Screen edge '+length(metrics.edge));
  if(hasRing() && d.i<iconBase && (metrics.disk>=0 || Math.hypot(d.x-p.side/2,d.y-p.side/2)<p.m[4]/2))parts.push('Disk edge '+length(metrics.disk));
  note.textContent=parts.join('   ·   ');
}
function overlay(p){
  const root=p.root.querySelector('.overlay');
  root.replaceChildren();if(!p.m)return;
  const place=(x,y,w,h,circle,active)=>{
    const node=document.createElement('i');
    const pct=n=>n/p.side*100+'%';
    Object.assign(node.style,{left:pct(x),top:pct(y),width:pct(w),height:pct(h),borderRadius:circle?'50%':'0'});
    if(active)node.className='target';root.append(node);
  };
  const mid=p.side/2;
  if(id('guides').checked){
    if(hasRing() && (!p.m[13]||page()===0)){
      for(const diameter of [2*p.m[3],2*p.m[18]])place(mid,mid,diameter,diameter,true);
    }
    if(hasRing() && !(p.m[13] && view().dataset.page==='Ring')){
      const safe=p.m[4]-2*p.m[28];
      place(mid,mid,safe,safe,true);
    }
    place(mid,mid,p.side,0);place(mid,mid,0,p.side);
  }
  for(const row of p.rows)if(row.i===p.hot || id('guides').checked)
    place((row.box[0]+row.box[2])/2,(row.box[1]+row.box[3])/2,row.box[2]-row.box[0],row.box[3]-row.box[1],false,row.i===p.hot);
  measure(p,root);
}
function applySize(){
  const native=scaleMode==='native',zoom=Number(id('zoom').value);
  document.body.classList.toggle('native',native);
  id('real').classList.toggle('on',!native && zoom===100);
  id('native').classList.toggle('on',native);
  id('amount').textContent=native?'1:1':zoom+'%';progress(id('zoom'));
  let highest=0;
  for(const p of panels){
    const dim=native?p.side/(devicePixelRatio||1):p.inch*scalePPI()*zoom/100;
    highest=Math.max(highest,dim);
    p.wrap.style.width=p.wrap.style.height=dim+'px';
  }
  document.documentElement.style.setProperty('--stage',Math.max(280,Math.ceil(highest)+86)+'px');
  const unit=scalePPI()/25.4;
  document.documentElement.style.setProperty('--calFit',Math.min(380,Math.ceil(50*unit+40))+'px');
  const length=[50,25,10,5].find(n=>n*unit<=$('#calibration').clientWidth)||5;
  id('ruler').style.width=length*unit+'px';
  if(+id('measured').dataset.reference!==length){
    id('measured').dataset.reference=length;
    id('measured').value=length;
    id('measured').min=length/4;
    id('marking').textContent=length+' mm';
    id('ruler').setAttribute('aria-label',length+' millimeter reference ruler');
  }
  id('calNote').textContent='Scale correction '+rounded(correction*100,1)+'% · Display width '+screen.width+' CSS px';
}
function palette(p){
  const box=p.root.querySelector('.palette'),tones=box.querySelector('.tones');
  const theme=viewName()==='Scheme'?['Black','Grey','Color'][Math.max(0,Math.min(2,id('theme').selectedIndex+focus))]:id('theme').value;
  box.hidden=theme==='Black'||layout()!=='ring';
  if(box.hidden)return;
  box.querySelector('summary').textContent=theme+' background';
  tones.replaceChildren();
  const options=theme==='Grey'?[['level','Grey level',6]]:[['black','Mix with black',p.tune],['grey','Mix with grey',p.grey]];
  for(const [key,label,base] of options){
    const row=document.createElement('div');row.className='tune';
    row.innerHTML='<label>'+label+' %</label><input type="number"><input type="range">';
    const controls=[...row.querySelectorAll('input')];
    for(const control of controls){
      Object.assign(control,{min:0,max:100,step:1,value:p.palette[key]??base});
      control.setAttribute('aria-label',label+' '+control.type);
      control.oninput=()=>{
        if(control.value===''||!control.checkValidity())return;
        remember(control);p.palette[key]=control.valueAsNumber;
        for(const other of controls)if(other!==control)other.value=control.value;
        progress(controls[1]);paint(p);
      };
      control.onchange=()=>{control.value=p.palette[key]??base;};
    }
    progress(controls[1]);tones.append(row);
  }
  box.querySelector('button').onclick=()=>{
    remember();for(const [key] of options)delete p.palette[key];draw();
  };
}
function draw(){
  if(!engine)return;
  id('error').textContent='';
  for(const p of panels){
    p.key=[page(),focus,layout()==='ring'?state.count:0,layout()==='lamps'?state.lamps:0].join('/');
    p.hot=-1;palette(p);paint(p);
  }
  applySize();
  const isMove=view().dataset.turn==='turn';
  id('prev').disabled=id('next').disabled=!isMove;
  const lower=['Gate','Review','ClockReview','Stand','Sitting'].includes(viewName());
  id('prev').textContent=lower?'↺':'‹';
  id('next').textContent=lower?'↻':'›';
  id('prev').title=lower?'Counterclockwise':'Previous choice';
  id('next').title=lower?'Clockwise':'Next choice';
  const a=panels[0],b=panels[1];
  id('position').textContent=!isMove?'Fixed view':page()===0?
    ((a.m?.[15]===b.m?.[15] && a.m?.[15]===0)?'Home':'Shortcut '+((a.m?.[15]||0)+1)):
    'Choice '+(focus>0?'+':'')+focus;
}
function selectPanel(p,name){
  const preset=profiles[name];
  if(preset)[p.side,p.inch,p.press,p.tune,p.grey]=preset;
  p.root.querySelector('.preset').selectedIndex=name;
  p.root.querySelector('.side').value=p.side;
  p.root.querySelector('.inch').value=p.inch;
  p.edits={};p.palette={};
}
function attach(root,name){
  root.append(id('board').content.cloneNode(true));
  const find=key=>root.querySelector(key);
  const p={root,canvas:find('canvas'),wrap:find('.wrap'),table:find('.line-editor'),dimensions:find('.dimensions'),
    note:find('.notice'),edits:{},tab:0,hot:-1};
  panels.push(p);
  selectPanel(p,name);
  find('.preset').onchange=e=>{remember();selectPanel(p,e.target.selectedIndex);draw();};
  for(const key of ['inch','side']){
    const input=find('.'+key);
    input.onchange=()=>{
      if(!input.checkValidity() || !input.value){input.value=p[key];return;}
      remember();p[key]=+input.value;find('.preset').selectedIndex=profiles.length;draw();
    };
  }
  const tabs=Array.from(root.querySelectorAll('.tabs button:not(.clear)'));
  tabs.forEach((el,i)=>{el.onclick=()=>{
    p.tab=i;tabs.forEach((t,j)=>t.classList.toggle('on',i===j));p.table.replaceChildren();table(p);
  };});
  find('.clear').onclick=()=>{remember();p.edits={};paint(p);};
  const hit=e=>{
    const rect=p.canvas.getBoundingClientRect();
    const x=(e.clientX-rect.left)/rect.width*p.side,y=(e.clientY-rect.top)/rect.height*p.side;
    const row=p.rows.filter(d=>x>=d.box[0]-3 && x<=d.box[2]+3 && y>=d.box[1]-3 && y<=d.box[3]+3)
      .sort((a,b)=>Math.hypot(a.x-x,a.y-y)-Math.hypot(b.x-x,b.y-y))[0] ||
      p.rows.find(d=>Math.abs(d.x-x)<=d.advance/2 && Math.abs(d.y-y)<=d.size/2);
    return {x,y,row};
  };
  let drag=null;
  p.canvas.onpointerdown=e=>{
    const {x,y,row}=hit(e);
    if(!row)return;
    tabs[Number(row.i>=iconBase)].click();
    drag={row,x,y,changed:false};
    p.canvas.setPointerCapture(e.pointerId);p.hot=row.i;overlay(p);
    const line=p.table.querySelector('[data-i="'+row.i+'"]');
    if(line)p.table.scrollTop=line.offsetTop-p.table.firstElementChild.offsetTop-30;
  };
  p.canvas.onpointermove=e=>{
    const {x,y,row}=hit(e);p.canvas.style.cursor=drag?'grabbing':row?'grab':'default';
    if(!drag)return;
    const d=drag.row,inside=n=>Math.max(0,Math.min(p.side-1,Math.round(n)));
    if(!drag.changed){remember();drag.changed=true;}
    const x1=inside(d.x+x-drag.x),y1=inside(d.y+y-drag.y);
    setPosition(p,d,[d.width===-2||x1===d.x?null:relative(p,x1),relative(p,d.width===-2?Math.min(y1,p.side/2-1):y1)]);
  };
  p.canvas.onlostpointercapture=()=>{drag=null;p.hot=-1;overlay(p);};
}
// Retain the live overrides in their original units, along with the pixels
// they actually produce on each screen. These are design samples, not a
// Home Assistant profile. Rendering another view must leave the editor alone.
function viewOption(key){
  const pageId=key.split('/')[0];
  return [...document.querySelectorAll('#screen option, #settingView option')].find(el=>el.dataset.id===pageId);
}
function editedViews(p){
  const views=[];
  for(const [key,edits] of Object.entries(p.edits)){
    if(!Object.keys(edits).length)continue;
    const option=viewOption(key);
    const q={...p,key,m:null};
    const entry={key,view:option.dataset.key,label:option.textContent};
    if(renderRows(q)){
      const [,button,gap,orbit,disk]=q.m;
      entry.geometryPx={button,gap,orbit,disk};
      entry.elements=q.rows.filter(d=>edits[d.i]).map(d=>({
        index:d.i,kind:d.i>=iconBase?'icon':'text',label:d.text,
        originalPx:{size:d.original,x:d.ox,y:d.oy},
        adjustedPx:{size:d.size,x:d.x,y:d.y},
        gapsPx:distances(q,d)
      }));
    }else entry.unavailable=true;
    views.push(entry);
  }
  return views;
}
function readLayout(data){
  const check=ok=>{if(!ok)throw new Error('Invalid layout');};
  const between=(n,lo,hi)=>Number.isFinite(n)&&n>=lo&&n<=hi;
  const integer=(n,lo,hi)=>Number.isInteger(n)&&between(n,lo,hi);
  const next=JSON.parse(snapshot());
  check((data.version===undefined||data.version===2)&&Array.isArray(data.panels)&&data.panels.length===2);
  const oldBase=data.iconBase??32;
  check(oldBase===32||oldBase===iconBase);
  const {buttonPercent:button,edgeGapPercent:gap,iconPercent:icon,housePercent:house,exponent,count,lamps}=data.layout;
  next.state={button,gap,icon,house,exponent,count,lamps};
  for(const [k,,,lo,hi,step] of settings)check((step===1?integer:between)(next.state[k],lo,hi));
  check(integer(data.focus,-10000,10000));
  next.focus=data.focus;
  for(const [k,v] of Object.entries({screen:data.screen,theme:data.theme,mark:data.homeIcon,
    sizes:data.sizeUnits,units:data.positionMode??data.positions})){
    check([...id(k).options].some(opt=>opt.value===v));
    next.fields[k]=v;
  }
  if(data.screen==='Settings'){
    check([...id('settingView').options].some(opt=>opt.value===data.view));
    next.fields.settingView=data.view;
  }
  check(/^#[0-9a-f]{6}$/i.test(data.homeColor));
  next.fields.accent=data.homeColor;
  next.fields.link=data.link===true;
  next.fields.guides=data.guides===true;
  next.panels=data.panels.map((p,i)=>{
    const preset=[...panels[i].root.querySelector('.preset').options].findIndex(o=>o.value===p.name);
    check(preset>=0&&integer(p.side,240,800)&&p.side%2===0&&between(p.diameterInches,1,5));
    const source=profiles[preset]||profiles[p.basePreset]||profiles[i];
    const palette={};
    for(const [k,v] of Object.entries(p.palette)){
      check(['black','grey','level'].includes(k)&&integer(v,0,100));
      palette[k]=v;
    }
    const edits={};
    for(const [key,rows] of Object.entries(p.adjustments)){
      check(/^\d+\/-?\d+\/\d+\/\d+$/.test(key)&&viewOption(key));
      const [,step,buttons,lights]=key.split('/').map(Number);
      check(integer(step,-10000,10000)&&(!buttons||integer(buttons,3,11))&&(!lights||integer(lights,2,14)));
      edits[key]={};
      for(const [i,values] of Object.entries(rows)){
        check(/^\d+$/.test(i)&&integer(+i,0,oldBase*2-1)&&Array.isArray(values)&&values.length===3);
        edits[key][+i>=oldBase?+i+iconBase-oldBase:+i]=values.map((v,j)=>{
          if(v===-1||integer(v,j?0:4,j?799:320))return v;
          const field=j?'unit':'sizeUnit';
          check((j?['screen','disk']:['screen','diameter']).includes(v[field])&&between(v.value,-10000,10000));
          return {[field]:v[field],value:v.value};
        });
      }
    }
    return {preset,side:p.side,inch:p.diameterInches,press:source[2],tune:source[3],grey:source[4],palette,edits,tab:0};
  });
  return next;
}
function init(){
  setup();attach(id('a'),0);attach(id('b'),1);
  id('screen').onchange=id('settingView').onchange=()=>{focus=0;updateShared();draw();};
  id('units').onchange=id('sizes').onchange=()=>{updateUnits();draw();};
  id('undo').onclick=undo;
  addEventListener('pointerdown',()=>{lastInput=null;},true);
  addEventListener('focusout',()=>{lastInput=null;},true);
  addEventListener('keydown',e=>{if((e.metaKey||e.ctrlKey)&&e.key.toLowerCase()==='z'&&!e.shiftKey){e.preventDefault();undo();}});
  for(const name of ['theme','guides','mark','accent']){
    const input=id(name);
    let before;
    input.addEventListener('pointerdown',()=>{before=snapshot();});
    input.addEventListener('focus',()=>{before=snapshot();});
    input.oninput=()=>{if(before && lastInput!==input){undoStack.push(before);id('undo').disabled=false;lastInput=input;}updateShared();draw();};
  }
  function step(dir){
    // Focus is the net detent count in the offline fixture. Do not bank
    // extra turns against an end stop when comparing the lower controls.
    const key=viewName();
    if(key==='Gate')focus=Math.max(-1,Math.min(1,focus+dir));
    else if(['ClockReview','Review'].includes(key) && panels.every(p=>p.m&&!p.m[13]))
      focus=Math.max(-1,Math.min(0,focus+dir));
    else if(['Stand','Sitting'].includes(key))focus=Math.max(-2,Math.min(0,focus+dir));
    else focus+=dir;
    draw();
  }
  id('prev').onclick=()=>step(-1);id('next').onclick=()=>step(1);
  id('real').onclick=()=>{id('zoom').value=100;scaleMode='real';applySize();};
  id('native').onclick=()=>{scaleMode='native';applySize();};
  id('zoom').oninput=()=>{scaleMode='real';applySize();};
  id('defaults').onclick=()=>{remember();defaults();draw();};
  id('reset').onclick=()=>{
    remember();focus=0;id('screen').selectedIndex=id('settingView').selectedIndex=0;id('theme').selectedIndex=2;
    id('guides').checked=id('link').checked=false;id('units').value='auto';id('sizes').value='px';defaults();
    panels.forEach((p,i)=>{selectPanel(p,i);p.root.querySelector('.type').click();});
    id('real').click();draw();
  };
  const calibrate=k=>{
    correction=Math.min(5,Math.max(.15,k));
    try{localStorage.setItem('dial-scale-'+screen.width,String(k));}catch{}
    id('measured').value=id('measured').dataset.reference;id('real').click();
  };
  id('calibrate').onclick=()=>{
    const el=id('measured');
    if(el.value&&el.reportValidity())calibrate(correction*Number(el.dataset.reference)/Number(el.value));
  };
  id('undoCal').onclick=()=>calibrate(1);
  id('credits').onclick=()=>$('dialog').showModal();
  id('openLayout').onclick=()=>id('layoutFile').click();
  id('layoutFile').onchange=async e=>{
    const file=e.target.files[0];
    if(!file)return;
    e.target.value='';
    try{
      const saved=readLayout(JSON.parse(await file.text()));
      remember();
      restore(saved);
    }catch{
      id('error').textContent='Could not open that layout. Choose a Dial studio JSON file.';
    }
  };
  id('save').onclick=()=>{
    const data={version:2,iconBase,positionMode:id('units').value,link:id('link').checked,guides:id('guides').checked,screen:id('screen').value,focus,theme:id('theme').value,layout:{buttonPercent:state.button,edgeGapPercent:state.gap,iconPercent:state.icon,housePercent:state.house,exponent:state.exponent,count:state.count,lamps:state.lamps},sizeUnits:id('sizes').value,
      view:view().textContent,positions:units(),homeIcon:id('mark').value,homeColor:id('accent').value,panels:panels.map(p=>({
        name:p.root.querySelector('.preset').value,side:p.side,diameterInches:p.inch,
        basePreset:profiles.findIndex(v=>v[2]===p.press&&v[3]===p.tune&&v[4]===p.grey),
        editedViews:editedViews(p),palette:p.palette,geometry:p.m?Object.fromEntries(p.metrics):null,lines:p.rows.map(d=>({...d,kind:d.i>=iconBase?'icon':'text',spacing:distances(p,d),sizeScreenPercent:rounded(d.size*100/p.side,3),sizeDiskPercent:rounded(d.size*100/p.m[4],3),xPercent:relative(p,d.x,'screen'),yPercent:relative(p,d.y,'screen')})),
        formulas:p.m?formulas(p):[],adjustments:p.edits
      }))};
    const a=document.createElement('a');a.download='dial-layout.json';
    a.href=URL.createObjectURL(new Blob([JSON.stringify(data,null,2)],{type:'application/json'}));
    a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2000);
  };
  addEventListener('resize',applySize);id('calibration').ontoggle=applySize;
  addEventListener('keydown',e=>{
    if(!['INPUT','SELECT','BUTTON'].includes(e.target.tagName) && !$('dialog').open){
      if(e.key==='ArrowRight')id('next').click();if(e.key==='ArrowLeft')id('prev').click();
    }
  });
  // A local link can open a specific screen without touching a saved layout.
  const showLinkedView=()=>{
    const key=location.hash.slice(1);
    const option=Array.from(document.querySelectorAll('option[data-key]')).find(o=>o.dataset.key===key);
    if(!option)return false;
    id('screen').value=option.parentElement.id==='settingView'?'Settings':option.value;
    id('settingView').value=option.parentElement.id==='settingView'?option.value:'Settings';
    id('screen').onchange();
    return true;
  };
  addEventListener('hashchange',showLinkedView);
  if(!showLinkedView())draw();
}
try{
  const bin=Uint8Array.from(atob(id('wasm').textContent.trim()),s=>s.charCodeAt(0));
  const wasi={fd_close:()=>8,fd_seek:()=>8,fd_write:()=>8};
  WebAssembly.instantiate(bin,{wasi_snapshot_preview1:wasi}).then(result=>{
    engine=result.instance.exports;engine._initialize();init();
  }).catch(e=>{id('error').textContent=String(e);});
}catch(e){id('error').textContent=String(e);}

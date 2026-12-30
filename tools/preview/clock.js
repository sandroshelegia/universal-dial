'use strict';
const el=id=>document.getElementById(id);
const tabs=[...el('variants').children], dec=new TextDecoder();
const roles={
  sky:['Weather icon',48,'weather'],outside:['Outside',0,'weather'],range:['Low / High',1],
  time:['Time',2],date:['Date',3],button:['Scene button',47,'scene'],scene:['Scene icon',49,'scene'],
  house:['Room icon',48,'pair'],room:['Room',0,'pair'],dot:['Separator',2,'pair'],
  otherSky:['Weather icon',49,'pair'],otherTemp:['Outside',1,'pair']
};
const state={};let initial,engine,mode='Clock',selected='time',active=false,drag,rows,comparison;
const past=[],future=[];
// Sample routes use the same C++ gesture fixtures as the full simulator.
// The three control rows have one shared set of coordinates and sizes.
// Symbols and main-ring summaries have independent roles.
const ringNames=['Home','AC','Heating','Lights','Weather','Cameras','Gate','Settings'];
const screens=Object.fromEntries(ringNames.map((label,i)=>['Ring'+i,[label,'Main',i]]));
Object.assign(screens,{
  Thermostat:['AC controls'],UnitHeat:['Heating controls'],Units:['Device picker'],UnitOff:['AC off'],
  UnitOffline:['AC unavailable'],UnitStart:['AC starting'],Target:['Set temperature'],Mode:['Mode'],Fan:['Fan speed'],Swing:['Swing'],
  Presets:['Preset'],Fire:['Fireplace'],Flame:['Flame level'],FireMode:['Fireplace mode'],FireTarget:['Fireplace temperature'],
  LampPick:['Light picker','Lights',1],LampBack:['Lights · Back','Lights',0],LampOn:['Lamp on'],LampOff:['Lamp off'],LampMenu:['Light controls'],Dimmer:['Dimmer'],Kelvin:['White temperature'],Hue:['Light color'],
  Scenes:['Scenes'],Confirm:['Confirm scene'],Routines:['Routines'],
  Desk:['Desk'],DeskSplit:['Desk · different times'],Stand:['Desk · standing'],Sitting:['Desk · sitting'],Settings:['Settings'],Bright:['Brightness'],
  Dim:['Idle brightness'],Idle:['Idle time'],Scheme:['Color theme'],Motion:['Animations'],Haptic:['Haptics'],Flip:['Flip display']
});
// Matched views make the same control easy to compare before and after a tap.
const browseEdit={Thermostat:'Target',Settings:'Bright',Fire:'Flame',LampMenu:'Dimmer'};
const editBrowse=Object.fromEntries(Object.entries(browseEdit).map(([a,b])=>[b,a]));
const originalRing={diameter:92,gap:8,regular:60,home:60};
const limits={diameter:[78,102,'Button'],gap:[4,14,'Gap'],regular:[28,76,'Icon'],home:[28,76,'Home icon']};
const baseStyles={Heading:34,Number:70,Choice:38,Caption:26,Symbol:80};
let ring={...originalRing},style={...baseStyles},linked=true,accent='edit';
const menuKeys={},styleOf={},outer={};
const rowOf={},anchor={},rowNames=['Upper','Middle','Lower'];
const geometry={},painted={480:{},360:{}};
const textKey=k=>roles[k][1]<48;
const section=k=>!screens[k]?0:k.startsWith('Ring')?1:2;
const corrected=key=>linked && styleOf[key] ? [style[styleOf[key]],...state[key].slice(1)]:state[key];
function infer(m,mem,side,seed){
  if(seed)menuKeys[mode]=[];
  if(side===480)for(const k of Object.keys(outer))delete outer[k];
  const mid=side/2;
  for(let i=0;i<96;i++){
    if(i<48?i>=m[14]:i-48>=m[20])continue;
    const ptr=engine.lines()+96*i;
    const [size,x,y]=new Int32Array(mem,ptr,3);
    const text=dec.decode(new Uint8Array(mem,ptr+32,64)).split(String.fromCharCode(0))[0];
    if(seed ? Math.hypot(x-mid,y-mid)>m[4]/2+3 : !menuKeys[mode].includes(mode+'_'+i)){
      if(i>=48 && side===480)outer[i]={x,y,text};
      continue;
    }
    if(!seed)continue;
    const key=mode+'_'+i;
    const dist=Math.abs(y-mid);
    const type=i>=48?(size===80?'Symbol':null):
      dist<12?(size<50||!/^[-0-9]/.test(text)?'Choice':'Number'):y<mid?'Heading':'Caption';
    // Read semantic row centers from the renderer before applying edits.
    const initialLower=engine.lowerOffset();
    const row=rowNames[[mid-m[25],mid,mid+(section(mode)===2?initialLower:m[25])].indexOf(y)];
    const desk=["Desk","DeskSplit","Stand","Sitting"].includes(mode);
    if(section(mode)===2 && row && !desk){
      rowOf[key]=row;
      if(i<48 && x===mid && !anchor[row])anchor[row]=key;
    }
    let group=row||key;
    if(desk)group=key;
    roles[key]=[i>=48?text.replace(/-/g,' '):text,i,mode+group];
    styleOf[key]=desk || (rowOf[key] && i<48)?null:type;
    state[key]=[size,x,y];
    menuKeys[mode].push(key);
  }
  if(seed)menuKeys[mode].sort((a,b)=>state[a][2]-state[b][2]||state[a][1]-state[b][1]);
}
function renderView(side){
  const isMenu=!!screens[mode], [,view=mode,focus=0]=screens[mode]||[];
  const ratios=[0,1,2,3,4].map(i=>engine.defaultRatio(i));
  if(isMenu){
    ratios[0]=ring.diameter/480;
    ratios[1]=ring.gap/480;
    ratios[3]=round(ring.regular,side)/round(ring.diameter,side);
    ratios[4]=round(ring.home,side)/round(ring.diameter,side);
  }
  engine.editAccent(+(accent==='edit'));
  return engine.render(side,side===480?2.1:1.8,...ratios,8,6,views[view],focus,+el('theme').value,+(side===480),50,50,0,0xe13e4c,-1,-1,-1);
}
function nav(){
  const group=section(mode);
  el('section').selectedIndex=group;
  el('variants').hidden=group!==0;
  el('menu').hidden=el('ringTools').hidden=group===0;
  el('pair').hidden=!browseEdit[mode]&&!editBrowse[mode];
  el('pair').textContent=browseEdit[mode]?'Show edit':'Show menu';
  el('link').checked=linked;
  el('accent').hidden=group!==2;el('accent').value=accent;
  el('link').parentElement.hidden=group===2;
  if(group){
    const opts=Object.keys(screens).filter(k=>section(k)===group);
    el('screen').replaceChildren(...opts.map(k=>new Option(screens[k][0],k)));
    el('screen').value=mode;
  }
  el('title').textContent=['Clock layout','Main ring','Inner disk'][group];
}
function openScreen(key){
  mode=key;active=false;
  const ids=keys();
  selected=ids.find(k=>rowOf[k]==='Middle'||styleOf[k]==='Number'||styleOf[k]==='Choice'||styleOf[k]==='Symbol')||(screens[key]?ids[0]:'time');
  fields();refresh();
}
function initMenus(){
  for(const [key,[min,max,label]] of Object.entries(limits)){
    const f=document.createElement('input'),l=document.createElement('label');
    l.textContent=label;f.type='number';f.id='ring-'+key;f.min=min;f.max=max;f.step=1;f.value=ring[key];
    f.title=label+' in px · '+min+' to '+max;
    f.oninput=()=>{if(f.value && f.validity.valid){mark();ring[key]=+f.value;refresh(f);}};
    f.onblur=()=>{f.value=ring[key];};
    l.append(f);el('ringControls').append(l);
  }
  el('section').onchange=e=>openScreen(['Clock','Ring0','Thermostat'][e.target.selectedIndex]);
  el('screen').onchange=e=>openScreen(e.target.value);
  const cycle=step=>{
    const s=el('screen');
    openScreen(s.options[(s.selectedIndex+step+s.options.length)%s.options.length].value);
  };
  el('pair').onclick=()=>openScreen(browseEdit[mode]||editBrowse[mode]);
  el('prev').onclick=()=>cycle(-1);el('next').onclick=()=>cycle(1);
  el('accent').onchange=e=>{mark();accent=e.target.value;refresh();};
  el('theme').onchange=()=>refresh();
  el('link').onchange=()=>{mark();linked=el('link').checked;refresh();};
}
function rollup(){
  return {mode,selected,state,linked,ring,style,accent};
}
function reset(items){
  mark();
  const affected=new Set(items);
  for(const k of items)if(rowOf[k]){
    for(const i in rowOf)if(rowOf[i]===rowOf[k])affected.add(i);
  }
  for(const k of affected){
    const type=styleOf[k];
    state[k]=initial[k].slice();
    if(linked&&type)style[type]=baseStyles[type];
  }
  refresh();
}
function keys(view=mode){
  if(screens[view])return menuKeys[view];
  if(view==='ClockRoom')return ['house','room','dot','otherSky','otherTemp','time','date'];
  return ['sky','outside','range','time','date'].concat(view==='Clock'?[]:['button','scene']);
}
function index(key,view=mode){
  return roles[key][1]+(view==='ClockRoom' && (key==='time'||key==='date')?1:0);
}
const round=(n,side)=>Math.round(n*side/480);
const scaled=(key,n)=>corrected(key).map(v=>round(v,n));
function draw(side,canvas,seed=false){
  const edits=new Int32Array(engine.memory.buffer,engine.changes(),96*3);
  edits.fill(-1);
  if(!seed)for(const key of keys())edits.set(scaled(key,side),index(key)*3);
  const ptr=renderView(side);
  if(!ptr)throw Error('Cannot draw this view.');
  const mem=engine.memory.buffer,m=new Int32Array(mem,engine.stats(),32);
  if(screens[mode]){
    infer(m,mem,side,seed);
    geometry[side]={radius:m[4]/2,inset:m[28]};
  }
  const result={};
  for(const key of keys()){
    const i=index(key);
    if(key==='button'){
      if(seed)state[key]=[m[1],side/2,side/2+m[3]/2];
      const [d,x,y]=scaled(key,side);
      result[key]=[x-d/2,y-d/2,x+d/2,y+d/2,Math.ceil(Math.hypot(x-side/2,y-side/2)+d/2)];
      continue;
    }
    if(i<48?i>=m[14]:i-48>=m[20])throw Error('Clock elements changed. Refresh the editor.');
    const a=new Int32Array(mem,engine.lines()+96*i,8);
    if(seed)state[key]=[rowOf[key] && i<48?a[5]:a[0],a[1],a[2]];
    painted[side][key]=a[0];
    const box=Array.from(new Int32Array(mem,engine.bounds()+i*20,5));
    result[key]=box;
  }
  if(canvas){
    const ctx=canvas.getContext('2d'),image=ctx.createImageData(side,side),rgb=image.data;
    const bits=new Uint8Array(mem,ptr,2*side*side);
    for(let i=0,j=0;i<bits.length;i+=2,j+=4){
      const v=bits[i]*256+bits[i+1],r=v>>11,g=(v>>5)&63,b=v&31;
      rgb[j]=r*255/31;rgb[j+1]=g*255/63;rgb[j+2]=b*255/31;rgb[j+3]=255;
    }
    ctx.putImageData(image,0,0);
  }
  return result;
}
// Studio uses the 480 px design as its editable master. Keep coordinates
// in the layout (including any subsequent manual edits) and scale once.
function designDefaults(){
  const middle=240,offset=104;
  state.time=[174,middle,middle];
  state.date=[40,middle,middle+offset];
  state.range=[30,middle,middle-offset];
  state.sky[0]=40;
  state.scene[0]=60;
  for(const key of keys('ClockRoom').filter(k=>groupOf(k)==='pair')){
    state[key][0]=40;
    state[key][2]=middle-offset;
  }
  // The artist edits a row as a group. Measure its actual painted widths
  // after changing the type, including icon whitespace and glyph bearings.
  // Seed once only. Dragging, nudging and opening layouts stay literal.
  for(const view of ['Clock','ClockRoom',...Object.keys(screens).filter(k=>section(k)===1)]){
    mode=view;
    const groups=new Map();
    for(const k of keys()){
      if(mode==='Ring7' && !textKey(k))state[k][0]=state[k][2]===middle?45:22;
      if(section(mode)===1)state[k][0]=corrected(k)[0];
      const group=groupOf(k);
      if(!groups.has(group))groups.set(group,[]);
      groups.get(group).push(k);
    }
    const boxes=draw(480,null);
    for(const [name,items] of groups){
      if(items.length<2 || name==='pair')continue;
      const widths=items.map(k=>boxes[k][2]-boxes[k][0]);
      const gaps=items.map((k,i)=>{
        if(i===0)return 0;
        if(name==='weather')return 14;
        if(!textKey(k))return textKey(items[i-1])?10:16;
        return state[k][2]===middle?8:6;
      });
      let left=Math.round(middle-widths.reduce((sum,w,i)=>sum+w+gaps[i],0)/2);
      for(const [i,k] of items.entries()){
        left+=gaps[i];
        state[k][1]+=left-boxes[k][0];
        left+=widths[i];
      }
    }
  }
}
function zoom(){
  const pane=el('stage').clientWidth-40,compare=el('compare').checked;
  const ppi=Math.hypot(3840,2160)/27*screen.width/3840;
  const scale=el('zoom').value;
  let a=scale==='real'?2.1*ppi:scale==='native'?480/devicePixelRatio:Math.min(780,Math.max(375,window.innerHeight*.67),compare&&pane>610?(pane-54)/1.75:pane);
  let b=scale==='real'?1.8*ppi:scale==='native'?360/devicePixelRatio:a*.75;
  el('comparison').hidden=!compare;
  for(const [id,w] of [['mainFace',a],['smallFace',b]])el(id).style.width=Math.min(w,pane)+'px';
  el('stage').style.flexWrap=compare&&a+b+28>pane?'wrap':'nowrap';
  el('readout').textContent=scale==='real'?'27″ 4K estimate · 2.1″ and 1.8″ at 100% zoom':scale==='native'?'Native pixels at 100% browser zoom':'480 px source'+(compare?'   →   360 px at 75%':'');
}
function snap(){return JSON.stringify(rollup());}
function mark(before=snap()){past.push(before);if(past.length>100)past.shift();future.length=0;}
function restore(data){
  const item=JSON.parse(data);Object.assign(state,item.state);mode=item.mode;selected=item.selected;style=item.style;ring=item.ring;linked=item.linked;accent=item.accent==='middle'?'middle':'edit';
  active=true;fields();refresh();
}
function undo(from,to){if(from.length){to.push(snap());restore(from.pop());}}
function pick(k){
  selected=k;active=true;
  for(const node of el('fields').children)node.classList.toggle('active',node.dataset.k===selected);
  inspect();
}
const groupOf=k=>roles[k][2]||k;
function moving(k){
  const group=el('group').checked;
  // Text always moves as a row across every menu. The optional group
  // switch also carries its accompanying glyphs, preserving their offsets.
  if(rowOf[k] && (textKey(k)||group))
    return Object.keys(rowOf).filter(i=>rowOf[i]===rowOf[k] && (group||textKey(i)));
  return keys().filter(i=>i===k || (el('group').checked && groupOf(k)===groupOf(i)));
}
function move(k,dx,dy,source){
  const list=moving(k);
  for(const [j,delta] of [[1,dx],[2,dy]]){
    const values=list.map(i=>source[i][j]);
    const d=Math.max(-Math.min(...values),Math.min(479-Math.max(...values),Math.round(delta)));
    for(const i of list)state[i][j]=source[i][j]+d;
  }
}
function fields(){
  nav();el('fields').replaceChildren();
  for(const t of tabs)t.setAttribute('aria-pressed',t.dataset.id===mode);
  for(const k of keys()){
    const line=document.createElement('div');line.className='line';line.dataset.k=k;
    const button=document.createElement('button');button.textContent=roles[k][0];button.onclick=()=>{el('face').focus({preventScroll:true});pick(k);};
    if(rowOf[k]){
      const name=document.createElement('span');name.className='rowName';
      name.textContent=rowOf[k];button.prepend(name);
    }
    line.append(button);
    for(const [j,label] of ['size','X','Y'].entries()){
      const f=document.createElement('input');f.type='number';f.step=1;f.min=j?0:4;f.max=j?479:320;
      f.id=k+'-'+j;f.setAttribute('aria-label',roles[k][0]+' '+label);
      let saved=false;
      f.onfocus=()=>{saved=false;pick(k);};
      f.oninput=()=>{
        if(f.value===''||!f.validity.valid)return;
        const v=+f.value;if(v===corrected(k)[j])return;
        if(!saved){mark();saved=true;}
        if(j)move(k,j===1?v-state[k][1]:0,j===2?v-state[k][2]:0,state);
        else if(rowOf[k]){
          for(const i in rowOf)if(rowOf[i]===rowOf[k])state[i][0]=v;
        }
        else if(linked&&styleOf[k])style[styleOf[k]]=v;
        else state[k][0]=v;
        refresh(f);
      };
      f.onblur=()=>{f.value=corrected(k)[j];};
      f.onkeydown=e=>{if(e.key==='Enter')f.blur();};
      line.append(f);
    }
    el('fields').append(line);
  }
}
function inspect(){
  const [l,t,r,b,d]=rows[selected], [s,x,y]=corrected(selected), small=scaled(selected,360);
  const menu=!!screens[mode],limit=menu?geometry[480].radius:240;
  const smallLimit=menu?geometry[360].radius:180;
  const outside=keys().filter(k=>rows[k][4]>limit||rows[k][2]<=rows[k][0]||comparison[k][4]>smallLimit);
  if(menu){
    const role=styleOf[selected];
    const inner=section(mode)===2;
    const tip=accent==='middle'?'The middle keeps the active color.':
      engine.isEditing()?'Editing · The upper label takes the active color.':'Browsing · The middle takes the active color.';
    el('linkInfo').textContent=inner?tip+' Row edits apply to all inner screens.':
      !linked?'Individual sizes for this screen.':role?role+' size applies across the main ring.':'This icon has its own size.';
    el('ringInfo').textContent='Disk '+2*limit+' / '+2*smallLimit+' px'+
      (inner?'  ·  Dot inset '+geometry[480].inset+' / '+geometry[360].inset+' px':'');
  }
  const collisions=new Set();
  let top=Infinity,below=Infinity;
  for(const k of keys()){
    const [a,c,u,v]=rows[k];
    if(k!==selected && groupOf(k)!==groupOf(selected) && a<r && u>l){
      if(v<=t)top=Math.min(top,t-v);
      if(c>=b)below=Math.min(below,c-b);
    }
    for(const z of keys()){
      if(k===z||groupOf(k)==='scene'&&groupOf(z)==='scene')continue;
      const [x0,y0,x1,y1]=rows[z];
      const [sl,st,sr,sb]=comparison[k],[zl,zt,zr,zb]=comparison[z];
      if((a<x1 && u>x0 && c<y1 && v>y0)||(sl<zr && sr>zl && st<zb && sb>zt)){collisions.add(roles[k][0]);collisions.add(roles[z][0]);}
    }
  }
  const shown=(side,size)=>rowOf[selected] && painted[side][selected]!==size
    ?size+' px · fitted to '+painted[side][selected]+' px':size+' px';
  el('selection').textContent=roles[selected][0]+' · '+shown(480,s);
  el('metrics').textContent=[(r-l)+' × '+(b-t)+' px visible',Number.isFinite(top)?top+' px above':'',Number.isFinite(below)?below+' px below':'',limit-d+' px to '+(menu?'disk rim':'edge')].filter(Boolean).join(' · ');
  el('scaled').textContent=shown(360,small[0])+' · X '+small[1]+' · Y '+small[2];
  el('status').textContent=outside.length?'Check the edge near '+outside.map(k=>roles[k][0]).join(', '):collisions.size?'Overlapping bounds — '+[...collisions].join(', '):'';
  let guide='';
  if(active&&el('guides').checked){
    guide='<path d="M0 240H480 M240 0V480" stroke="#7aaccd" stroke-opacity=".58" stroke-dasharray="3 4"/>';
    for(const k of moving(selected)){
      if(!rows[k])continue;
      const [a,c,u,v]=rows[k];
      guide+='<rect x="'+(a-3)+'" y="'+(c-3)+'" width="'+(u-a+6)+'" height="'+(v-c+6)+'" rx="3" stroke="#5fdfea" fill="none" stroke-opacity="'+(k===selected?'1':'.52')+'"/>';
    }
    guide+='<path d="M'+(x-4)+' '+y+'h8M'+x+' '+(y-4)+'v8" stroke="#62e3de" stroke-width="1.5"/>';
  }
  el('overlay').innerHTML=guide;
}
function refresh(exclude){
  for(const key of Object.keys(ring)){
    const f=el('ring-'+key);if(f!==exclude)f.value=ring[key];
  }
  rows=draw(480,el('face'));comparison=draw(360,el('small'));
  for(const k of keys())for(let j=0;j<3;j++){
    const f=el(k+'-'+j);if(f!==exclude)f.value=corrected(k)[j];
  }
  for(const node of el('fields').children)node.classList.toggle('active',active&&node.dataset.k===selected);
  el('undo').disabled=!past.length;el('redo').disabled=!future.length;
  inspect();
}
function pointer(e){
  const rect=el('face').getBoundingClientRect(),x=(e.clientX-rect.left)*480/rect.width,y=(e.clientY-rect.top)*480/rect.height;
  const key=[...keys()].sort((a,b)=>(a==='button')-(b==='button')).find(k=>{
    const [l,t,r,b]=rows[k];return x>=l-4 && x<=r+4 && y>=t-4 && y<=b+4;
  });
  return {key,x,y};
}
function download(file,name){
  const a=document.createElement('a');a.href=URL.createObjectURL(file);a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),30000);
}
async function start(){
  const bytes=Uint8Array.from(atob(el('wasm').textContent.trim()),s=>s.charCodeAt(0));
  const wasm=await WebAssembly.instantiate(bytes,{wasi_snapshot_preview1:{fd_close:()=>8,fd_seek:()=>8,fd_write:()=>8}});
  engine=wasm.instance.exports;engine._initialize();engine.clockEditor();
  for(const tab of tabs){mode=tab.dataset.id;draw(480,null,true);}
  for(const k of Object.keys(screens)){mode=k;draw(480,null,true);}
  designDefaults();
  initMenus();
  initial=JSON.parse(JSON.stringify(state));mode='Clock';
  for(const tab of tabs)tab.onclick=()=>{mode=tab.dataset.id;if(!keys().includes(selected))selected='time';active=false;fields();refresh();};
  const face=el('face');
  face.onpointerdown=e=>{
    const p=pointer(e);
    if(!p.key){
      if(screens[mode] && !['LampPick','LampBack','LampMenu','Dimmer','Hue','Kelvin'].includes(mode)){
        const k=Object.values(outer).find(v=>Math.hypot(p.x-v.x,p.y-v.y)<=ring.diameter/2);
        if(k){
          const i=(Math.round(Math.atan2(k.x-240,240-k.y)*4/Math.PI)+8)%8;
          if(mode==='Ring'+i)openScreen(['Clock','Thermostat','UnitHeat','LampPick',mode,mode,mode,'Settings'][i]);
          else openScreen('Ring'+i);
          return;
        }
      }
      active=false;refresh();return;
    }
    e.preventDefault();face.focus({preventScroll:true});pick(p.key);
    face.setPointerCapture(e.pointerId);
    drag={...p,before:snap(),from:JSON.parse(JSON.stringify(state)),moved:false};
  };
  face.onpointermove=e=>{
    const p=pointer(e);
    face.style.cursor=drag?'grabbing':p.key?'grab':'default';
    if(!drag)return;
    const dx=Math.round(p.x-drag.x),dy=Math.round(p.y-drag.y);
    if(!drag.moved){if(!dx&&!dy)return;mark(drag.before);drag.moved=true;}
    move(drag.key,dx,dy,drag.from);refresh();
  };
  face.onlostpointercapture=()=>{drag=null;face.style.cursor='grab';};
  el('undo').onclick=()=>undo(past,future);el('redo').onclick=()=>undo(future,past);
  el('reset').onclick=()=>{active=false;reset(keys());if(screens[mode])ring={...originalRing};refresh();};
  el('resetOne').onclick=()=>reset(moving(selected));
  el('zoom').onchange=el('compare').onchange=zoom;
  el('guides').onchange=el('group').onchange=inspect;
  window.onresize=zoom;
  window.onkeydown=e=>{
    if(e.target.matches('input,select'))return;
    if((e.metaKey||e.ctrlKey)&&e.key.toLowerCase()==='z'){e.preventDefault();el(e.shiftKey?'redo':'undo').click();return;}
    if(e.key==='Escape'){active=false;refresh();return;}
    if(e.key.toLowerCase()==='g'){el('guides').click();return;}
    const dir={ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowUp:[0,-1],ArrowDown:[0,1]}[e.key];
    if(dir){e.preventDefault();if(!e.repeat)mark();active=true;const step=e.shiftKey?10:1;move(selected,dir[0]*step,dir[1]*step,state);refresh();}
  };
  el('save').onclick=()=>{
    const settings={format:'unified-dial-studio-v1',side:480,...rollup(),innerRows:Object.fromEntries(rowNames.map(row=>[row,state[anchor[row]]])),units:['size','x','y'],resolved480:Object.fromEntries(Object.keys(state).map(k=>[k,corrected(k)])),scaled360:Object.fromEntries(Object.keys(state).map(k=>[k,scaled(k,360)]))};
    download(new Blob([JSON.stringify(settings,null,2)],{type:'application/json'}),'dial-studio.json');
  };
  el('png').onclick=()=>{
    const out=document.createElement('canvas');out.width=out.height=480;
    const ctx=out.getContext('2d');ctx.beginPath();ctx.arc(240,240,240,0,Math.PI*2);ctx.clip();ctx.drawImage(face,0,0);
    out.toBlob(blob=>download(blob,'dial-'+mode+'-480.png'));
  };
  el('open').onclick=()=>el('file').click();
  el('file').onchange=async e=>{
    try{
      const data=JSON.parse(await e.target.files[0].text());
      if(data.format!=='unified-dial-studio-v1'||data.side!==480||![...tabs.map(t=>t.dataset.id),...Object.keys(screens)].includes(data.mode))throw Error();
      // Older exports recorded two scale labels before the actual rows.
      // Keep the old selection on its row, or select the target value if
      // the person had picked a label that no longer exists.
      for(const view of ['Target','FireTarget']){
        const id=i=>view+'_'+i;
        if(!Object.hasOwn(data.state,id(4)))continue;
        if(data.mode===view){
          const row=[2,3,4].findIndex(i=>data.selected===id(i));
          data.selected=id(row<0?1:row);
        }
        for(let i=0;i<3;i++)data.state[id(i)]=data.state[id(i+2)];
      }
      const clean={};
      for(const key of Object.keys(initial)){
        // Keep old exports usable when a new sample is added.
        const a=data.state[key]??initial[key];
        if(!Array.isArray(a)||a.length!==3||!a.every((v,i)=>Number.isInteger(v)&&v>=(i?0:4)&&v<=(i?479:320)))throw Error();
        clean[key]=a;
      }
      const sizes={},geometry={};
      for(const [k,[min,max]] of Object.entries(limits)){
        const value=data.ring[k];if(!Number.isInteger(value)||value<min||value>max)throw Error();geometry[k]=value;
      }
      for(const k of Object.keys(baseStyles)){
        const value=data.style[k];if(!Number.isInteger(value)||value<4||value>320)throw Error();sizes[k]=value;
      }
      // Older layouts could store a different size and position on
      // every screen. Migrate once, without changing clock or ring edits.
      for(const row of rowNames){
        const ref=anchor[row],base=initial[ref];
        const sample=keys(data.mode).find(k=>rowOf[k]===row && textKey(k) && initial[k][1]===240)||ref;
        const master=data.innerRows?.[row]||clean[sample];
        if(!Array.isArray(master)||master.length!==3||!master.every((v,i)=>Number.isInteger(v)&&v>=(i?0:4)&&v<=(i?479:320)))throw Error();
        const [size,x,y]=master;
        for(const k in rowOf)if(rowOf[k]===row){
          const cx=x+initial[k][1]-base[1];
          if(cx<0||cx>479)throw Error();
          clean[k]=[size,cx,y];
        }
      }
      if(!keys(data.mode).includes(data.selected))throw Error();
      mark();restore(JSON.stringify({mode:data.mode,selected:data.selected,state:clean,style:sizes,ring:geometry,linked:!!data.linked,accent:data.accent}));
    }catch{el('status').textContent='Open a layout saved from Dial studio.';}
    e.target.value='';
  };
  const view=location.hash.slice(1);
  if(Object.hasOwn(screens,view))openScreen(view);
  else {fields();refresh();}
  zoom();
}
start().catch(e=>{el('readout').textContent='Unable to load the editor. '+String(e);console.error(e);});

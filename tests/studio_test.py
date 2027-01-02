"""Check the offline editor against the real WebAssembly painter."""
import json
from math import hypot
from pathlib import Path
from playwright.sync_api import sync_playwright

url=(Path(__file__).resolve().parents[1]/"build/dial-studio.html").as_uri()

def check(browser):
    p=browser.new_page(screen=dict(width=1920,height=1080),viewport=dict(width=1440,height=940),device_scale_factor=2)
    p.set_default_timeout(5000)
    errors=[]
    p.on("pageerror",lambda e:errors.append(str(e)))
    p.goto(url)
    p.wait_for_selector("#time-0")
    assert p.evaluate("state.time")==[174,240,240]
    assert p.evaluate("state.sky")==[40,205,90]
    assert p.evaluate("state.range")==[30,240,136]
    assert p.evaluate("state.date")==[40,240,344]
    assert p.evaluate("scaled('time',360)")==[131,180,180]
    for view in ('ClockMorning','ClockNight','ClockRoom','Clock'):
        p.click('[data-id="'+view+'"]')
        assert not p.inner_text('#status')
    # Check the visible ink for both displays, including the settings
    # footer where a wider label previously covered the haptics symbol.
    assert p.evaluate("""()=>{
      for(const view of ['ClockNight','ClockRoom','Ring7']){
        openScreen(view);
        for(const [n,boxes] of [[480,rows],[360,comparison]]){
          const groups=new Map();
          for(const k of keys()){
            const [s,x,y]=scaled(k,n),[l,t,r,b]=boxes[k];
            if(!groups.has(y))groups.set(y,[]);
            groups.get(y).push([l,r]);
            if(k==='time' && Math.abs(t+b-n)>1)return false;
          }
          for(const [y,group] of groups){
            const left=Math.min(...group.map(a=>a[0])),right=Math.max(...group.map(a=>a[1]));
            if(Math.abs(left+right-n)>2)return false;
            if(view==='Ring7'){
              group.sort((a,b)=>a[0]-b[0]);
              if(group.some(([l],i)=>i && l-group[i-1][1]<2))return false;
            }
          }
        }
      }
      openScreen('Clock');
      return true;
    }""")
    p.click('[data-id="ClockMorning"]')
    p.fill('#scene-2','413')
    assert p.input_value('#button-2')=='413'
    p.click('#undo')
    assert p.input_value('#button-2')=='426'
    p.click('[data-id="Clock"]')
    rect=p.locator('#face').bounding_box()
    x=rect['x']+rect['width']/2
    y=rect['y']+rect['height']/2
    p.mouse.move(x,y)
    p.mouse.down()
    p.mouse.move(x,y+12*rect['width']/480,steps=4)
    p.mouse.up()
    assert p.input_value('#time-2')=='252'
    p.keyboard.press('ArrowLeft')
    assert p.input_value('#time-1')=='239'
    p.click('#undo')
    p.click('#undo')
    assert p.evaluate("state.time")==[174,240,240]
    p.click('#redo')
    assert p.input_value('#time-2')=='252'
    p.click('#reset')
    p.fill('#sky-2','84')
    assert p.input_value('#outside-2')=='84'
    p.uncheck('#group')
    p.fill('#sky-2','83')
    assert p.input_value('#outside-2')=='84'
    p.select_option('#zoom','real')
    for key,inches in [('face',2.1),('small',1.8)]:
        assert abs(p.locator('#'+key).bounding_box()['width']-inches*hypot(1920,1080)/27)<.1
    p.select_option('#zoom','native')
    assert p.locator('#face').bounding_box()['width']==240
    p.select_option('#zoom','edit')
    p.select_option('#section',label='Main ring')
    assert p.evaluate("mode==='Ring0' && Object.keys(outer).length===8")
    rc=p.locator('#face').bounding_box()
    p.mouse.click(rc['x']+rc['width']*.774,rc['y']+rc['width']*.226)
    assert p.evaluate('mode')=='Ring1'
    p.select_option('#section',label='Inner disk')
    assert p.evaluate('mode')=='Thermostat'
    p.click('#pair')
    assert p.evaluate('mode')=='Target'
    p.click('#pair')
    assert p.evaluate('mode')=='Thermostat'
    for choice in p.evaluate("Object.keys(screens)"):
        p.evaluate('k=>openScreen(k)',choice)
        assert p.evaluate('keys().length>0 && keys().every(k=>rows[k][4]>0 && comparison[k][4]>0)'),choice
        assert not p.inner_text('#status'),(choice,p.inner_text('#status'))
    assert p.evaluate("Object.keys(screens).filter(k=>section(k)===2).length") == 38
    assert p.evaluate("""()=>Object.keys(screens).filter(k=>section(k)===2).every(k=>{
        const rows=keys(k);
        if(['Desk','DeskSplit','Stand','Sitting'].includes(k)){
            const ys=rows.map(i=>corrected(i)[2]);
            return Math.min(...ys)<185 && Math.max(...ys)>=293 && rows.every(i=>!rowOf[i]);
        }
        return rows.length && rows.every(i=>{
            const row=rowNames.indexOf(rowOf[i]),[font,x,y]=corrected(i);
            return font===[36,56,32][row] && y===[185,240,293][row] &&
                (x===240 || !textKey(i) || (row===0 && keys(k).some(j=>!textKey(j))) ||
                 (k==='Units' && row===1 && x>240 && rows.some(j=>
                     !textKey(j) && rowOf[j]==='Middle' && corrected(j)[1]<240 && roles[j][0]==='cool'))) &&
                scaled(i,360)[0]===[27,42,24][row] && scaled(i,360)[2]===[139,180,220][row];
        });
    })""")
    # Check the painted accent, not just the selected item in the editor.
    def colored_rows(view):
        return p.evaluate("""view=>{
          openScreen(view);
          return ['face','small'].map(id=>{
            const c=el(id),ctx=c.getContext('2d'),mid=c.width/2;
            const i=row=>keys().find(k=>rowOf[k]===row && textKey(k));
            return rowNames.map(row=>{
              const [,x,y]=scaled(i(row),c.width);
              const data=ctx.getImageData(x-20,y-8,40,16).data;
              for(let j=0;j<data.length;j+=4){
                if(Math.max(data[j],data[j+1],data[j+2])-Math.min(data[j],data[j+1],data[j+2])>60)return true;
              }
              return false;
            });
          });
        }""",view)
    for view in ('Thermostat','Settings','LampMenu','Fire'):
        assert colored_rows(view)==[[False,True,False]]*2,view
    for view in ('Target','Bright','Dimmer','Flame'):
        assert colored_rows(view)==[[True,False,False]]*2,view
    # A menu has a complete ring. In edit mode the bottom is open, but
    # the black disk still extends all the way to the same outer radius.
    assert p.evaluate("""()=>{
      for(const [view,edit] of [['Fire',false],['Flame',true],['Thermostat',false],['Target',true],['FireTarget',true]]){
        openScreen(view);
        for(const id of ['face','small']){
          if(['Target','FireTarget'].includes(view) && keys().filter(textKey).length!==3)return false;
          const c=el(id),m=c.width/2,r=geometry[c.width].radius,ctx=c.getContext('2d');
          const value=(x,y)=>Math.max(...ctx.getImageData(m+x,m+y,1,1).data.slice(0,3));
          if(value(-r,0)<=value(-r-1,0))return false;
          if(edit ? value(0,r-1)!==0 : value(0,r-1)===0)return false;
          for(let y=-r-2;y<=r+2;y++){
            const x0=Math.floor(Math.sqrt(Math.max(0,(r+.5)**2-y*y)))+1;
            for(const x of [-x0,x0])if(value(x,y)!==value(-r-1,0))return false;
          }
        }
      }
      openScreen('Target');
      return true;
    }""")
    p.select_option('#accent','middle')
    assert colored_rows('Target')==[[False,True,False]]*2
    p.select_option('#screen','Mode')
    assert not p.is_visible('#link')
    assert 'Dot inset 18 / 14 px' in p.inner_text('#ringInfo')
    p.fill('#Mode_0-0','31')
    p.fill('#Mode_0-2','181')
    p.select_option('#screen','Fan')
    assert p.input_value('#Fan_0-0')=='31' and p.input_value('#Fan_0-2')=='181'
    p.click('#undo')
    assert p.input_value('#Mode_0-2')=='185'
    p.select_option('#screen','Thermostat')
    p.fill('#Thermostat_1-0','40')
    p.fill('#Thermostat_2-1','239')
    p.select_option('#screen','Presets')
    assert p.input_value('#Presets_1-0')=='40' and p.input_value('#Presets_2-1')=='239'
    assert p.evaluate("corrected('Ring0_1')[0]===70 && corrected('Settings_0')[0]===31")
    p.select_option('#screen','Fan')
    p.fill('#ring-diameter','94')
    assert 'Disk 260 /' in p.inner_text('#ringInfo')
    with p.expect_download() as download:
        p.click('#save')
    saved=download.value.path()
    info=json.loads(saved.read_text())
    assert info['scaled360']['Fan_0'][0]==23 and info['resolved480']['Mode_0'][0]==31
    p.click('#reset')
    assert p.input_value('#Fan_0-0')=='36'
    p.select_option('#accent','edit')
    p.set_input_files('#file',saved)
    p.wait_for_function("state.Fan_0[0]===31 && ring.diameter===94 && accent==='middle'")
    assert info['innerRows']=={'Upper':[31,240,185],'Middle':[40,240,240],'Lower':[32,239,293]}
    assert p.input_value('#Fan_0-0')=='31'
    assert p.evaluate("state.sky[2]===83 && state.outside[2]===84")
    with p.expect_download() as download:
        p.click('#png')
    raw=download.value.path().read_bytes()
    assert raw[:4]==b'\x89PNG' and int.from_bytes(raw[16:20],'big')==480
    for w in [1920,1440,1150,920,800,390]:
        p.set_viewport_size(dict(width=w,height=920))
        assert p.evaluate('document.documentElement.scrollWidth<=window.innerWidth'),w
    assert not errors,errors
    print("PASS drag and nudge, 4 clock states,",p.evaluate('Object.keys(screens).length'),"menu views, shared rows, accent placement, physical sizes, JSON and PNG")
    p.close()

if __name__=="__main__":
    with sync_playwright() as pw:
        browser=pw.chromium.launch()
        try:
            check(browser)
        finally:
            browser.close()

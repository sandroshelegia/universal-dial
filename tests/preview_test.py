"""Run after tools/preview/build.py. No network or connected device is required."""
from pathlib import Path
from math import hypot
from playwright.sync_api import sync_playwright
import json

root = Path(__file__).resolve().parents[1]
link = (root / 'build/dial-preview.html').as_uri()

def run(browser):
    for width,dpr in [(3840,1),(1920,2),(2560,2)]:
        p=browser.new_page(screen=dict(width=width,height=width*9//16),
                           viewport=dict(width=1420,height=1000),device_scale_factor=dpr)
        errors=[]
        p.on('pageerror',lambda e:errors.append(str(e)))
        p.set_default_timeout(4000)
        p.goto(link)
        p.wait_for_selector('#a .dimensions b')
        for key,inch,side,expected in [('a',1.8,360,[69,198,6]),('b',2.1,480,[92,264,8])]:
            panel=p.locator('#'+key)
            assert panel.locator('.dimensions b').all_inner_texts()==[f'{n} px' for n in expected]
            size=panel.locator('canvas').bounding_box()['width']
            assert abs(size-inch*width*hypot(16,9)/16/27)<.1,(width,inch,size)
            assert panel.locator('canvas').evaluate('c=>c.width===c.height && c.width')==side
        assert p.locator('#ruler').evaluate('el=>el.getBoundingClientRect().right <= el.parentElement.getBoundingClientRect().right+1')
        p.fill('#measured','40')
        p.click('#calibrate')
        assert abs(p.locator('#b canvas').bounding_box()['width']-2.1*width*hypot(16,9)/16/27*1.25)<.1
        p.click('#undoCal')
        p.click('#native')
        assert p.locator('#b canvas').bounding_box()['width']==480/dpr
        if width!=1920:
            assert not errors,errors
            p.close()
            continue
        # The ring shares its 56 px middle row with inner menus, scaled from 480 px.
        for panel, size in [('a', 42), ('b', 56)]:
            assert p.locator('#'+panel+' .entry').nth(1).locator('input').first.input_value()==str(size)
        p.locator('#a .entry').nth(1).locator('input').first.fill('49')
        assert p.evaluate('panels[0].rows[1].size===49 && panels[1].rows[1].size===56')
        with p.expect_download() as download:
            p.click('#save')
        exported=json.loads(download.value.path().read_text())
        assert exported['panels'][0]['lines'][1]['size']==49
        assert exported['panels'][0]['lines'][1]['sizeScreenPercent']==13.611
        assert round(exported['layout']['buttonPercent'],3)==19.167
        first=exported['panels'][0]['editedViews'][0]['elements'][0]
        assert first['originalPx']['size']==42 and first['adjustedPx']['size']==49
        assert not exported['panels'][1]['editedViews']
        p.select_option('#screen',label='Clock')
        p.select_option('#units','px')
        p.locator('#b .entry').first.locator('input').nth(2).fill('178')
        with p.expect_download() as download:
            p.click('#save')
        layout_path=download.value.path()
        both=json.loads(layout_path.read_text())
        assert both['panels'][0]['editedViews']==exported['panels'][0]['editedViews']
        clock=both['panels'][1]['editedViews'][0]
        assert clock['view']=='Clock' and clock['elements'][0]['adjustedPx']['y']==178
        p.click('#reset')
        p.set_input_files('#layoutFile',layout_path)
        p.wait_for_function("viewName()==='Clock' && panels[1].rows[0].y===178")
        assert p.input_value('#units')=='px'
        p.select_option('#screen',label='Main ring')
        assert p.evaluate('panels[0].rows[1].size')==49
        p.click('#undo')
        assert p.evaluate('panels[0].rows[1].size')==42
        p.set_input_files('#layoutFile',dict(name='bad.json',mimeType='application/json',buffer=b'{}'))
        p.wait_for_function("id('error').textContent.includes('Could not open')")
        assert p.evaluate('panels[0].rows[1].size')==42
        p.set_input_files('#layoutFile',dict(name='old.json',mimeType='application/json',
            buffer=json.dumps({k:v for k,v in exported.items() if k not in {'version','positionMode'}}).encode()))
        p.wait_for_function("panels[0].rows[1].size===49")
        p.select_option('#units','auto')
        p.click('#a .clear')
        assert p.evaluate('panels[0].rows[1].size')==42
        p.fill('#button','20')
        assert p.locator('#b .dimensions b').first.inner_text()=='96 px'
        p.click('#defaults')
        p.select_option('#mark',index=1)
        assert p.evaluate("panels.every(p=>p.rows.some(r=>r.text==='star'))")
        p.select_option('#mark','House')
        p.click('#native')
        rect=p.locator('#a canvas').bounding_box()
        p.mouse.move(rect['x']+90,rect['y']+90)
        p.mouse.down()
        p.mouse.move(rect['x']+90,rect['y']+92)
        p.mouse.up()
        assert p.evaluate("panels[0].rows[1].y===184 && panels[1].rows[1].y===240")
        p.click('#undo')
        assert p.evaluate("panels[0].rows[1].y===180")
        p.click('#reset')
        p.check('#link')
        def field_value(panel, row, key):
            return p.locator('#'+panel+' .entry').nth(row).locator('input').nth(key)
        assert abs(float(field_value('a',0,2).input_value())+4100/99)<.01
        assert field_value('b',0,2).input_value()=='-42'
        field_value('a',0,2).fill('-50')
        assert p.evaluate("panels.map(p=>p.rows[0].y)")==[131,174]
        assert 'Screen edge' in p.locator('#a .measure').inner_text()
        assert p.locator('#a .overlay svg line').count()>0
        for mode,span in [('disk',99),('screen',360),('px',1),('auto',99)]:
            p.focus('#units')
            p.select_option('#units',mode)
            field_value('a',0,2).focus()
            gaps=p.evaluate('distances(panels[0],panels[0].rows[0]).gaps')
            labels=p.locator('#a .overlay svg text').all_text_contents()
            assert gaps and len(labels)==len(gaps),(mode,gaps,labels,p.evaluate('panels[0].hot'))
            for g,label in zip(gaps,labels):
                assert label.endswith(' px' if mode=='px' else '%')
                value=float(label.rstrip(' px%'))
                assert abs(value-g['gap']*(1 if mode=='px' else 100/span))<.006
                assert label in p.locator('#a .measure').inner_text()
            assert p.evaluate('panels[0].rows[0].y')==131
        p.click('#reset')
        p.click('#undo')
        assert p.evaluate("panels.map(p=>p.rows[0].y)")==[131,174]
        p.click('#undo')
        assert p.evaluate("panels.map(p=>p.rows[0].y)")==[139,185]
        p.select_option('#sizes','diameter')
        field_value('a',1,0).fill('25')
        assert p.evaluate("panels.map(p=>p.rows[1].size)")==[50,66]
        p.select_option('#sizes','screen')
        field_value('a',1,0).fill('15')
        assert p.evaluate("panels.map(p=>p.rows[1].size)")==[54,72]
        p.select_option('#sizes','px')
        assert field_value('a',1,0).input_value()=='54'
        p.select_option('#units','px')
        assert field_value('a',0,2).input_value()=='139'
        p.select_option('#units','screen')
        assert field_value('b',0,1).input_value()=='50'
        p.select_option('#units','auto')
        p.click('#a .palette summary')
        p.locator('#a .palette input[type=number]').first.fill('79')
        assert p.locator('#a .palette input[type=range]').first.input_value()=='79'
        p.click('#undo')
        p.click('#reset')
        views=p.evaluate("""()=>{
          const options=[...document.querySelectorAll('#screen option, #settingView option')];
          return Object.fromEntries(options.map(el=>[el.dataset.key,el.dataset.page]));
        }""")
        import re
        actual=re.search(r'enum class Page\s*\{([^}]+)',(root/'firmware/ui.h').read_text())[1]
        assert set(views.values())=={s.strip() for s in actual.split(',')}
        assert "ClockRoom" in views and "Sensor" not in views
        # Render each sample with the hardware profiles and compare UI::page
        # to its expected destination. Exercise a second state where possible.
        for key in views:
            def open_view():
                return p.evaluate("""key=>{
                  const el=document.querySelector('option[data-key="'+key+'"]');
                  const select=el.closest('select');
                  if(select.id==='settingView')id('screen').value='Settings';
                  else id('settingView').selectedIndex=0;
                  select.value=el.value;
                  select.dispatchEvent(new Event('change'));
                  return panels.map(p=>p.m&&[p.m[30],p.m[31],p.rows.length,
                      p.canvas.getContext('2d').getImageData(0,0,p.side,p.side).data.some((v,i)=>i%4!==3&&v>0)]);
                }""",key)
            for data in open_view():
                assert data and data[0]==data[1] and data[2]>0 and data[3],(key,data)
            if key in ('Main','Settings','Lights','Thermostat','Fan','Lists','Mode','Dimmer','Cameras'):
                p.click('#next')
                p.click('#prev')
            if key=='Lights':
                p.fill('#lamps','14')
                assert p.evaluate('panels.every(p=>p.m[10]===16)')
                p.fill('#lamps','6')
            if key=='Units':
                assert p.evaluate('''panels.every(p=>{
                    const mid=p.side/2,r=p.m[4]/2-p.m[28];
                    const top=p.rows.find(t=>t.text==='Living Room');
                    const mode=p.rows.find(t=>t.i>=iconBase && t.text==='cool' && t.y===mid);
                    const target=p.rows.find(t=>t.text==='22°' && t.y===mid);
                    const room=p.rows.find(t=>t.text==='Room 24°' && t.y>mid);
                    return top && top.x===mid && top.width>=top.advance && mode && target && room &&
                        mode.box[2]<=target.box[0] && room.x===mid &&
                        p.rows.filter(t=>t.i<iconBase || t===mode).every(t=>t.box[4]<=r);
                })''')
            if key in ('Presets','Scenes','LampMenu'):
                def check_word(text):
                    assert p.evaluate('''word=>panels.every(p=>{
                      const d=p.rows.find(t=>t.y===p.side/2 && t.text===word);
                      return d && d.width>=d.advance && d.size<=(p.side===360?42:56) &&
                        d.box[4]<=p.m[4]/2-p.m[28];
                    })''',text),text
                check_word(dict(Presets='Medium',Scenes='Living Room',LampMenu='Level')[key])
                if key=='Presets':
                    p.click('#next')
                    check_word('Moderate')
            if key.startswith('Clock') and key!='ClockReview':
                assert p.evaluate('''panels.every(p=>{
                    const time=p.rows.find(r=>r.text==='10:08');
                    return time && time.x===p.side/2 && time.y===p.side/2;
                })'''),key
            if key in ('Cameras','CameraHint','CameraWait','CameraFail'):
                assert p.evaluate('''panels.every(p=>{
                    const b=p.rows.find(r=>r.text==='back');
                    return b && b.y===(p.side===360?320:427) && b.size===(p.side===360?40:54);
                })'''),key
            if key=='ClockRoom':
                assert p.evaluate("panels.every(p=>['21°','16°','home'].every(t=>p.rows.some(r=>r.text===t)) && !p.rows.some(r=>r.text.startsWith('Low ')))")
            if key in ('ClockMusic','ClockMusicCurrent','ClockComputer'):
                assert p.evaluate('''panels.every(p=>{
                    const time=p.rows.find(d=>d.text==='10:08'),date=p.rows.find(d=>d.text.includes('May'));
                    const low=p.rows.find(d=>d.text==='L 11°'),high=p.rows.find(d=>d.text==='H 21°');
                    const temp=p.rows.find(d=>d.text==='16°'),sky=p.rows.find(d=>d.i>=iconBase && d.y===temp.y);
                    const scale=v=>Math.round(v*p.side/480);
                    const dots=p.rows.filter(d=>d.text==='·' && d.y===temp.y).sort((a,b)=>a.x-b.x);
                    const rangeOK=viewName()==='ClockMusicCurrent' ? !low && !high && !dots.length :
                      low && high && low.size===scale(26) && high.size===low.size &&
                      low.y===temp.y && high.y===temp.y && dots.length===2 && dots[0].x+dots[1].x===p.side &&
                      dots.every(d=>d.size===date.size) &&
                      low.box[2]<dots[0].box[0] && dots[0].box[2]<sky.box[0] &&
                      temp.box[2]<dots[1].box[0] && dots[1].box[2]<high.box[0];
                    return time.size===scale(174) && date.size===scale(40) && temp.size===date.size &&
                      Math.abs(sky.box[0]+temp.box[2]-p.side)<=4 &&
                      temp.y===scale(136) && date.y===scale(344) && rangeOK &&
                      temp.y-Math.floor(temp.size/2)>=p.m[1]+2*p.m[2];
                })'''),key
            if key=='Music':
                assert p.evaluate('''panels.every(p=>p.rows.filter(r=>r.text==='music').length===1 &&
                        p.rows.some(r=>r.text==='playlist' && r.x>p.side/2 && r.y>p.side/2))''')
            if key in ('Computer','Music','Seek','Lists'):
                assert p.evaluate('''panels.every(p=>{
                    const title=p.rows.find(d=>d.width===-2),radius=p.m[4]/2;
                    const stroke=Math.round(6*p.side/480);
                    if(!title || title.size!==Math.round(26*p.side/480) || p.side/2-title.y+Math.ceil(title.size/2)!==radius-2*stroke)return false;
                    const inkGap=radius-stroke-title.box[4];
                    // No arc on playlists. Individual letters can leave extra space.
                    if(viewName()==='Lists')return inkGap>=stroke-1;
                    return viewName()==='Music'?inkGap===stroke:Math.abs(inkGap-stroke)<=1;
                })'''),key
            if key in ('Clock','ClockRange','ClockRangeEdit','ClockMorning','ClockNight'):
                assert p.evaluate('''panels.every(p=>{
                    const time=p.rows.find(r=>r.text==='10:08'),temp=p.rows.find(r=>r.text==='16°');
                    const range=p.rows.find(r=>r.text.startsWith('Low '));
                    if(!time || !temp)return false;
                    if(viewName()==='ClockRangeEdit' && !p.m[13]){
                        const back=p.rows.find(r=>r.text==='back');
                        const low=p.rows.find(r=>r.text==='L 11°'),high=p.rows.find(r=>r.text==='H 21°');
                        const control=p.rows.find(r=>r.text==='ac' && r.y>p.side/2);
                        const setpoint=p.rows.find(r=>r.text==='22°' && r.y>p.side/2);
                        return !back && control && setpoint && control.y<setpoint.y &&
                            low && high && low.y===temp.y && high.y===temp.y &&
                            temp.box[3]<time.box[1] && time.y===p.side/2;
                    }
                    if(!range)return false;
                    const icon=p.rows.find(r=>r.i>=iconBase && r.y===temp.y);
                    const top=p.rows.find(r=>r.i>=iconBase && r.x===p.side/2 && r.y<temp.y);
                    return icon && range.x===p.side/2 && Math.max(temp.box[3],icon.box[3])<range.box[1] &&
                        range.box[3]<time.box[1] && (!top || top.y+p.m[1]/2<Math.min(temp.box[1],icon.box[1]));
                })'''),key
            if key=='Dimmer':
                assert p.evaluate("panels.every(p=>['Desk','Sofa','60%','back'].every(t=>p.rows.some(r=>r.text===t)) && !p.rows.some(r=>r.text==='home'))")
            if key=='Main':
                p.click('#a .glyph')
                p.click('#a .sizes')
                p.click('#a .math')
                assert '360 × 19.1667%' in p.locator('#a .line-editor').inner_text()
                assert p.evaluate('panels[0].rows[1].size===42 && panels[1].rows[1].size===56')
                p.click('#a .type')
        print('Checked',len(views),'examples and',len(set(views.values())),'firmware pages per dial')
        p.select_option('#screen','Main ring')
        p.select_option('#a .preset',index=2)
        assert p.evaluate('panels[0].m[13]===1 && panels[0].m[9]===8')
        p.fill('#b .side','412')
        p.locator('#b .side').press('Tab')
        p.fill('#b .inch','1.75')
        p.locator('#b .inch').press('Tab')
        assert p.evaluate("panels[1].m[0]===412 && panels[1].inch===1.75")
        for w in (1360,1150,980,760,390):
            p.set_viewport_size(dict(width=w,height=980))
            assert p.evaluate('document.body.scrollWidth')<=w
        assert not errors,errors
        p.close()

if __name__=='__main__':
    with sync_playwright() as pw:
        browser=pw.chromium.launch()
        try:
            run(browser)
            print('PASS all firmware pages, fonts and formulas, 4K display scaling, panel edits, drag, export and custom sizing')
        finally:
            browser.close()

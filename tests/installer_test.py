"""Smoke-test the static site and card discovery without a device or a serial request."""
import functools, http.server, threading
from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[1]
class Handler(http.server.SimpleHTTPRequestHandler):
    def log_message(self,*args): pass
with http.server.ThreadingHTTPServer(('127.0.0.1',0),functools.partial(Handler,directory=str(root/'build/site'))) as http:
    threading.Thread(target=http.serve_forever,daemon=True).start()
    with sync_playwright() as pw:
        browser=pw.chromium.launch()
        page=browser.new_page()
        errors=[]
        page.on('pageerror',lambda e:errors.append(str(e)))
        page.goto('http://127.0.0.1:%d/'%http.server_port)
        assert page.locator('#confirm').is_disabled()
        for w,board in [(390,'elecrow'),(1024,'waveshare'),(360,'m5stack')]:
            page.set_viewport_size(dict(width=w,height=860))
            page.locator('[value='+board+']').check()
            for name in ('universal-dial-source.zip','SHA256SUMS',board+'/sources.zip',board+'/components.zip'):
                assert page.locator('a[href="'+name+'"]').count()==1,name
            assert not page.locator('#confirm').is_checked()
            assert not page.locator('#mount button[slot=activate]').count()
            page.locator('#confirm').check()
            page.locator('#mount button[slot=activate]').wait_for(timeout=5000)
            assert page.locator('esp-web-install-button').get_attribute('manifest')==board+'/manifest.json'
            assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
            assert page.evaluate('!!customElements.get("esp-web-install-button")')
        page.goto(page.url+'demo/')
        page.wait_for_function('!!customElements.get("unified-dial")')
        result=page.evaluate("""()=>{
          const card=document.createElement("unified-dial");
          card.start=()=>{};card.render=()=>{};
          card.setConfig(card.constructor.getStubConfig());
          const before=card.shadowRoot.textContent;
          card.hass={services:{esphome:{alpha_read_settings:{},alpha_read_profile_part:{},unrelated_read_settings:{},beta_read_settings:{},beta_read_profile_part:{}}}};
          return [before.includes("No Universal Dial"),card.devices.map(x=>x.prefix),card.visual];
        }""")
        assert result==[True,['alpha','beta'],True],result
        assert not errors,errors
        browser.close()
    http.shutdown()
print('PASS 3 USB choices, backup gate, local installer, mobile layout and card discovery')

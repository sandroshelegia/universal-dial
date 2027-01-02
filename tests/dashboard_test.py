"""Exercise real dashboard controls against simulated Home Assistant actions in Chromium.

Run directly with Python and Playwright. No network access or hardware is needed.
"""
import json
from pathlib import Path

from playwright.sync_api import expect, sync_playwright


ROOT = Path(__file__).resolve().parents[1]
DEMO = (ROOT / "home-assistant/index.html").as_uri()
EXAMPLE = json.loads((ROOT / "examples/profile.json").read_text())
EMPTY = dict(EXAMPLE, modules=[])
CARD = "document.querySelector('unified-dial')"


def run(browser):
    page = browser.new_page(viewport={"width": 1000, "height": 900})
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.set_default_timeout(4000)
    page.goto(DEMO)
    page.on("dialog", lambda dialog: dialog.accept())

    def card(expression):
        return page.evaluate(CARD + "." + expression)

    def button(label):
        return page.get_by_role("button", name=label, exact=True)

    def click(label):
        button(label).click()

    def field(name):
        return page.get_by_label(name, exact=True)

    def choose_icon(value,position=0,label="Icon"):
        control=field(label).nth(position)
        control.click()
        dialog=page.locator(".icon-picker[open]")
        choice=dialog.locator(f'button[data-choice="{value}"]')
        # The picker adds its icons when the browser dispatches the toggle event.
        expect(choice.locator("svg")).to_have_count(1)
        choice.click()
        expect(dialog).to_have_count(0)

    def status():
        return page.locator("footer p").inner_text()

    def check_spacing():
        # The top Home or bottom Back button lies on the vertical centerline.
        distance = page.locator(".face").evaluate("""face => {
            const rect = face.getBoundingClientRect();
            const disk = face.querySelector(".core").getBoundingClientRect();
            const tiles = face.querySelectorAll(".tile");
            const tile = tiles[face.ariaLabel.startsWith("Lights ring") ? tiles.length-1 : 0].getBoundingClientRect();
            const orbit = Math.abs(tile.y + tile.height/2 - rect.y - rect.height/2);
            return ((orbit - disk.width/2) - (rect.width/2 - orbit))*face.getRootNode().host.hw.side/rect.width;
        }""")
        assert abs(distance) <= (1 if card("hw.orbit")%1 else 0) + .1, distance

    def check_shortcut_icons(home, regular):
        # Dashboard zoom should preserve the native proportions sent by the dial.
        widths = page.locator(".face").evaluate("""(face,side) => {
            const scale = side / face.getBoundingClientRect().width;
            return Array.from(face.querySelectorAll(".tile svg"),
                icon => Math.round(icon.getBoundingClientRect().width * scale));
        }""", card("hw.side"))
        assert len(widths) > 1 and widths == [home]+[regular]*(len(widths)-1), widths

    def check_light_sizes(expected):
        # Each pair is the visible diameter and clearance on either side.
        sizes = page.locator("unified-dial").evaluate("""card => [14,15,16].map(count => {
            const core = document.createElement("div");
            const {radius,points} = card.fitRing(core,count,true);
            const edge = card.hw.side/2 - points.at(-1)[1] - radius;
            return [2*radius,edge];
        })""")
        assert sizes == expected, sizes

    def load_profile(profile):
        # A previous result also starts with 'Import'. Clear it before reading each file.
        card("setStatus('')")
        with page.expect_file_chooser() as chooser:
            click("Import")
        chooser.value.set_files({
            "name": "layout.json", "mimeType": "application/json",
            "buffer": json.dumps(profile).encode(),
        })
        page.wait_for_function("() => document.querySelector('unified-dial').message?.startsWith('Import')")

    def save():
        click("Save & restart")
        page.get_by_text("Saved and verified.").wait_for()
        assert not card("dirty")

    assert card("draft") == EXAMPLE
    assert not button("Save & restart").is_enabled()
    # Observe every request to check that no light, scene, or climate is operated.
    page.evaluate("""() => {
      const dial = document.querySelector('unified-dial');
      window.calls = [];
      const send = dial.h.callWS;
      dial.h.callWS = request => {
        calls.push(request);
        if (window.conflict && request.service.endsWith('_save_settings'))
          return {response:{status:'conflict',message:''}};
        if (window.disconnected) throw Error('Disconnected');
        return send(request);
      };
    }""")
    check_spacing()
    check_shortcut_icons(60,60)
    assert page.locator('.face svg[data-icon="ac"]').count() == 1
    tile = page.locator('.face .tile svg[data-icon="partlycloudy"]')
    fills = lambda svg: svg.locator("path").evaluate_all("paths=>paths.map(p=>p.getAttribute('fill'))")
    assert fills(tile)==["#ff9815", "#f9f9f9"], fills(tile)
    click("Weather")
    assert fills(tile)==["#f9f9f9","currentColor","currentColor"], fills(tile)
    weather = page.locator('.core .condition svg')
    assert weather.get_attribute("data-icon") == "partlycloudy"
    for state, icon in [("sunny","sunny"), ("exceptional","exceptional"), ("clear-night","clear-night"), ("lightning","lightning"), ("lightning-rainy","lightning-rainy"), ("unavailable","unknown"), ("partly-cloudy","partlycloudy")]:
        page.evaluate("""state => {
          const dial = document.querySelector("unified-dial");
          dial.h.states["weather.home"].state = state;
          dial.refreshStatuses();
        }""", state)
        assert weather.get_attribute("data-icon") == icon
        if state in ("sunny", "exceptional"):
            assert fills(weather)==["#ff9815"]
        elif state=="clear-night":
            assert fills(weather)==["#81d4fa"]
        elif state=="lightning-rainy":
            assert set(fills(weather))=={"#f9f9f9","#ff9815","#30b3ff"}
        elif state in ("lightning", "partly-cloudy"):
            assert set(fills(weather))=={"#f9f9f9","#ff9815"}
    click("Home")
    assert field("Home color").input_value()=="#e13e4c"
    assert not card("dirty")
    choose_icon("star",label="Home icon")
    assert card("draft.options.homeIcon")=="star"
    assert page.locator('.face .tile').first.locator('svg[data-icon="star"]').count()==1
    choose_icon("home",label="Home icon")
    assert card("draft.options?.homeIcon===undefined")
    assert page.locator('.face .tile').first.locator('svg[data-icon="home"]').count()==1
    assert not card("dirty")
    click("Display")
    assert not card("dirty")
    click("Lights")
    assert field("Shortcut color").input_value()=="#ffc107"
    field("Shortcut color").fill("#aa1177")
    assert card("selected.color")=="#aa1177"
    field("Icon color").first.fill("#00cc77")
    assert card("selected.items[0].color")=="#00cc77"
    button("Reset Icon color").first.click()
    click("Reset Shortcut color")
    assert card("selected.color===undefined") and card("selected.items[0].color===undefined")
    check_light_sizes([[80,6],[75,4.5],[72,5]])
    assert card("fitRing(document.createElement('div'),4,true).radius")==46
    assert page.evaluate("""(() => {
      const card=document.querySelector("unified-dial");
      return [3,7,8,9,10,11].every(n=>{
        const core=document.createElement('div');
        const {points,radius}=card.fitRing(core,n);
        return radius===46 && points[0][1]===-186 && Math.round(parseFloat(core.style.width)*4.8)===264;
      });
    })()""")
    click("Preview lights")
    check_spacing()
    assert page.get_by_role("img").get_attribute("aria-label").endswith("Patio, All Off, Back")
    click("Add light")
    assert "Choose a light entity" in status()
    assert not button("Save & restart").is_enabled()
    assert field("Entity").last.locator('option[value="light.patio"]').count() == 0
    field("Entity").last.select_option("light.entrance")
    assert field("Dial label").last.input_value() == "Entrance"
    field("Dial label").last.fill("Patio")
    assert page.get_by_text("Another item here uses the same dial label.",exact=False).count()==2
    field("Dial label").last.fill("   ")
    assert "ASCII" in status()
    assert page.get_by_text("Another item here uses the same dial label.",exact=False).count()==0
    field("Dial label").last.fill("Hallway")
    field("Room or group").last.fill("Entrance")
    assert card("draft.modules[0].items.at(-1).room")=="Entrance"
    field("Room or group").last.fill("")
    field("Short ring label").last.fill("Hall")
    assert card("draft.modules[0].items.at(-1).shortName")=="Hall"
    field("Short ring label").last.fill("")
    choose_icon("ceiling",-1)
    click("Move Hallway up")
    assert card("draft.modules[0].items[2]") == dict(name="Hallway", entity="light.entrance", icon="ceiling")
    click("Add light")
    field("Entity").last.select_option("light.downstairs")
    assert "light.entrance" in page.get_by_text("Group of", exact=False).inner_text()
    click("Remove Hallway")
    assert "separately" not in page.get_by_text("Group of", exact=False).inner_text()
    click("Preview home ring")
    click("Media")
    field("Show on dial").uncheck()
    assert "Media" not in page.get_by_role("img").get_attribute("aria-label")
    assert card("draft.modules[3].items") == EXAMPLE["modules"][3]["items"]
    click("Climate")
    # A single unit owns the icon on both the ring and the editor tab.
    for kind in ("radiator", "ac"):
        choose_icon(kind)
        assert button("Climate").locator("svg").get_attribute("data-icon") == kind
        assert page.locator(f'.face svg[data-icon="{kind}"]').count() == 1
    click("Move Climate screen up")
    click("Add unit")
    field("Entity").last.select_option("climate.office")
    choose_icon("radiator",-1)
    assert card("draft.modules[0].type") == "climate"
    click("Home")
    assert not field("Settings color").count()
    field("Home color").fill("#ee1166")
    assert card("draft.options.homeColor")=="#ee1166"
    click("Reset Home color")
    assert field("Home color").input_value()=="#e13e4c"
    shortcut = field("Bottom clock shortcut")
    assert shortcut.input_value() == "auto"
    assert shortcut.locator("option").all_text_contents()[:2] == ["Nothing", "Automatic thermostat"]
    assert not field("Clock thermostat").count()
    assert field("Room temperature").input_value() == ""
    shortcut.select_option("off")
    assert card("draft.options.clockThermostat") == "off"
    room=field("Room temperature")
    assert room.locator("optgroup").evaluate_all("groups => groups.map(g=>g.label)")==["Temperature sensors","Thermostats and ACs"]
    assert room.locator("option[value='climate.office']").inner_text()=="Office · 22.2°C"
    assert not room.locator("option[value='climate.upstairs']").count()
    room.select_option("sensor.bedroom")
    assert card("draft.options.roomSensor")=="sensor.bedroom"
    room.select_option("climate.living_room")
    assert card("draft.options.clockThermostat")=="off"
    shortcut.select_option("climate.office")
    assert room.input_value()=="climate.living_room"
    assert card("draft.options.roomSensor")=="climate.living_room"
    assert card("draft.options.clockThermostat") == "climate.office"
    assert card("draft.options.clockShortcut") == "thermostat"
    field("Room temperature").select_option("thermostat")
    assert card("draft.options.roomSensor") == "thermostat"
    field("Room temperature").select_option("sensor.room")
    shortcut.select_option("light.island")
    assert card("draft.options.clockShortcut") == "light.island"
    assert card("draft.options.roomSensor") == "sensor.room"
    shortcut.select_option("climate.living_room")
    field("Room temperature").select_option("")
    assert card("draft.options.roomSensor") == ""
    shortcut.select_option("sensor.room")
    sample=page.locator(".sensor-sample")
    assert sample.inner_text()=="21°C" and sample.locator('svg[data-icon="thermometer"]').count()==1
    field("Decimal places").select_option("1")
    assert sample.inner_text()=="21.4°C"
    choose_icon("water",label="Reading icon")
    assert card("draft.options.readingIcon")=="water"
    assert sample.locator('svg[data-icon="water"]').count()==1
    field("Decimal places").select_option("2")
    assert sample.inner_text()=="21.36°C"
    shortcut.select_option("climate.living_room")
    assert not field("Decimal places").count()
    assert card("draft.options.readingIcon===undefined") and card("draft.options.readingDecimals===undefined")
    click("Display")
    assert not page.get_by_text("Settings gear position on the main ring").count()
    assert not field("Control timeout").count()
    card("hw.control_timeout=true")
    card("edit()")
    field("Control timeout").select_option("60")
    assert card("draft.options.controlSeconds")==60
    card("hw.control_timeout=false")
    card("edit()")
    assert "default control timeout" in status()
    field("Control timeout").select_option("20")
    assert not field("Control timeout").count()
    assert not field("Home color").count() and not field("Room temperature").count()
    assert not shortcut.count() and field("Settings color").count()==1
    click("Move Settings screen up")
    assert card("ringRows().at(-2)") is None
    labels=page.locator("nav button").all_inner_texts()
    assert labels[0].startswith("Home")
    assert labels[card("ringRows().length")-1].startswith("Display"), labels
    click("Move Settings screen down")
    assert card("ringRows().at(-1)") is None
    field("Thermostat arc").select_option("custom")
    field("Arc minimum °C").fill("12")
    field("Arc minimum °C").press("Tab")
    assert card("draft.options.climateScale")==[12,30]
    field("Thermostat arc").select_option("shared")
    for box in page.locator(".setting-list input[type=checkbox], .shortcut-row input[type=checkbox]").all():
        assert box.evaluate("el => [el.offsetWidth, el.offsetHeight]") == [18, 18]
    assert page.locator(".setting-list .show-control").all_text_contents()==[
        "Brightness","Idle brightness","Idle time","Color Theme","Animations","Flip display"]
    for _ in range(3):
        click("Move Color Theme up")
    field("Show Idle time in Settings").uncheck()
    assert card("draft.options.settingsOrder")==[2,0,4,1,3,6,5]
    assert card("draft.options.settingsMask")==13
    field("Show Idle time in Settings").check()
    assert card("draft.options.settingsOrder")==[2,0,4,1,3,6,5]
    assert card("draft.options.settingsMask")==15
    field("Show Idle time in Settings").uncheck()
    assert field("Show Color Theme in Settings").is_checked()
    assert not button("Move Color Theme up").is_enabled()
    assert not page.locator(".setting-list").get_by_text("Haptics").count()
    assert not field("When to vibrate").count()
    field("Idle time (seconds)").fill("7")
    assert not button("Save & restart").is_enabled()
    field("Idle time (seconds)").fill("45")
    assert not field("Show Idle time in Settings").is_checked()
    assert field("Idle time (seconds)").is_enabled()
    assert card("draft.options.settingsMask")==13
    for name,minimum in [("Brightness","10"),("Idle brightness (%)","0")]:
        control=field(name)
        assert control.get_attribute("type")=="number"
        assert control.get_attribute("min")==minimum and control.get_attribute("max")=="100"
        assert control.locator("..").locator("output").inner_text()=="%"
        for invalid in ("",str(int(minimum)-1),"101","45.5"):
            control.fill(invalid)
            assert not button("Save & restart").is_enabled()
        control.fill(minimum)
        assert button("Save & restart").is_enabled()
    field("Brightness").fill("81")
    assert card("draft.options.idleBrightness")==0
    assert not page.get_by_text("Send actions",exact=True).count()
    assert field("Test mode").input_value()=="off"
    field("Test mode").select_option("on")
    assert card("draft.options.live") is False
    field("Test mode").select_option("off")
    assert card("draft.options.live") is True
    field("Theme").select_option("color")
    sample=page.locator("aside .face")
    assert sample.locator('[aria-pressed="true"]').get_attribute("aria-label")=="Preview Home color"
    prior=card("draft")
    start=sample.evaluate("el=>el.style.backgroundColor")
    sample.locator("button.tile").nth(1).click()
    assert card("draft")==prior and card("page")=="display"
    assert sample.evaluate("el=>el.style.backgroundColor")!=start
    field("Mix with black").fill("70")
    assert sample.locator("button.tile").nth(1).get_attribute("aria-pressed")=="true"
    assert field("Mix with black (%)").input_value()=="70"
    field("Mix with grey (%)").fill("101")
    assert not button("Save & restart").is_enabled()
    field("Mix with grey (%)").fill("22")
    assert field("Mix with grey").input_value()=="22"
    assert card("draft.options.fieldBlack")==70 and card("draft.options.fieldGrey")==22
    field("Theme").select_option("grey")
    field("Grey level").fill("34")
    assert card("draft.options.greyLevel")==34 and not field("Mix with black").count()
    assert page.locator("aside .face").first.evaluate("el=>el.style.backgroundColor")=="rgb(87, 87, 87)"
    field("Theme").select_option("black")
    assert not field("Grey level").count()
    field("Theme").select_option("grey")
    field("Animations").select_option("off")
    draft = card("draft")
    assert draft["animations"] is False
    assert draft["brightness"] == 81 and draft["idle_seconds"] == 45
    with page.expect_download() as download:
        click("Export")
    assert json.loads(download.value.path().read_text()) == draft
    assert not page.evaluate("calls.length")
    save()
    calls = page.evaluate("calls")
    assert [c["service"] for c in calls] == ["sample_elecrow_save_settings", "sample_elecrow_read_settings"]
    assert calls[0]["service_data"]["revision"] == "1" and calls[0]["domain"] == "esphome"
    assert json.loads(calls[0]["service_data"]["settings"]) == draft
    assert card("base") == draft

    # Verify the optimistic concurrency check, failed read and draft preservation.
    field("Idle time (seconds)").fill("60")
    page.evaluate("window.conflict = true")
    click("Save & restart")
    assert card("dirty") and "Someone changed" in status()
    page.evaluate("window.disconnected = true")
    click("Reload")
    assert card("dirty") and "Disconnected" in status()
    page.evaluate("window.disconnected = false; window.conflict = false")
    click("Reload")
    assert not card("dirty") and card("draft") == draft
    # Reject unrecognized or unsafe inputs, without replacing the draft.
    first = EXAMPLE["modules"][0]
    for bad in [
        dict(EMPTY, version=2), dict(EMPTY, extra="unexpected"),
        dict(EMPTY, modules=[first, first]),
        dict(EMPTY, modules=[dict(first, items=first["items"] * 2)]),
        dict(EMPTY, modules=[dict(first, items=[dict(first["items"][0], entity="switch.one")])]),
        dict(EMPTY, modules=[dict(first, items=[])]),
        dict(EMPTY, modules=[dict(first, items=[dict(name="Lamp", icon="lamp", entity=f"light.{i}")
                                               for i in range(15)])]),
    ]:
        load_profile(bad)
        assert "Import failed" in status() and card("draft") == draft
    # Transfer preserves every assignment and lets users decide what to hide.
    previous_hw=card("hw")
    card("hw.max_buttons=8")
    card("hw.mac_supported=false")
    card("hw.camera_supported=false")
    overflow=[dict(type="lights",enabled=True,items=[dict(name="Lamp",icon="lamp",entity=f"light.test_{i}")]) for i in range(7)]
    computer=dict(type="mac",enabled=True,items=[dict(name="Computer",icon="mac",entity="local.mac")])
    camera=dict(type="cameras",enabled=True,items=[dict(name="Camera",icon="cameras",entity="camera.test")])
    load_profile(dict(EMPTY,modules=overflow+[computer,camera]))
    assert "Imported locally" in status() and "Hide a screen" in status(),status()
    assert card("draft.modules")==overflow+[dict(computer,enabled=False),dict(camera,enabled=False)]
    assert not button("Save & restart").is_enabled()
    card("draft.modules[0].enabled=false")
    card("edit()")
    assert button("Save & restart").is_enabled()
    card("hw="+json.dumps(previous_hw))
    load_profile(EMPTY)
    assert "Imported locally" in status()
    assert card("dirty") and card("draft") == EMPTY
    field("New screen").select_option("lights")
    click("Add screen")
    click("Add light")
    field("Entity").first.select_option("light.patio")
    assert card("draft.modules[0].enabled")
    click("Remove Patio")
    assert not card("draft.modules[0].enabled")
    click("Remove Lights screen")
    assert card("draft") == EMPTY
    click("Reload")
    assert card("draft") == draft
    click("Home")
    assert field("Bottom clock shortcut").input_value() == "climate.living_room"
    assert field("Room temperature").input_value() == ""
    # Responsive layouts in standard cards and narrow mobile dashboards.
    for width in (1000, 680, 450, 360, 320):
        page.set_viewport_size({"width": width, "height": 880})
        for name in ("Home", "Display", "Lights", "Climate", "Weather", "Media", "Scenes"):
            click(name)
            assert page.evaluate("document.documentElement.scrollWidth") <= width, (width, name)
    page.emulate_media(color_scheme="dark")
    page.locator("#board").select_option("waveshare")
    assert card("board") == "waveshare" and len(card("draft.modules")) == 2
    check_spacing()
    check_shortcut_icons(45,45)
    click("Display")
    assert field("When to vibrate").input_value()=="all"
    # Same device and revision, but the sensor no longer reports a motor.
    page.evaluate("""async () => {
      const el=document.querySelector("unified-dial");
      const orig=el.read;
      el.read=async()=>({revision:el.revision,hw:{...el.hw,haptics:false}});
      try { await el.refreshOrder(); } finally { el.read=orig; }
    }""")
    assert not field("Haptics").count() and not field("When to vibrate").count()
    for flag in ("undefined", "'false'", "0"):
        card("hw.haptics="+flag)
        card("render()")
        assert not field("Show Haptics in Settings").count()
        assert not field("Haptics").count()
    card("hw.haptics=true")
    card("render()")
    assert field("When to vibrate").input_value()=="all"
    field("Haptics").select_option("2")
    field("When to vibrate").select_option("ends")
    assert card("draft.options.hapticClicks") is False and card("draft.options.haptics")==2
    assert "Each click past" in page.locator(".haptic-events").inner_text()
    assert page.evaluate("document.documentElement.scrollWidth")<=320
    save()
    click("Reload")
    assert field("When to vibrate").input_value()=="ends"
    assert field("Haptics").input_value()=="2"
    field("When to vibrate").select_option("alerts")
    assert card("draft.options.hapticClicks") is False and card("draft.options.hapticLimits") is False
    assert "end stops stay silent" in page.locator(".haptic-events").inner_text()
    save()
    click("Reload")
    assert field("When to vibrate").input_value()=="alerts"
    field("When to vibrate").select_option("ends")
    assert "hapticLimits" not in card("draft.options")
    card("hw.haptic_alerts_only=false")
    card("render()")
    assert field("When to vibrate").locator("option").count()==2
    field("Haptics").select_option("0")
    assert "Haptics are off" in page.locator(".haptic-events").inner_text()
    field("When to vibrate").select_option("all")
    assert card("draft.options.hapticClicks") is True
    card("hw.haptic_events=false")
    card("render()")
    assert not field("When to vibrate").count()
    click("Lights")
    check_light_sizes([[60,4],[56,4],[54,4]])
    assert card("fitRing(document.createElement('div'),4,true).radius")==34.5
    field("New screen").select_option("scenes")
    click("Add screen")
    click("Add scene")
    field("Entity").first.select_option("scene.reading")
    click("Home")
    choose_icon("star",label="Home icon")
    field("Home color").fill("#eab131")
    field("Bottom clock shortcut").select_option("off")
    # This panel has no climate module. Its temperature can still come from one.
    field("Room temperature").select_option("climate.office")
    save()
    click("Reload")
    assert card("draft.options.homeIcon")=="star"
    assert field("Home color").input_value()=="#eab131"
    assert field("Room temperature").input_value()=="climate.office"
    assert field("Bottom clock shortcut").input_value()=="off"
    page.evaluate("""()=>{
      const card=document.querySelector('unified-dial');
      card.h.states['climate.office'].attributes.current_temperature=null;
      card.refreshStatuses();
    }""")
    assert field("Room temperature").locator("option:checked").inner_text()=="Office · Unavailable"
    assert not field("Computer on clock").count()
    field("New screen").select_option("mac")
    click("Add screen")
    click("Home")
    assert field("Computer on clock").input_value()=="playing"
    assert field("Weather with Computer").input_value()=="inline"
    field("Computer on clock").select_option("off")
    assert not field("Weather with Computer").count()
    field("Computer on clock").select_option("connected")
    field("Weather with Computer").select_option("current")
    save()
    click("Reload")
    assert field("Computer on clock").input_value()=="connected"
    assert field("Weather with Computer").input_value()=="current"
    assert card("draft.options.clockComputerRange") is False
    card("hw.mac_clock_options=false")
    card("render()")
    assert not field("Computer on clock").count()
    page.locator("#board").select_option("elecrow")
    assert not field("Computer on clock").count()
    assert card("draft") == draft
    page.locator("#board").select_option("m5stack")
    face = page.locator(".face")
    assert face.locator(".tile").count() == 7 and not face.locator(".core").count()
    check_shortcut_icons(39,35)
    click("Preview lights")
    assert face.locator(".core").count() == 1 and not face.locator(".tile").count()
    def label_size():
        return face.locator(".choice-label").evaluate("el => getComputedStyle(el).fontSize")
    initial_size = label_size()
    for name in ["Island", "Desk", "Patio", "All Off", "Back"]:
        assert name in face.inner_text()
        assert label_size() == initial_size
        if name != "Back":
            click("Next choice")
    assert button("Next choice").is_disabled()
    click("Press · Back")
    assert face.locator(".tile").count() == 7 and not card("dirty")
    # Run a clean first boot with no modules. Switch to a different target while
    # the original read is in flight. A late reply cannot switch the editor back.
    page.evaluate("""empty => {
      const dial = document.querySelector('unified-dial');
      const previous = dial.h.callWS;
      const response = (board) => ({response:{profile:JSON.stringify(empty),board,side:360,press_button:false,revision:"1"}});
      dial.h.callWS = req => {
        if (req.service === "first_read_settings") {
          return new Promise(resolve => {window.lateReply = () => resolve(response("elecrow"))});
        }
        if (req.service === "second_read_settings") return response("waveshare");
        return previous(req);
      };
      dial.setConfig({prefix:"first"});
      dial.setConfig({prefix:"second"});
      lateReply();
    }""", EMPTY)
    assert card("board") == "waveshare" and not card("dirty")
    assert card("draft.modules.map(m=>m.label)") == ["AC","Heating"]
    assert card("screenIcon('climate')")=="ac" and card("screenIcon('climate-1')")=="radiator"
    click("Heating")
    assert page.locator(".core").inner_text()=="Home"
    click("Add unit")
    field("Entity").last.select_option("climate.office")
    assert field("Icon").last.locator("svg").first.get_attribute("data-icon")=="radiator"
    field("Shortcut name").fill("Upstairs")
    field("Shortcut name").press("Tab")
    assert page.locator(".core").inner_text()=="Upstairs"
    click("Add fireplace")
    assert card("screenIcon('climate-1')")=="fire"
    choose_icon("radiator",label="Shortcut icon")
    assert card("screenIcon('climate-1')")=="radiator"
    choose_icon("",label="Shortcut icon")
    click("Remove Fireplace")
    assert card("screenIcon('climate-1')")=="radiator"
    assert not button("Move Upstairs screen up").is_enabled()
    click("Move Upstairs screen down")
    assert card("ringRows()[0]") is None
    click("Move Upstairs screen up")
    assert card("selected.label")=="Upstairs"
    field("New screen").select_option("lights")
    click("Add screen")
    click("Add light")
    field("Entity").first.select_option("light.patio")
    assert card("selected.items[0].name") == "Patio"
    click("Preview lights")
    assert page.get_by_role("img").inner_text().startswith("Back")
    page.set_viewport_size({"width":1000,"height":900})
    page.evaluate("""() => {
      const dial = document.querySelector("unified-dial");
      for(let i=1;i<=11;i++)dial.h.states["camera.test_"+i]={state:"idle",attributes:{friendly_name:"View "+i}};
    }""")
    field("New screen").select_option("cameras")
    click("Add screen")
    for i in range(1,11):
        click("Add camera")
        field("Entity").last.select_option("camera.test_"+str(i))
    assert not button("Add camera").is_enabled()
    assert card("selected.items[5].entity")=="camera.test_6"
    field("New screen").select_option("gate")
    click("Add screen")
    field("Open door").select_option("button.open_door")
    field("Open gate").select_option("script.open_gate")
    field("Doorbell").select_option("binary_sensor.bell")
    field("Snapshot").select_option("camera.entry")
    field("Address").fill("Main Street 12")
    field("Address").press("Tab")
    assert card("selected.address")=="Main Street 12"
    assert "Main Street 12" in page.locator(".face").inner_text()
    field("Call release script").select_option("script.release_call")
    assert button("Save & restart").is_enabled()
    assert card("selected.items.length")==5
    assert page.locator(".face .tile").count()==3
    assert page.locator(".face svg[data-icon=door]").count()==1
    assert page.locator(".face svg[data-icon=gate-open]").count()==1
    assert page.locator(".face").bounding_box()["x"]<field("Open door").bounding_box()["x"]
    field("Call release script").select_option("")
    assert card("selected.items.length")==4
    assert not button("Save & restart").is_enabled()
    page.get_by_text("Set up guarded release",exact=True).click()
    example=field("Guarded release YAML").input_value()
    assert "button.open_door" in example and "binary_sensor.bell" in example and "mode: queued" in example
    field("Open door").select_option("script.open_door")
    assert "action: script.turn_on" in field("Guarded release YAML").input_value()
    assert not button("Save & restart").is_enabled()
    field("Call release script").select_option("script.release_call")
    page.evaluate("""() => document.querySelector('unified-dial').setConfig({devices:[
      {prefix:'second',title:'Office'},{prefix:'first',title:'Dial A'}]})""")
    assert field("Dial").input_value()=="second"
    assert card("selected.type")=="gate"
    assert button("Save & restart").is_enabled()
    # A missing entity survives unrelated edits. Ensure import strings are rendered
    # as text even when the device gets a label containing markup.
    missing = dict(EMPTY, modules=[dict(first, items=[
        dict(name="<b>Label</b>", entity="light.missing", icon="lamp")
    ])])
    load_profile(missing)
    assert card("draft") == missing
    if button("Preview lights").count():
        click("Preview lights")
    assert page.get_by_role("img").locator("b").count() == 0
    warning = page.locator('section p[data-entity="light.missing"]')
    assert warning.is_visible() and "Missing entity" in warning.inner_text()
    # An account without editor rights never sends a request.
    page.evaluate("""() => {
      const dial = document.querySelector('unified-dial');
      dial.h.user.is_admin = false;
      dial.h.callWS = () => { throw Error('Unexpected service call'); };
      dial.setConfig({prefix:'visitor'});
    }""")
    assert "administrator" in status()
    assert not errors, errors
    print("PASS Dashboard workflows, three devices, validation, offline/conflict, import/export, 320–1000 px layouts")


if __name__ == "__main__":
    with sync_playwright() as playwright:
        chromium = playwright.chromium.launch()
        try:
            run(chromium)
        finally:
            chromium.close()

"""Send the real browser card's save requests to host-compiled firmware.

Run after at least one ESPHome build, or set ARDUINOJSON_INCLUDE to the
directory containing ArduinoJson.h. Requires C++17 and Playwright Chromium.
"""
import json
import os
from pathlib import Path
import subprocess
import tempfile

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
DEMO = (ROOT / "home-assistant/index.html").as_uri()


def compile_adapter(output):
    include = os.environ.get("ARDUINOJSON_INCLUDE")
    if not include:
        path = next((ROOT / ".esphome").glob("**/managed_components/bblanchon__arduinojson/src"), None)
        if not path:
            raise SystemExit("Build one board first or set ARDUINOJSON_INCLUDE.")
        include = str(path)
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O1",
                    "-Wall", "-Wextra", "-I", include,
                    str(ROOT / "tests/user_trials.cpp"), "-o", str(output)], check=True)


def exercise(browser, binary, hardware):
    board = hardware["board"]
    page = browser.new_page(viewport={"width": 390, "height": 840})
    page.set_default_timeout(6500)
    page.on("dialog", lambda d: d.accept())
    errors = []
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.route("**/*", lambda route: route.continue_() if route.request.url.startswith("file:") else route.abort())
    page.goto(DEMO)
    replies = []

    def call(req):
        assert req["domain"] == "esphome" and req["return_response"]
        assert req["service"] in ("trial_read_settings", "trial_save_settings")
        args = req["service_data"]
        previous = replies[-1]["profile"] if replies else ""
        inputs = [previous, args.get("settings", ""), args.get("revision", "")]
        result = subprocess.run([str(binary), json.dumps(hardware)], input="\n".join(inputs) + "\n",
                                text=True, capture_output=True)
        assert not result.returncode, result.stderr
        data = json.loads(result.stdout)
        replies.append(data)
        fields = ("status", "message") if args else ("profile", "revision", "board", "max_buttons", "compact", "radius", "icon_px", "home_icon_px", "orbit", "disk", "min_edge")
        response = {k: data[k] for k in fields}
        if not args:
            response.update(hardware)
        return {"response": response}

    page.expose_function("dialRequest", call)
    page.evaluate("""() => {
        const card = document.querySelector("unified-dial");
        card.h.callWS = window.dialRequest;
        card.setConfig({prefix: "trial"});
    }""")
    page.get_by_text("Loaded from the dial.", exact=True).wait_for()
    assert json.loads(replies[-1]["profile"])["modules"] == []

    def field(label):
        return page.get_by_label(label, exact=True)

    def click(name):
        page.get_by_role("button", name=name, exact=True).click()

    def new_screen(name):
        field("New screen").select_option(name)
        click("Add screen")

    def add(kind, entity):
        click("Add " + kind)
        field("Entity").last.select_option(entity)

    def save():
        before = len(replies)
        click("Save & restart")
        page.get_by_text("Saved and verified.", exact=True).wait_for()
        # The live editor can also poll for an order change. Require exactly
        # one write and a matching readback even if another read intervenes.
        batch = replies[before:]
        writes = [reply for reply in batch if "status" in reply]
        assert len(writes) == 1 and writes[0]["status"] == "saved", [r.get("status") for r in batch]
        assert "status" not in batch[-1] and batch[-1]["profile"] == writes[0]["profile"]
        return replies[-1]

    new_screen("lights")
    add("light", "light.downstairs")
    add("light", "light.entrance")
    page.get_by_text("Also assigned separately", exact=False).wait_for()
    click("Remove Entrance")
    add("light", "light.studio")
    add("light", "light.porch")
    click("Move Porch up")
    field("Dial label").last.fill("Изба")
    assert page.get_by_role("button", name="Save & restart").is_disabled()
    field("Dial label").last.fill("Workshop")
    saved = save()
    lights = ["light.downstairs", "light.porch", "light.studio"]
    assert saved["subscriptions"] == lights
    assert [a["entity"] for a in saved["commands"]] == lights + ["light.downstairs"]
    assert [a["name"] for a in saved["commands"]] == ["light.toggle"] * 3 + ["light.turn_off"]
    assert next(m for m in json.loads(saved["profile"])["modules"] if m["type"]=="lights")["items"][2]["name"] == "Workshop"

    field("Show on dial").uncheck()
    click("AC")
    add("unit", "climate.office")
    field("Icon").last.click()
    page.locator('.icon-picker[open] button[data-choice="radiator"]').click()
    add("unit", "climate.living_room")
    saved = save()
    assert saved["subscriptions"] == ["climate.office", "climate.living_room"]
    assert [a["name"] for a in saved["commands"]] == [
        "climate.set_temperature", "climate.set_hvac_mode"]
    assert all(a["entity"] == "climate.office" for a in saved["commands"])
    assert float(saved["commands"][0]["value"]) == 21 and saved["commands"][1]["value"] == "off"

    # A malformed backup cannot remove the saved layout or run commands.
    bad = json.loads(saved["profile"])
    bad["modules"][0]["items"][0]["entity"] = "switch.wrong_domain"
    before = len(replies)
    with page.expect_file_chooser() as chooser:
        click("Import")
    chooser.value.set_files({"name": "mistake.json", "mimeType": "application/json",
                             "buffer": json.dumps(bad).encode()})
    page.get_by_text("Import failed.", exact=False).wait_for()
    assert len(replies) == before
    click("Remove AC screen")
    click("Lights")
    field("Show on dial").check()
    assert save()["subscriptions"] == lights
    click("Remove Lights screen")
    clean = save()
    assert clean["subscriptions"] == clean["commands"] == []
    usb = hardware.get("mac_supported", False)
    assert field("New screen").locator('option[value="mac"]').count() == int(usb)
    if usb:
        new_screen("mac")
        saved = save()
        computer = next(m for m in json.loads(saved["profile"])["modules"] if m["type"] == "mac")
        assert computer["enabled"] and computer["items"][0]["entity"] == "local.mac"
        assert saved["subscriptions"] == saved["commands"] == []
        click("Remove Computer screen")
        assert save()["subscriptions"] == []
    assert not errors, errors
    page.close()
    print("PASS", board, "browser → profile → simulated reboot → renderer and recorded actions")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        binary = Path(tmp) / "user_trials"
        compile_adapter(binary)
        with sync_playwright() as pw:
            browser = pw.chromium.launch()
            try:
                for device in (
                    dict(board="elecrow", side=480, display_inches=2.10, press_button=True),
                    dict(board="waveshare", side=360, display_inches=1.80, press_button=False,
                         darkness=60, grey_mix=60),
                    dict(board="waveshare", side=360, display_inches=1.80, press_button=False,
                         darkness=60, grey_mix=60, mac_supported=True),
                    dict(board="m5stack", side=240, display_inches=1.28, press_button=True),
                ):
                    exercise(browser, binary, device)
            finally:
                browser.close()

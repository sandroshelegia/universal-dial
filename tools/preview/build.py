"""Build a single offline sizing tool with the shared C++ renderer and no user data."""
from pathlib import Path
import base64
import csv
import html
import json
import os
import subprocess
import sys
import tempfile

source = Path(__file__).resolve().parent
root = source.parents[1]
sys.path.insert(0, str(source.parent))
from icons import panels

boards = dict(panels())
presets = ["waveshare", "elecrow"] + [k for k in boards if k not in {"waveshare", "elecrow"}]
names = {"m5stack":"M5Stack Dial"}
fields = ["side","display_inches","press_button","darkness","grey_mix"]
values = [[boards[name][k] for k in fields] for name in presets]
# A sizing preset only. No device driver is advertised or required.
presets.append("crow146")
names["crow146"] = "CrowPanel 1.46″"
values.append([360,1.46,True,boards["elecrow"]["darkness"],boards["elecrow"]["grey_mix"]])
output = root / "build" / "dial-preview.html"
output.parent.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory() as directory:
    wasm = Path(directory) / "preview.wasm"
    subprocess.run([os.environ.get("ZIG", "zig"), "c++", "-target", "wasm32-wasi",
                    "-mexec-model=reactor", "-std=c++17", "-O2", "-DNDEBUG",
                    "-fno-exceptions", "-fno-rtti", "-Wl,-z,stack-size=1048576",
                    "-Wl,--strip-all", str(source / "preview.cpp"), "-o", str(wasm)], check=True)
    page = (source / "index.html").read_text()
    # The same table feeds the browser and the C++ view dispatcher.
    groups = {}
    ids = {}
    settings = []
    for idx, line in enumerate(s for s in (source / 'views.def').read_text().splitlines() if s.startswith("VIEW(")):
        key, group, label, slot, page_name, layout, arrows = next(csv.reader([line[5:-1]], skipinitialspace=True))
        ids[key] = idx
        option = (f'<option data-id="{idx}" data-key="{key}" data-page="{page_name}" '
                  f'data-layout="{layout}" data-turn="{arrows}">{html.escape(label)}</option>')
        if group == "Settings":
            settings.append(option)
            if key != "Settings":
                continue
        groups.setdefault(group, []).append(option)
    page = page.replace("%%VIEWS%%", "".join(
        f'<optgroup label="{html.escape(group)}">{"".join(opts)}</optgroup>' for group, opts in groups.items()))
    page = page.replace("%%SETTINGS%%", "".join(settings[i] for i in (0,1,5,2,3,4,7,6)))
    page = page.replace("%%BOARDS%%", "".join("<option>" + html.escape(names.get(name, name.title())) +
                                               "</option>" for name in presets))
    page = page.replace("%%PROFILES%%", json.dumps(values))
    page = page.replace("/*PREVIEW_JS*/", (source / "preview.js").read_text())
    page = page.replace("/*PREVIEW_CSS*/", (source / "style.css").read_text())
    licenses = ["LICENSE", "LICENSES/MIT.txt", "NOTICE.md", "assets/Roboto-OFL.txt", "assets/LUCIDE-LICENSE.txt",
                "assets/MDI-LICENSE.txt", "assets/Apache-2.0.txt"]
    notices = html.escape("\n\n".join((root / item).read_text() for item in licenses))
    code = base64.b64encode(wasm.read_bytes()).decode()
    output.write_text(page.replace("%%NOTICES%%", notices).replace("%%WASM%%", code))
    clock = (source / "clock.html").read_text().replace("%%VIEWS%%", json.dumps(ids))
    clock = clock.replace("/*CLOCK_JS*/", (source / "clock.js").read_text())
    output.with_name("dial-studio.html").write_text(clock.replace("%%NOTICES%%", notices).replace("%%WASM%%", code))
print(output)

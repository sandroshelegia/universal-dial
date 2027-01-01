# One platform, three board adapters

The board defines what is physically available. The profile defines what this particular user wants on the dial. A profile can move between boards because it does not store coordinates, pin numbers or button behavior.

## Household independence

The shared project must work in any home. Discover what Home Assistant exposes and let the user choose sources in the editor. Keep names, entity IDs, room assignments and special cases for individual homes in private profiles. Use fictional fixtures in tests and previews. See [the project rules](../AGENTS.md).

```text
  ESPHome board package         Home Assistant dashboard
  display, backlight, inputs     edit, preview, export
             │                          │
             │                  read / save settings
             │                          │
             └─────── common.yaml + runtime.h ─────────┐
                           │                          │
              profile.h → model.h ← bindings.h    NVS storage
                           │
                       ui.h + dial_ui.h
                           │
                  ui_render.h → canvas.h → RGB565
```

## Compare dial layouts

Build the standalone preview with Python 3, a host C++17 compiler and Zig 0.14.1. Set the `ZIG` environment variable if the executable is outside your search path. Display profiles and tuning come from the board packages.

```sh
python3 tools/preview/build.py
python3 tests/preview_test.py
python3 tests/studio_test.py
```

Open `build/dial-studio.html` to edit the 480 px clock, main ring and inner menus. The right-hand face redraws the same composition at 360 px. Each field uses pixels. Main ring summaries optionally share type sizes. Under **Inner disk**, editing a text row changes the size and position of that row in every menu. **Move rows together** also moves accompanying icons. Choose **Show edit** and **Show menu** to compare the accent on a temperature, brightness or flame control. **Move up on edit** and **Always middle** change how the preview places the accent. The theme selector changes the preview only. **Save layout** exports JSON with editable values and the resolved sizes for each panel. **Open** restores this file in Dial Studio. These are local design files, separate from Home Assistant profiles.

For the full set of device samples, open `build/dial-preview.html` in a browser. It contains the firmware renderer compiled to WebAssembly. You can copy just that HTML file to another computer. The optional browser tests require Python Playwright and Chromium.

The tool starts with the Waveshare and Elecrow side by side. **Actual size** assumes a 27-inch 3840 × 2160 display. Measure the reference line under Display calibration on the monitor you are using and enter its observed length if needed. **1:1 pixels** uses the browser's device pixel ratio. The zoom control enlarges both dials without changing their firmware dimensions.

Shared layout values are percentages. The physical exponent adjusts the button size on compact menus only. The edge gap follows the screen width. Icons follow button diameter. The preview reads the default ratios from the firmware geometry. Text, icon and geometry tables report each panel's final native pixels. Drag a glyph or edit its size and center coordinates to explore alternatives. On ordinary menus the coordinates are percentages of the inner radius, measured from the center. The standard vertical offset is 42% of the radius, with extra clearance for large text. Full screens use percentages of the display from the top left. Choose Pixels to inspect the native coordinates. Under **Sizes**, select pixels, a percentage of screen width or a percentage of disk diameter. **Link edits** applies the same size or position to matching elements on both panels. Undo reverses one gesture, including a reset.

The green measurement guides use bounding boxes obtained by drawing each glyph in isolation. The arrows measure gaps to the closest text or icon with an overlapping projection on that axis. A negative edge clearance means the content extends beyond the indicated circle. Gaps and edge clearances follow **Positions**. A percentage uses screen width or the inner radius as its denominator, with no offset. Glyph width and height follow **Sizes**. The values describe the example at the selected panel resolution. They remain constant when zooming. Colors are adjustable per panel under Background.

The view list in `tools/preview/views.def` declares the expected firmware destination for each sample. Fixtures use the real UI state machine with fictional data and local gesture events. Camera images and cover art are synthetic. The adjustments are local to that view. Use **Save layout** to download a single `dial-layout.json` for both panels. **Open layout** restores the edits, including older **Export values** files. Undo restores the previous layout after opening a file. Monitor calibration stays local.

To use the two dials as examples for a common sizing rule, set **Positions** and **Sizes** to **Pixels**, leave **Link edits** off, and adjust each panel independently. The file includes the resolution, physical diameter, shared ratios and per-panel palette. Each edited view records the original and adjusted pixel sizes and centers, with the gaps to nearby objects. The raw overrides retain their chosen units. Compare corresponding elements across panels, then check the resulting rule on other panel sizes. The file has no connection to a live Home Assistant profile.

## Make the smallest change

| Goal | Files | Recompile |
|---|---|---|
| Replace a lamp or add a climate entity | Use the [dashboard card](dashboard.md) | No |
| Share a preset | Export a profile and replace private names and entity IDs | No |
| Change available light icons or the module accent | [modules.json](../modules.json), then run `python tools/catalog.py` | Yes, also replace the dashboard JS |
| Add new icon art | Add one drawing to [assets/icons](../assets/icons) and follow [Change an icon](#change-an-icon) | Yes |
| Support a new board | Entry YAML and a hardware package in [boards](../boards) | Just that board |
| Change what a tap does | [ui.h](../firmware/ui.h) and [test_ui.cpp](../tests/test_ui.cpp) | All boards using the change |

The shared firmware owns the Mac player, transport protocol and controls. A board with a compatible serial link supplies read and write functions and registers the link in its setup. The editor offers Computer only when that capability is present.

[modules.json](../modules.json) is the source of truth for module IDs, entity domains, item limits, labels, selectable icons and base accents. The generator writes a compact C++ table and updates the embedded registry in the single-file dashboard card. Keep the generated files in Git so no generator is needed for normal builds. Preview colors use the board's calibration.

### Change an icon

Edit the corresponding [SVG](../assets/icons). Use a 24 × 24 viewBox and a flat list of paths or rectangles with `currentColor`. Keep the drawing centered. The vent, radiator and laptop use 20 units of visible width, preserving their proportions. Register selectable item names in `modules.json`. See [tools/icons.py](../tools/icons.py) for names that reuse another drawing. A drawing by itself adds no new feature or control.

Weather artwork uses one path per solid hex fill. The generator creates native masks for the colored layers. The clock, current conditions and forecasts use these colors. Shared controls such as heating still use their own tint. The unknown state uses a single fallback mask.

For weather, use the [Home Assistant condition name](https://developers.home-assistant.io/docs/core/entity/weather/) as the filename under `assets/icons/weather` and specify its color in [weather.json](../assets/weather.json). The `weather` color follows the module accent. The extra `unknown` drawing handles unsupported states.

For timed media jumps, use the numbered MDI pair `rewind-N` and `fast-forward-N` matching the player's actual interval in seconds. The video controls use 15 seconds. Add a new interval only when a player supports it. Keep `previous` and `next` for track changes. The standard Home Assistant media module issues track commands.

Run these commands from the repository root after changing artwork, geometry, boards or selectable icons. They require Python 3.13 and a C++17 compiler.

```sh
python -m pip install -r requirements-art.txt
python tools/catalog.py
python tools/atlas.py
python tools/catalog.py --check
python tools/atlas.py --check
```

The dashboard embeds the shapes it uses. The Climate tab and the ring both use the first configured device’s icon, even with a single unit. An empty editor previews the first available device type. The firmware embeds Roboto and rasterizes each glyph at its requested pixel size. Icons use four-bit coverage masks sized for the supported boards. It applies the button color when drawing. Register any new drawing role with its size in [tools/atlas.py](../tools/atlas.py). The atlas skips artwork without a registered role and reuses matching masks across roles.

### Add a new feature type

Adding an instance of a supported feature is a dashboard operation. A new kind of control requires code. For example, to add read-only temperature sensors, start with a `sensors` entry using domain `sensor`, a small limit and one icon. Add the shortcut drawing and regenerate the catalog and masks. Wire the unit attribute in `bind` and map it in `report`. Render a preview and add a destination in `UI::open`, with matching input, Back and idle tests. Keep the existing item state string for the value. A read-only sensor needs no outgoing action.

For a controllable module, allow only its necessary actions and arguments in [bindings.h](../firmware/bindings.h). Keep service names and destinations out of user-supplied action strings. Test unknown, unavailable and disconnected states, turn-only browsing, cancellation, and disappearance of subscriptions when hidden. Include a profile migration if an existing saved assignment would no longer load.

## Porting example — M5Stack Dial

Start with [m5stack.yaml](../m5stack.yaml) and [boards/m5stack.yaml](../boards/m5stack.yaml). The [M5Stack reference](https://docs.m5stack.com/en/core/Dial) describes the controller, panel, touch and encoder. Confirm your hardware revision before flashing. The 240 px example uses the same firmware and dashboard as the other two, including the same ability to export a layout and import it on a different dial. The M5Stack board is a compile-tested example. Verify the front button and touch behavior on your hardware.

1. Copy the entry YAML and point its hardware include at your new board file. Give the new board a unique lowercase `board_name` and a human-readable `board_title`. The board name distinguishes builds. `dial_name` identifies the individual unit on the network.
2. Choose the matching ESP32 target, flash size, bus and display initialization. The current adapter expects a square pixel area behind a round display, RGB565 big-endian transfers through `panel.draw_pixels_at`, and a normalized `bl_pwm` output. For a different transport adapt the final transfer in [runtime.h](../firmware/runtime.h). The UI supports a touchscreen with or without a rotary encoder.
3. Supply the active screen width as `side` and its physical diameter as `display_inches`. The [shared geometry](../firmware/dial_ui.h) chooses separate controls if the [proportional button](ui.md#shared-spacing-rule) measures under 7 mm. The board needs no pixel coordinates. After changing geometry or board profiles, run `python3 tools/catalog.py` and `python3 tools/atlas.py` to refresh the preview profiles and native icon masks. Tune darkness and grey mix from 0 to 100 for the panel. The dashboard gets those values from the device.
4. Set `press_button` according to the physical control. Rotation emits `ud::turn(1)` or `ud::turn(-1)`. A press calls `ud::press()`. A touch-only port sets `press_button` to false and omits the encoder and button inputs. The M5Stack uses ESPHome's encoder. Elecrow and Waveshare share an optional edge recorder with different decoding rules. Only their packages include [the recorder](../boards/encoders/input.h).
5. A switch under a touchscreen can register a single gesture twice. M5Stack uses [contact.h](../firmware/contact.h) to delay a touch for 40 ms after release, letting a physical click consume it. For an independent knob switch, follow the Elecrow example.
6. On boards with PSRAM the canvas attempts a full buffer. If unavailable it draws 16 rows at a time in internal RAM. At 240 px this reduces the canvas allocation from 115,200 to 7,680 bytes. The display driver, networking, fonts and UI also use memory. A successful compile does not establish runtime memory headroom.
7. Add the board to the CI matrix and the profile trials. Confirm correct rotation direction, one action per click, touch alignment around the rim, readable labels, idle wake, a settings reboot, and reconnection on the physical unit before sharing a working-hardware claim.

### Touch input

Use the [ESPHome touchscreen callbacks](https://esphome.io/components/touchscreen/) from the Waveshare example. Supply calibrated display coordinates with `touchBegin`, movement with `touchUpdate`, and a single `touchEnd` on release. Use `touchEnd(true)` when a switch sits beneath the touchscreen. Check the driver actually delivers intermediate points during a drag, particularly with interrupt-driven screens.

[Contact](../firmware/contact.h) compares the start and end points, remembers the largest excursion and measures how close the path came to the center. A tap stays within 1/30 of the screen diameter. A swipe moves at least 1/8 of the diameter along one axis and at least 1.5 times as far along that axis as across it. Short drags, strongly diagonal movement and out-and-back drags are ignored. [UI::gesture](../firmware/ui.h) applies the [screen rules](ui.md#touch-navigation) and calls the usual turn or tap handler. New multipage controls should handle one step in `UI::turn`. The renderer and gesture handler both use `UI::choiceDots` for the number of choices. Return zero for screens where each option has its own visible button. Set `UI::activeDot` if the selection uses an index other than `index_`.

## Tests and reproducibility

Use Python 3.13, a C++17 compiler and the project root. With an existing board build, skip the setup and compile steps. The test option writes random local credentials for compilation only. Never install a test build.

```sh
python -m pip install -r requirements.txt
python tools/setup.py --test
esphome compile m5stack.yaml
bash tools/test.sh
python -m pip install playwright
python -m playwright install chromium
python tests/dashboard_test.py
python tests/user_trials.py
```

The C++ suite discovers ArduinoJson in the ESPHome build or accepts `ARDUINOJSON_INCLUDE` pointing at the include directory. It checks profiles, rejected writes, contact arbitration, simulated commands, menu combinations and pixel parity for full and partial rendering. [Browser trials](trials.md) send real editor requests through the host-compiled C++ logic. No test needs a token or a live home.

### Mac companion and USB tests

From the project root, use the same Python environment and ArduinoJson headers as above.

```sh
python -m pip install -r macos/requirements.txt
python -m unittest discover -s macos
python tests/mac_usb.py
esphome compile waveshare-usb.yaml
```

The tests simulate USB messages, pairing, media feedback and login job changes. The [Mac setup guide](mac-usb.md) describes the separate dependency check on macOS.

### Screenshots

To regenerate screenshots, run `python tools/gallery.py` in an environment with Pillow, the ArduinoJson headers and a C++ compiler. The screenshots originate in the firmware renderer. Hardware color, encoder feel, touch alignment and frame rate need separate testing.

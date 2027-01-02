# Version 1 profile

See [the example](../examples/profile.json). The five original keys remain required. The optional boolean `animations` defaults to true when omitted. Modules is an ordered array with up to 16 entries. Climate, Lights and Scenes can repeat. Other types appear at most once. Home and Settings are always present. A disabled module keeps its items without subscribing or showing controls. Omitted modules are also valid. Empty items only when disabled. No duplicate entities, even in disabled modules.

| type | domain | items up to | icon choices (first is default) |
|---|---|---|---|
| lights | light | 14 | lamp (default), plus every shared SVG drawing |
| climate | climate or switch | 11 | ac, radiator, fire |
| cameras | camera | 10 | cameras |
| gate | button or script, camera, binary_sensor | 5 | gate, door, snapshot, bell, call_guard (required on enabled saves) |
| desk | local.desk | 1 | desk |
| routines | scene | 2 | morning, night. Optional `summarySensor` on each entry references a read-only sensor with up to 128 printable ASCII characters. Separate up to five lines with `|`. |
| scores | sensor | 6 | scores |
| weather | weather | 1 | weather |
| media | media_player | 1 | music |
| mac | local.mac | 1 | mac |
| scenes | scene | 6 | scene |

Each module can set an optional color as #RRGGBB. Light and climate items also support individual icon colors. Omit the field for the built-in palette. Pure black is reserved for the surface. Every item requires name, entity and icon. Lights may also have an optional room for the center heading and shortName of 1–12 printable ASCII characters for the outer button. The center uses name. AC items may set initialMode to heat, cool, auto, heat_cool, dry or fan_only. It is used only if the dial has no supported remembered mode and the AC advertises that option. Light and climate items and climate shortcuts can also carry an mdi name and a mask of exactly 256 lowercase hexadecimal digits. The mask encodes 32 × 32 pixels in row order, most significant bit first. These fields are paired and only affect artwork. Name is 1–12 printable ASCII characters with at least one non-space character. Entity is the specified domain followed by a dot and one or more lowercase ASCII letters, digits or underscores, at most 96 characters total. Theme is black, grey or color. Brightness is an integer 10–100 percent. idle_seconds is an integer 10–300. Compact JSON must fit 6000 bytes. Unknown keys are rejected.

A module can have a printable ASCII label of up to 12 characters. Climate accepts an optional group of AC or Heating and a shortcut icon override of ac, radiator or fire. Leave the override out for automatic selection. A fireplace item uses a switch entity plus mode (select), flame (number) and ambient (sensor). Optional thermostat (climate) and status (sensor) enable thermostat setpoints and operating-state checks.

Gate accepts an optional printable ASCII address of up to 32 characters for the ring preview. Gate requires door, gate, snapshot and bell exactly once when enabled. Door and gate independently accept a button or a script with no required parameters. Manual requests use button.press or script.turn_on. The call_guard role is a separate script required for every new or edited enabled Gate profile. It receives only call_epoch, the positive UTC ring timestamp from the bell's emitted_ring_epoch attribute. Older profiles without a guard still load. Their manual Gate screen works, and the call screen offers Back only. A configured guard never falls back to the manual action. The script must verify the correct door, the call timestamp and previous release before acting. Routines requires both roles. Desk uses the local identifier in the table.

The optional root options object supports the following keys. Times use minutes after local midnight.

| Keys | Values and defaults |
|---|---|
| climateScale | Optional Celsius arc interval `[10,30]` by default, or `"device"` for the native range. Two ascending integer endpoints from −50 to 100. Fahrenheit and fireplace controls use their own ranges. |
| homeIcon | When the board reports `home_icon_choice`, use `home` (default), `star`, `scenes` or an object with `mdi` and `mask` as for climate icons. Changes the ring shortcut only. |
| readingIcon | For a bottom sensor shortcut on boards offering `clock_reading_style`, omit for automatic selection or choose `thermometer`, `water`, `sunny`, `power`, `home`, `star` or a custom `mdi` and `mask` object. |
| readingDecimals | Omit for automatic precision (whole degrees for temperatures, source precision otherwise). Use −1 to keep the source precision or 0–3 for a fixed number of places. Text states are preserved. |
| homeColor, settingsColor | Optional shortcut colors as six-digit hex strings including the # prefix. |
| settingsSlot | Optional main ring position, starting with 1 after Home. Zero or absent puts Settings last. |
| greyLevel | Optional integer 0–100 for the Grey background. When unset the board uses RGB 16,16,16. |
| fieldBlack, fieldGrey | Optional integer percentages 0–100 for Color. The icon color is darkened first, then mixed with neutral grey. Missing percentages use the board defaults. |
| settingsOrder | Optional permutation of the seven control IDs, default `[0,4,1,2,3,6,5]`. IDs correspond to bit positions in settingsMask. Hidden or unsupported entries keep their position. Back is automatic. |
| settingsMask | Integer 0–127, default 15. Bits 1, 2, 4, 8, 16, 32 and 64 show Brightness, Idle time, Color Theme, Animations, Idle brightness, Flip display and Haptics. Haptics requires a detected motor. Zero leaves only Back. |
| live, nightDim | Boolean, true and false respectively |
| flip | Boolean, default false. Rotate the display and touch together. |
| haptics | Integer 0–3, default 1. Off, Light, Medium, Strong on supported boards. Off silences all pulses. |
| hapticLimits | Boolean, default true. Set this and hapticClicks to false for Alerts only when the device advertises haptic_alerts_only. |
| hapticClicks | Boolean, default true. False silences ordinary clicks. The editor offers this when `read_settings` reports both `haptics` and `haptic_events`. |
| controlSeconds | 20 (default), 40, 60 or 120 seconds of inactivity on a control screen. Omit the key unless the dial reports `control_timeout`. |
| idleBrightness, nightBrightness | 0–100 percent, defaults 10 and 0 |
| nightStart, nightEnd | 0–1439, defaults 1380 and 420 |
| morningStart, morningEnd, eveningStart | 0–1439, defaults 420, 600 and 1260. Morning must end after its start and by evening. |
| sitMinutes, standMinutes, snoozeMinutes | 1–240, defaults 45, 45 and 15 |
| clockRoutines, routinesOnRing | Independent booleans, both true by default. The scheduled scene takes priority in the bottom clock position. |
| clockShortcut | thermostat (default), an assigned light, media player, camera, scene or local.desk, or a read-only sensor ID. |
| clockComputer | On USB builds reporting `mac_clock_options`, show the enabled Computer shortcut at the top of the clock during playback (`playing`, default), while connected (`connected`) or never (`off`). |
| clockComputerRange | With the top shortcut visible, include the low and high beside current weather if they fit (true, default) or show current conditions alone (false). A room reading takes priority. |
| clockThermostat | auto (default), off or the assigned unit entity ID. A pinned unit must be enabled, running and available to appear. |
| roomSensor | Empty or absent hides the room reading. A `sensor.*` ID reads its state. With `room_sensor_modes`, a fixed `climate.*` ID reads its `current_temperature` independently of the shortcut and ring, while `thermostat` follows the clock thermostat. The live `clock_thermostat_entity` response identifies the unit on the clock and is empty when there is none. |

## Settings actions

The default prefix in Home Assistant is `esphome.unified_dial_`. The individual ESPHome device name determines the prefix.

| Action | Input | Response |
|---|---|---|
| `read_settings` | None | `profile` (JSON string or object) or `profile_bytes` for a split response, `revision` (string), `settings_defaults` (ordered control IDs), `board`, `title`, `side`, `display_inches`, `press_button`, `compact`, `max_buttons`, `min_edge`, `radius`, `icon_px`, `home_icon_px`, `orbit`, `disk`, `darkness`, `grey_mix`, `camera_supported`, `camera_configured` |
| `read_profile_part` | `offset` (UTF-8 byte offset) | `revision` and `part` (string) |
| `wifi_scan` | None | Start a secured network scan. Returns accepted. |
| `wifi_status` | None | Status, active SSID, network names and signal, and the current request ID. |
| `wifi_join` | ssid, password, request_id | Starts a connection test. Returns accepted. The password is kept outside the profile. |
| `seed_weather_history` | `entity`, `unit`, `day` (year × 1000 plus day of year), `low` and `high` | `accepted`. Merges only today’s matching readings. |
| `save_settings` | `settings` (compact JSON string) and `revision` from the preceding read | `status` and `message` |

A `saved` response precedes a restart to register new subscriptions. Re-read to verify. An `unchanged` result skips the restart. On `conflict`, reload and reconcile edits. The remaining results are `invalid`, `busy` and `storage`. Saving sends no appliance commands.


The optional `climate_startable` field of `read_settings` counts off climate entities in enabled modules with a usable startup mode or native power action. This lets an installer verify the connected dial without activating equipment.

When Weather is enabled, read_settings also reports forecast_days and forecast_hours. Each counts the currently cached entries for the corresponding row, excluding today's range from the four upcoming days.

The read-only `max_buttons` counts Home and Settings plus enabled modules. Hidden modules consume no slots. The card checks the limit before saving and the firmware checks it again before writing. The `compact` flag selects separate menu and control pages. The `icon_px` and `home_icon_px` fields give the dashboard the renderer’s regular and Home icon sizes in pixels. Hardware properties come from the board package and are read-only. They are excluded from the saved JSON profile. A new board can supply its own identifier, geometry, color calibration and press capability without adding a new board name to the dashboard or shared menu code.


### Reading large profiles

A settings response can return `profile` as a JSON string or object. If neither representation fits the inline limit the response contains `profile_bytes`. Read `read_profile_part` with a zero-based UTF-8 byte offset. Append each returned `part` and advance by its encoded byte length. Require matching `revision` on every reply and reject incomplete responses. The complete profile is still limited to 6,000 bytes.

## Local Wi-Fi setup

The optional `local_wifi_setup` capability in `read_settings` advertises an on-device editor. It shares the radio with the dashboard. Only an explicit on-device request can join without a Home Assistant session. The dashboard action still requires Home Assistant to reconnect before saving a new network. Passwords stay out of the profile, preview and status response.

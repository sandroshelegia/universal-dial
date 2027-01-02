# Configure a dial from Home Assistant

Open [the offline demo](../home-assistant/index.html) from a local copy of the repository to try all three layouts. Keep `index.html` next to `unified-dial.js`. The demo stores edits in memory. Each example dial has a separate profile. Refreshing the page resets them.

## Install the dashboard card

**HACS option after publication.** In HACS open the menu, choose Custom repositories and paste the GitHub repository URL. Choose Dashboard, add the repository, download Universal Dial and refresh the browser. This is a custom repository. No HACS listing is required.

As an administrator, edit a dashboard and search Add card for **Universal Dial**. The card looks for paired ESPHome dials and offers a selector when it finds more than one. To request this explicitly in a Manual card, use the following.

```yaml
type: custom:unified-dial
discover: true
visual: true
```

If you do not use HACS, follow steps 3–5 below. Use the discovery settings above or pin a particular device using its prefix. Avoid installing two copies of the same JavaScript module.

## Manual setup for a specific dial

1. Set up your dial using the [firmware instructions](../README.md). Use a unique ESPHome device name for each dial.
2. Open **Developer tools → Actions** in Home Assistant. Search for `read_settings` and note the name of the action for your dial. For `esphome.unified_dial_read_settings`, the prefix is `unified_dial`.
3. Copy [unified-dial.js](../home-assistant/unified-dial.js) into your Home Assistant configuration directory at `www/unified-dial.js`. Only this one file is needed. If you created the `www` directory for the first time, restart Home Assistant to make it available.
4. As a Home Assistant administrator, open **Settings → Dashboards → ⋮ → Resources**. Enable advanced mode in your user profile if Resources is hidden. Add `/local/unified-dial.js?v=1` as a **JavaScript module**. For YAML-managed resources, add the same URL with type `module` to your existing Lovelace resources list.
5. Refresh the browser. Add a **Manual** card to a dashboard and paste the following configuration.

```yaml
type: custom:unified-dial
prefix: unified_dial
title: Wall dial
visual: true
```

The card defaults to `unified_dial` and the title **Universal Dial**. To manage several devices from a single card, list their prefixes and display titles under devices. Each dial keeps its own saved profile. The selector prompts before discarding unsaved edits.

~~~yaml
type: custom:unified-dial
devices:
  - prefix: example_dial_a
    title: Dial A
  - prefix: example_dial_b
    title: Dial B
~~~

For a single dial, use prefix directly. Set `visual: true` for the full shortcut list, visibility checkboxes and expanded device selection with live firmware storage. For example, if the second action is `esphome.desk_dial_read_settings`, set `prefix: desk_dial`. The title only changes the card heading. Always check the board and action prefix at the top before saving.

When the editor connects, it checks the selected ESPHome device’s action permission. If disabled, choose **Allow Home Assistant actions** for a trusted dial. The grant applies to the whole device. It permits calls to Home Assistant actions and preserves other ESPHome settings. If automatic identification fails, open the device in ESPHome and enable the option there.

The editor requires an administrator account and a paired ESPHome device that supports action responses. Restrict access to your dashboard and ESPHome actions appropriately. The card’s administrator check only controls this editor. The card needs no credentials, proxy, cloud service, custom integration or HACS installation.

## Change shortcut order

Use the arrows next to a screen in the editor and save. Use the arrows beside individual assignments to order devices within a group. In Display, use the arrows beside the Settings controls to order that menu independently. Hiding a control preserves its position and value. On the dial, hold a shortcut until it’s selected for moving, turn the encoder to move it, then tap the center or briefly press the knob to save it in that position. Tap Home to cancel. Home stays fixed. Moving a shortcut from the left of Home to its right shifts the others one place clockwise. Turning back reverses the shift. Settings moves like any other shortcut. Select Settings and use the same up and down arrows as the other shortcuts. The moved shortcut stays selected after a successful save. The editor checks for dial changes every ten seconds while there are no unsaved edits. Reload to pick up changes after a conflict.

## Add a light

1. In Home Assistant, make sure the light has a `light.*` entity. If you already have a **Lights** tab, open it. For a new dial, choose **Lights** under **New screen** and press **Add**.
2. Select **Add light** and choose the entity. The card suggests a short label. Use up to 12 printable ASCII characters. Open Icon to choose from the shared artwork or select Custom for the MDI picker. Use the arrows beside the light to change its position.
3. Select **Preview lights** to see a layout sketch. Both full-size dials open on Back. Use Short ring label to override the caption while keeping the full name in the center. Room or group supplies the heading above that name. M5Stack shows one light at a time. Use the arrows to preview All Off and Back at the end of the list. The sketch does not operate devices.
4. Choose **Save & restart**. The selected dial restarts to register its new Home Assistant subscriptions. Leave the card open for **Saved and verified**. The editor reads the profile back and checks it against the draft. No firmware rebuild is required.

A Home Assistant light group counts as one assignment. Add the group once to control several bulbs together. The card flags a group member that also has its own button when Home Assistant publishes the membership. Group membership can be hidden by some integrations.

**All Off** applies to assigned lights reported as on. It can include every bulb in an assigned group. Assigning the same entity twice is blocked. A group and one of its members have distinct IDs, so both remain selectable.

## Give each dial its own dashboard

Install the JavaScript resource once. Each dial stores its own profile. The editor uses the ESPHome actions exposed by the firmware and needs no older board-specific cards, sync automations or assignment helpers.

1. In **Developer tools → Actions**, find each device’s `read_settings`, `read_profile_part` and `save_settings` actions. The part between `esphome.` and `_read_settings` identifies one dial.
2. Add an administrator-only dashboard for each device under **Settings → Dashboards**. Give each a different title, enable the sidebar entry and choose a panel view.
3. Add one Manual card per dashboard. Replace each example prefix with the one from step 1.

**First dashboard**

```yaml
type: custom:unified-dial
prefix: hall_dial
title: Hall
visual: true
```

**Second dashboard**

```yaml
type: custom:unified-dial
prefix: desk_dial
title: Desk
visual: true
```

Open both dashboards. Check the board and prefix above each preview. Reload each card to verify the connection without changing any settings. **Save & restart** applies to the dial named by that card’s prefix.

## Customize the ring

- **Show on dial** hides or restores a screen while retaining assignments. Hiding a screen disables subscriptions for that module on the next restart.
- The arrows beside the screen title move the entire screen. The arrows beside each entry change only that item's position.
- The bin beside a light removes its button. Removing the last item hides that screen. The bin beside a screen title removes that screen and its assignments from the draft. These edits leave the Home Assistant entities in place.
- **Display** controls the palette, brightness and idle time. Home and Settings stay available even with every optional screen removed. Use the arrows to order controls on each dial. Each row has a visibility checkbox, an editable value and ordering arrows. You can change any value in Home Assistant even while its control is hidden on the dial. The thermostat arc has a shared Celsius range, device limits or a custom range. It changes only the display. Hidden controls retain those values.
- **Choose units** and **Choose lights** let you assign several devices at once. The climate picker suggests devices by their reported HVAC modes. Select **Show all climate devices** to include other units.
- A layout card configured with profile_store saves its profile to the named Home Assistant storage dashboard and view. It requires an administrator and exactly one matching card, with hardware geometry and a valid profile. Use **Save layout** to persist edits and **Export** to transfer the profile. A layout card cannot push settings to a dial.
- **Export** saves the current valid draft as JSON. Export immediately after loading if you want a backup of the existing configuration. Files contain names and entity IDs. Check them before sharing.
- **Import** replaces the draft with a validated profile. Review missing entities and hardware warnings before saving. You can open an oversized profile to choose which assignments to keep. Resolve excess items and unsupported features before applying it. The card also warns about low contrast in custom colors. The [sample profile](../examples/profile.json) illustrates a basic layout. [Profile limits and action format](contract.md) describe the available fields.

Saving changes stores the profile on the dial. The card itself holds unsaved edits only while it remains open. Keep a JSON backup before replacing a device or erasing flash.

## Optional modules

**AC and Heating.** A fresh dial offers both groups, hidden until you assign a unit. Use New screen to add another group to an existing profile. Each shortcut has its own name and icon. Automatic uses the AC vent for AC and the radiator for Heating. Adding a fireplace changes Heating to a flame. A custom Climate group follows its first unit unless it includes a fireplace. The manual icon override affects the shortcut only.

**Icon colors.** Set a shortcut color on its screen or change Home and Settings under Display. Light and climate assignments have their own icon colors. Reset restores the default or the group color. Device states, thermostat modes and fault indicators keep their own colors. Save to apply.

**Gate address.** Enter an optional street address on the Gate screen. The ring displays it above the door icon. The address is a label only. It does not change the camera, door or gate assignments.

**MDI artwork.** Select Custom in the icon menu to open Home Assistant's picker for each light, climate unit or climate shortcut. If the picker is unavailable, enter an mdi: name. Choose Use built-in icon to restore the previous drawing or select another from the visual list. Custom artwork is stored with the profile as a 32 × 32 monochrome mask. The 6000-byte profile limit includes those masks.

**Computer.** Use the [Waveshare 1.8″ USB firmware and Mac helper](mac-usb.md). Add Computer and save the profile. The dial reports its connection status directly. Computer works independently of the Home Assistant Media screen.

For supported USB firmware with Computer enabled, open **Home → Clock → Computer on clock**. The default is **During playback**. **While connected** keeps the shortcut available when paused. **Hidden** keeps it off the clock. Under **Weather with Computer**, choose **Current only** or **Current + low/high**. A selected room temperature takes priority. The clock shortcut opens the player, where the top button switches sources.

**Display.** The control timeout defaults to 20 seconds. Choose 40, 60 or 120 seconds if you need more time to browse or adjust values. This is independent of the idle dimming delay. When moving a profile to older firmware, select the default to remove the option.

The Dial label field is an editable alias. Choose a short, distinct label for a long name or one using characters the display cannot draw. This keeps the entity ID and its original Home Assistant name intact.

**Wi-Fi.** Open Settings in the live editor and select Scan networks. Pick a secured 2.4 GHz network or type its name. Enter the password and choose Connect. The dial tests the new connection and saves it only after Home Assistant reconnects. If the test fails it returns to the previous network. Wi-Fi details are separate from the profile and its exports. This requires a working connection to start.

**Wi-Fi recovery at the dial.** In Settings, turn to Wi-Fi immediately before Back. This entry remains available even when all other settings are hidden. Select a secured 2.4 GHz network, or choose Other network for manual entry. Retry saved reconnects without asking for the password. Turn or swipe to select a character, then tap the center or press the knob to enter it. Choose lowercase, uppercase or the two number and symbol groups. Tap Del to erase, or use the eye to review the new entry. It hides again after 15 seconds of inactivity. Below 1.75 inches the character picker has a dedicated Space button. At 1.75 inches and above, a keyboard button opens the full alphabetical layout. Choose Next after a manual network name, then Join after entering the password. Manual entry supports printable ASCII and passwords of 8–63 characters.

The local test requires the chosen network to provide an IP address for three seconds. It can succeed while Home Assistant is offline. A failed attempt keeps the previous credentials. Back or two minutes of inactivity clears an unfinished password. Once submitted, the test can finish in the background. If the new network isolates the dial from Home Assistant, use this same menu to switch back.

**Lights.** With one light or one Home Assistant light group, tap the center or pause for 750 ms to select it. When the outline and Back arrow appear, tap the center to switch it on or off. Back restores the summary without switching the light. On the main ring, the outer icon does the same for a simple on/off light. For a dimmer, tap the outer icon to open Power and browse adjustments. The outer arrow returns to the main ring. With several light assignments, tap an outer lamp to toggle it or select a lit, dimmable lamp and tap the center to adjust it. Brightness opens directly if it is the only adjustment. A light with tunable white or color shows a menu. Back skips the menu when it was never opened.

**Home.** Select Home below the preview to choose the clock shortcut, room temperature, Home icon and Home color. The Home icon picker offers House, Star, Scenes and a custom MDI icon in Home Assistant. Choose House to restore the original. Settings keeps its own shortcut color and the thermostat arc range. Enter Brightness as a whole percentage from 10 to 100 and Idle brightness from 0 to 100. The example editor calls Settings “Display”. Changes take effect after Save & restart.

**Bottom clock shortcut.** Choose Nothing, Automatic thermostat, a named unit, another assigned control or a read-only sensor. Automatic follows the last unit you used if it is still running and available. Otherwise it picks the first running, available unit in menu order. The editor shows the unit reported by the dial. A named unit disappears when it is off or unavailable. Nothing leaves the regular shortcut empty and keeps all main ring controls.

**Sensor readings.** In Home, choose a Reading as the bottom clock shortcut. Temperature sensors default to a thermometer and whole degrees. Pick a different Reading icon or set Decimal places to 0–3 or As reported. A live sample shows the result. Selecting another source resets these display overrides. The room reading above the clock is independent.

**Scheduled scenes.** On dials with Routines, a scheduled scene takes priority over the regular shortcut. To leave the bottom of the clock completely empty, choose Nothing and turn off Show scheduled scenes on clock. Compact dials reserve the bottom for scheduled scenes only.

**Home → Room temperature** lists temperature sensors and the measured temperatures from thermostats and ACs. Pick any source, including a unit outside the ring, even if the bottom shortcut is set to Nothing. Follow clock thermostat tracks the unit shown on the clock. Hidden removes the room reading. When the clock has no room reading, it shows the daily low and high below the current outdoor temperature if both are available. If a fixed source becomes unavailable the reading disappears until it recovers. The thermostat control keeps its own setpoint and current-temperature marker.

**Climate capabilities.** With several ACs or thermostats, the main ring shows how many are running. Tap the center to open the list and turn to select one. With one device, the main ring shows its name and state. Tap the center or pause for 750 ms to select it. The inner disk gains an outline and the shortcut becomes a Back arrow. Tap the arrow to return to the summary. An off device keeps **Off** in the center and shows its startup action below, such as **Tap to heat**. Once selected, tap the center to start an off unit or open a running unit. Both paths open the controls at Set temp when supported. Tap again to edit. Select a climate entity in the dashboard. The editor reads its reported modes, target temperature limits, step size, fan speeds and vertical swing. These are live attributes. The available controls can change as the device changes state. The shortcut icon controls appearance.

**Fireplace.** In Heating, select Add fireplace and choose the power switch. The editor looks for matching entities on the same Home Assistant device. Review the suggested mode selector, flame number, ambient temperature sensor, thermostat and operating status. Choose missing or ambiguous matches manually. In Manual, the dial allows whole flame levels from 1 to the reported maximum. In Thermostat, it uses the separate climate target. Eco has neither editor. When a status sensor is configured, the dial waits for on, off or standby before sending commands. Check the device's actual mode names and operating states before using these controls.

**Cameras and Gate.** Cameras accepts up to ten sources. The Gate snapshot stays separate. The viewer allows nine seconds for a request and retries early failures before showing “No image”. A failed refresh leaves the last complete frame on screen for that camera. Set camera_host in the board substitutions to a trusted local Home Assistant IPv4 address before building. Snapshots use the local HTTP camera proxy on port 8123 and short-lived per-camera tokens. Use only on a trusted network. Images require PSRAM and a baseline JPEG with a Content-Length header, up to 192 KiB including headers. The M5Stack example supports Gate controls without images. Choose a button or no-argument script independently for Open door and Open gate. Assign a camera and a binary sensor that changes from off to on on a call. A button may report unknown before its first press. Every enabled Gate screen requires a separate Call release script when saving. Open Gate → Set up guarded release for the instructions and copyable YAML. Existing profiles without the script retain manual controls and show Back only on calls. Choose a script that accepts call_epoch, verifies the specific entrance, and rejects expired or previously released calls. The bell must expose emitted_ring_epoch. When available, latest_door_release_epoch suppresses a release for the same call or within the preceding 60 seconds. A call presents Door and Back, with Door disabled when its guard is unavailable. It never activates a script by itself. Only assign scripts you intend to expose to anyone with physical access to the dial.

### Set up guarded release

For manual use, choose your existing door and gate buttons or scripts. These assignments control access directly. No extra permission toggle is required. Keep this dashboard restricted to trusted administrators and place the physical dial where only authorized people can use it.

An incoming call uses the separate **Call release script**. The card generates the script from your assignments. This path needs call timestamps from your doorbell integration. A binary on/off reading alone cannot verify a call. The script and helper below are only needed when you enable Gate.


1. In the Universal Dial card, add **Gate**. Choose the manual **Open door** and **Open gate** actions, **Snapshot** and **Doorbell**. Use distinct entities.
2. In Home Assistant, check the doorbell attributes in **Developer Tools → States**. The example needs **emitted_ring_epoch** and **latest_door_release_epoch** in Unix seconds. The latter must be zero when no release has occurred. If your integration provides different metadata, adapt the script to an authoritative source. Missing timestamps prevent release.
3. Create a **Text** helper under **Settings → Devices & services → Helpers**. Use **input_text.dial_last_released_call** and initialize its value to 0 once. Use a separate helper per entrance and share that entrance's script across dials.
4. In **Settings → Automations & scenes → Scripts**, create a script and choose **Edit in YAML**. Copy the example from the card's **Set up guarded release** section. Check the door, bell and helper IDs before saving. The example queues requests, checks for a matching ring less than 60 seconds old, rejects recent releases and records the call before running the door action.
5. Select the new script under **Call release script** and choose **Save & restart**. Keep the script's targets in sync with the card. The card checks the entity type and uniqueness. Home Assistant runs the conditions inside the script. Test using a harmless substitute action first.

**Desk.** Set sitting, standing and snooze times. The timer runs locally until stopped or restarted. It prompts for the next posture if the clock is showing.

**Routines.** Assign morning and night scenes and choose the time windows. The clock offers Morning from 07:00 to 10:00 and Night from 21:00 to 07:00 by default. Confirm Run to send the scene. The clock hides the shortcut for the rest of the local calendar day once the command enters the queue. Use Show scheduled scenes on clock and Show Routines on main ring to control each placement separately. An eligible scene takes priority over the clock thermostat until it is used or the window ends. The dial displays the scene name. Manage the actions inside the scene in Home Assistant.

**Scores and weather.** Scores reads a sensor's state and optional team_abbr, opponent_abbr, team_score, opponent_score and quarter attributes. Weather requests both daily and hourly forecasts every 15 minutes. Missing data is retried after a minute. Full-size layouts show four days and four times spaced two hours apart. Opening the editor can restore missing extremes from the current day in Home Assistant Recorder.

**Display.** Choose a room temperature sensor, idle and night brightness and the night interval. Disable Send actions to browse without issuing control commands. Local settings and desk controls remain usable.

## Troubleshooting

| Message or symptom | Next step |
| --- | --- |
| Custom element unavailable | Check the resource URL, refresh the browser and verify that `/local/unified-dial.js` returns JavaScript. After an upgrade, change the query string to `?v=2` to refresh cached copies. |
| Missing action or no response | Check the ESPHome connection, both `read_settings` and `save_settings` actions, and the prefix. A display title or a device ID will not work as the prefix. |
| The desired entity is missing | Confirm its domain and access permissions. An already assigned entity is excluded from other pickers. Reopen the tab after creating a new entity. |
| Someone changed this dial | Export your draft, reload the updated dial profile, then reapply the desired edits. The firmware checks the revision before accepting changes. |
| Save could not be verified | The dial may already have accepted the write. Wait for it to reconnect, export the draft, then choose **Reload** and inspect the stored assignments. The card does not automatically retry a write. |
| Dial can read entities but cannot control them | Review the permission for the ESPHome device to perform Home Assistant actions in its integration options. Grant it only to trusted firmware. |

## Test the card locally

Run these commands from the repository root in a Python environment with Playwright. The test uses only simulated Home Assistant responses and a local Chromium browser.

```sh
python -m pip install playwright
python -m playwright install chromium
python tests/dashboard_test.py
```


## Display preferences

Choose **Settings** to reorder controls. The default is Brightness, Idle brightness, Idle time, Color Theme, Animations, Haptics, then Flip display. The dial supplies its default order and hardware capabilities. Hiding a control preserves its value.

On a dial with a detected motor, open **Settings → Haptics**. Strength is independent of **When to vibrate**. Choose **Every click** for ordinary taps and turns, or **Ends and alerts only** to silence them. Reaching the first or last item or a minimum or maximum counts as an ordinary click. Trying to turn past it gives a double pulse in either mode. Choose **Alerts only** to silence end stops as well. Each further click in that direction repeats the pulse. Desk reminders (including a snooze expiring) and gate calls also give a double pulse. When you turn quickly, overlapping pairs merge so the motor finishes promptly when you stop. A continuous ring has no end stop. A gate camera refresh, opening Gate by hand or reconnecting to a ringing sensor does not trigger a call. **Off** silences all feedback. Hiding Haptics on the dial leaves both controls available in the editor.

**Grey** has a grey level from 0% black to 100% white. **Color** darkens the active icon color by the black percentage and then blends in neutral grey. The sliders and numeric fields control the same percentages. Tap a shortcut in the preview to see the result while keeping Settings open. Use display defaults to remove the overrides for that theme.

Turn **Test mode** on to browse live data without sending appliance, scene or media commands. Local settings still work. Test mode stores the inverse of the existing `live` flag, so profiles keep their prior behavior.

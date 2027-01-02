# Using the dial

Turn once from the clock to highlight Home. Each further click moves one position. Tap an outer shortcut to open its screen or switch a single on/off light directly. Tap the center to take the action for the highlighted shortcut. A press on the knob does the same thing on supported dials. Home and Settings stay available even with an empty profile.

The order of enabled modules in the [dashboard profile](contract.md) sets the order around the ring, clockwise after Home. Disabling a module keeps its items for later. The dial subscribes only to enabled modules. Saving a changed profile restarts the dial.

Inner lists put **Back** last. Tap the center to confirm a choice, or press the knob where supported. Returning from a child keeps the original control or lamp selected when it is still available. A shortcut opened from the clock leads back to the clock. The outer arrow cancels an unconfirmed choice and restores any display preview. Back never runs a scene.

## Main ring timing

Turn to browse. A shortcut with several lights, ACs or thermostats shows the group name and the number that are on or running. The count stays visible even if just one is running. Tap the center to open the list. Waiting never opens a group.

A shortcut with one device shows its name and current state. A running thermostat shows the mode and setpoint with the room temperature below when available. An off device shows **Off**.

**Tap the center or pause for 750 ms** to select that device. The inner disk gains a colored outline and the shortcut becomes **Back**. Selection sends no command. The next tap or knob press acts on the selected device. Tap Back to restore the summary. It stays there until you select again or turn away and return.

| Selected device | Next center tap or knob press |
|---|---|
| One light or Home Assistant light group | Switch it on or off and stay on the ring. |
| One AC or thermostat that is off | Turn it on and open its controls at **Set temp** when supported. |
| One AC or thermostat that is on | Open its controls. Choose Off there to switch it off. |

Tap the outer bulb to switch a single on/off light directly or open a dimmer’s controls. If the arrow is showing, tap it first to restore the bulb. On full-size screens, a shortcut that opens a menu becomes **Back**. Returning to the ring keeps the shortcut highlighted.

## Touch navigation

Tap to open the main ring, then tap a shortcut directly. Swipes leave the clock, the main ring and the full ring of individual lights unchanged. Weather closes with a tap.

Choice dots follow the upper edge of the disk. Their centers sit 4% of the display diameter inside the edge, or 5% on compact screens. When dots appear above an open control, swipe left for the next choice and right for the previous one. Each swipe moves one position and stops at either end of the list. The path must enter the center disk and can start or finish on an outer button. Compact menus use the enlarged disk. Compact Lights shows one item at a time with dots. Tap the center to toggle the selected light. For a dimmable light that is on, tap the brightness button below to adjust it. An arrow there takes you back from the editor.

In the temperature editor, swipe right or up to raise the target by one thermostat step, or left or down to lower it. In the device menu, tap the center to save. On the clock, tap the highlighted thermostat again to save or tap anywhere else to cancel. A knob press saves on dials with a press switch and a full-size clock. Vertical swipes preview display brightness and idle time, and adjust volume immediately. A volume swipe must pass through the center control. Swiping between the transport buttons leaves the track unchanged.

Taps register on release. Swiping to Run, a lamp, or All Off only moves the focus. Tap separately to activate the choice. A physical turn or press cancels an unfinished touch. The front switch on M5Stack also cancels a touch released just before the switch registers.

Hold a stationary touch for 650 ms to return to the clock. A separate knob switch confirms on release. Holding it for 650 ms returns to the clock and consumes the release. The M5Stack front switch handles its shared touch surface separately.

Controls return to the clock 20 seconds after your last input by default. On supported firmware, choose 40, 60 or 120 seconds under **Display → Control timeout** in Home Assistant. This includes Music, Computer, playlists, setpoints, display editors and scene confirmations, whether opened from the clock or the ring. Playback updates do not extend the timer. A timeout never runs a scene. Leaving without confirmation discards pending temperature, flame and lamp edits and restores display previews.

The main ring and clock use the configured idle delay to dim the display. An incoming gate call allows 60 seconds to answer. Wi-Fi setup allows 120 seconds of inactivity for password entry and masks a visible password after 15 seconds. Below 1.75 inches, use the character picker for network names and passwords. Turn or swipe, then tap the center to enter the character. Space has its own button. At 1.75 inches and above, the keyboard button also opens the full grid.

## Animations

When you move a shortcut, Home stays at twelve o’clock and the name in the center stays put. Crossing Home slides the other shortcuts one position around the ring. One more click exchanges the held shortcut with its next neighbor. Turn back to undo each step. The slide takes up to 240 ms on displays with animations enabled.

Use **Settings → Animations** or **Display → Animations** in the dashboard. The switch saves immediately. With motion on, the clock expands and contracts over 340 ms. The main ring moves in the direction of the detent, including across the wrap. The center slides with the highlight while the new background appears in the same frame. Inner choices keep their dots in place. The first turn takes up to 300 ms. Following turns use the interval between detents, capped at 300 ms. The renderer presents a complete destination for each detent even when intermediate frames are omitted. Touch or a knob press takes control and cancels unplayed turns.

On the main ring, a paused partial turn moves the highlight 4° after 45 ms. Returning the encoder to its original contact restores the exact resting frame. Completing the click continues from the preview. The preview never changes the selection or triggers a device. Elecrow hides the hint after 350 ms if its contact remains between detents. The next complete click still counts.

The board supplies a frame budget in milliseconds. Initial values are 48 for Waveshare and 76 for Elecrow, based on full-frame submissions observed during USB tests. These are tuning estimates, not measured refresh rates. Insufficient memory and compact layouts use immediate changes.

## Main ring capacity

| Board | Display | Visible button | Clearance on each side | Maximum including Home and Settings |
|---|---|---|---|---|
| M5Stack Dial 1.28″ | 240 × 240 | 58 px · 7.86 mm on a separate menu | 4 px | 8 |
| Waveshare 1.8″ | 360 × 360 | 69 px · 8.76 mm | 6 px | 11 |
| Elecrow 2.1″ | 480 × 480 | 92 px · 10.22 mm | 8 px | 11 |

These are layout limits. The active profile determines which shortcuts appear.

### Shared spacing rule

The 480 px reference uses a 92 px button and 8 px clearance. Multiply the screen width by 23/120 for the button diameter and 1/60 for the clearance. Round each to a whole pixel, with ties up. Keep half pixels in the radius and path calculations. On a 360 px display this gives a diameter of 69 px and a path radius of 139.5 px. The painter rounds positions at the end and antialiases the circumference.

Each main button sits halfway between the display edge and the center disk. Changing the shortcut count changes only the angles. The disk stays 198 px across on Waveshare and 264 px on Elecrow. The closest two buttons must have at least the same gap between them as the clearance at the edge, measured after rounding button positions.

Desk splits the space left by the two arrow buttons into three equal horizontal gaps. When the durations match, Start sits above them and the duration below. The timer changes phase automatically, displays a reminder for 30 seconds and lets you snooze. Gate places Back at six o’clock with Door and Gate one button diameter plus the edge clearance away, measured between centers. The main ring keeps its normal orbit.

Main-ring touch targets stay circular and equal in size. Extend the button radius by the smaller of the edge clearance and half the smallest gap between neighboring buttons. Measure clearance on both sides after rounding the button centers so each circle fits between the display edge and the center disk. The compact layout reserves the same space for its central label. A tap exactly between two touching targets triggers neither shortcut.

The shared UI measures the resulting diameter using the active display width in millimeters. It keeps the center disk with the ring at 7 mm or more. Below 7 mm it shows a separate shortcut menu and enlarges its buttons using the factor `(2.1 / display_inches)^0.47`. This compensation is applied once, after choosing the layout. Dense Lights groups have their own check.

### Icons and text

Icons use whole pixel sizes. Standard ring icons use 15/23 of the button diameter. On the compact ring an ordinary shortcut gets 14/23 of its button diameter. Home gets 31/46 to compensate for whitespace in its drawing. Each SVG is rasterized at the sizes a board needs. Selection changes colors and leaves the icon size unchanged.

The dashboard and firmware use the same [icon drawings](../assets/icons). The default Weather shortcut has an amber sun (`#FF9815`) and a white cloud on black. Selection swaps amber and black and adds a black outline around the white cloud. Lights use amber (`#FFC107`) for the shortcut and lit bulbs. A custom shortcut color keeps the single-color icon. The clock and Weather screen use the current condition. The sun, lightning bolts and severe weather warning use the same amber as the Weather shortcut. The clear-night moon is light blue. The current temperature stays white. An unavailable source removes the reading from the clock. Opening Weather then shows a neutral cloud with a question mark. Heat mode and radiator groups share the same orange (`#FF6F22`). A climate group containing only radiators defaults to **Heating**. Each group can have a separate label and icon. Heating uses a radiator until a fireplace is assigned, then uses a flame. AC uses the vent.

Main ring summaries and inner controls share the Roboto sizes, positions and fitting rules below. Opening the ring keeps a short label or a central icon at the same size.

The compact main ring uses a fixed center label at 10% of screen width. The space between buttons fits a word such as **Settings** or **Radiator**. Longer labels end in dots. The clock uses the full screen width.

| Compact layout | Main label | Control title | Value | Hint |
|---|---:|---:|---:|---:|
| 1.28″ at 240 px | 24 | 24 | 34 | 18 |

### Inner controls

The highlight ring and adjustment arc share the outside edge of the inner disk. The black disk keeps its full diameter across the opening at the bottom. The ring grows inward by 1/80 of the screen width, rounded to the nearest pixel. The arc grows inward by 1/40 of the screen width, rounded to the nearest pixel and then down to an even width so its centerline and tips land on whole pixels.

| Screen | Disk radius | Ring thickness | Arc thickness | Arc centerline radius |
|---|---:|---:|---:|---:|
| 480 px | 132 px | 6 px | 12 px | 126 px |
| 360 px | 99 px | 5 px | 8 px | 95 px |

Browsing a numeric control shows the ordinary ring. The adjustment arc appears after entering the editor, including for fireplace flame level. Leaving the editor restores the browsing view.

The main ring and inner menus share three centered rows. Each entry below gives the Roboto size followed by the Y coordinate in pixels. For a standard screen scale the 480 px sizes and the 55 px upper and 53 px lower offsets by the screen width divided by 480. Round each result to the nearest whole pixel before placing the rows around the center.

| Screen | Upper | Middle | Lower |
|---|---|---|---|
| 480 px | 36 at 185 | 56 at 240 | 32 at 293 |
| 466 px | 35 at 180 | 54 at 233 | 31 at 284 |
| 360 px | 27 at 139 | 42 at 180 | 24 at 220 |
| 240 px separate control | 24 at 70 | 34 at 120 | 18 at 170 |

The sizes are maxima. Measure each label at its full row size and shrink it to fit the available chord. Cap this fitting calculation at 320 px of natural width on the 480 px design, scaled with resolution. Longer text scrolls once and ends with an ellipsis. With animation disabled it abbreviates immediately. An icon may replace the value. A leading icon sits to the left of a centered heading. Separate desk durations are centered under their respective arrows on the lower line. The temperature range determines the arc angles. Its ends have no numeric labels. Labels inside outer buttons use their own sizes.

The selected color marks the middle choice while browsing. It moves to the upper label while changing a value, including modes, fan speeds and brightness. The edited value becomes white. The active button and rim keep their color. The instruction stays neutral. Back keeps its gray label.

Dot centers sit 18 px inside a 264 px disk. Multiply the actual disk diameter by 18/264 and round once for other sizes. The same circle limits text at the farthest row of painted pixels. Fixed prompts keep their row size. Outer lamp buttons can use a separate short label.

### Long labels

Every screen uses the same behavior when a label still exceeds its allotted width after sizing. Hold the beginning for 850 ms, scroll once at one screen width per five seconds, hold the end for 850 ms, then center the shortened label with `...`. Curved titles follow their arc. Multiple labels can scroll independently, including forecast columns and lamp buttons. A refresh with unchanged text and selection preserves each label's progress. With animations off, show the shortened label immediately.

The editable Wi-Fi field keeps its separate behavior. Long entries move back and forth while visible. Hidden passwords show centered dots.

### Other panel sizes

These are calculations for future ports. The repository has no device drivers for these two additional boards.

| Example panel | Layout | Button diameter | Outer margin | Closest gap at capacity | Capacity |
|---|---|---|---|---|---|
| [CrowPanel 1.46″](https://www.elecrow.com/crowpanel-1-46inch-hmi-esp32-rotary-display-360-360-ips-round-touch-knob-screen.html) · 360 × 360 | Standard | 69 px | 6 px | 9 px | 11 |
| [Waveshare P4 1.75″](https://docs.waveshare.com/ESP32-P4-Knob-Touch-AMOLED-1.75X) · 466 × 466 | Standard | 89 px | 8 px | 12.24 px | 11 |

## Compact navigation

The same physical cutoff applies to every board. On the 240 px, 1.28″ display a proportional button would be 46 px or 6.23 mm, so the shortcuts and control disk get separate pages. The 1.46″ example has a 7.11 mm button and keeps both on screen.

![Compact clock, menu and selected lamp](screens-240.png)

Lights starts with the first lamp, followed by the remaining lamps, All Off and Back. The list stops at both ends. Weather closes on a tap or press. In Media, previous, play or pause and next are inside the disk. Press to return. Compact touch-only hardware uses a final Back choice and a touch arrow for value editors and Media.

## Rotation and selection

On a full ring a clockwise turn follows the circle, including across the last shortcut. For a short row of choices, follow the direction of the rim at that row. Clockwise moves right across top dots and left across bottom buttons. A row exactly on the centerline reads left to right. A partial row stops at its endpoints.

Gate starts on Back on a dial with a press switch. Turn clockwise for Door and counterclockwise for Gate. Turning moves only the highlight. During a doorbell call, turning cannot select an entrance. Dials without a press switch keep direct touch control. The full routine review and an active desk timer also use lower buttons. Compact confirmation uses the dots at the top.

## Moving between screens on larger dials

| Control | Elecrow 480 px | Waveshare 360 px |
|---|---|---|
| Inner menu | Turn through choices. Back comes last. Press or tap the middle to confirm. | Turn through choices including Back last and tap the middle. |
| Return from an inner menu | Tap the arrow on the active shortcut, or select Back and press. | Tap the arrow on the active shortcut, or select Back and tap the center. |
| Lights | Opens with Back selected. Press or tap to activate. | Opens with Back selected. Tap to activate. |
| Weather | Tap anywhere or press to exit. | Tap anywhere to exit. |
| Cameras | Turn to change camera. Tap anywhere or press to exit. | Turn to change camera. Tap anywhere to exit. |
| Media | Turn for volume. Press or tap the bottom arrow to exit. | Turn for volume. Tap the bottom arrow to exit. |

The Cameras screen centers the full-width 16∶9 image vertically. The Back button scales down to fit between the image and the screen edge with equal clearance. The entire screen remains a touch target for exit. Gate keeps its full-screen crop and three entrance controls.

The idle timer returns to the clock and dims the panel to the configured idle brightness. The first turn or touch also performs its normal action. The clock centers Home Assistant time on both axes. The first row shows current weather. A second row normally shows today’s low and high when available. With the Computer shortcut above the time, the dial keeps the regular clock size on 480 and 360 px screens. When space allows, the low appears on the left and the high on the right. They use 26 px on the 480 px design and 20 px on the 360 px screen. The two dots match the separator in the date. If a room temperature is displayed, it sits beside the outdoor reading and replaces the low and high. Today's range combines observed extremes for this weather source with the forecast for today. A tomorrow-only forecast never supplies today's range. On full-size dials, Weather shows four days and four times at two-hour intervals when forecast data is available.

Tap the weather icon, outdoor temperature or forecast range for details. The touch area follows the visible weather rows. Both clock buttons accept taps within one edge gap of their circles (8 px at 480 and 6 px at 360). The room reading, time, date and unused space open the main ring.

## Climate availability

An unreachable Home Assistant connection shows Offline. A missing or unavailable device shows Unavailable. In either state the climate screen displays the device icon in grey, with no temperature or power action. A mixed group keeps the other devices accessible.

## Desk

The selected Desk shortcut shows the Stand and Sit buttons and the configured duration. In the dedicated control the focused button fills with the Desk color. Tap to start. While the timer runs, the same area shows the current posture, countdown, Skip and Stop. Skip advances the session and displays the posture reminder. Snooze belongs to the reminder. A physical press opens the selectable controls. Compact boards open the controls in a separate disk.

## Lights

A light can be a single entity or a Home Assistant light group. If a group already includes a lamp, adding that lamp again creates two ways to control it. The count reflects the number of configured controls reporting on.

Lights accepts up to **14 lights or groups** plus **All Off** and **Back**. It tries the normal ring first. Dense layouts start at one sixth of the display width, move the buttons outward, then reduce their diameter one pixel at a time until they fit. When the resulting diameter falls below 7 mm, that group uses the full-page picker.

| Panel | Main size (lights) | Dense group through 12 lights | 13 lights | 14 lights |
|---|---:|---:|---:|
| Waveshare 1.8″ | 69 px (up to 9) | 60 px | 56 px | Picker |
| Elecrow 2.1″ | 92 px (up to 9) | 80 px | 75 px | 72 px |
| Waveshare P4 1.75″ (calculated) | 89 px (up to 9) | 78 px | Picker | Picker |

- Turn to browse the full circle in either direction, including across the last and first lamp. Turning alone never switches a light.
- For one light or Home Assistant light group, tap the center or pause for 750 ms to select it. Tap the center with the outline visible to switch it on or off. **Please wait** means the dial is waiting for Home Assistant to confirm the new state. For a dimmer, tap the outer bulb to open Power. When the light is on, turn to reach Level and any supported Tone and Color choices.
- Multiple light assignments show a count and open the light list at any time. The following controls apply inside that list.
- Tap an outer lamp to toggle it immediately. The dark center shows its name and action. Yellow means on, neutral grey means off, and a dimmer grey marks unavailable items. A filled outer button with a dark icon marks focus.
- The power symbol just before Back is **All Off**. It sends one turn-off command per configured light currently reporting on. It ignores lights outside this module, off lights and unavailable lights.
- The arrow at six o'clock returns to the ring. Both full-size dials start on Back and include it when turning.
- Use short, distinct names for the small buttons. Long labels may be shortened on those buttons. The center displays the selected name at a larger size.

## Other modules

| Module | Actions |
|---|---|
| Climate | Pick a unit when there is more than one. Open the setpoint, turn to adjust and confirm to send. The white marker shows the requested temperature. A smaller dot shows the measured value if available. An AC offers fan speed and vertical swing only when the current state and supported options permit them. |
| Media | Tap the center to play or pause. Tap left or right to skip tracks. Volume changes immediately in five percentage point steps when the player reports a volume. Choose a player that supports the controls you use. |
| Routines | The confirmation opens on Cancel. Tap Run or turn counterclockwise to Run on the bottom row and confirm. On a compact screen turn clockwise to the next dot. An optional Home Assistant sensor supplies a description on larger panels. The description is read when the review opens. |
| Scenes | Select a scene, then review its name. Confirmation opens on Cancel. Turn right to Run and confirm to activate the scene. |
| Settings | Use the arrows in the Home Assistant editor to reorder controls on each dial. Edit brightness, idle delay or color scheme. Changes preview immediately. Tap the center to save, or use Back to restore the prior setting. Reload the dashboard before editing a profile that changed on the dial. |

On a full clock, the bottom shortcut opens the last adjustable unit you used. If it becomes unavailable, the first adjustable unit takes its place.

For one AC or thermostat, tap the center or pause for 750 ms to select it. With several devices, open the list and turn to select one. In either view, the hint tells you how the device will start. **Tap to heat**, **Tap to cool**, **Tap for Auto**, **Tap for fan** and **Tap to dry** use the indicated mode. **Tap to turn on** lets the integration choose its default. Tapping a running device goes straight to the same controls. **Set temp** is first when available. Tap it to edit. Turning the knob before that tap browses the other controls. Back returns to the selected device in a list or to the shortcut for a single device.

The dial uses the last supported mode, the configured startup mode or the only available mode, in that order. Otherwise it asks Home Assistant to turn on the unit using its native power action if supported. If a mode must be chosen, the dial shows **Choose mode**. The dial waits up to ten seconds for a usable target after startup. Dry and fan-only modes open their available controls. Fireplace power remains a separate selection.

The main ring shows a count for a group of climate devices. A single running thermostat and a running unit in the device list show the device name, mode icon beside the setpoint and current room temperature when available. Half-degree targets keep their decimal. Fan speed and swing are available inside the controls. The room picker puts the device icon next to the name. When a thermostat offers more than one running mode, Mode lists only the running modes. The inner disk offers a separate power action labelled “Tap to turn off” when supported. A thermostat with a single running mode uses direct power instead. The separate fireplace switch is a power control independent of its operating modes. The clock editor adjusts temperature only. The selected thermostat uses the mode color with a black icon and reading. The full-size clock stays centered. Its adjustment arc reaches the display edge and scales from 12 px at 480 px. The clock and temperature editor use the same 10–30°C scale over 280 degrees for standard residential climate devices. The ends show readings outside the scale, while the setpoint still obeys each device’s limits. The Celsius interval can be customized or set to device limits. Fahrenheit, fireplace and ranges outside the configured interval use device limits. All thermostat gauges place the room marker on the same arc as the white target. Thermostats with a 1° step or no reported step show the nearest whole setpoint and start editing there. A reported 20.5° displays as 21° without sending a command. Fractional setpoints follow the device step to hundredths of a degree, including 0.1°, 0.25° and 0.5°. Whole degrees omit the decimal. Room markers use half degrees and weather uses whole degrees. During clock adjustment the top shortcut is hidden and the forecast fits on one line. Overlap changes the marker to grey without moving it. Equal rounded readings share the same center.

Use the outer arrow on a large dial or the physical press in compact mode to leave a temperature editor without sending its pending change. Live changes to the mode list or loss of availability invalidate a pending selection. While the dial is waiting for capabilities it shows **Waiting for HA**. If a climate device goes offline, the dial clears readings and blocks commands. It keeps previously reported modes and limits until Home Assistant updates or removes them, or the connection to Home Assistant closes. A unit with no supported actions shows its state and lets you return without sending a command. The generic climate module uses a single target temperature.

## Adapting the shared UI

All boards compile the same [input model](../firmware/ui.h) and [renderer](../firmware/ui_render.h). The board supplies the resolution, physical display diameter and presence of a physical switch. [Shared geometry](../firmware/dial_ui.h) determines button centers, navigation and theme colors. Touch uses the same positions as the visible controls.

| Change | Where to work |
|---|---|
| Add an entity, reorder modules or remove a screen | Edit the profile in Home Assistant. No firmware rebuild is needed. |
| Change a control color | Edit module accents in `modules.json` and neutral colors in `firmware/dial_ui.h`. The renderer derives the field color and selection contrast. |
| Add an icon | Add the drawing to [assets/icons](../assets/icons), register the role and [regenerate the catalog and masks](development.md#change-an-icon). |
| Add a module | Extend the [profile contract](contract.md), the [module catalog](../modules.json), dashboard editor and data model. Register state subscriptions and explicitly allowed actions in `firmware/bindings.h`. Add the navigation and rendering branches, then test all boards. |
| Support different hardware | Supply the display, backlight and input adapter, including encoder direction. For a new resolution, define ring geometry and test hit areas before flashing. |

Run the navigation suite from the repository root with a C++17 compiler.

```sh
c++ -std=c++17 -O1 -Wall -Wextra tests/test_ui.cpp -o /tmp/unified-dial-ui
/tmp/unified-dial-ui
```

The suite records draw calls and captures intended actions without contacting Home Assistant. It checks all three sizes, all 32 module visibility combinations, all light counts from 1 to 14, canceled scene confirmations, disconnected controls and live changes while editing. These tests cannot establish panel refresh speed or physical touch alignment.

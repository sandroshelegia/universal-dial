# Universal Dial

Control lights, heating, air conditioning and more from a touchscreen dial. Choose the devices and arrange shortcuts in Home Assistant. The same interface runs on the [Waveshare 1.8″ ESP32-S3 knob](https://www.waveshare.com/esp32-s3-knob-touch-lcd-1.8.htm) and the [Elecrow CrowPanel 2.1″ rotary display](https://www.elecrow.com/crowpanel-2-1inch-hmi-esp32-rotary-display-480-480-ips-round-touch-knob-screen.html). **M5Stack Dial support is experimental and untested on physical hardware.**

**The rotary knob is optional for everyday Home Assistant controls.** On Waveshare 1.8″ and Elecrow 2.1″, you can use the touchscreen alone. Tap the center of the clock to open the ring, tap a shortcut, then [swipe to browse choices or adjust a value](docs/ui.md#touch-navigation).

| Home | Weather and clock |
| :---: | :---: |
| ![Home selected on the Waveshare shortcut ring](docs/waveshare-home.png) | ![Clock showing partly cloudy weather at 16 degrees, low 11 and high 21](docs/waveshare-clock.png) |
| **Heating** | **Adjust temperature** |
| ![Heating selected with a target of 22 degrees and room reading of 20.5](docs/waveshare-thermostat.png) | ![Temperature control with the setpoint and room markers on the arc](docs/waveshare-temperature.png) |

*Waveshare 1.8″ · 360 × 360 pixels · Rendered by the firmware with sample readings.*

### See it in action

![Turning the Waveshare ring to select AC and adjust the set temperature](docs/waveshare-demo.gif)

[Download the full 23-second demo](docs/waveshare-demo.mp4?raw=true) · Silent MP4, 864 × 864 pixels. The full clip also shows the clock and forecast.

## Browser installer and source preview

This release provides source code and a ready-to-use Home Assistant dashboard card. Build a dial using [ESPHome](#developer-installation-with-esphome) or [run the USB installer locally](docs/publish.md#build-locally). The [release workflow](docs/publish.md#before-offering-any-firmware-download) packages a browser installer, factory images, source archives, licenses and checksums. No public firmware download is provided yet. First-time USB onboarding needs physical testing. Camera snapshots require a custom build with a trusted local camera host.

Universal Dial is an independent project. Hardware and software names identify compatibility and do not imply sponsorship or endorsement.

**Try it before flashing.** Download this repository, extract it and open [home-assistant/index.html](home-assistant/index.html) in a browser. Try adding a lamp, changing the order, or switching between simulated dials. Nothing connects to your home. The demo previews the menu layout. The screenshots above use the firmware renderer.

[Install the dashboard card](docs/dashboard.md) · [Compare two displays](docs/development.md#compare-dial-layouts) · [Try the user trials](docs/trials.md) · [Add a board](docs/development.md)

For separate controls, [pin a dashboard to each dial](docs/dashboard.md#give-each-dial-its-own-dashboard). One copy of the card serves all paired dials. [Gate setup](docs/dashboard.md#set-up-guarded-release) includes a Home Assistant script for doorbell calls.

## What you can configure

| Screen | Dashboard assignments | On the dial |
|---|---|---|
| Lights | 1–14 light entities or groups | Circular selector or one light at a time on compact displays, individual toggle and All Off |
| AC and Heating | Up to 11 units per group | Independent shortcuts, setpoints, supported modes, fan and swing. Optional fireplace power, mode and flame level |
| Cameras | Up to 10 cameras | Browse still images on boards with PSRAM |
| Gate | Door and gate buttons or scripts, camera and doorbell | View the entrance, respond to a call and activate the assigned control |
| Desk | Local timer | Sit, stand, stop and snooze reminders |
| Routines | Two scenes | Scheduled morning and night shortcuts with confirmation |
| Scores | Up to 6 sensors | Browse team scores and match status |
| Weather | 1 weather entity | Current condition, temperature and up to four daily forecasts |
| Media | 1 media player | Play, pause, previous, next and volume |
| [Computer](docs/mac-usb.md) | Waveshare 1.8″ with USB data | Mac playback, artwork, volume, favorites and playlists |
| Scenes | 1–6 scenes | Select and confirm before running |

Home and Settings stay available even with no devices. Hide a screen to retain its assignments, or remove it. The card also sets theme, brightness and idle timeout. Tap the center to save a display adjustment. Back or timeout restores the previous value. The dashboard checks the revision before saving its own changes.

![Home Assistant editor with three lights and a circular preview](docs/dashboard.png)

This is a **developer preview** of the shared dial design. The hardware configurations target the boards below. The new builds require physical testing. The [module guide](docs/dashboard.md#optional-modules) describes the Home Assistant entities and board requirements. Media uses a Home Assistant player. Animations are optional in the dashboard and on the dial. Full-size boards with sufficient PSRAM use the shared motion renderer. Compact boards use immediate updates. Use ASCII labels up to 12 characters. For non-Latin names choose a short display alias.

## Control a Mac from the Waveshare

Turn the dial for volume, tap the artwork to play or pause, and use the top button to switch between macOS Now Playing and Apple Music. The optional **Computer** screen works over USB alongside your usual Wi-Fi controls. Audio stays on the Mac.

Use the [USB firmware and pairing guide](docs/mac-usb.md). Enable **Computer** in Home Assistant, then double-click **[Install Mac Helper.command](Install%20Mac%20Helper.command)** on the Mac. The helper reconnects automatically at login. Set **Home → Clock → Computer on clock** to **During playback**, **While connected** or **Hidden**.

## Adjust heating from the clock

Tap the thermostat below the date to expand the temperature arc. Swipe up or right to raise the setpoint and down or left to lower it, or turn the knob. Tap the highlighted thermostat again to save. Tap anywhere else on the clock to cancel.

| Thermostat shortcut | Expanded temperature dial |
| :---: | :---: |
| ![Waveshare clock with a 22° heating shortcut below the date](docs/waveshare-clock-thermostat.png) | ![The selected thermostat turns orange and its temperature arc expands to the screen edge](docs/waveshare-clock-arc.png) |

## Developer installation with ESPHome

Use the matching ESP32-S3 board. The two larger dials use 16 MB flash and octal PSRAM. The M5Stack example targets 8 MB flash and can draw in internal RAM. Compare your pinout and display controller with the board file before flashing. Save the original firmware and settings first. Different boards sold under similar names may have incompatible pinouts.

| Hardware | Configuration | Display | Controls |
|---|---|---|---|
| [Elecrow CrowPanel 2.1″ · DHE03921D](https://www.elecrow.com/crowpanel-2-1inch-hmi-esp32-rotary-display-480-480-ips-round-touch-knob-screen.html) | [elecrow.yaml](elecrow.yaml) | 480 × 480, ST7701S RGB, CST826-compatible touch | Turn, tap, swipe or press knob, PCF8574 |
| [Waveshare ESP32-S3-Knob-Touch-LCD-1.8](https://www.waveshare.com/esp32-s3-knob-touch-lcd-1.8.htm) | [waveshare.yaml](waveshare.yaml) | 360 × 360, JC3636W518V2 QSPI profile, CST816 touch | Turn, tap or swipe |
| M5Stack Dial 1.28″ | [m5stack.yaml](m5stack.yaml) **(untested on hardware)** | 240 × 240, GC9A01 SPI, FT3267 via ft5x06 | Turn, tap, swipe or press front button |

To rearrange shortcuts without the knob, use the Home Assistant dashboard. Moving shortcuts on the dial itself requires the knob. The optional USB Mac controls also use the knob for volume and playlist selection. On the Home Assistant Media screen, swipe up or down in the center to adjust volume.

The **1.28″ M5Stack** uses one ring at a time. Select a shortcut to replace the menu with a full-size control. Tap to act and press to go back. The larger dials keep the shortcut ring around the control. The [main ring limits](docs/ui.md#main-ring-capacity) include Home and Settings.

![M5Stack clock, seven shortcuts and full-size light control](docs/screens-240.png)

[See Waveshare](docs/screens-360.png) · [See M5Stack](docs/screens-240.png) · [Port another ESP32 dial](docs/development.md)

1. Download a fresh copy per dial. Keep the directories together. Run these commands from its root with Python 3.13 and a USB data cable. Use the ESPHome version in [requirements.txt](requirements.txt).

   ```sh
   python3 -m venv .venv
   . .venv/bin/activate
   python -m pip install -r requirements.txt
   python tools/setup.py
   ```

2. Enter your 2.4 GHz Wi-Fi details at the prompts. Keep the generated `secrets.yaml` private. In your board's top-level YAML set `dial_name` to a unique lowercase name using letters, digits and hyphens, and set `dial_timezone` to your local zone, for example `Europe/Berlin`. Leave the hardware substitutions unchanged.
3. Check the configuration and install over USB. For another board replace **elecrow.yaml** in both commands with **waveshare.yaml** or **m5stack.yaml**. Choose your dial's serial port.

   ```sh
   esphome config elecrow.yaml
   esphome run elecrow.yaml
   ```

4. In Home Assistant, add the discovered ESPHome device. Use the generated `api_key` when asked. Only on trusted firmware, allow the device to perform Home Assistant actions in its ESPHome integration options. The time comes from Home Assistant. A fresh device has no assigned controls.
5. Follow [Install the dashboard card](docs/dashboard.md) for the one JavaScript file and a Manual card. Use a Home Assistant version that supports ESPHome action responses. Check for the dial's `read_settings` action in Developer Tools.
6. In the card, add **Lights**, select **Add light**, pick a light, give it a label and select **Save & restart**. The card verifies the saved profile after the dial reconnects. Further changes use this same flow, without compiling again.

The [example profile](examples/profile.json) illustrates a basic setup. Replace its example IDs with your own entities before saving. Exports include your entity names. Keep backups outside your checkout.

## For contributors

- [Dashboard setup and troubleshooting](docs/dashboard.md)
- [Navigation, controls and sizing](docs/ui.md)
- [Profile contract](docs/contract.md)
- [Extend and test the firmware](docs/development.md)

A missing screen can mean it has been hidden or has no assignments. An unavailable device keeps its place. Tap visible shortcuts directly or turn the dial. When dots appear above a choice, [swipe across the open control](docs/ui.md#touch-navigation) to browse. In the temperature editor, swipe right or up to raise the target and left or down to lower it. Tap to save. On Elecrow, pressing confirms a choice. On M5Stack, pressing opens the highlighted shortcut and then serves as Back inside it. Never rely on a hidden card as access control. Restrict who can call the ESPHome settings actions.


## License

Original code is [MIT licensed](LICENSES/MIT.txt). The combined ESPHome firmware is covered by [GPLv3](LICENSES/GPL-3.0-only.txt). Third-party files retain their respective licenses. Read the [redistribution guide](NOTICE.md) and [release checklist](docs/publish.md) before sharing builds.

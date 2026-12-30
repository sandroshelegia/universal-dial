# Control a Mac over USB

The **Computer** shortcut on a Waveshare 1.8″ can control the Mac connected to its USB data port. The dial keeps its Wi-Fi and Home Assistant controls. Audio continues to play through the Mac's output. The standard Waveshare build and other boards do not enable this shortcut.

The firmware and helper have connected over USB on a physical Waveshare 1.8″. The first-time installer and media controls still need a full test on a clean Mac.

Already running the USB firmware with Computer enabled? [Install the Mac helper](#install-the-mac-helper).

## Enable Computer on the dial

1. For a new installation follow steps 1 and 2 in the [ESPHome guide](../README.md#developer-installation-with-esphome) to create your private settings with `python tools/setup.py`. Set the device name and time zone in `waveshare.yaml`. For an existing dial keep its name, keys and Wi-Fi settings, and export a backup of the current profile in the dashboard.
2. Close any other USB helper, serial monitor or ESPHome log window. Connect the Waveshare to the Mac. Use the following commands **in place of** the standard firmware installation. Choose the serial port for this dial. The second command installs firmware and restarts the dial.

   ```sh
   esphome config waveshare-usb.yaml
   esphome run waveshare-usb.yaml --no-logs
   ```

3. Add the dial to the ESPHome integration in Home Assistant if needed. Follow the [dashboard card guide](dashboard.md) and open the card for that dial. Choose **Computer** under **New screen**, press **Add** and select **Save & restart**. If Computer is already in the list of screens, make it visible. Wait for the dial to reconnect. No Home Assistant media entity is required.

## Install the Mac helper

The companion runs in the background for your Mac account. Leave the dial connected by a USB data cable. A charge-only cable can power the screen without carrying commands.

1. Start with the [Waveshare USB firmware](#enable-computer-on-the-dial) and enable **Computer** on the dial. Close any serial log window. For the first pairing, connect just the dial you want to control.
2. Double-click **[Install Mac Helper.command](../Install%20Mac%20Helper.command)** in the extracted project. If you launch it in Terminal, use `bash "Install Mac Helper.command"` from the project root.
3. If Python 3.13 or [media-control](https://github.com/ungive/media-control) is missing, the installer offers to install it using [Homebrew](https://brew.sh/). If you need Homebrew, install it and reopen the command. Allow Music automation if macOS asks and you want Music controls.
4. Wait for the message that Universal Dial Mac is running. Open **Computer** on the dial. The helper starts at login and reconnects to the same USB device, including after unplugging it.

The installer creates a private Python environment and copies the helper under `~/Library/Application Support/Universal Dial/`. It installs a per-user login job and writes diagnostic messages to `~/Library/Logs/Universal Dial/companion.log`. Run it again from an updated checkout to upgrade. The previous helper stays available until the new one passes its startup checks. Keep Python and media-control installed.

From the project root, run `bash "Install Mac Helper.command" --check` to test dependencies in a temporary folder without pairing or changing login settings. Run `bash "Install Mac Helper.command" --remove` to stop and remove the login helper while retaining your paired device and playlist preferences. To pair a different dial, remove the helper, run the manual command below with `--forget`, and install again with only the new dial attached.

## Run manually without automatic startup

Use this option for development or to choose a port explicitly. Remove the automatic helper first so only one process uses the port. Activate the project environment, install media-control, then run

```sh
python -m pip install -r macos/requirements.txt
python macos/dial.py --check
python macos/dial.py --list
python macos/dial.py --pair
python macos/dial.py
```

The list shows candidate ports without opening them. If several are listed, unplug and reconnect the dial to identify its port. Run `python macos/dial.py --pair PORT` with the full path in place of `PORT`. Pairing listens for a Computer message before saving the USB serial number locally. Only pair hardware you trust.

Keep the last command running. The companion waits for the paired device and reconnects when you plug it back in. macOS may ask for permission to control Music. Stop with **Control-C**. To remove the pairing, stop the companion first and run `python macos/dial.py --forget`. No background service is installed.

## Use the controls

- Open **Computer** and turn the knob for volume. On outputs with fixed volume, the Music app's volume may be available while it is playing. Tap the center to play or pause. If controls do nothing, check **Test mode** on the dial.
- Tap the top button in the player to switch between **Computer** (macOS Now Playing) and **Music** (Apple Music). Computer is available whenever the companion is connected, even with playback paused. Both views can show the same song when Music owns Now Playing. Switching views leaves playback alone.
- The player keeps your choice until you leave. The bottom arrow returns to the clock or ring you opened it from. Next time you open the player, it follows active playback again.
- The side buttons skip tracks. Compatible Safari videos offer 15-second jumps.
- In Music, tap the lower-left star to change a track's favorite status. The button highlights immediately while Music saves. The highlight clears on confirmation. If no confirmation arrives within four seconds, the dial shows the last reported state.
- Tap the list and note at lower right to browse up to six playlists, ranked by plays observed on this Mac. Turn to select and tap the center to play. The playlist title follows the same curve inside the artwork as the song title.
- Choose **Home → Clock → Computer on clock** in the dashboard to control the top shortcut. Music, Computer and playlists return to the clock after 20 seconds without input. Playback continues.
- If the port is missing, check the cable and native USB connection. If pairing times out, check the firmware variant, the visibility of Computer and whether another app has the port open. Stop the companion before flashing over USB again.

## Data and permissions

Once the paired dial announces Computer, the helper polls playback and output volume even when the clock is visible. Titles, artists, playlist names and available artwork travel directly to the dial over USB. The Mac needs no Home Assistant token. Pairing and playlist counts are local to `~/Library/Application Support/Universal Dial/`. Forgetting a pairing preserves `plays.json`. Delete that file while the companion is stopped to reset the ranking.

Safari uses macOS playback controls by default. When running manually, for YouTube videos that ignore those commands, `python macos/dial.py --safari-video` enables an optional fallback that looks for one matching YouTube watch tab. This requires permission to automate Safari and Safari's **Allow JavaScript from Apple Events** setting. That setting applies across the browser. The companion never changes it. Leave the option off if you do not want this access.

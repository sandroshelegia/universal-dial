# Universal Dial redistribution guide

Copyright © 2026 Unified Dial contributors. Universal Dial is independent of the Home Assistant, ESPHome, Espressif, Elecrow, Waveshare and M5Stack projects and companies. Product names identify compatible software and hardware. No endorsement is implied.

## Source and artwork

- Original project code, including the standalone dashboard, browser UI, build tools and original firmware contributions, retains the [MIT grant](LICENSES/MIT.txt). The combined ESPHome firmware is distributed as a whole under [GNU GPL version 3](LICENSES/GPL-3.0-only.txt). Retain the MIT notices within that combination.
- [ESPHome](https://github.com/esphome/esphome), copyright 2019 ESPHome. The CST816 component in boards/components/cst816 is derived from version 2026.11.1. Its Python files are MIT and its C++ files are GPLv3. The two modified C++ files identify the local changes and date. [Upstream license](boards/components/cst816/LICENSE).
- The M5Stack Dial configuration draws on [Dial Builder](https://github.com/derekmcauley7/ha-dial-builder) by Derek McAuley. Retain [its MIT notice](assets/Dial-Builder-MIT.txt).
- The project uses the public-domain option for stb_truetype by Sean Barrett and contributors. Both upstream options are retained in [the header](firmware/stb_truetype.h).
- Roboto and embedded font data are distributed under the [SIL Open Font License 1.1](assets/Roboto-OFL.txt), copyright 2011 The Roboto Project Authors. The license applies to the font software.
- Material Design Icons by Pictogrammers. Retain the [upstream notice](assets/MDI-LICENSE.txt) and [Apache License 2.0](assets/Apache-2.0.txt). See the icon collection notice for separately licensed symbols. The project adapts, centers and rasterizes glyphs, adds a slash for swing off and combines laptop and play for the computer shortcut. The font and paths are included for building the UI.
- The AC symbol adapts Lucide air-vent through scaling and centering. Retain the [Lucide and Feather notices](assets/LUCIDE-LICENSE.txt). The radiator coil is original.
- The two dashboard JS copies include third-party vector data. Both carry license text so the card can be downloaded independently. The standalone HTML previews also embed notices.

## Locally built software

The source repository does not ship precompiled firmware. Local builds incorporate additional software. A copy of the project alone is not a complete corresponding-source offer for compiled firmware.

- ESPHome 2026.11.1 C++ runtime is GPLv3. Its Python tooling is MIT. See the [upstream license](boards/components/cst816/LICENSE).
- ESP-IDF includes Apache-2.0 code, separately licensed components and binary Wi-Fi and PHY libraries. See [ESP-IDF](https://github.com/espressif/esp-idf), [Wi-Fi libraries](https://github.com/espressif/esp32-wifi-lib) and [PHY libraries](https://github.com/espressif/esp-phy-lib). Preserve the component-specific terms.
- The USB build includes [Improv 1.2.7](assets/Improv-LICENSE.txt) under Apache 2.0 for serial setup. The build also uses ArduinoJson, noise-c, libsodium, mDNS and dependencies selected by the toolchain. The local installer archives the managed component licenses and lockfiles for each board. Review the full dependency graph before redistribution.
- The local browser installer uses [ESP Web Tools](https://github.com/esphome/esp-web-tools) 10.5.2 under Apache 2.0. Its license is copied to web/LICENSE and notices.zip. Review bundled browser dependencies before publishing the site.

## Optional Mac helper

The Python and AppleScript companion and login installer are project source under the [MIT license](LICENSES/MIT.txt). The installer uses separately installed [Python](https://www.python.org/), [pySerial](https://github.com/pyserial/pyserial), [Pillow](https://github.com/python-pillow/Pillow) and [media-control](https://github.com/ungive/media-control). Their packages, recorded media and album artwork are excluded from the source distribution. The playlist symbol is an original project drawing.

See [the release checklist](docs/publish.md) for the boundary between publishing this source and distributing locally built images.

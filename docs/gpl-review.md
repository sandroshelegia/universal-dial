# Universal Dial GPL review

Review scope covers the source preview, the locally generated USB site and ESPHome 2026.11.1. This is an engineering assessment. It does not determine whether a statutory exception or a license defense applies in any jurisdiction.

## Release decision

| Deliverable | Recommendation |
|---|---|
| Reviewed Git source, documentation and sample PNG files | Publish together with the license files and notices. |
| Standalone dashboard JavaScript | Retain the embedded MIT, Apache and icon notices. Use the checked dist copy. |
| Personal builds | Build locally and flash your own device. Keep build outputs private. |
| Prebuilt firmware, public USB flasher, downloadable CI artifacts or a preflashed product | Hold pending the source and exception review below. |

## What was checked

The installed ESPHome package license matches the copy in boards/components/cst816/LICENSE. The [upstream license](https://github.com/esphome/esphome/blob/dev/LICENSE) assigns GPLv3 to the C++ runtime and MIT to Python. The local CST816 implementation and header differ from upstream and carry dated change notices. The Python files matched the installed package. See the [license map](../NOTICE.md) and [local GPL text](../LICENSES/GPL-3.0-only.txt).

GPLv3 sections 4 and 5 cover source distribution. Preserve attribution, change notices, license and warranty information. Original MIT contributions retain their separate grant. Treat the combined firmware as GPLv3. The dashboard runs independently of ESPHome and communicates via Home Assistant actions. Its MIT grant covers original code, with separate artwork terms.

The three local USB builds list esp_wifi and esp_phy. The factory images contain Wi-Fi and PHY identifiers. Available Waveshare and Elecrow development link maps reference archive members from libnet80211.a, libpp.a and libphy.a. These maps corroborate use of the libraries but are not exact link maps for all three USB images. No dedicated M5Stack hardware test was performed.

Espressif documents [Wi-Fi](https://github.com/espressif/esp32-wifi-lib) and [PHY](https://github.com/espressif/esp-phy-lib) libraries as Apache-2.0 object code. Permission to redistribute the object code and the availability of preferred source for modification are separate questions. The checked materials did not establish a specific ESPHome linking exception for these archives.

## Open questions before public binary distribution

1. Preserve the exact linker maps for each proposed image. Identify linked archive members, license versions, modifications and source availability. Repeat for the bootloader. The local components ZIP is an inventory, not a source distribution.
2. GPLv3 section 1 defines Corresponding Source and System Libraries. For any binary-only archive, identify the qualifying Major Component, its normal packaging and the archive's function. A vendor SDK label alone does not establish that both parts of the exception apply. Ask qualified open-source counsel to assess this against the exact build or obtain sufficient permission from the relevant rights holders. No conclusion that distribution is unlawful is implied.
3. If cleared, provide exact sources and build scripts for all covered non-exempt components, along with modifications, configuration, notices and a reproducible build procedure. Test the source package on a clean machine. For downloads under section 6(d), give equivalent no-charge source access with clear directions alongside the image and retain it as required. A branch link or a dependency list alone is insufficient.
4. For physical products, separately assess section 6 installation information and any signing restrictions. Review bundled browser dependencies before hosting the installer. Keep credentials and private profiles out of all releases.

The manual workflow can create a draft from a version tag. There is no automatic publication or Pages deployment. Review past releases, artifacts and other branches independently before changing repository visibility.

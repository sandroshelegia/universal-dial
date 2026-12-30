# Release Universal Dial

## Source release

Use a clean checkout of the public source repository. Check the remote, commit authors and staged changes. Verify that the default branch, earlier commits, uploaded artifacts, Pages deployments and release attachments contain no personal data or private firmware. The automated checks cover the current tree. Only the repository owner can confirm visibility and access settings.

1. Run `python3 tools/check_release.py`, the native tests and browser tests. See [development](development.md). After editing the card, run `python3 tools/licenses.py` to refresh the embedded licenses and the copy under dist.
2. Commit the reviewed changes. Run `python3 tools/check_release.py --archive` to produce the reviewed source ZIP and checksum in build. Keep the default branch private until the review is complete.
3. Publish the reviewed commit and check the GitHub Actions results. For a source-only preview, create a tag on that commit. GitHub supplies the source archive. Optional attachments are universal-dial-source.zip and its checksum only. Do not attach the build directory, local device images, settings exports or test logs.
4. The public name is Universal Dial. The existing ESPHome node prefix and the custom card identifier unified-dial remain stable to preserve pairing and dashboard compatibility.

## Before offering any firmware download

Read the [GPL review](gpl-review.md) for the evidence and unresolved questions.

Use **Actions → Build USB installer and optional draft**. The default run builds and tests without uploading. For a release candidate run from an existing tag such as `v0.1.0-preview` and select **draft**. This follows the [ESPHome release workflow](https://github.com/esphome/workflows) pattern. It never publishes automatically.

Check SHA256SUMS with `sha256sum -c SHA256SUMS` in the downloaded assets directory. Each factory image has a matching generated runtime and managed source archive, component notices, configuration and lockfile. The project ZIP contains build scripts and the editable UI. Vendor SDK sources and radio library clearance remain separate review items. After completing the review below, publish the draft and extract installer.zip unchanged to a versioned HTTPS directory. Keep source links live with every version. Test the links in a signed-out browser.

Before distributing compiled images, identify and resolve the GPLv3 corresponding-source obligations for the complete linked build, including binary radio libraries. Espressif publishes Wi-Fi and PHY libraries in object form. Their Apache license alone does not establish a GPL system-library exception. Obtain a documented determination, any required permission or the missing source before enabling downloads.

For every image, retain the exact project revision, patches, generated configuration, scripts, component sources and versions, license notices, toolchain information and any required installation information. Verify a rebuild from that material and offer complete corresponding source at no extra charge beside the download for as long as required. The component reports and the project ZIP alone do not meet this requirement. Review bundled web dependencies and their notices separately before distributing the web installer.

## First-flash checklist

Use a spare board of each exact revision. Save the original firmware and settings before erasing. Confirm the right screen orientation, touch, encoder, button where provided, and boot after power loss. On a trusted network, test fresh USB Wi-Fi setup, discovery, encrypted ESPHome pairing, the card picker, permissions, saving and restoring settings, and Wi-Fi recovery after changing routers. Check that another dial can be added without a name collision. Do not label a board hardware-tested until this flow passes.

## Build locally

Use Python 3.13 in a fresh virtual environment and run these commands from the repository root on macOS or Linux.

```sh
python -m pip install -r requirements.txt ziglang==0.14.1 playwright
python -m playwright install chromium
export ZIG="$(python -c 'import pathlib, ziglang;print(pathlib.Path(ziglang.__file__).parent/"zig")')"
python tools/check_release.py --archive
python tools/preview/build.py
for board in elecrow waveshare m5stack; do python tools/public_build.py "$board" || exit 1; done
python tools/site.py
python tests/installer_test.py
python -m http.server 8080 --bind 127.0.0.1 --directory build/site
```

Open [the local installer](http://127.0.0.1:8080/) in Chrome or Edge. Stop it with Control-C. The local USB build generates isolated configurations without per-home secrets, uses an automatic MAC suffix for unique device names and leaves API encryption provisioning to first connection. There is no shared OTA key. This edition uses USB for firmware updates. ESP Web Tools is bundled locally from its pinned, SHA-512 checked package. For local testing, serve only build/site on the loopback address. Never serve the whole repository.

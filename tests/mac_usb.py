"""Run the Python companion against the firmware parser without USB or media access."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "macos"))
from companion import media


def compile_link(folder):
    include = os.environ.get("ARDUINOJSON_INCLUDE") or next(
        (ROOT / ".esphome").glob("**/managed_components/bblanchon__arduinojson/src"), None)
    if not include:
        raise SystemExit("Build one board first or set ARDUINOJSON_INCLUDE.")
    # Quoted includes look beside the header first. Isolate the hardware-specific
    # dependencies so the unmodified parser can use the host stubs in mac_usb.cpp.
    shutil.copyfile(ROOT / "firmware/mac_link.h", folder / "mac_link.h")
    for name in ("runtime.h", "esp_crc.h", "esp_random.h"):
        (folder / name).touch()
    binary = folder / "link"
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra",
                    "-I", folder, "-I", include, "-I", ROOT / "firmware",
                    ROOT / "tests/mac_usb.cpp", "-lz", "-o", binary], check=True)
    return binary


def exercise(process, folder):
    def send(packet=b""):
        process.stdin.write(packet.strip() + b"\n")
        process.stdin.flush()
        result = bytearray()
        for line in process.stdout:
            if line.startswith(b"END "):
                return bytes(result), line.strip()
            result.extend(line)
        raise AssertionError("Firmware simulator exited before replying")

    bridge = media.MediaBridge(None, media.Library(folder))
    response, state = send()
    bridge.receive(response, 1)
    assert bridge.session == 0x42 and bridge.view == 1 and state == b"END 0 0 0"
    bridge.level = 30
    bridge.tracks[0] = ["Example", "Artist", True, 0]
    bridge.store(0, b"\xf0\x03" * 144 * 144)
    old = bridge.packet()
    assert send(old.replace(b"Example", b"Changed"))[1] == b"END 0 0 0"
    reply, state = send(old)
    assert b"ACK MEDIA" in reply and state == b"END 1 0 30 Example"
    for band in range(6):
        bridge.receive(reply, 1)
        assert bridge.art_request[1:] == (0, band)
        reply, state = send(bridge.art_packet())
    assert b"ACK ART" in reply and state == b"END 1 1 30 Example"

    reply, _ = send(b"level")
    bridge.receive(reply + reply, 1.2)
    assert len(bridge.changes) == 1 and bridge.changes[0][:3] == ("level", 0, 32)
    bridge.level, bridge.ack = 32, bridge.seq
    assert send(bridge.packet())[1] == b"END 1 1 32 Example"

    # macOS and Music can both point at the same song. A fresh report
    # must not switch the dial back after the user chose Computer.
    bridge.now_id = ("com.apple.Music", "Example", "Artist")
    bridge.tracks[1] = bridge.tracks[0].copy()
    send(bridge.packet())
    bridge.receive(send()[0], 1.3)
    assert bridge.view == 2
    bridge.receive(send(b"switch")[0], 1.4)
    assert bridge.view == 1
    for owner in ("com.apple.Music", "com.apple.Safari", "com.apple.Music"):
        bridge.now_id = (owner, "Example", "Artist")
        bridge.tracks[1][2] = owner == "com.apple.Music"
        bridge.receive(send(bridge.packet())[0] + send()[0], 1.5)
        assert bridge.view == 1
    bridge.receive(send(b"switch")[0], 1.6)
    assert bridge.view == 2
    reply, state = send(b"disconnect")
    assert state == b"END 0 0 0" and b"00000043" in reply
    assert send(old)[1] == b"END 0 0 0"
    bridge.receive(reply, 6)
    assert not bridge.changes and bridge.session == 0x43
    bridge.tracks[0][0] = "Reconnected"
    assert send(bridge.packet())[1] == b"END 1 0 0 Reconnected"


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as directory:
        folder = Path(directory)
        with subprocess.Popen([compile_link(folder)], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as process:
            exercise(process, folder)
        assert process.returncode == 0
    print("PASS Mac USB metadata, artwork, volume, source selection, corrupt or duplicate messages and reconnect")

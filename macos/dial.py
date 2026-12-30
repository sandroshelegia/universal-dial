"""Connect a paired Waveshare to macOS media over its native USB data port."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import logging
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import serial
from serial.tools.list_ports import comports

from companion import media

PAIRING = media.LIBRARY / "usb-serial"
LOG = logging.getLogger("universal_dial")


def candidates():
    # Only enumerate native Espressif serial/JTAG devices. Never probe all ports.
    return [p for p in comports() if (p.vid, p.pid) == (0x303A, 0x1001)
            and p.device.startswith("/dev/cu.usbmodem") and p.serial_number
            and p.serial_number.isprintable() and p.serial_number.strip()]


def select(ports, device=None, identity=None):
    matches = [p for p in ports if (device is None or p.device == device)
               and (identity is None or p.serial_number == identity)]
    if len(matches) != 1:
        return None
    selected = matches[0]
    if sum(p.serial_number == selected.serial_number for p in ports) == 1:
        return selected


def connect(port):
    # Avoid the usual serial reset. A second helper or flasher must not share the link.
    link = serial.Serial(port=None, baudrate=115200, timeout=0, write_timeout=.35, exclusive=True)
    link.dtr = link.rts = False
    link.port = port.device
    link.open()
    try:
        link.reset_input_buffer()
        if not select(candidates(), port.device, port.serial_number):
            raise OSError("USB identity changed")
    except BaseException:
        link.close()
        raise
    return link


def identify(link, timeout=5):
    # Pairing is read-only. Wait for a complete, live Computer heartbeat.
    end = time.monotonic() + timeout
    tail = b""
    while time.monotonic() < end:
        *lines, tail = (tail + link.read(8192)).split(b"\n")
        tail = tail[-512:]
        for line in lines:
            hello = media.HELLO.fullmatch(line)
            if hello and int(hello[1], 16):
                return True
        time.sleep(.025)
    return False


def pair(device):
    port = select(candidates(), device)
    if port is None:
        raise SystemExit("Select one native Waveshare port with --list and --pair PORT. Check the cable and plug orientation.")
    with connect(port) as link:
        if not identify(link):
            raise SystemExit("No Computer heartbeat. Use the USB firmware and enable Computer in the dial dashboard.")
    PAIRING.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(mode="w", dir=PAIRING.parent, delete=False) as file:
        file.write(port.serial_number)
    Path(file.name).replace(PAIRING)
    print("Paired. Start dial.py without --pair to run the companion.")


def check():
    if not all(path.is_file() for path in (media.MUSIC, media.SOUND)):
        raise SystemExit("Missing companion scripts. Keep the macos folder together.")
    tool = shutil.which("media-control")
    if not tool:
        raise SystemExit("Install media-control with Homebrew and make sure it is on PATH.")
    try:
        version = media.run(tool, "--version")
    except (OSError, subprocess.SubprocessError):
        raise SystemExit("Could not start media-control. Check its installation.") from None
    if not version.startswith("media-control "):
        raise SystemExit("Unexpected media-control version output.")
    media.CONTROL = tool
    print("Mac helper ready.", version.splitlines()[0], flush=True)


def serve(link, pool):
    bridge = media.MediaBridge(pool)
    last = time.time()
    try:
        while True:
            now = time.time()
            if not 0 <= now - last < 3:
                # Mac sleep can pause monotonic time. Discard old commands on wake.
                bridge.reset()
                bridge.partial = b""
                link.reset_input_buffer()
            last = now
            previous = bridge.session
            bridge.step(link, link.read(8192))
            if previous != bridge.session:
                LOG.info("Computer connected." if bridge.session else "Waiting for Computer.")
            time.sleep(.003 if bridge.pending else .008 if bridge.view in (1, 2) else .025)
    finally:
        bridge.reset()


def run(identity):
    print("Waiting for the paired dial. Press Control-C to stop.", flush=True)
    with ThreadPoolExecutor(max_workers=6) as pool:
        warned = False
        while True:
            try:
                port = select(candidates(), identity=identity)
                if port:
                    with connect(port) as link:
                        LOG.info("USB open. Waiting for Computer.")
                        warned = False
                        serve(link, pool)
            except OSError:
                if not warned:
                    LOG.warning("USB disconnected or busy. Retrying the paired dial only.")
                    warned = True
            time.sleep(1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--list", action="store_true", help="List candidate ports without opening them")
    mode.add_argument("--check", action="store_true", help="Check local tools without opening USB or reading media")
    mode.add_argument("--pair", metavar="PORT", nargs="?", const="", help="Pair one attached dial by heartbeat")
    mode.add_argument("--forget", action="store_true", help="Remove the locally saved USB pairing")
    parser.add_argument("--safari-video", action="store_true", help="Allow optional YouTube seeking via Safari Apple Events")
    args = parser.parse_args()
    logging.basicConfig(level=logging.INFO, format="%(message)s")
    if sys.platform != "darwin":
        parser.error("The media companion requires macOS.")
    if args.list:
        ports = candidates()
        for port in ports:
            print(port.device)
        if not ports:
            print("No native USB serial ports found. Check the data cable and plug orientation.")
    elif args.forget:
        PAIRING.unlink(missing_ok=True)
        print("USB pairing removed.")
    elif args.pair is not None:
        try:
            pair(args.pair or None)
        except OSError:
            parser.error("Could not pair. Close other serial apps and check USB and local storage.")
    else:
        check()
        if args.check:
            return
        if not PAIRING.is_file():
            parser.error("Run with --pair first.")
        media.SAFARI_VIDEO = args.safari_video
        run(PAIRING.read_text())


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("Companion stopped.")

"""Install the paired USB companion for this Mac user. Run via Install Mac Helper.command."""
import argparse
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import tempfile
import time

SOURCE = Path(__file__).resolve().parent
LABEL = "local.waveshare.mac-media"
DOMAIN = f"gui/{os.getuid()}"
SERVICE = DOMAIN + "/" + LABEL


def run(*args, **kwargs):
    subprocess.run(args, check=True, **kwargs)


def status():
    return subprocess.run(["launchctl", "print", SERVICE], capture_output=True)


def stop():
    if status().returncode == 0:
        run("launchctl", "bootout", SERVICE)
        for _ in range(50):
            if status().returncode:
                return
            time.sleep(.1)
        raise RuntimeError("The current helper is still stopping. Try again in a moment.")


def start(plist):
    run("launchctl", "bootstrap", DOMAIN, plist)
    time.sleep(2)
    if b"state = running" not in status().stdout:
        raise RuntimeError("The Mac helper did not start. Check the companion log.")


def write_atomic(path, data):
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
        f.write(data)
    Path(f.name).replace(path)


def prepare(folder):
    # Keep the virtual environment at its final path. A failed update cannot damage the old one.
    run(sys.executable, "-m", "venv", folder)
    python = folder / "bin/python"
    run(python, "-m", "pip", "install", "--disable-pip-version-check", "--only-binary=:all:",
        "-r", SOURCE / "requirements.txt")
    shutil.copyfile(SOURCE / "dial.py", folder / "dial.py")
    scripts = folder / "companion"
    scripts.mkdir()
    for file in (SOURCE / "companion").iterdir():
        if file.suffix in (".py", ".applescript"):
            shutil.copyfile(file, scripts / file.name)
    command = [str(python), str(folder / "dial.py")]
    run(*command, "--check")
    return command


def config(command, log):
    tool = shutil.which("media-control")
    if not tool:
        raise RuntimeError("Install media-control first.")
    return plistlib.dumps(dict(
        Label=LABEL, ProgramArguments=command, RunAtLoad=True, KeepAlive=True,
        ThrottleInterval=10, ProcessType="Interactive",
        StandardOutPath=str(log), StandardErrorPath=str(log),
        EnvironmentVariables={"PATH": str(Path(tool).parent) + ":/usr/bin:/bin:/usr/sbin:/sbin"}))


def manage(home, remove=False):
    library = home / "Library"
    data = library / "Application Support/Universal Dial"
    plist = library / "LaunchAgents" / (LABEL + ".plist")
    log = library / "Logs/Universal Dial/companion.log"
    prior = plist.read_bytes() if plist.exists() else None
    old = None
    if prior:
        cfg = plistlib.loads(prior)
        cmd = cfg.get("ProgramArguments", [])
        if len(cmd) == 2:
            folder = Path(cmd[1]).parent
            if (folder.parent == data and folder.name.startswith("helper-")
                    and cmd == [str(folder / "bin/python"), str(folder / "dial.py")]):
                old = folder
        packaged = [str(home / "Applications/Universal Dial Mac/Universal Dial Mac")]
        if cfg.get("Label") != LABEL or (old is None and (cmd != packaged or remove)):
            raise RuntimeError("Another login helper uses this name. Leave it in place and review it first.")
    active = status().returncode == 0
    if active and not prior:
        raise RuntimeError("An unmanaged helper is running. Quit it before installing.")
    if remove:
        if old:
            stop()
            plist.unlink()
            if old.is_dir():
                shutil.rmtree(old)
        print("Login helper removed. Pairing and playlist preferences are preserved.")
        return

    for parent in (data, plist.parent, log.parent):
        parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix="helper-", dir=data))
    try:
        command = prepare(folder)
        contents = config(command, log)
        if not (data / "usb-serial").is_file():
            print("Checking the attached dial. Enable Computer in Home Assistant first.", flush=True)
            run(*command, "--pair")
        if active:
            stop()
        try:
            write_atomic(plist, contents)
            start(plist)
        except BaseException:
            stop()
            if prior:
                write_atomic(plist, prior)
                if active:
                    start(plist)
            else:
                plist.unlink(missing_ok=True)
            raise
    except BaseException:
        shutil.rmtree(folder, ignore_errors=True)
        raise
    if old and old.is_dir():
        shutil.rmtree(old)
    print("Universal Dial Mac is running. It will start automatically when you sign in.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument("--remove", action="store_true")
    actions.add_argument("--check", action="store_true")
    args = parser.parse_args()
    if sys.platform != "darwin" or os.getuid() == 0:
        parser.error("Use your Mac login account without sudo.")
    os.umask(0o077)
    if args.check:
        with tempfile.TemporaryDirectory() as tmp:
            command = prepare(Path(tmp))
            config(command, Path(tmp) / "test.log")
            print("Check passed. No pairing or login changes made.")
    else:
        manage(Path.home(), args.remove)


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))

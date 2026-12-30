"""Create per-device secrets without ever printing secrets or replacing existing files."""
import base64
from getpass import getpass
import json
import os
from pathlib import Path
import secrets
import sys

dest = Path(__file__).resolve().parents[1] / "secrets.yaml"
if dest.exists():
    sys.exit("secrets.yaml already exists. Edit it locally or use a fresh copy for another dial.")
if sys.argv[1:] == ["--test"]:
    ssid, password = "BuildCheck", secrets.token_urlsafe(24)
elif len(sys.argv) == 1:
    ssid = input("2.4 GHz Wi-Fi network name: ")
    password = getpass("Wi-Fi password: ")
else:
    sys.exit("Usage: python tools/setup.py [--test]")
if not 1 <= len(ssid.encode()) <= 32 or not 8 <= len(password.encode()) <= 63:
    sys.exit("Check SSID (1 to 32 bytes) and WPA password (8 to 63 bytes).")
values = dict(wifi_ssid=ssid, wifi_password=password,
              api_key=base64.b64encode(secrets.token_bytes(32)).decode())
with open(dest, 'x', opener=lambda path, flags: os.open(path, flags, 0o600)) as file:
    for key, value in values.items():
        file.write(f"{key}: {json.dumps(value, ensure_ascii=False)}\n")
print("Created local secrets.yaml. Keep it private.")

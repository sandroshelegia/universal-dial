# Try a new household without connecting a device

[User trials](../tests/user_trials.py) opens the dashboard card at a 390 px phone width. It replaces the Home Assistant transport with a [local C++ adapter](../tests/user_trials.cpp). The card sends its actual save requests to the firmware profile parser. The adapter reloads the saved profile into a fresh model, registers simulated entity reports, renders into an RGB565 buffer and captures outgoing action requests in memory.

Run this from the repository root after an ESPHome build with a C++17 compiler and Python available.

```sh
python -m pip install playwright
python -m playwright install chromium
python tests/user_trials.py
```

The test discovers ArduinoJson under the local ESPHome build directory. To run without a previous board build, point `ARDUINOJSON_INCLUDE` at an ArduinoJson 7.4.3 source directory containing `ArduinoJson.h`.

## What the trial checks

The same workflow runs against a 480 px Elecrow profile, a 360 px Waveshare profile and a 240 px M5Stack Dial profile. Each starts with no assigned devices.

1. Add a light group and one of its members. The dashboard warns about overlap. Remove the member, add two separate lights and change their order.
2. Try a non-ASCII label. Save remains disabled until the user supplies a short printable alias.
3. Save and verify the assignment order through the simulated reboot. Toggle each light on the dial. With only the group reporting on, **All Off** targets that group once.
4. Hide Lights and add two thermostats. The hidden lights keep their names and order without any live subscriptions. Increase a setting from 20.5 to 21 degrees, then choose Off for that thermostat.
5. Import a backup with the wrong entity domain. The card rejects the import without sending a write. Remove AC, restore Lights, then remove Lights and verify that the dial has no remaining entity subscriptions.

These trials use synthetic states and exercise the shared renderer, navigation and action mapping. They cannot verify real Home Assistant permissions, Wi-Fi, flash persistence, panel output or encoder behavior. A hardware trial should begin on a spare device with non-critical entities.

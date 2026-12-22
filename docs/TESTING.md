# Build and test

[← README](../README.md) · [Docs index](README.md)

| I want to… | Command |
| --- | --- |
| Run all native tests (Windows) | `.\scripts\test-host.ps1` |
| Run all native tests (Linux/macOS) | `bash scripts/test-host.sh` |
| Run some suites only | `OTABOT_TESTS="ui settings" bash scripts/test-host.sh` |
| Render page screenshots | `bash tools/ui-shots.sh <folder> [en\|it]` |
| Open the SDL emulator | `.\tools\run-emulator.ps1` / `bash tools/run-emulator.sh` |
| Build LCD firmware | `pio run -e esp32s3-lcd` |
| Build + flash AMOLED | `pio run -e esp32s3-amoled -t upload --upload-port COM3` |

## Native tests

- **Needs:** `g++` (C++17, `-Wall -Wextra -Werror`) and Python 3. About ten minutes.
- **Runs on the PC only:** test doubles replace the display, Chronos, I2C, FreeRTOS, USB serial and preferences. Nothing is flashed, and no serial port is opened.
- **Board selection:** the runners pass `OTABOT_BOARD_LCD_169` or `OTABOT_BOARD_AMOLED_18` explicitly, so `pin_config.h` cannot change it. Defining both is rejected.
- **Checking the result:** `test-host.sh` prints "All host tests passed" even after a failed assertion. Check the exit code and search the output for `Assertion`.
- **`OTABOT_TESTS`:** suite names are those passed to `build_test` / `Invoke-HostTest`. Run the full set before a commit.

### What the suites cover

| Area | Highlights |
| --- | --- |
| Eyes | Every style × expression × blink state, dirty-region erasure, uniqueness between faces, solid styles without pupils, panel fit on six sizes |
| Faces and animations | Catalog of 254 IDs, reaction loops, performances, continuous playback, timestamp rollover |
| Raster fixtures | Frozen baselines in `tests/fixtures/`. Re-record only with `-DRECORD_FACE_BASELINE` and the runner's flags. Tests use `-ffp-contract=off` so the fixtures reproduce exactly |
| UI and pages | Each page on 240x280, 240x320 and 368x448: no text overflow, taps hit their widgets, gestures kept apart, EN/IT labels |
| Settings | Profile v1–v18 migration, validation, SAVE/UNDO, USB parser, web form, menu scrolling |
| Touch and IMU | Real touch driver on both boards, pickup and shake policies, drive meter (tare, lean, axis swap) |
| Drive and OBD | ELM327 framing and PIDs, engine-hot / car-battery / break reminders, fuel estimate |
| Obbo | Readings, unavailable values, channel search and the shared protocol copy; radio and pairing are only compiled |
| ESP-NOW link | Packet format, replay and stop rules, tilt mapping, paired-peer record; no radio code yet |
| Sound | PWM adapters, ES8311 codec and PCM worker, SD WAV fallback, night mute |
| Network and OTA | Saved networks, NTP, weather cache, updater/QR doubles |
| Power | AMOLED PMU key, LCD power hold, backlight, battery plausibility, doze |

**Not proven by native tests:** BLE interoperability, iOS permissions, real panels, touch accuracy, IMU registers, real OBD dongles, Wi-Fi/TLS, audibility, battery and charging circuitry. Physical results go in [Hardware validation](HARDWARE_VALIDATION.md).

## Screenshots and emulator

`tools/ui-shots.sh` renders every page except Eyes, with demo data, for both panels. It needs only `g++` and Pillow, and uses the test raster and 5x7 font. Use it to check layout, not colors.

The SDL emulator runs the real UI, gestures, settings and USB parser in a window. It is a preview aid, not a test.

- **Windows:** install MSYS2 UCRT64 with `pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2`.
- **Linux/macOS:** install `libsdl2-dev` (or `SDL2-devel`).

```powershell
.\tools\run-emulator.ps1 -Size 368x448 -Page settings
.\tools\run-emulator.ps1 -Headless -Frames 120 -Page weather -Screenshot weather.ppm
.\tools\run-emulator.ps1 -TestInput        # mouse-input checks, no window
```

**Options:**
- `--size WxH` / `-Size` picks the panel.
- `--command` runs a USB command at startup.
- `-Rebuild` forces a rebuild.

**Mouse:**
- A quick press is a tap.
- Pressing still for 1.2 s is a hold.
- Dragging swipes or scrolls.
- A wiggly vertical stroke pets the eyes.

**Keys:**
- `0`–`7` open pages.
- `n` sends a notification.
- `r` toggles navigation.
- `p` saves a screenshot.
- `q` quits.
- `Enter` types a USB command.

## Firmware builds

| Board | FQBN options | Flag |
| --- | --- | --- |
| LCD 1.69 OLD | `CDCOnBoot=cdc,PSRAM=disabled,FlashSize=16M` | `-DOTABOT_BOARD_LCD_169` |
| AMOLED 1.8 V2 | `CDCOnBoot=cdc,PSRAM=opi,FlashSize=16M` | `-DOTABOT_BOARD_AMOLED_18` |

```sh
arduino-cli compile --fqbn "esp32:esp32:esp32s3:<options>" \
  --build-property "upload.maximum_size=6553600" \
  --build-property "compiler.cpp.extra_flags=<flag>" OTA-bot-Mochi
```

- **Library pins:** core 3.3.12, ChronosESP32 1.9.1, GFX 1.6.9, ESP32Time 2.0.6, NimBLE 2.5.2 (`versions.ini`).
- **Partitions:** `partitions.csv` is the 16 MB OTA layout. `upload.maximum_size` matches one 6.25 MiB slot. See [OTA](OTA.md) before migrating.
- **Never enable PSRAM on LCD OLD:** it takes the buzzer and power pins (GPIO33/35/36), which caused a continuous beep and I2C crashes.
- **PlatformIO:** `esp32s3-lcd` (default) and `esp32s3-amoled` mirror the CLI. CI builds only the Arduino CLI path. Build environments one at a time.
- **Linux serial access:** `sudo usermod -aG dialout "$USER"`, then log in again.

## Device checklist

Run on the bench, parked. Record the firmware hash and the results in [Hardware validation](HARDWARE_VALIDATION.md).

1. **Boot:** log shows `UI ready`, the touch address and `IMU ready`; the greeting face returns to the mood within 3 s.
2. **Navigation:** swipe through all pages. Down on Clock opens Desk, then Games. Down on Weather opens DETAILS. Up walks back.
3. **Phone:** Chronos time sync in 12h/24h; disconnect and reconnect; long notification opens Alerts; incoming call; weather; navigation opens Route.
4. **Settings:**
   - Hold on Eyes opens Settings. Changes show live; SAVE keeps them across reboot, UNDO restores them.
   - Holding on a value steps it back.
   - Check the style preview and UI COLOR.
   - Switch EN/IT.
5. **Eyes:**
   - Every style, including KAWAII.
   - Tap, double tap, petting, IMU gaze.
   - Shake only on the bench.
6. **Drive:**
   - Lean on both ASSE PIEGA settings.
   - OBD dongle (H14).
   - Car mode, plus the automatic switch when OBD connects.
   - Warnings for hot coolant, car battery below 12 V and the 2-hour break.
7. **Doze:** after 30 min without phone or touch, the face turns sleepy and dims; a touch wakes it.
8. **Sound:** bench first. Categories, night mute, `sound test`, SD WAV fallback ([Sound](SOUND.md)).
9. **Battery:** without a battery it reads NOT MEASURED. With one, compare against a multimeter.
10. **Long run:** BLE session of at least 2 h; record heap, power and battery life.

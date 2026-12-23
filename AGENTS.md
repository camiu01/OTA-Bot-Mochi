# Repository guidance

**OTA bot** is the project and the device; **Mochi** is the character on it (eyes,
the `mochi` eye style, games). Use `OTABOT_`/`otabot` for new identifiers. Never rename
the stored `mochi*` NVS namespaces, `MOCHI-OTA-v1` marker or `mochi-*-app.bin` names:
existing devices depend on them.

## Target and build

Arduino C++ firmware, not a desktop application. The sketch is
`OTA-bot-Mochi/OTA-bot-Mochi.ino`; Arduino compiles `src/` recursively.

| Profile | Board | Panel | PSRAM |
| --- | --- | --- | --- |
| default (`OTABOT_BOARD_LCD_169`) | Waveshare ESP32-S3-Touch-LCD-1.69 **OLD** | ST7789 240x280 | **disabled** |
| `OTABOT_BOARD_AMOLED_18` | Waveshare ESP32-S3-Touch-AMOLED-1.8 **V2** | CO5300 368x448 | **OPI** |

- `pin_config.h` follows the official schematics. Touch, RTC and IMU share one
  I2C bus driven through `src/bus/i2c_bus.*` (LCD SDA11/SCL10, AMOLED
  SDA15/SCL14); never open a second controller on those pads. LCD buzzer is
  GPIO33 (new revision: GPIO42).
- Never enable OPI PSRAM on the LCD OLD: it claims GPIO33/35/36 (buzzer and
  power control); that build beeped continuously and crashed in the I2C driver
  on 2026-10-13. The AMOLED canvas needs PSRAM=opi.
- Battery/charging circuitry is not verified; per-board validation gaps live in
  `docs/BOARDS.md` and `TODO.md`.

Native checks, from the repository root:

```powershell
.\scripts\test-host.ps1
git -c core.whitespace=cr-at-eol diff --check
```

```sh
bash scripts/test-host.sh
git diff --check
```

The runners need `g++` (C++17, `-Wall -Wextra -Werror`) and take about ten
minutes. `test-host.sh` prints "All host tests passed" even after a failed
assertion: check its exit code and search the output for `Assertion`. Suites
other than `tests/swipe_test.cpp` need the shared source lists in the runners;
keep both runners aligned. Raster fixtures in `tests/fixtures/` are re-recorded
with `-DRECORD_FACE_BASELINE` using the runner's exact flags. Native stubs do not
verify BLE, panels, touch coordinates or electrical behavior.

Compile or upload firmware only when the user asks. Reference builds:

```sh
# LCD 1.69 OLD (default)
arduino-cli compile --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,PSRAM=disabled,FlashSize=16M" \
  --build-property "upload.maximum_size=6553600" \
  --build-property "compiler.cpp.extra_flags=-DOTABOT_BOARD_LCD_169" OTA-bot-Mochi

# AMOLED 1.8 V2
arduino-cli compile --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,PSRAM=opi,FlashSize=16M" \
  --build-property "upload.maximum_size=6553600" \
  --build-property "compiler.cpp.extra_flags=-DOTABOT_BOARD_AMOLED_18" OTA-bot-Mochi
```

`platformio.ini` mirrors them as `esp32s3-lcd` (default) and `esp32s3-amoled`;
CI builds only the Arduino CLI path. Both profiles use `partitions.csv` (16 MB
OTA layout v1); the size override matches each 6.25 MiB slot. Moving from the old
layout needs a user-authorized USB install. CI pins Arduino CLI 1.2.0, ESP32 core
3.3.12, ChronosESP32 1.9.1, GFX Library for Arduino 1.6.9, ESP32Time 2.0.6 and
NimBLE-Arduino 2.5.2; `.github/workflows/checks.yml` gates firmware builds on the
native tests and attaches binaries to releases, without OTA deployment.

## Runtime architecture

- **Main loop.** The sketch owns hardware init and the loop. BLE/USB/touch,
  timers, sync, sound and brightness run between bounded 33 ms frames; an
  `Arduino_Canvas` composes each frame, then `present_frame()` sends only the rows whose
  hash changed (`ui/dirty_rows.h`); set `dirty_rows::stale()` after drawing to the panel any
  other way. `power/cpu_speed.h` picks the CPU clock.
- **Callbacks.** Chronos, ANCS, OBD and network callbacks only fill bounded,
  mutex-protected snapshots or counters (`src/ui/ui_state.*`, `obd_state.h`).
  Never draw, play sound, write preferences or issue sync from a callback.
- **Pages.** `screens.*` has eight swipe destinations: Eyes, Clock, Music,
  Route, Alerts, Weather, Drive, Settings. Desk tools and games are children of
  Clock; Drive tools are children of Drive. Eyes is home: idle pages return to it
  after `home_seconds` (Drive, active route/timer, calls and unsaved Settings
  stay). New alerts/routes auto-select a page, alerts return after
  `alert_seconds`, and switching waits while a finger is down.
- **Eyes.** Configured expression/style is separate from temporary face policy,
  visual-life pose, geometry and dirty-region rasterization. MOCHI and TRAPEZ stay
  solid and pupil-free; BLOUB has pupils/highlights. Differentiate moods by shape
  and motion, not color alone. Reactions may fade to temporary colors, then
  restore the selected ink. The geometry source is authoritative;
  `src/eyes/README.md` has legacy geometry.
- **Settings.** Changes update RAM and bump a renderer revision; only explicit
  SAVE writes NVS. Profile v18 is 37 bytes: v17 with
  bytes 30–35 text and box color/hue/intensity (0 = default, 1–6 preset, 7 custom)
  and 36 checksum. v17 is 31 bytes: the v16 layout
  with byte 25 talk level (bits 0–1) and talk-in-car (bit 2), 26–29 custom eye
  and UI hue/intensity, 30 checksum; color 6 and UI color 7 mean custom. v16 is
  26 bytes: v12 layout plus byte 24 UI color (0 = as eyes, 1–6 = preset), 25 checksum; v16 adds the idle-dim delay index
  (0–3 = 30 s, 1, 2, 5 min) in byte 23 bits 2–3 beside the gauge style, and v15
  (same size, no delay bits) decodes as one minute. v12/v14 (25 bytes) have byte 16 max
  RPM in hundreds (30–120), bytes 17–20 OBD slots (ObdValue 0–16), 21 alert
  seconds, 22 back-to-Eyes seconds (0 = never), 23 gauge style (0–3), 24
  checksum. Keep decoding v12/v14, v10/v11 (17 bytes; byte 15 bit 1 = OBD scan),
  v9 (16), v5–v8 (13), v4 (12) and v1–v3 (8); older firmware cannot read v18. Route overrides, timers, counters and games are RAM-only.
- **UI.** `ui_theme.*` owns the minimal dark palette and primitives (`ui_card`,
  `ui_box`, `ui_button`, `ui_bar`, `ui_center`, `ui_status`); the accent is the
  eye color. `i18n.*` owns EN/IT labels; on-device labels are uppercase, USB
  vocabulary stays English and phone text is not translated.
- **Touch.** Dedicated I2C probing plus portable gesture policies: released
  taps, stationary holds, horizontal page swipes and vertical scrolling are
  separate; a gesture never also edits a setting. The one exception is
  `settings/value_editor.h`: while its bar, list or color picker is open it owns every gesture.
- **ESP-NOW.** `link_espnow.cpp` runs only while a visible page needs it: SENSORS, a Drive home with sensor places, or their Settings list (`link_wanted`); its callback only
  queues bytes. `link_sensors.h` (readings, pairing) is host-tested. Peers and keys live in NVS
  `otabot-link` and never reach a log. The robot rules are not used yet. See `docs/ESPNOW.md`. The separate Obbo project (https://github.com/camiu01/Obbo)
  keeps an identical copy of `link_protocol.h`; update both.
- **Sound.** Each expression has its own chirp; `faces/<expression>.wav` on SD wins,
  then family WAVs. Backlight and audio use distinct LEDC channels/timers in
  `pwm_channels.h`. Sound defaults off, night mute on; no blocking tone loops.
  AMOLED charge-start cues read the PMU on the shared bus without configuring
  charging; SD reaction WAVs fall back to `face.wav`, then the expression's chirp.
- **Drive home.** `vehicle/dash_layout.h` (host-tested) owns the five places and their record in NVS `otabot-dash`;
  `ui/drive_dash.h` and `ui/drive_home.h` draw them and `settings/dash_page.h` edits them. Sources and names are append-only.
  `ui/drive_record.h` builds optional CSV rows; the `drive_log.cpp` worker writes them. Mount the card only through `bus/sd_card.h`.
- **Vehicle.** `src/vehicle` is the optional BLE ELM327 client: a priority-1
  worker scans, connects and polls only while a Drive page is visible and OBD
  scan is on, remembers the last dongle in NVS namespace `mochi-obd`, and its
  notify callback only queues bytes. `elm327.h` (framing, PIDs, sequence) is
  host-tested; `obd_ble.cpp` gets a syntax check only.
- **Network.** Weather keeps phone data and optionally uses Wi-Fi/Open-Meteo.
  `src/network` owns reconnection, main-task NTP and a low-priority HTTPS worker.
  Credentials use their own NVS record and never appear in logs or API replies.
  See `docs/NETWORK.md`.

## Project conventions

- Follow `CONTRIBUTING.md`: tabs, functions under 50 executable lines, files
  under 400 lines, English documentation, Doxygen API comments.
- No `delay()` or `Serial` inside `src/eyes`; use non-blocking timestamps.
- Commits and PRs use English Conventional Commits, with no `Co-Authored-By`,
  session links or "generated with" lines.
- Behavior docs: `docs/UI.md`, `docs/SETTINGS.md`, `docs/DESK.md`,
  `docs/SOUND.md`. Track unverified hardware/CI work in `TODO.md`; never mark
  physical validation done from native mocks.
- README, TODO, CHANGELOG and `docs/` follow
  [CONTRIBUTING.md](CONTRIBUTING.md#documentation-conventions); read it before
  editing Markdown.

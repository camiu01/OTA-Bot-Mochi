# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

Release notes on GitHub hold the full detail for each version.

## [Unreleased]

## [1.15.1] - 2026-12-23

### Added

- Drive home chosen by the user: one large value and four tiles from motion, OBD,
  wireless sensors, clock and route. Each OBD or sensor value has its own style (bar,
  shift light, dial, number), scale and warnings; ready-made layouts and mph/°F/psi.
- Optional CSV recording of the Drive home, and of every paired sensor, on microSD (AMOLED V2).
- USB `link` prints counters and recent events of the wireless sensor radio.
- A short PWR click enters or leaves standby; holding it 4 seconds still powers off.

### Changed

- Battery: the CPU runs at 160 MHz while the screen is idle-dimmed or the power saver is
  on and at 80 MHz in standby, instead of always 240 MHz. The main loop rests between
  frames, and the AMOLED audio and recording tasks sleep while they have nothing to do.
- The LCD receives only the rows that changed, as the AMOLED already did, and its panel
  controller sleeps in standby.
- The incoming-call page shows the caller as the largest text.

### Fixed

- iPhone: a burst of phone data could hide a reconnection from the ANCS worker and leave
  notifications silent until the next reconnection.
- Idle dimming slows drawing also when the brightness is 3 % or less.
- Help sentences in Settings were cut with "..." when a line was too wide, and the color
  picker's selection ring touched the COLOR label.

## [1.15.0] - 2026-12-23

### Added

- SENSORS page in DRIVE TOOLS: pair up to six wireless
  [Obbo](https://github.com/camiu01/Obbo) nodes over ESP-NOW, confirm them on screen and
  read up to eight values from each.
- Level the sensor opens a guided page: it says to keep the device still, waits for your
  hand to leave, shows progress and explains a failure.

### Changed

- ESP-NOW packets carry the sender's Wi-Fi channel, and readings can be marked as not
  available.

### Fixed

- Internet weather, city search and the release check could fail every time on AMOLED:
  their HTTPS memory now lives in PSRAM.
- Sensor calibration could fail at once without reading the sensor, or reject a still
  device whose chip reads slightly above 1 g.

## [1.14.0] - 2026-12-22

### Added

- VOLUME tile in the quick panel, in the default layout in place of Weather. A
  customized layout is kept: add it from Settings → DISPLAY → Quick panel.
- Standby from the quick panel, Settings → DISPLAY or USB `standby`: screen and
  sounds off, still connected. A touch, BOOT, the alarm or a finished timer wakes it.
- Every expression has its own sound, also heard when choosing the mood. On AMOLED
  a WAV in `/otabot/sounds/faces/<expression>.wav` replaces it, and
  `<expression>-02.wav` to `-20.wav` add random alternatives. Clips can also sit in
  one folder per expression: `/otabot/sounds/faces/<expression>/01.wav` to `20.wav`.
- Settings → SOUND chooses how often OTA bot talks by itself (every 1–5 minutes by
  default) and whether it does so in car mode. Touch and movement always get an answer.
- Custom eye, menu, text and box colors, mixed from hue and intensity on the display or in the
  browser, with a live preview. The eye shape and RPM gauge lists draw every
  choice.
- Hold a settings row to read what it does.
- Settings → DISPLAY → Quick panel chooses the tiles; holding a tile no longer
  changes it.

### Changed

- Brightness, volume and the other numbers open a full-screen bar instead of cycling
  through presets; percentages now run from 0 to 100. Holding a row no longer steps
  back to the previous value. Eye shape, idle dimming and the OBD values open a list.
- Several settings have clearer names, and long rows use two lines instead of being cut.
- The project and device are called OTA bot in the code, web pages and device
  messages; Mochi remains the name of the character and of its eye style. Build
  flags are now `OTABOT_BOARD_LCD_169` and `OTABOT_BOARD_AMOLED_18` (the old
  ones stop the build), and web API headers start with `X-Otabot-`. Saved
  settings and update file names are unchanged.
- The microSD folder is now `/otabot/` instead of `/mochi/`: rename it on existing
  cards, or custom sounds stop playing. Firmware 1.13.0 and older still looks for
  an update in `/mochi/update/`.
- The maintenance Wi-Fi is now called `Otabot-…` instead of `Mochi-…`. Its password
  is unchanged; phones that saved the old network must join the new one.

## [1.13.0] - 2026-12-18

### Added

- IMU gestures with IMU faces on: upside down holds a confused face, a knock on
  the case makes the eyes flinch toward it, and a free fall shows surprise, then
  dizziness on landing. Off on the drive dashboard. Knocks are read from the
  sensor FIFO.

### Changed

- Confused now sways and swaps its big eye, Surprised pops wide and blinks
  twice, and Dizzy spins its crosses.
- Sixteen tap, double-tap and pet faces that were still now move: Focused
  scans, Skeptic glances aside, Excited bounces, Star twinkles, Zen breathes,
  Music grooves, Squish squashes, Derp's eyes wander, and more.
- Livelier idle eyes: a slow breath, irregular and occasional double blinks,
  a new look-around gesture, sleepier nights and livelier mornings, and
  boredom after three minutes alone with yawns and a happy hop on the next
  touch.
- Look-alike faces now differ: Frustrated huffs with deeper lids, Melting
  sags, Side Eye slides aside, Panicked darts and Proud lifts its chin.
- Alerts show a top banner like new tracks while the eyes are pushed down and
  blink shut; tapping the banner opens Alerts instead of a forced switch.
  The gaze springs with a small overshoot, face motions and gestures vary
  every time (the eyes drift apart and the right one lags a little), affection
  grows with touches and fades when ignored, the eyes stretch awake after idle dim,
  and charging or a low battery shows on the face.
- The web settings page has switches, sliders and color swatches, per-setting
  reset, search, section chips with change counts, a session countdown, an
  eye-colored header and a translated device status in cards.
- The quick panel tiles can be chosen from the web settings page, and the
  panel opens faster with a lighter blur.

## [1.12.0] - 2026-12-15

> **Settings profile v16.** Older profiles load and migrate on the next SAVE;
> after saving, an older firmware cannot read the profile and falls back to defaults.

### Added

- Header: the phone-link dot is now a Bluetooth icon; while charging the battery
  shows a bolt and an accent-filled cell.
- Quick panel on Eyes: drag down from the top edge for a frosted (blurred) panel
  of eight shortcut tiles (brightness, night, idle dim, sound and pages). Hold a
  tile to swap it; the layout is saved separately from the profile.
- Pomodoro focus (5–90 min) and break reminder interval (10–120 min) are
  adjustable while paused; the Pomodoro rest is a fifth of the focus and the
  label counts completed focus phases.
- A due break reminder keeps the eyes sleepy until Mochi is lifted, shaken or
  the timer is tapped, which also restarts the interval.
- Idle dimming delay: off, 30 s, 1, 2 or 5 min (Settings, USB `dim-delay`,
  web settings). Profile v16 keeps the delay in spare bits of byte 23.

### Changed

- Settings DISPLAY order puts brightness, idle dimming and the night schedule
  first; several EN/IT labels are clearer (for example DIM WHEN IDLE /
  ATTENUA SE INATTIVO, UPSIDE DOWN / SCHERMO CAPOVOLTO).
- Battery: an idle-dimmed screen draws 10 frames per second, and Wi-Fi retries
  to an unreachable network back off from 1 to 15 minutes.
- The Clock page redraws its text 10 times per second instead of every frame.

### Fixed

- Scrolling vertically between Clock and Desk no longer plays the sideways page
  slide.

## [1.11.0] - 2026-12-10

### Added

- Weather **DETAILS** page under Weather (swipe down): high, low, UV index and
  pressure; forecasts show min/max range bars.
- Music gestures: hold to play/pause, double tap the title to skip; the phone
  volume shows as a bar.
- Clock shows the weekday, two-tone digits with a pulsing colon and a seconds bar.
- Settings rows show icons; the Eyes row previews the selected style.
- Drive warnings over the page title: engine hot (≥105 °C), car battery below 12 V
  with the engine off, and a reminder after two hours of driving. The OBD page
  shows an estimated L/100 km. Car mode turns on when the OBD link comes up.
- LEAN AXIS setting (DRIVE tab, `set lean-axis side|front`) for mounts where the
  screen's left/right is the vehicle's front/back. It is stored in bit 7 of v15 byte 24.
- Doze: after 30 minutes without phone link or touch Mochi looks sleepy and dims to 5 %.
- The Clock status chip cycles through link state, alarm and today's low/high.
- KAWAII eye style: big rounded eyes with large pupils and a double sparkle.
- UI COLOR setting (LOOK tab, web page, `set ui-color`): the interface accent can
  follow the eyes or use its own preset. Profile v15 (26 bytes) stores it; older
  profiles still load and migrate on the next SAVE, but older firmware cannot read v15.
- Hold a DISPLAY or DRIVE settings row to step back to the previous value.
- UNDO in the Settings footer restores the saved profile while changes are unsaved.
- Gesture hints on Music and Weather; the temperature shows a degree sign.
- `MOCHI_TESTS` selects host test suites by name in both runners.
- Car mode: hold DRIVE TOOLS to limit swipes to Eyes, Music, Route and Drive and
  stop alerts from switching the page (RAM-only).

### Changed

- AMOLED frames send only the band of rows that changed since the last frame,
  compared against a PSRAM copy: idle Eyes went from about 14 to about 20 frames per
  second on the bench, and identical frames are not sent at all.
- Modern theme: tonal cards without outlines, pill buttons, a status capsule in
  the header, round play button and toggle switches on the LCD menu.
- The Settings SAVE button lights up only with unsaved changes.
- Settings labels use full-contrast text; rows that open a screen show only a chevron.
- The settings menu is split into private row and value-cycling headers to stay
  under the 400-line file limit.
- The header hides an unknown battery level, and the unread badge no longer touches
  the status capsule.

### Fixed

- PlatformIO AMOLED builds now allocate PSRAM buffers through the heap capabilities.
  Arduino's `ps_malloc()` returned null without `BOARD_HAS_PSRAM`, which silently
  disabled the page slide and the notification glow in those builds.

## [1.10.1] - 2026-12-09

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.10.1).

### Fixed

- iPhone Music no longer stays on "waiting" while notifications work: AMS discovery
  no longer asks iOS to secure an already encrypted link, which could time out after
  30 s on every retry. Thanks to [@dotSynergy](https://github.com/dotSynergy) for the
  fix ([#18](https://github.com/camiu01/OTA-Bot-Mochi/pull/18)).

## [1.10.0] - 2026-12-02

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.10.0).

### Added

- Pages under Music (recent tracks), Route (trip summary) and Alerts (stats per
  app with CLEAR ALL, and muted apps).
- Hold an alert to mute its app; muted alerts no longer wake Mochi.
- Unread alert badge in the header, music equalizer, new-track banner, route
  progress bar toward the next turn and an arrival card.

- First-boot guide: language, phone type, eye color and a gesture tip, shown once when no
  saved profile exists; DONE or SKIP saves the profile.
- Alarm row under BIG CLOCK: the sides move the alarm by 15 minutes, the centre turns it on or off;
  saved 3 seconds after the last tap.
- BUBBLES / BOLLE game under Games: pop multicolor rising bubbles before three escape.
- Games use a fixed bright palette instead of the eye color: sky and pink Pong paddles with an amber
  ball, sky X and pink O in Tris, lime pipes and an amber bird in Flappy Bird, and one color per
  die type in Dice.
- Vector icons on the desk, games and drive tool tiles.
- `tools/ui-shots.sh`: headless screenshots of every page on both panels, without SDL.
- Header battery label alternates every 4 seconds with the estimated runtime (for example `~3H2`)
  and turns warm at 15 % or less.

### Changed

- Shorter labels that no longer split or clip on the AMOLED panel: ANALOGICO, STATO MOCHI,
  DICE/DADI, SCORE, the Italian route hint and device status lines; the BIG CLOCK alarm row shows
  only the time when on.
- Plain words instead of jargon on screen: TELEFONO/PHONE instead of BLE, SENSORE/MOTION instead
  of IMU, and clearer swipe hints (SCORRI IN BASSO / SCORRI SU).
- Up/down chevrons beside the page dots show where a vertical swipe leads, and Clock now says
  that desk tools are below.
- Settings: tap the section title to pick any of the seven sections from a grid.
- A short ring at each tap on utility pages confirms the touch.
- The header always shows a battery glyph filled to the level, warm when low.
- Timer: digits stay white when paused and the label says PAUSED or how to set the custom time.
- Drive pages without a motion sensor explain it and note that OBD and trip still work.
- Alerts show one position counter; long messages page with dots.
- Flappy Bird shows sample pipes before the first game; BUBBLES pops with a short ring.
- DEVICE STATUS points to Diagnostics for the full technical list.

## [1.9.0] - 2026-11-30

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.9.0).

### Added

- Error log: the last eight panic, watchdog and brownout resets and weather or release-check failures,
  kept in NVS (`mochi-log`, saved at most once a minute); USB `log` and `log clear`, Diagnostics row.
- Battery history: 4 hours of 5-minute samples in RAM, discharge rate and estimated runtime left;
  Diagnostics sparkline and USB `battery`.
- Release check: with Internet weather on, Mochi reads the latest GitHub release tag once a day
  and shows whether a newer firmware exists. Nothing is downloaded or installed; USB `update`
  and `update check`, plus a one-time NEW FIRMWARE alert.
- Low-battery alert at 15 % (once until 20 % or charging) and a power saver that caps brightness
  at 20 % and drops to 20 fps while the battery is low.
- Daily alarm (USB `alarm HH:MM` / `alarm off`, kept in NVS `mochi-alarm`) and a STAND UP reminder
  after an hour of interaction without a 15-minute pause.
- Today's counters (notifications, active minutes), USB `stats` and two more Diagnostics rows.
- Settings backup: USB `export` prints the profile as hex; `import <hex>` validates it and changes RAM
  (then `save`).
- Browser settings page shows device status (battery history, errors, release check, alarm, today) from
  the authorized `GET /status`.
- Error log codes for a missing IMU, a failed settings save and a dropped live OBD link.
- Release builds fail when `MOCHI_FIRMWARE_VERSION` does not match the release tag.

## [1.8.0] - 2026-11-25

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.8.0).

### Added

- OBD page settings: RPM gauge style (bar, shift light, dial, number only), max RPM and four selectable values,
  in the touch menu and browser settings.
- OBD values: intake air, engine load, manifold pressure, timing advance, short/long fuel trim, O2 voltage,
  ECU voltage, MAF, outside temperature, barometer and engine run time; only the selected ones are polled.
- Adjustable alert display time and back-to-Eyes idle time (or never).
- Desk tally counter and two-player scoreboard.
- Timer modes: tea (3 min), pasta (10 min), a repeating 30-minute break reminder with an alert, and a
  custom countdown set in one-minute steps (1-180 min).
- Eye styles PIXEL, ROUND (with a highlight) and VISOR.
- CAR / AUTO settings tab, before SYSTEM, for every OBD option.

### Changed

- Settings profile version 12 (25 bytes); versions 10 and 11 migrate with defaults.
- Desk tool menu uses a four-row grid.
- README and AGENTS.md rewritten.
- GIF export (`export-all-gifs`) covers all ten eye styles.

## [1.7.0] - 2026-11-24

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.7.0).

### Added

- Drive dashboard with lean/G tools and a BLE ELM327 OBD client (PR #10).
- OBD view shows the check-engine lamp and stored-trouble-code count (PID 0101, read-only).
- **OBD dongle scan** setting (SYSTEM, USB `obd-scan`, web form); profile version 11.
- Remembered OBD dongle, preferred on later scans; otherwise the strongest signal.
- Stopwatch mode in the desk Timer; tap the digits to start/pause, hold to reset.
- Drive shortcuts: hold to ZERO; tapping the home reopens the last Drive tool; lean gauge on the home.
- Idle pages return to Eyes after 60 seconds without input, except Drive, an active route, a running timer, calls and unsaved Settings.
- Minimal dark restyle: neutral greys, eye color as accent only, amber warnings, outlined cards, centered buttons, toggle switches, status dots and progress bars.
- Host syntax check for `obd_ble.cpp` against declaration-only NimBLE stubs.

### Changed

- Expression grid split out of `settings_menu.cpp` into `settings_grid.h`.
- Device labels are uppercase in English and Italian (settings rows, face names, OTA/SD, diagnostics), matching the rest of the UI; the web settings form shows the same labels.
- Timer mode labels drop the `MODE:` prefix so they fit the button; STARGAZING stars are brighter.
- Documentation aligned with the shared camiu01 conventions: README layout, TODO grouped by area, this changelog format and the docs/ index.

## [1.6.0] - 2026-11-17

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.6.0).

## [1.5.0] - 2026-11-06

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.5.0).

## [1.4.0] - 2026-11-02

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.4.0).

## [1.3.0] - 2026-10-29

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.3.0).

## [1.2.1] - 2026-10-28

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.2.1).

## [1.2.0] - 2026-10-27

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.2.0).

## [1.1.0] - 2026-10-21

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v.1.1.0).

## [1.0] - 2026-10-20

See the [release notes](https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.0).

[Unreleased]: https://github.com/camiu01/OTA-Bot-Mochi/compare/v1.15.1...HEAD
[1.15.1]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.15.1
[1.15.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.15.0
[1.14.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.14.0
[1.13.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.13.0
[1.12.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.12.0
[1.11.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.11.0
[1.10.1]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.10.1
[1.10.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.10.0
[1.9.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.9.0
[1.8.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.8.0
[1.7.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.7.0
[1.6.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.6.0
[1.5.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.5.0
[1.4.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.4.0
[1.3.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.3.0
[1.2.1]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.2.1
[1.2.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.2.0
[1.1.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v.1.1.0
[1.0]: https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.0

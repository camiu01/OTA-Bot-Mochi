# Dashboard settings

[← README](../README.md) · [Docs index](README.md)

The device is a Dasai-inspired dashboard companion, not a vehicle instrument.
Eyes remain the default page. It does not detect whether the car is moving.
Change settings only while parked; neither touch nor USB is a driving control.
Use a suitable regulated USB power supply, not the vehicle's 12V supply directly.

## Touch menu

Swipe to Settings, or hold a stationary finger on the eyes screen for 1.2 seconds.
Tap a row to change it. Numbers open a full-screen bar, colors a picker and
settings with more than four choices a list;
other rows move to the next choice. Swipes do not also activate rows. Changes are live in RAM and do not write flash while browsing.

- **Bar:** slide along it, tap a point, or use − and + (5% per press on
  percentages). The screen previews brightness while you slide. DONE closes it.
- **Colors:** tap a preset, or slide COLOR and INTENSITY to mix your own. Menu
  colors that are too dark to read are lightened. The eyes, or a sample row for the
  menu colors, show the result above the presets; the eye shape list draws each shape.
- **Help:** hold any row to read what it does. Tap to close.
- SAVE lights up only with unsaved changes. While there are unsaved changes and a
  saved profile exists, the right footer button reads UNDO and restores the saved
  values; otherwise it returns to Eyes.
- Rows that only open another screen show a chevron without a value.

| Tab | Row | Choices |
| --- | --- | --- |
| LOOK | Eye shape | list with a drawing of each: normal, mochi, bloub, trapez, anime, kitsune, headlight DRL, pixel, round, visor, kawaii; the row shows a small preview of the style in the eye color |
| LOOK | Eye color | white, mint, cyan, amber, pink, blue, or a custom color |
| LOOK | Menu color | as eyes (default), the same presets, or a custom color; accent of buttons, bars and highlights |
| LOOK | Text color | default near-white, the same presets, or a custom color; dark picks are lightened |
| LOOK | Box color | default grey, the same presets, or a custom color; shown darkened behind the text |
| LOOK | Face | opens a 2-column grid of all expressions/animated moods, three rows visible at a time; tap a cell, swipe to scroll |
| DISPLAY | Day brightness | 0–100% bar; 0% is the lowest readable level |
| DISPLAY | Dim when idle | list: off, 30 s, 1 min, 2 min, 5 min |
| DISPLAY | Night by schedule | off / on; requires synchronized local time |
| DISPLAY | Night starts | 00:00-23:00, one-hour steps; default 22:00 |
| DISPLAY | Night ends | 00:00-23:00, one-hour steps; default 07:00 |
| DISPLAY | Night brightness | 0–100% bar over the darker night range |
| DISPLAY | Night mode now | off / on; ON overrides the schedule |
| DISPLAY | Alert stays | 5–120 s bar; default 60 |
| DISPLAY | Back to eyes | off, or up to 240 s; default 60 |
| DISPLAY | Quick panel | chooses the eight tiles of the [quick panel](UI.md#quick-panel) |
| DISPLAY | Standby | screen and sounds off until touched; see [Standby](UI.md#standby) |
| FACES | Eye movement | Calm / Normal / Playful (USB values `calm` / `dasai` / `playful`) |
| FACES | Changes by itself | off / on |
| FACES | How it changes | return / group of 5 / sequence / continuous |
| FACES | Allowed faces | enable/exclude faces globally on display or in a temporary local Wi-Fi browser session; see [Face library](FACE_LIBRARY.md) |
| FACES | Favorites | compact picker containing starred, enabled faces |
| FACES | Edit favorites | tap cells to toggle `*` stars; an empty list is allowed |
| SENSORS | React to movement | off / on |
| SENSORS | Shake = dizzy | off / on |
| SENSORS | Level the sensor | opens the guided calibration page |
| SENSORS | Auto rotate | on / off, session-only, requires calibration |
| SENSORS | Upside down | normal / flipped |
| SOUND | Sound | off / on |
| SOUND | Volume | 0–100% bar; 0% is silent, 100% is the 30% amplitude limit |
| SOUND | Talks by itself | never, 5–15 min, 1–5 min (default) or 20–60 s; see [Sound](SOUND.md) |
| SOUND | Talks in car | off (default) / on |
| SOUND | Mute at night | on / off |
| SOUND | SD sounds | on / off (AMOLED V2 only); optional recordings from the SD card |
| SOUND | Which sounds | open separate face/timer/alert/ambient/charging switches |
| SOUND | Test sound | two short bench tones; reports off/night mute/PWM failure |
| CAR / AUTO | Drive home | five places for motion, OBD, sensor or phone values; stored at once ([details](DESK.md#choose-what-drive-shows)) |
| CAR / AUTO | Record to SD | off / Drive / all sensors too; AMOLED V2 only, stored at once ([details](DESK.md#record-to-microsd)) |
| CAR / AUTO | OBD dongle scan | on / off; BLE ELM327 search while Drive is visible |
| CAR / AUTO | RPM gauge | bar / shift light / dial / number only, each drawn on its tile |
| CAR / AUTO | Max RPM | 3000–12000 in 500 steps; tachometer full scale |
| CAR / AUTO | OBD value 1–4 | list: hidden or one of sixteen engine values |
| SYSTEM | Diagnostics | read-only live device status; swipe vertically to browse, BACK returns to SYSTEM |
| SYSTEM | Language | English / Italiano |
| SYSTEM | Font | AMOLED V2 only; Default bitmap, Inter, or DM Sans across the on-device interface. Applies immediately and persists on SAVE. |
| SYSTEM | Calm mode | on / off |
| SYSTEM | Route view | large / details |
| SYSTEM | Phone type | Android/Chronos (default) or iPhone/ANCS; SAVE and restart to switch |
| SYSTEM | Firmware update | temporary Wi-Fi and browser upload of a matching release `*-app.bin`; see [OTA](OTA.md) |
| SYSTEM | Firmware from SD | AMOLED V2 only; check `/otabot/update/mochi-amoled-18-v2-app.bin`, then explicitly confirm installation; see [microSD updates](OTA.md#update-from-microsd-amoled-v2) |
| SYSTEM | Set from phone | temporary browser access to display settings, saved Wi-Fi, automatic NTP and city-based weather; see [Web settings](WEB_SETTINGS.md) and [Network](NETWORK.md) |

Use previous/next arrows to cycle the seven sections. Three 44-pixel row targets are visible at a time. Swipe up/down to reach the
remaining rows; SOUND's test is the final row. Section arrows and bottom actions stay fixed.
Each row places its label above its value, giving both the full text width.
The seven sections have localized titles; FACES keeps playback controls visible
together; scroll down for Allowed faces, Favorites and Edit favorites.
Scrolling does not edit or save preferences. Horizontal swipes still change the
main page. Each row card is one unambiguous 44-pixel target aligned to its
visible bounds, so the bottom of a card never activates the next row; grid rows
are contiguous full-height targets with only the thin column gutters inert.
The face picker uses six 108×44-pixel touch targets instead of fifteen 72×26
targets. More scrolling leaves room for a finger and longer face names. Row hit
boundaries use the same scaled coordinates as drawing, including the top edge;
rounding on the AMOLED panel cannot shift a tap into the next option.

The selected eye color also drives the entire UI palette immediately: text,
icons, active buttons, and tinted cards. SAVE persists this through the same color
preference; no separate theme setting or profile migration is needed.

**Screen flip** rotates the whole interface by 180 degrees so the device can be
mounted with its buttons at the top. The canvas renders rotated, touch
coordinates are mirrored to match, and the IMU gaze re-baselines so tilting
still reads in the viewer's frame. The change applies immediately in RAM and
persists only after SAVE; `set flip on|off` is the USB equivalent.

### IMU calibration and automatic rotation

With the device parked, first use **Screen flip** if needed so the screen is
readable. Hold OTA bot still in its normal upright mounting position, then choose
**SENSORS → Level the sensor** and tap START on the guided page. It waits two seconds
for your hand to leave, then twenty stable samples (one to two seconds) establish a gaze
zero and gravity reference. Movement restarts the average; after five seconds
without a stable result it reports FAILED. The page tells movement, a missing sensor
and a storage error apart. Tap TRY AGAIN while still. Do not calibrate while driving. A successful calibration is
saved automatically, including the first one; no separate SAVE is needed.
Open the page again at any time to replace it with a new stable calibration.
SAVED confirms persistence. FAILED also covers storage/write errors: the new
reference can still work in RAM after a write error, but it was not saved.
Failed sampling or saving never removes the previous saved record.

**Auto rotate** defaults on, but has no effect until calibration succeeds.
It compares gravity with the calibrated reference, so it does not assume the
IMU chip's physical axis polarity. A stable upside-down pose for 600ms rotates
the entire UI and touch mapping by 180 degrees; returning upright restores it.
Sideways, flat, strong-acceleration, and interrupted sample sequences do not
qualify. Calibrating flat cannot establish an in-panel up/down reference.
Rotation waits until the finger is released. The IMU is polled on all pages,
and the gaze re-baselines after rotation.

The gravity reference and its display orientation live in a separate versioned,
checksummed NVS record, tagged for the board profile. They are restored at boot
for both gaze zero and automatic rotation. Missing, invalid, or unavailable
storage leaves the manual Screen flip as the fallback until calibration succeeds.
Identical calibration records skip the flash write. Ordinary sensor samples and
automatic turnovers do not write flash. General settings SAVE/defaults do not
overwrite the separate calibration.

Only the **Auto rotate switch** remains session-only and defaults on after reboot.
Changing Screen flip after calibration invalidates the active reference for that
session, allowing a manual override and fresh calibration; the saved reference
will be loaded again on reboot unless replaced by another successful calibration.
Turning Auto rotate off returns to the manual Screen flip.
The user reports general functional operation on AMOLED V2. Exact mounting,
thresholds and touch-alignment acceptance records remain to be captured per board;
no 90/270-degree layout is implemented.

Anime adds large reflective irises; Kitsune uses Normal's 56x84 oval geometry with
feline slit pupils; Headlight DRL adds filled angular eyes without pupils, with
a selected-color center and a fixed white rim. They remain selected while moods change. Display, web settings and USB
share all seven choices (`set style anime`, `set style kitsune`, `set style drl`).
The v10 profile stays seventeen bytes; IDs 0–3 retain their original meaning.
Downgrading to firmware that only knows four styles resets an unknown-style
profile to defaults, so select an older style and SAVE before downgrading.

The background stays black. MOCHI and TRAPEZ are solid eyes without pupils or
highlights; BLOUB has black pupils and white highlights, and NORMAL has black
pupils. Resting emotions use the selected body color. Hearts and stars follow
that color; other symbols use the configured pupil ink or are engraved into
solid eyes. Related emotions differ through curved lids, slopes, width,
opening, height, and [procedural reactions](ANIMATIONS.md#gif-informed-ordinary-reactions).
During reactions, hearts fade to pink, tears to blue, and angry eyes to orange/red.
Each loop restores the selected body color without changing the profile or theme.
Tap EYES to preview the actual animated eyes. This is not a separate preview page.

Automatic faces stay visible for at least six seconds, repeating complete short
animation loops before switching. A random zero to two additional loops varies
the dwell (zero or one for cycles of 9.6 seconds or longer). Changes wait for the
real rendered cycle boundary, not a timer started before the entry blink.
An active idle gesture or finger contact postpones automatic handoff.
Tap, double-tap and pet reactions keep their existing durations.

The `gauge`, `glow`, and `headlights` moods are decorative animations.
Gauge accelerates its needle into the red zone, repeatedly drops back and climbs
again like a rev limiter, then returns to idle. It does not read real speed
or RPM. Glow starts with the selected eye color, cycles body colors and halos,
then returns to that color without editing the Color preference.
Headlights paints slow-pulsing side beams. All
three scale to both LCD and AMOLED and remain separate from the real clock
and playable Pong tools.

Twenty-six [original colored performances](ANIMATIONS.md), from `dancing` through
`enraged`, add reversible six-second sequences. `mistake` displays `OTA BOT!`;
`encouragement` displays `GO OTA BOT!`. They restore the selected
eye color at the end and wait for a complete cycle before automatic reactions.
Their semantic colors do not change the saved palette.

Tap SAVE to persist the whole profile. SAVED means the write succeeded; FAILED
means it did not. EYES and swiping away do not save automatically.
Phone type selects Android/Chronos or iPhone/ANCS. After changing it, tap SAVE
and restart OTA bot manually; the active BLE mode changes only at boot.

## USB serial commands

Open Serial Monitor at **115200 baud**, with **Newline** or **Both NL & CR**.
Only one serial monitor can own the port at a time. USB CDC must be enabled in
the board configuration. Commands are case-insensitive, bounded to 95 bytes,
and take effect on receipt of a line terminator.

```text
help
show
log
log clear
battery
update
update check
alarm 07:30
alarm off
stats
export
set style mochi
set color mint
set ui-color eyes
set color custom
set eye-hue 200
set eye-intensity 80
set text-color default
set box-color custom
set box-hue 170
set talk normal
set talk-car off
set mood happy
set brightness 30
set night-brightness 5
set night on
set dashboard on
set shake off
set dim off
set dim-delay 60
set random on
set face-flow group5
set imu-face on
set flip on
set route large
set phone iphone
set animation dasai
set language it
set sound on
set sound-level 10
set sound-night-mute on
save
reboot
```

USB levels are hardware values, not the percentages on screen: `set brightness`
accepts 5–90, `set night-brightness` 1–20 and `set sound-level` 0–30. `talk` accepts
`never`, `rare`, `normal` or `often`. Hues (`eye-hue`, `ui-hue`, `text-hue`,
`box-hue`) accept 0–255 and the matching `-intensity` fields 0–100.
Style/color/mood choices are the names listed in the table. All switches
accept only `on` or `off`. Unknown commands, extra arguments, out-of-range numbers,
and oversized lines are rejected without changing the active settings.
`reboot` restarts the device after confirming; unsaved RAM changes are lost.

`show` prints the selected preferences, whether changes are unsaved, the sound
backend status, and the best-effort battery estimate (`battery=unavailable`
without plausible hardware), never notification or caller data. `defaults`
restores defaults in RAM; use `save`
only if you also want to replace the saved profile.
USB commands and replies remain English in both display languages.
`weather` prints non-sensitive phone packet counters; `weather sync` queues an app
synchronization and requests a rate-limited Internet refresh when configured.
See [Network](NETWORK.md) and [Audio and motion](SOUND.md).

## Temporary route layout versus saved default

On Route, tap the bottom **VIEW** button to switch LARGE/DETAILS immediately.
This is a session-only override, not an unsaved preference: SAVE for other fields
does not persist it. It survives route updates and page changes but resets on reboot.
Hold a stationary finger on Route for 1.2 seconds to use the configured default again.

In Settings → SYSTEM, **Route view** selects the preferred layout; SAVE writes
it to NVS. USB equivalents:

```text
route details
route large
route default
set route details
save
```

`route ...` is temporary; `set route ...` edits the default in RAM and `save`
persists it. An existing override stays active until explicitly reset or rebooted.
`show` distinguishes `route-default` from `route-current`. Eyes still opens at
boot; there is no new saved startup page or automatic vehicle/desk detection.

## Section picker

Tap the section title (between the arrows) to open a grid of all seven sections
and jump straight to one; the current section is highlighted and BACK closes the
grid. The arrows still step to the previous or next section. A small chevron
under or beside the title marks it as tappable.

## First-boot guide

When no saved profile exists, OTA bot opens a four-step guide after the startup
animation instead of the eyes: language (English/Italiano), phone type
(Android/iPhone), eye color, and a tip screen (swipe sideways for pages, hold
the eyes for Settings, Wi-Fi under Settings > SYSTEM). Each choice applies at
once, so later steps use the chosen language and color. NEXT moves on; DONE or
SKIP saves the profile, so the guide does not return. Choosing a phone type
different from the one OTA bot started with restarts it, like the menu setting.
Defaults reset with USB `defaults` change RAM only and do not bring the guide back
unless the saved profile is erased.

## Defaults and persistence

Default firmware preferences:

- MOCHI eyes, white on black, neutral mood.
- Calm mode on: calls alone do not take over the current page.
- New notifications open Alerts; starting phone navigation opens Route, in both
  dashboard and non-dashboard modes. Regular route updates do not repeat the switch.
- Day brightness 30%; manual and automatic night off, night brightness 5%; schedule defaults 22:00-07:00.
- Idle dimming off, keeping the eyes visible when used as a powered companion.
- Shake reaction off; ordinary IMU gaze remains active.
- Random and IMU expression changes off until explicitly enabled.
- Large navigation layout by default.
- Screen flip off: touch and IMU use the panel's native orientation.
- Dasai-inspired motion preset, English UI, sound off, PWM level 10%, night mute on.

## Automatic expressions

Enable **Changes by itself** in FACES and/or **React to movement** in SENSORS, then SAVE. They change
expressions only, not the selected eye style or saved color. Render-only mood
colors follow the visible expression, including temporary reactions.

Automatic reactions wait for the selected mood to complete a visible cycle:
12 seconds for Gauge/Pong, 9.6 seconds for Glow, 3.6 seconds for Headlights,
six seconds for performances, Moon and the blink-to-symbol Music/Low battery/
Loading/Sparkle/Target/Glitch faces, and three seconds for other non-neutral expressions. Timing starts when the
renderer actually shows the mood, including after returning from a reaction.
Neutral allows automatic reactions immediately. Touch reactions remain immediate;
decorative tilt/gaze keeps running while automatic mood changes wait.

- **Random:** The first change waits a random 12–30 seconds, then the next safe
  displayed cycle boundary. **How it changes** selects playback:
  **Return** shows one random face, then rests on the base for 12–30 seconds
  (counted from restoration so a long scene cannot accidentally chain);
  **Group of 5** chains five random faces, then rests on the
  selected base for 12–30 seconds; **Sequence** continuously visits faces in
  enum/menu order; **Continuous** chains random faces without base pauses.
  Continuous excludes the last eight selected IDs and the two most recent
  visual families (for example, happy variants or sleepy variants), as well as
  the current/base family. History resets after an explicit mood change or reboot.
  Sequence, Group of 5 and Return keep their existing selection rules.
  In Continuous, an expired IMU reaction hands control directly back to random
  playback. It does not restart the 12–30-second idle wait, which repeated
  sensor reactions could otherwise postpone indefinitely. Shake still uses
  its bounded two-second override; neither sensor option is disabled.
  All four require **Changes by itself** on. USB: `set face-flow return|group5|sequence|continuous`.
  SAVE persists the mode; older profiles default to Return.
  Each face keeps its complete cycle: ordinary faces three seconds, performances
  and the Moon/blink-to-symbol faces six seconds, Gauge/Pong twelve, Glow 9.6,
  and Headlights 3.6. Random dwell repeats these whole cycles.
  Automatic reactions draw from the whole expression set (every
  expression except neutral and the special dizzy state), avoiding the base
  mood and consecutive duplicates. Touch reactions keep a curated playful pool
  of 27 choices (happy, glee, focused, skeptic, love, awe, sleepy eyes,
  excited, grin, curious, wondering, star, smug, confused, shy, sparkle,
  beaming, mild happy, smirk, daydream, cheeky, zen, music, idea, squish,
  derp, hyper).
- **IMU lateral axis:** A mount-relative X deflection of at least 0.25g in one
  direction for 350ms produces a brief skeptic expression.
- **IMU longitudinal axis:** A mount-relative Y deflection of at least 0.25g
  in one direction for 350ms produces focused.
- **IMU vertical axis:** A mount-relative Z deflection of at least 0.8g for
  100ms produces surprised. One isolated sample is not enough.
- IMU reactions last 2.2 seconds with a five-second cooldown. Long automatic
  scenes finish before an ordinary IMU mood can replace them. IMU can interrupt
  ordinary random faces. Disabling **Changes by itself** or choosing a manual mood restores
  the base. Shake-to-dizzy remains a separate opt-in and has the highest priority
  once the selected mood's visible cycle is complete.

The sensor axes depend on mounting orientation: these are decorative motion
responses, **not** detection of turns, braking, potholes, or driver fatigue.
Start the device while parked. Thresholds need testing on the actual mounting;
keep IMU/shake reactions off if rough-road motion is distracting.

The same sensor also drives a bounded decorative gaze, separate from the mood
reactions above. It is clamped to ±14 pixels, damped, and only recenters below
about 0.1g of sustained load, so a gentle curve keeps the eyes displaced for the
whole bend instead of averaging back to centre. The eye pair also rolls by up to
4 pixels while leaning. Both effects are decorative; the user confirmed IMU
operation, not measured motion accuracy or every mounting; see `TODO.md`.

For solid MOCHI/TRAPEZ, love, dizzy and star draw whole-eye hearts, crosses and
stars, while crying, the ten symbol faces (halo, devil, fire, moon, sparkle,
bolt, diamond, ring, target, money) and the glyph faces (music, low battery,
power, loading, idea, glitch, question, calculating) engrave their mark into the
body. None of them inserts a pupil or highlight inside another eye body.

A short tap on Eyes requests a three-second random expression even when Random
mood is off, and holds the gaze toward the touch point for about 2.5 seconds.
A quick double tap instead requests a 3.5-second playful face (awe, excited,
star, sparkle, glee, beaming, manic, hyper, squish, derp) with the same glance. Repeated taps select
a different expression without changing the saved base, style, or color. The tap
reactions take priority over ordinary IMU moods; an active dizzy reaction keeps
priority and ignores them. Petting still requests affectionate faces, and
further strokes keep the same face until three seconds after the last recognized stroke.
Slow strokes accumulate even one-pixel samples. One vertical pass of 32 pixels
over at least 120 ms is enough, without reversing; sideways drift below 64 pixels
is tolerated. Repeated up/down rubbing also qualifies with shorter individual
passes: at least 20 pixels of vertical displacement and 32 pixels of accumulated
travel are required. Jitter, taps within their existing 18-pixel box and horizontal
swipes do not pet.
The pink heart follows the contact independently of the selected eye color.
Continued petting does not replay the reaction sound on every stroke.
Each reaction chirps with a fresh random pitch drawn from its face family's
tone band (see [Audio and motion](SOUND.md)).
A hold still opens Settings and a swipe does not also trigger a random face.
These reactions remain available in dashboard mode, which only calms idle motion.

The full profile is stored as a validated twenty-six-byte NVS blob with a
checksum. Version sixteen adds the idle-dim delay to version fifteen,
which added the interface color; version-fifteen profiles keep a one-minute
delay, and firmware older than this release cannot read version sixteen.
Twenty-five-byte profiles remain readable. Version twelve stores the OBD page settings and page timings with the
default font. Version fourteen also stores Inter or DM Sans. Older seventeen-byte
fork profiles retain the font from versions twelve and thirteen. An older Inter
build shared its version-eleven flag with OBD scanning, so those profiles use
the default font. Version ten appends the charging-sound category and reads the
prior sixteen-byte version-nine night schedule unchanged. Version seven adds
Phone mode while preserving the prior layout.
Thirteen-byte version-six profiles retain Face flow and default to Android mode;
version-five profiles retain Screen flip and default to Return. Twelve-byte
version-four and eight-byte versions one/two/three profiles retain their
existing choices, with Screen flip defaulting off, sound options disabled by
the master switch, English UI, and Dasai motion. Versions one/two default the new
route layout to large; version-one automatic
face options remain off. The next explicit SAVE upgrades a legacy profile.
Unknown/corrupt blobs fall back to defaults. If storage is
unavailable, settings still work in RAM but SAVE reports failure. Already saved,
unchanged profiles are not written again. Flash erasure or changing the NVS
partition can remove preferences.

Night mode selects brightness, reduces animation intensity, and mutes audio when
Night mute is enabled. It does not apply a blue-light filter or detect ambient
lighting. Optional dimming reduces brightness to at most 3% after the chosen time without
touch or wake-up events (30 s to 5 min; profiles older than v16 use 1 min),
and never raises a 1% or 2% night setting. PWM failure is diagnosed over serial;
the existing GPIO fallback uses full brightness, so check this on the board before
using night mode in a car.

Firmware compilation/upload and physical display, touch, IMU, and NVS validation
remain with the user. Native tests cover the logic with hardware substitutes.

### Version eight: optional SD audio

Version 8 retained the thirteen-byte layout and used bit 6 of byte 7 for
`sound_sd`; bit 7 remains reserved. Versions 1-7 migrate with SD sounds off.
Version 7 phone-mode flags and all older layouts remain readable. SD audio is
available on the AMOLED V2 SOUND list, above **Which sounds** and **Test sound**,
and requires master Sound.
Persistence still requires explicit SAVE. See [Sound](SOUND.md).

### Version ten: charging-sound category

Version 10 appends one byte for the charging-sound switch and reads sixteen-byte
version-nine night schedules unchanged; earlier lengths migrate as before.
The **Charging** switch lives with the other categories under SOUND → Sound
options and defaults on. It gates only the automatic AMOLED charge-start cue;
Startup keeps no category switch. Enabling it does not change charger
configuration. See [Sound](SOUND.md#startup-charging-and-reaction-rules).

### Interface font

Inter uses the Medium and SemiBold faces from [Inter 4.1](https://github.com/rsms/inter/releases/tag/v4.1).
DM Sans uses the Medium and SemiBold weights from [Google Fonts](https://github.com/google/fonts/tree/6ebe737e44fd64ee736bbc6feed6136a6dbfd222/ofl/dmsans).
The firmware embeds compact raster glyphs and needs no font files at runtime.
With Pillow installed, run `python tools/export-settings-font.py` with the Inter
release's `extras/otf` directory or pass `--dm-sans` followed by the DM Sans
variable TTF. The [Inter license](../OTA-bot-Mochi/src/ui/fonts/OFL-Inter.txt)
and [DM Sans license](../OTA-bot-Mochi/src/ui/fonts/OFL-DM-Sans.txt) are included.

### Version eleven: OBD dongle scan

Version 11 keeps the seventeen-byte layout and uses bit 1 of byte 15 for
`obd_scan`; version-ten profiles (bit 1 reserved) migrate with the scan on.
**CAR / AUTO → OBD dongle scan** (first row), USB `set obd-scan on|off` and the web
form field `obd_scan` edit it in RAM; SAVE persists it. Off stops all BLE OBD
scanning and polling on the Drive page. See [Drive](DESK.md#ble-obd-dongle).

### Version twelve: OBD page and page timings

Version 12 is twenty-five bytes: the version-eleven layout, then byte 16 max RPM
in hundreds (30–120, default 70), bytes 17–20 the four OBD values (0 hidden,
1 coolant, 2 throttle, 3 fuel, 4 battery, 5 intake air, 6 load, 7 manifold kPa,
8 timing, 9 short trim, 10 long trim, 11 O2 voltage, 12 ECU voltage, 13 MAF,
14 outside temperature, 15 barometer, 16 run time; defaults 1–4), byte 21 alert time in seconds (5–120, default 60), byte 22
back-to-Eyes time in seconds (0 = never, up to 240, default 60), byte 23 RPM
gauge style (0 bar, 1 shift light, 2 dial, 3 number only) and byte 24 the
checksum. Versions 10 and 11 migrate with these defaults. Display holds the two
timings; the CAR / AUTO tab, before SYSTEM, holds OBD scan, gauge, max RPM and the four values. Web fields:
`alert_seconds`, `home_seconds`, `obd_gauge`, `obd_rpm_max`, `obd_slot1`–`obd_slot4`.

### Startup, charging and SD reaction families

Startup and AMOLED charge-start cues use the existing master Sound, level and
Night mute settings. The charge cue additionally requires the Charging category
and Face-family WAVs the Faces category.
Enable SD sounds on AMOLED to use the optional recordings; otherwise the cues
are synthesized. SAVE must persist Sound before a startup cue can play at the
next reboot. Names, fallback order, the
silent charge baseline and cooldown are documented in [Sound](SOUND.md).

### Versions seventeen and eighteen: talk and custom colors

Version 17 is thirty-one bytes: bytes 0–24 as version sixteen, byte 25 the talk
interval (bits 0–1) and talk in car (bit 2), bytes 26–29 custom eye and menu hue
and intensity, byte 30 the checksum. Eye color 6 and menu color 7 mean custom.

Version 18 (current) is thirty-seven bytes: bytes 0–29 as version seventeen, then
bytes 30–32 text color, hue and intensity, bytes 33–35 box color, hue and
intensity, and byte 36 the checksum. Text and box color are 0 (default), 1–6
(preset) or 7 (custom). Older profiles migrate with the defaults; older firmware
cannot read version eighteen.

### Automatic night schedule (version nine)

In Settings / DISPLAY, enable **Night by schedule**, then set **Night starts** and
**Night ends**. Endpoints are local hours, edited in one-hour steps; defaults
are 22:00 and 07:00. The start is inclusive and the end exclusive. Intervals
can cross midnight. Equal endpoints and hours outside 0-23 are rejected.

The schedule defaults off and waits for a trusted clock synchronized by the
phone or the existing Wi-Fi/NTP path. Without synchronized time it applies only
the manual Night setting. On iPhone/ANCS, configure Wi-Fi/NTP if phone time is
not otherwise available. Manual night ON always forces night; switch it OFF to
let the automatic interval determine day/night. Disabling the schedule returns to
the manual setting immediately.

Automatic night uses the existing night brightness, calmer motion and Night mute
switch. It does not change phone-media volume or pause music. Schedule edges
change runtime behavior without overwriting the manual Night flag or writing
NVS. Only SAVE persists the schedule. USB uses `set night-auto on`,
`set night-start 22`, and `set night-end 7`; web settings expose the same fields.

Version 9 is sixteen bytes: the original fields remain in bytes 1-11; byte 12
holds the automatic-night flag, bytes 13/14 hold start/end hours, and byte 15 is
the checksum. Version 10 keeps that layout and adds byte 16 for the
charging-sound switch, moving the checksum to byte 17. Thirteen-byte v5-v8,
twelve-byte v4 and eight-byte v1-v3 records
remain readable and migrate with automatic night off. The next explicit SAVE
upgrades an old record. No automatic time transition saves a profile.

## Device diagnostics

Open Settings > SYSTEM, scroll to Diagnostics and tap Open. Swipe vertically
through the seventeen read-only rows; BACK returns to the same SYSTEM position.
The existing one-second screen refresh updates values while the page is visible.
There is no SAVE action inside diagnostics and it never changes settings or NVS.

The page shows compiled board profile, phone BLE connection,
Wi-Fi station association (not Internet reachability), IMU initialization, SD's
last audio attempt, sound policy/backend status, free internal RAM, its minimum
since boot, free PSRAM, uptime, the ESP32 reset reason, battery with estimated
runtime left, a 4-hour battery sparkline with the discharge rate, the error log
count with its newest entry, the firmware version with the release check,
today's notifications and active minutes, and the alarm time.
Sound status does not
measure physical audibility. Reset reason names are technical platform labels.
Host previews show `--` for unavailable platform measurements; zero free PSRAM
on the LCD profile is expected with PSRAM disabled.

SD is unsupported on LCD OLD. On AMOLED it shows Off when SD audio is disabled,
Not checked until the first attempt, Ready after opening a valid clip, Unavailable
after a mount failure, or Failed after a missing/invalid WAV or read error.
This is an atomic observation from the audio worker, not a live card-presence
probe: removing an idle card is detected only by a later audio operation.
Opening diagnostics never mounts SD or touches the I2C bus. No SSIDs, credentials,
phone messages, media titles or device addresses are exposed.

### Battery history and runtime estimate

`battery_sample()` folds every trusted reading into a RAM-only ring of 48
samples taken every 5 minutes (4 hours). The runtime estimate is a straight
line over the current discharge segment: it needs 30 minutes and a drop of at
least 2 points, and restarts on charging or any rise. It inherits every limit
of the displayed percentage (LCD OLD divider unverified, AMOLED scale mapped to
observed endpoints), so treat it as a rough guide. USB `battery` prints the
samples oldest first.

### Error log

The newest eight errors live in NVS namespace `mochi-log` with a boot counter.
Recorded: panic, watchdog and brownout resets (at boot), failed weather fetches
failed release checks, a missing IMU at boot, a failed settings save and a
dropped live OBD link. Each entry holds only a code, the boot number and
seconds since boot. Changes are written at most once a minute from the main
loop. USB `log` lists them newest first; `log clear` empties the log.

### Local alerts, power saver and alarm

OTA bot posts its own alerts like the break reminder (notification page plus the
notification sound, subject to the usual sound settings):

- LOW BATTERY at 15 % or less while not charging, once until the battery reaches
  20 % or charging starts. While at or below 15 % the power saver caps the screen
  at 20 % brightness and draws at 20 fps; it ends on charging or above 15 %.
- NEW FIRMWARE once per boot for each newer release tag.
- ALARM at the set minute, once a day, only while the clock is synced. Set it with
  USB `alarm 07:30` or turn it off with `alarm off`; it is saved immediately in NVS
  namespace `mochi-alarm` (separate from the settings profile).
- STAND UP after an hour of touches with no pause of 15 minutes or more.

USB `stats` prints the alarm and today's counters: notifications received
(including OTA bot's own alerts) and minutes with at least one touch. They reset at
the start of each day and are not saved.

### Settings backup

USB `export` prints one line, `import <hex>`, holding the current profile in the
saved format. Paste that line back to restore it: it is decoded with the same
validation as the saved record (all supported versions), changes RAM only, and
needs `save` to persist. Faces filters and favorites are not included.

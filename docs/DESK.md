# Contextual views

[← README](../README.md) · [Docs index](README.md)

The primary carousel contains eight pages: Eyes, Clock, Music, Route, Alerts,
Weather, Settings and Drive. Extra tools are grouped under Clock, not added as more
swipe destinations. The device does not infer whether it is in a car or on a desk.
Use touch controls only while parked.

## Drive dashboard

**DRIVE / CRUSCOTTO** is a primary page between Weather and Settings (two swipes
right from Eyes, or BOOT after Weather). It is meant for a dash or handlebar
mount; operate it only while stopped.

Drive shows one large value and four tiles. Until you change it, the large value is
lean (L/R, a gauge up to 60° and the session maxima) and the tiles are pitch, total G,
OBD speed and RPM; `--` means no recent data. See
[Choose what Drive shows](#choose-what-drive-shows). Like Clock → Scrivania, **swipe
down** for **DRIVE TOOLS / STRUMENTI GUIDA**, a tile menu:

| Tile | Content |
| --- | --- |
| BIG LEAN / PIEGA GRANDE | Huge L/R lean, pitch and session lean maxima |
| G-METER | Large friction circle (acceleration, not felt force; 0.5 g / 1 g rings), total G, max acceleration/braking/total |
| LEAN GRAPH / GRAFICO PIEGA | Ten seconds of lean (accent, ±60°) and lateral G (warm, ±1.2 g) |
| TRIP / VIAGGIO | Synchronized clock, trip time since zero, lean/acceleration/braking/total peaks, phone next turn when a route is active |
| OBD | Engine data from a BLE ELM327 dongle (see below) |
| SENSORS / SENSORI | Readings from wireless Obbo nodes (see below) |

Tap a tile to open it; swipe up from a tool to DRIVE TOOLS and from DRIVE TOOLS
to Drive. Swiping down on a tool or on the menu stays there; horizontal swipes
move relative to Drive. Every motion tool has a **ZERO / AZZERA** button that
resets the reference, trip time, peaks and graph. Values are RAM-only.
Shortcuts: **hold** on the Drive home or on a motion tool does the same ZERO;
**tap** the Drive home (below the status row) to reopen the last tool opened
from DRIVE TOOLS in this session, or DRIVE TOOLS itself the first time.

### Choose what Drive shows

Open **Settings → CAR / AUTO → DRIVE HOME / COMPONI CRUSCOTTO**, tap a place, then
a group and a value. Each choice is stored at once, without SAVE.

To start quickly, open **READY-MADE / GIA' PRONTI** and tap a layout twice. It
replaces all five places:

| Layout | Large value | Tiles |
| --- | --- | --- |
| CLASSIC / CLASSICO | lean | pitch, G, speed, RPM |
| MOTORBIKE / MOTO | lean | G, pitch, time, trip |
| CAR + OBD / AUTO + OBD | RPM | speed, coolant, fuel, battery |
| NO OBD / SENZA OBD | time | trip, next turn, G, pitch |

The button beside it switches these values between km/h, °C, bar, m and mph, °F, psi, ft.
It does not change the other Drive pages, or the distance text sent by the phone.

| Group | Values |
| --- | --- |
| MOTION / MOVIMENTO | lean, pitch, total G |
| OBD | speed, RPM and the sixteen engine values |
| SENSORS / SENSORI | any reading of a paired Obbo node that is sending now |
| OTHER / ALTRO | time, trip time, distance to the phone's next turn |

OBD and sensor places also have:

- **STYLE / STILE:** four tiles with a drawing: bar, shift light, dial or number
  only, for example coolant as a shift light. A new value follows
  **CAR / AUTO → RPM gauge** until you pick one. RPM uses **Max RPM** from the same tab.
- **MIN, MAX and WARN < / WARN > (AVV.):** the ends of the gauge, and the limits outside
  which the place turns orange. RPM has none. Warnings work only while Drive is on
  screen and make no sound: do not use them as the only alarm.
- **NAME / NOME** (sensors only)**:** OIL, FUEL, BOOST, BATTERY and others, because a node only reports
  the kind of reading. RPM and AIR/FUEL also change the range of a plain number.

If the node changes the order of its readings, the place
shows `--` instead of a wrong value when the kind no longer matches.

The home turns on only the radios it needs. With sensors and no OBD value, the OBD
search and its overheating and battery banners pause on this page. With both, ESP-NOW and
Bluetooth run together: **this mix has not been tested with a real dongle.**

### Record to microSD

AMOLED V2 only. **Settings → CAR / AUTO → RECORD TO SD / REGISTRA SU SD** is off until
you choose. The choice is stored at once.

| Choice | Files in `/otabot/logs/` |
| --- | --- |
| OFF / NO | none |
| DRIVE / CRUSCOTTO | `drive-*.csv`: the five places, one row a second |
| ALL / TUTTO | also `sensors-*.csv`: every reading of every paired node, one per row |

- It records **only while the Drive home is on screen**: other pages turn the radios off.
  An empty cell means no recent data. ALL turns ESP-NOW on even when no place shows a sensor.
- The bottom line says RECORDING TO SD, or SD ERROR when the card is missing or full.
- A new pair of files starts after a restart, a change of places, units or language, or ten
  minutes away from the page. Names use the date, or `noclock-` before the clock is set.
- Italian files use `;` and a decimal comma, English ones `,` and a point, so Excel opens
  them in columns. The next-turn distance is stored; street names are not.
- Data is written every two seconds. **Leave Drive and wait five seconds before removing
  the card or turning off**, or the last rows can be lost. Files are never deleted
  automatically.

The first stable reading after the page opens or after ZERO defines "up" and
the gyroscope bias (the device must be still: under about 6°/s). Screen X
projected on the horizontal plane is "right" and "ahead" completes the frame,
so any mount works without settings. Lean is positive when the right side goes
down; pitch shows FWD/AVANTI when the front is lower than at ZERO. Zero it with
the vehicle upright and stopped.

Lean fuses the QMI8658 gyroscope with the accelerometer: the roll rate is
integrated and pulled (about 2.5 s time constant) toward a reference. While
turning faster than about 9°/s the reference is the ratio of the body-right to
body-up yaw-rate components, which equals tan(lean) in a coordinated turn and
needs no speed; on straights it is accelerometer tilt. A car's body roll is
small, so in a car the G-ball is the useful part. The gyroscope is powered only
while this page is visible and the accelerometer keeps its usual 50 ms poll; the
page redraws every 100 ms and keeps the backlight from idle-dimming. No GPS
speed is read.

### Sensors

**SENSORS / SENSORI** in DRIVE TOOLS shows readings from up to six wireless
[Obbo](https://github.com/camiu01/Obbo) nodes (small ESP32 boards), with up to eight
readings each. They use ESP-NOW: no router or phone is needed.

1. Tap **ADD SENSOR**, then hold the node's BOOT button for two seconds.
2. Check the name and the last two address bytes, then tap **PAIR**.
3. Tap a node to see all its readings; tap outside the button to go back.

- **NO DATA** means that nothing arrived for five seconds; `--` means that the sensor
  is connected but has no value now.
- **FORGET** needs a second tap. Pair the node again to use it again.
- The radio is on only while this page is open. OBD scanning pauses meanwhile.
- If a node drops out, USB `link` prints packet counters, the age of each node and the last 24 radio
  events (since power-on; no addresses or keys). `wifi` is the Arduino Wi-Fi status and `obd` the OBD state.
- Pair at home: the key travels unencrypted during pairing. Later packets are encrypted.

### BLE OBD dongle

OTA bot can read a **BLE** ELM327 OBD-II dongle (for example OBDLink CX, Vgate
iCar Pro BLE, vLinker BLE). Classic-Bluetooth-only dongles cannot connect: the
ESP32-S3 has BLE only. Wi-Fi dongles are not supported.

While the Drive page is visible and **Settings → CAR / AUTO → OBD dongle scan** is on
(default; USB `set obd-scan on|off`), a priority-1 worker scans for four seconds
every ten seconds. Candidates are devices whose name contains OBD, ELM,
VLINK, VGATE, ICAR, VEEPEAK, KONNWEI or OBDLINK, or that advertise the serial
services FFF0, FFE0, 18F0 or E7810A71-…. The last dongle that completed GATT
discovery is remembered (its address only, in the `mochi-obd` NVS namespace) and
preferred; otherwise the strongest signal wins. With the scan off the OBD tool
shows OBD SCAN OFF and no BLE central activity starts. It subscribes to the first notify
characteristic and writes to the first write characteristic of that service. No
pairing is configured. The Chronos/ANCS phone link stays as is; OTA bot is central
and peripheral at once.

The session sends ATZ, ATE0, ATL0, ATS0, ATH0, ATSP0, probes 0100, then polls
RPM (010C) and speed (010D) every round plus, in turn, monitor status (0101)
and only the values chosen for the four slots: coolant (0105), throttle (0111),
fuel level (012F), adapter voltage (ATRV), intake air (010F), engine load (0104),
manifold pressure (010B), timing advance (010E), short/long fuel trim (0106/0107),
O2 sensor bank 1 sensor 1 voltage (0114), ECU voltage (0142), MAF (0110),
outside temperature (0146), barometric pressure (0133) or engine run time (011F).
0101 gives the check-engine lamp and the stored-trouble-code count, shown as
CHECK ENGINE n DTC (warm while the lamp is on) or NO STORED FAULTS; codes are
not listed and never cleared. A PID unsupported three
times is skipped until the next probe. Three empty engine replies mean ignition
off: the view shows IGNITION OFF / QUADRO SPENTO and keeps reporting battery
voltage while it re-probes. Values older than three seconds turn grey; missing
ones show `--`.

The page layout is configurable in Settings → CAR / AUTO or the browser settings:
**RPM gauge** picks a bar, a ten-block shift light (top two warm, all blinking
above 95 %), a dot dial beside the speed, or the number only; **Max RPM** (3000–12000)
sets the full scale, which turns warm above 85 %; **OBD value 1–4** choose the
four small values from the sixteen above, or hidden. Many older ECUs, such as the Fiat 1.2 Fire, do not report fuel
level: it shows `--`; pick another value instead.

Leaving the page stops polling; the link is dropped after one minute hidden so
the dongle can sleep. Only the dongle address is stored; vehicle values are not. Only ELM327 text commands are sent; no
DTC clearing or writes to the vehicle are implemented. Motorcycles often lack
standard OBD-II; check the bike's connector and protocol first.

## Navigation

Route uses the configured large/details default when a new session begins.
Large mode shows a 96x96 received turn icon, emphasized distance, and two larger
instruction lines. Missing/incomplete icons remain placeholders, never guessed
turn arrows. Details retains speed, ETA/duration, and the smaller turn card.

Swipe down on Route to switch temporarily between large and details. Hold on
Route for 1.2 seconds to restore the configured default. Choose and SAVE
**Settings → SYSTEM → Route view** for future
boots. [Settings](SETTINGS.md) documents USB commands and session/save separation.
Starting real navigation in Chronos opens Route as before; repeated route updates
do not pull you back after a manual page change.

## Desk tools

Swipe down on Clock to open Scrivania, then select:

| Tool | Content |
| --- | --- |
| BIG CLOCK | Large hours/minutes, seconds, AM/PM when applicable, and date; alarm row below: `-`/`+` move it by 15 minutes, the centre turns it on or off |
| DESK OVERVIEW | Time, phone connection, temperature/city, and weather freshness |
| TIMER / POMODORO | Local 5-minute or 15-minute timer, one 25-minute focus/5-minute rest pair, or a stopwatch |
| DEVICE STATUS | BLE connection, backlight percentage, IMU initialization, clock sync, preference save state, sound state, battery estimate, and a charge bolt while the PMU reports charging |
| ANALOG CLOCK | Hour, minute and second hands with synchronized digital time below |
| TALLY / CONTATORE | Tap the card for +1, -1 or RESET below; hold resets |
| SCOREBOARD / PUNTEGGIO | Two sides A and B: tap a half for +1, -1 undoes the last side changed, RESET or hold clears both |
| PHONE TOOLS (Android only) | Find phone, camera, battery, alarms, reminders, hourly weather, contacts, QR and language association; see [Chronos](CHRONOS.md) |

The hub shows eight 108x40-pixel cards in Android mode and seven in iPhone mode,
in a two-column, four-row grid. Counters are RAM-only. Gaps between cards are
not tap targets. Coordinates scale for both the 240x280 LCD and 368x448 AMOLED.

## Games and D&D dice

Swipe **down again from Scrivania** to open **GAMES / GIOCHI**. It groups:

| Game | Content |
| --- | --- |
| POLYHEDRAL DICE / DADI POLIEDRICI | Roll 1–100 dice of one selected type: D4, D6, D8, D10, D12, D20 or D100 |
| PONG | Play against an automatic right paddle; tap the court at the desired height to move the left paddle, RESET starts a new game |
| TIC TAC TOE / TRIS | You play X against Mochi O; tap an empty cell, NEW GAME clears the board |
| FLAPPY BIRD | Tap the court to start, flap through the pipes, or retry after a collision |
| BUBBLES / BOLLE | Tap to start, then pop the colored bubbles before they reach the top; three escapes end the game |

Dice starts at **1D20**. Use the top `<` / `>` buttons to change die type.
The main view shows a large projection of the actual solid: tetrahedron,
cube, octahedron, pentagonal trapezohedron, dodecahedron or icosahedron.
Its number is the first die's result, not the pool total, which appears below.
D100 uses two D10s for tens (00–90) and units (0–9); **00 + 0 means 100**.
A single D20 shows Mochi's star eyes on a natural **20** and sad eyes on a
natural **1**, beside the solid. These badges do not navigate away, change the
selected face or palette, reroll, or write preferences. Other results and
multi-die pools have no critical badge.
Open **details / dettagli** to adjust the count by **−10, −1, +1 or +10**,
clamped to 1–100. This separate panel contains the sum and individual results;
**BACK / INDIETRO** returns to the solid without rerolling.
The four count actions are 48×44 design pixels. ROLL and DETAILS/BACK use
116-pixel-wide buttons from design row 224 to four physical pixels above the
panel bottom. This replaces the tiny lower strip and carousel dots on the dice
page with taller touch targets; the gutter between the two buttons stays inert.
Tap **ROLL / LANCIA** or shake for a new roll. Shake works only while the dice
page is visible, independently of the **Shake dizzy** face setting. It uses the
existing deliberate multi-reversal gesture and five-second cooldown; no IMU
means touch-only rolls. Shaking on that page does not trigger Dizzy.
Each die is drawn once using Arduino's
bounded random source; repainting, waiting or returning to the page never rerolls.
Details show the sum and twelve individual values per page. Tap the
left/right half of the result card to browse pages, indicated by `<1/9>` for
a 100-die pool. D100 results are 1–100, not 0–99. Changing count/type clears
the old result. The selection, last roll and page remain in RAM across navigation;
reboot resets to 1D20. No preferences are written.

Rolls are homogeneous `XdY` pools, not mixed expressions. Modifiers and automatic
advantage/disadvantage rules are not implemented. Games and dice also work in
iPhone mode and without a phone connection.

Pong runs at the display frame cadence, pauses off-page or behind a call overlay,
and caps physics catch-up at 100 ms. Scores wrap after 99. Game state stays in
RAM and never writes preferences. Taps move the paddle; holds and swipes keep
their normal navigation behavior.

Tris shows whose turn it is, a winning stroke, and win/loss/draw messages in
English or Italian. Mochi replies after a non-blocking 450 ms thinking pause:
it takes an immediate win, blocks your immediate win, then prefers the center
and corners. It is a simple tactical opponent, not an unbeatable solver.
Occupied cells and taps during Mochi's turn are ignored. A finished board stays
visible until NEW GAME. Leaving the tool preserves the RAM-only match; reboot
clears it. The `tic_tac_toe` Mood is a separate decorative demo.

Flappy Bird uses an original small bird drawing, two scrolling pipes and
10 ms physics steps with at most 100 ms catch-up. Tap to start/flap; a pipe,
ceiling or floor collision ends the game. Tap again to retry. The display shows
score / session best, kept only in RAM. Leaving the page or showing a call
overlay pauses physics without simulating time away on return.

All games share a fixed bright palette (`src/ui/game_colors.h`) that does not
follow the eye color: Pong has a sky player paddle, a pink opponent paddle and an
amber ball; Tris draws your X in sky and Mochi's O in pink; Flappy Bird has lime
pipes and an amber bird; each die type has its own color (D4 coral, D6 amber, D8
lime, D10 sky, D12 violet, D20 pink) with tinted faces.

BUBBLES (BOLLE in Italian) sends bubbles in six fixed bright colors up from
the bottom of the court; they do not follow the eye accent. Tap one to pop it
(the touch target is a little larger than the drawing). Each pop scores a point
and makes later bubbles rise faster and appear more often, up to a cap. The three
dots top right are lives: a bubble reaching the top costs one, and the third ends
the game. Score / session best are RAM-only; leaving the page or a call overlay
pauses the game.

Swipe up from a desk tool to return to Scrivania. From Dice, Pong, Tris,
Flappy Bird or Bubbles, swipe up to Games, then up to Scrivania, then up to Clock. Swiping down on Games
or Dice stays on the same page. A horizontal swipe from a tool goes to the previous/next primary page
relative to Clock, so the carousel still has only eight destinations. The Clock
position dot stays selected in these tools.

Time requires a Chronos sync after boot and then continues while disconnected.
Analog Clock uses 24-hour source time for its hands, regardless of the digital
12/24-hour preference. Missing or malformed time shows a sync prompt rather
than invented hands. The main Clock and BIG CLOCK keep their existing layouts.
Weather uses received phone data and has missing/stale states; it is not measured
by the board. Device status shows initialization, not vehicle telemetry. The
battery row is a best-effort LiPo estimate from an unverified ADC divider on
`BAT_ADC` (LCD) or the AXP2101 battery-voltage ADC (AMOLED V2); implausible
readings (no battery fitted) are reported as NOT MEASURED,
and the conversion is native-tested but physically unvalidated. A charge bolt
appears beside the row while the AMOLED PMU reports a stable charging state.

## Local timer

MODE cycles 5 minutes, 15 minutes, Pomodoro, Tea (3 min), Pasta (10 min),
Break reminder, Custom and Stopwatch, resetting paused. While paused, tapping
the left or right third of the digits card (shown as - and +) changes the
length of the adjustable modes:

| Mode | Step | Range | Default |
| --- | --- | --- | --- |
| Custom | 1 min | 1–180 min | 10 min |
| Pomodoro focus | 5 min | 5–90 min | 25 min; rest is a fifth of the focus, at least 1 min |
| Break reminder | 5 min | 10–120 min | 30 min |

The MODE button shows the current lengths, for example POMODORO 50/10 or
PAUSA OGNI 45. All three are RAM-only and reset at reboot.

Pomodoro enters its rest after the focus phase, then stops at DONE; while it
runs, the label counts completed focus phases this session (FOCUS x2).

The break reminder repeats: each interval posts one local OTA BOT alert (TIME FOR
A BREAK / FAI UNA PAUSA) with the notification cue, and the eyes stay sleepy
until the break is confirmed. Lifting or shaking OTA bot (IMU pickup or shake) or
tapping the digits card confirms it and restarts the interval from that moment;
the label reads BREAK! LIFT OR TAP until then. Pickup needs the IMU faces
option, like eye wake on pickup. A running break timer does not keep the page
from returning to Eyes.

Stopwatch counts up (ELAPSED / TRASCORSO), switches to H:MM:SS after an hour
and stops at 99:59:59 as DONE. START/PAUSE controls the countdown; tapping the
large time does the same, and a **hold** anywhere on the timer resets it
paused, like RESET. START/PAUSE is a full-width 50-pixel accent button; RESET
and MODE are 48-pixel buttons beside each other, all with matching touch zones.

The timer runs while other pages or call overlays are visible and does not need
BLE. Completion never changes the selected page and is silent by default.
Optional buzzer cues signal rest/completion when enabled; see [Audio](SOUND.md).
The timer is not persisted: reboot resets it. No background flashing is implemented.

## Eye interaction

A short tap on the Eyes page produces a temporary random expression for three
seconds, even with automatic random expressions disabled. It returns to the
selected base mood and does not write flash. Holds/swipes remain separate gestures.

Native tests cover layout bounds, tool navigation, session/default separation,
profile migrations, timer pause/rollover/work-rest completion, and tap restoration.
They also cover Pong bounce/scoring/rollover, paused-session restoration, clock
field validation and both panels' new tool controls. `PONG` and `CLOCK_EYES` in
the Mood grid are separate decorative animations; see the
[eye engine](../OTA-bot-Mochi/src/eyes/README.md).
Physical rendering, touch targets, and actual Chronos behavior still need testing
after a successful firmware build and upload.
Dice fixtures exhaust every face of all seven types, 1/100-die bounds, the
10,000 maximum sum, count/type edits, pagination, inert touch gaps, navigation,
EN/IT labels and result persistence on LCD, taller LCD and AMOLED layouts.
They do not establish hardware random-source quality or physical touch usability.
Flappy Bird checks cover timing, collisions, scoring, restart, wrap and page/call
pause restoration. The real IMU-driver fixture covers shake routing with face
shake disabled, cooldown and off-page isolation. Both new features retain the
existing large hub tiles and the primary carousel.

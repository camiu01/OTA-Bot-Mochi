# Audio, expressive motion, and language

[← README](../README.md) · [Docs index](README.md)

## Optional buzzer

The `BUZZER` pin is GPIO33, the `Buzz` net of the OLD board revision, matching the
official Waveshare schematic and demo (`beePin = 33`; the new revision uses GPIO42).
Sound is **off by default** and never allocates PWM/GPIO merely because firmware
booted.

In Settings → SOUND, enable Sound, choose a level, and optionally open Sound
options for independent face, timer, notification/call, and ambient switches.
BACK returns from these options. SAVE explicitly persists the profile.
Outside the menu, tapping the top status strip on Clock, Music, Route, Alerts, Weather,
or desk tools toggles the same master switch for the session and chirps once
when unmuting; the strip is inactive on Eyes and in Settings, and SAVE persists
that RAM value with the rest of the profile. The header speaker icon is crossed
out whenever sound is off, night-muted, or unusable after a PWM failure; on
Eyes has no audio-status glyph, including while muted.

```text
set sound on
set sound-level 10
set sound-faces on
set sound-timer on
set sound-alerts on
set sound-ambient on
set sound-charging on
set sound-night-mute on
save
```

Level is a bounded 1–30% PWM duty setting, **not measured loudness**. Actual pitch
and audibility depend on the buzzer/driver. These are generated short chirps,
not recordings or synthesized speech. Verify the OLD board's buzzer on the bench
before using it in the car.

- Eye taps, double taps, pets, and automatic facial reactions can chirp with a
  **one of 20 two-note melodies per face family** (100 total): bright/playful faces
  get an ascending mid-high warble, affectionate faces a warm mid-range chirp,
  sleepy/calm faces a slow low one, surprised/excited faces a quick high bounce,
  and negative/uneasy faces a short low blip that stays flat. Variants change
  pitch, melodic rise and/or duration within each family. Selection is random,
  without consecutive repeats within a family during the session.
- Pomodoro rest and timer completion can signal once.
- New notifications/calls can signal once, not continuously ring.
- Ambient chirps are quieter, rate-limited to at least a minute, and restricted
  to idle Eyes with no active route/call.
- Night mute defaults on and cancels active/queued sound in night mode.
- Categories, master mute, priority, cooldowns, and stale-queue expiry prevent
  replaying a backlog after sound is enabled.

Notes are scheduled from the main loop without blocking BLE/touch/animation.
Backlight uses channel 0 at 5kHz/8-bit, buzzer uses channel 2 initially at
2.2kHz/10-bit. Distinct timer allocation matters on newer cores, not just distinct
channel numbers. Native core-2/core-3 tests check frequency isolation. PWM failures
stop audio; there is no GPIO-HIGH fallback. Device status shows PWM state, not
proof of physical sound.

## AMOLED V2 speaker (ES8311)

The Waveshare ESP32-S3-Touch-AMOLED-1.8 V2 uses an ES8311 codec at `0x18`,
not a PWM buzzer. The same cues, switches, priority, cooldowns, night mute, and
USB test commands drive its speaker when built with `OTABOT_BOARD_AMOLED_18`.
Sound remains off by default; neither codec nor I2S is initialized until the
first permitted cue. Merely enabling sound leaves the backend `armed`.

The codec uses the existing shared I2C bus on SDA15/SCL14. Playback is
16 kHz, signed 16-bit Philips I2S in stereo. Generated tones and mono WAVs are
duplicated into both slots; stereo WAVs preserve their two channels. Clock pins are
MCLK=256× sample rate on GPIO16, BCLK=9, WS=45, and data out=8.
GPIO46 enables the speaker amplifier during a cue and its bounded DMA drain.
No RX channel is allocated and microphone data on GPIO10 is not captured.
Initialization follows the
[official V2 audio example](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8/tree/78e13f852929c2ab4f9d5e0ad1c50ea378dbf2b4/examples/arduino-v2/examples/15_ES8311).

A dedicated task owns note timing, sample-level 5 ms fades, PCM generation,
and DMA writes with a 20 ms timeout; only the main task accesses I2C and
settings. Each generated cue is copied once with its current level, at most five
notes and one second total. Optional SD WAVs use the same worker and are bounded
to three seconds; file mounting/reads never run on the display task. It finishes on the sample clock even when rendering
stalls, without the old 100 ms refresh expiry. The low-level single-tone
diagnostic adapter still expires after 100 ms. The amplifier stays enabled
through internal pauses and five silent 5 ms blocks after the cue, allowing
the four DMA descriptors to drain. Master/night/category cancellation immediately
lowers the amplifier enable; DMA errors do so in the worker itself.
Once first used, the worker
and I2S channel remain allocated and stream silence while muted, avoiding
repeated allocation and cross-task teardown.

Native regressions reproduce main-loop polls every 80/160 ms and verify both
notes of short tap/face cues and the longer manual test. These do not measure
actual frame stalls or prove physical speaker audibility on the board.

On this board the level is 1–30% PCM amplitude, not PWM duty or measured
loudness; codec digital volume is fixed at the reference example's 85%.
USB reports `i2s-ready` or `i2s-error`, not `pwm-ready`/`pwm-error`.
The legacy `gpio=-1` field means there is no PWM buzzer, not that the codec
is missing. Allocation, codec-write, DMA-timeout, and short-write failures
mute output; disable/re-enable Sound before retrying. Readiness does not
prove physical audibility, which still requires the bench test.

On 2026-10-19 the AMOLED firmware built and uploaded with Arduino CLI 1.2.0,
ESP32 core 3.3.12, and the library pins in `TESTING.md`. The device reported
`ES8311 ready` and `i2s-ready` through two bench tests at level 10; the user
confirmed audible tones and working horizontal swipes. The native suite passed.
Volume-range calibration, physical master/night mute checks, and extended
BLE/display/audio operation remain unverified. Test settings were RAM-only.

On 2026-10-21 the sample-clocked cue fix passed the full native suite and was
built/uploaded to the AMOLED V2 on COM6 using PlatformIO 6.1.19,
Espressif32 platform 8.0.0, and Arduino core 3.3.12. The existing and generated
partition layouts matched, including NVS. The device answered USB commands and
reported `i2s-ready` after three manual test requests at level 10. The user
then disconnected/powered off the board during RAM-setting restoration; no
`save` was sent, so the saved profile remains unchanged. Physical audibility
and the affected eye reactions were not individually confirmed in that session.

On 2026-10-27 the user's general “everything works” confirmation superseded the
remaining audio complaint, consistent with v1.2.0's audio-stabilization notes.
This is user-reported functional operation, not agent hardware testing or an
enumeration of mute/category/level combinations. A recorded two-hour concurrent
BLE/display/audio session and loudness measurements remain outstanding.

On 2026-11-03 both PlatformIO profiles compiled with the pinned dependencies:
LCD used 2,325,436 flash bytes / 81,896 static RAM bytes; AMOLED used
2,412,219 / 82,624. Existing ChronosESP32 and Arduino_GFX dependency warnings
remain. The installed COM6 partition table matched the generated 16 MB OTA v1
table byte-for-byte before the user-authorized AMOLED upload; esptool verified
all written hashes. The application SHA-256 was
`e6c20df8d1798afcf7cbeebb929017a32150d314d20495c333b63499832c7106`.
USB charge-start and unplug previews at level 8 were accepted and followed by
`i2s-ready`; master-off blocking, the charge-start cooldown and night mute were
checked. Original settings were restored with Sound off and `unsaved=no`;
no `save` was sent. These checks do not establish audibility, actual SD playback,
all-variant listening, physical cable-edge behavior or long-session stability.
The native runner passed the preceding suites before an overstrict random-coverage
assertion failed. After correcting that test-only assumption, the sound suite
passed independently; both PWM core branches and ES8311 also passed. All 140
exported WAVs passed format, uniqueness, amplitude and overwrite checks.

## Motion presets

Settings → FACES offers **Calm**, **Normal**, and **Playful** (USB values
`calm`, `dasai`, `playful`). All use smoother gaze
and soft blinks; expression changes hand off through a roughly 320ms close/open
transition rather than a sudden shape replacement. Decorative backdrops fade
separately; eye ink is never dimmed by the backdrop transition. Expressive presets add double
blink, wink, side glance, curious lean, bounce/stretch, and nod.

Calm mode caps motion intensity; night reduces it further. Presets do not
change the saved base mood, style, or color. MOCHI/TRAPEZ remain solid and
pupil-free throughout transitions.

```text
set animation dasai
save
```

## English / Italian UI

Settings → SYSTEM → Language changes labels immediately in RAM; SAVE persists them.

```text
set language it
save
```

Use `en` for English. Existing profiles default to English. Both label tables are
compiled into firmware with a safe English fallback. Built-in labels use ASCII
for the bitmap font; phone text retains the existing accent approximation.
Caller names, messages, city names, and route instructions are received content,
not translated. USB command names/replies and Chronos 12/24-hour choice are unchanged.

## Weather troubleshooting

Firmware now retains forecasts across current-packet updates and handles
forecast-first packet order. It queues one app sync after connection/subscription,
and the Weather footer or `weather sync` requests another, at most once per 30s.

`weather` reports current/forecast/city packet counts, item count, and availability,
never location or payloads. If current packets remain zero, check the paired
Chronos app, weather enablement, internet, and manual city/location permission.
The firmware cannot fetch provider data itself or grant phone permissions.
The user confirmed weather operation on 2026-10-20, superseding the earlier
failure. The later general functional confirmation is consistent with that report.
Native parser tests alone would not establish phone-to-board delivery.

## No audible sound

Sound is opt-in. Enabling it does not continuously play a tone; ambient cues are
infrequent and suppressed outside idle Eyes. In SOUND, turn Sound on, check
Night mute, scroll down to **Test sound**, and tap it while testing on the bench.
This explicit two-tone test ignores category switches but respects master/night
mute, duty limits, cooldown, and PWM failures. It does not save anything.

Alternatively use USB at 115200 baud:

```text
show
set sound on
set night off
set sound-level 15
sound test
sound
```

Wait one second between `sound test` and `sound`. These changes stay in RAM until
`save`. The `sound` reply shows GPIO, level, and one of:

- `off`: master switch disabled.
- `night-mute`: night mode and Night mute enabled.
- `armed`: enabled, no PWM allocated yet.
- `pwm-ready`: PWM allocated, **not a measurement of audible sound**.
- `pwm-error`: allocation/write failed. Disable sound, allow a loop to process
  mute, then re-enable before retrying.

If PWM is ready but the test is silent, the electrical buzzer path still needs
physical verification: confirm audible output on GPIO33 before using it in the
car. The buzzer pin was corrected from GPIO34 to GPIO33 on 2026-10-13 after
checking the official Waveshare schematic and demo. Do not infer an
active/passive buzzer model from the PWM-capability description or substitute
GPIO HIGH without confirming the circuit.

## Optional SD sound effects (AMOLED V2 only)

In Settings / SOUND, enable **SD sounds**, listed above **Which sounds** and
**Test sound**. This option defaults
off, including after migration from older profiles. Master Sound, category
switches, volume limits and Night mute still apply. Tap SAVE to persist changes;
the LCD board keeps its buzzer behavior and does not show this option.
The AMOLED browser settings form exposes `sound_sd`.
USB accepts `set sound-sd on` / `set sound-sd off`.

Place files in `/otabot/sounds/` on a FAT-formatted microSD card. Cards
prepared for firmware 1.13.0 or older use `/mochi/`: rename that folder to `/otabot/`.

| File | Event |
| --- | --- |
| `ambient.wav` | Idle ambient cue |
| `mood.wav` | Mood change |
| `tap.wav` | Tap feedback |
| `face.wav` | Generic fallback for every face family |
| `face-bright.wav` | Bright / playful reactions |
| `face-warm.wav` | Affectionate reactions: love, shy, kiss |
| `face-soft.wav` | Calm / sleepy reactions |
| `face-bounce.wav` | Excited / surprised reactions |
| `face-flat.wav` | Negative / uneasy reactions: sad, angry, worried |
| `face-bright-01.wav` … `face-bright-20.wav` | 20 bright / playful variants |
| `face-warm-01.wav` … `face-warm-20.wav` | 20 affectionate variants |
| `face-soft-01.wav` … `face-soft-20.wav` | 20 calm / sleepy variants |
| `face-bounce-01.wav` … `face-bounce-20.wav` | 20 excited / surprised variants |
| `face-flat-01.wav` … `face-flat-20.wav` | 20 negative / uneasy variants |
| `notification.wav` | New alert |
| `rest.wav` | Timer rest phase |
| `done.wav` | Timer completion |
| `call.wav` | Incoming call |
| `test.wav` | Test sound |
| `startup.wav` | Once after the startup animation, if sound is enabled |
| `charging.wav` | A newly detected stable charge start on AMOLED V2 |
| `charging-01.wav` … `charging-20.wav` | 20 ascending charge-start variants |
| `unplugged.wav` | Generic fallback when external power is removed on AMOLED V2 |
| `unplugged-01.wav` … `unplugged-20.wav` | 20 descending external-power removal variants |

Use RIFF/WAVE, uncompressed signed **16-bit PCM at 16,000 Hz**, mono or stereo,
with a maximum duration of **three seconds per file**. MP3, floating-point WAV,
24-bit audio and other sample rates are rejected. No decoder library is added.
Example conversion with an existing FFmpeg installation:

```sh
ffmpeg -i input.mp3 -t 3 -ar 16000 -ac 1 -c:a pcm_s16le tap.wav
```

Mounting and reads run on the existing audio worker, using one-bit SDMMC
(CLK2, CMD1, D0=3), following the
[official Waveshare V2 pin configuration](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8/blob/main/examples/arduino-v2/libraries/Mylibrary/pin_config.h).
The card is mounted once and stays mounted while SD sounds are enabled; a missing
file or unsupported WAV closes only that clip and falls back to the built-in cue
instead of forcing a remount. A failed mount backs off for ten seconds before
retrying, so an absent card cannot stall every cue. The firmware opens only the
fixed paths above for reading; it never formats or
writes to the card. Missing cards, missing files and unsupported WAV files fall
back to the built-in cue. A mid-playback read failure stops the clip. Disabling
SD sounds or master Sound, or activating Night mute, cancels playback and
unmounts the card. SD sounds do not play phone music; the Music page remains a
remote control.

Native tests cover RIFF bounds, formats, scaling, fixed paths, missing cards,
read failures, opt-in behavior and immediate mute. Actual SD latency, card
removal/reinsertion, speaker loudness and display/BLE coexistence remain unverified
on hardware. Insert/remove the card while powered off for the initial bench
check, then verify Test sound at a low volume.

### Startup, charging and reaction rules

Startup and charging cues follow the master Sound switch, level and Night mute.
Charge-start and unplug cues additionally require the **Charging** category, found with the
other switches under SOUND → Which sounds and on by default. Startup needs no
category switch. Reaction-family files additionally require the Faces category.
Version ten adds the charging-sound field; earlier profiles migrate with it on.
Save Sound and SD sounds
before restarting if the next boot should use `startup.wav`.

Startup is requested once after the 2.2-second intro. Enabling sound later does
not replay it. Higher-priority phone alerts/calls can suppress a startup or
charging cue rather than delaying it into a backlog.

Charge-start detection uses read-only AXP2101 REG01 bits 6:5, following the
[manufacturer's datasheet, section 6.13.2.2](https://files.waveshare.com/wiki/common/X-power-AXP2101_SWcharge_V1.0.pdf).
It checks every 500 ms and requires two consistent samples. The same debounced
state drives the header charge bolt, the DEVICE STATUS indicator and
`battery=<n>% charging=on|off` in the USB `show` output. The initial known
state is a silent baseline: booting while already charging plays no additional
charge cue. A later idle/discharging-to-charging transition requests one sound.
External-power removal uses REG00 bit 5 (VBUS-good), independently debounced
with two samples. Its known powered-to-unpowered transition requests an unplug
cue, even after the battery has finished charging. Charge completion while VBUS
remains good does **not** play an unplug sound. See the
[AXP2101 reference implementation](https://github.com/lewisxhe/XPowersLib/blob/master/src/XPowersAXP2101.hpp)
(`isVbusGood`, STATUS1=REG00).
Each direction has an independent 30-second audio cooldown, so unplugging
soon after charge start is not suppressed by the charge-start cooldown.
Missing PMUs, wrong chip IDs, read errors and reserved status values never
create a synthetic event. Boot establishes silent baselines for both signals.
LCD OLD has no verified power-state input and emits neither automatic cue.
An unplug sound requires the board to remain powered, for example by a suitable
connected battery; removing its only power source cannot produce a sound.
No charger voltage, current, safety limit, IRQ or power rail is changed.

Each of the 254 expressions has its own short generated melody, played by touch,
motion and automatic reactions and when the mood is chosen in Settings, over USB
or in the browser. To replace one on AMOLED, put a WAV named after the expression
in `/otabot/sounds/faces/`, for example `faces/love.wav`; names are those listed
by the USB `mood names` command. For several sounds on one expression, add
`love-02.wav`, `love-03.wav` and so on up to `love-20.wav`: one is picked at random,
never the same twice in a row. Numbers must have no gaps; files after a gap are
ignored. A face reaction never interrupts a charging cue.

With many clips, use one folder per expression instead: `faces/love/01.wav` to
`faces/love/20.wav`. It is tried before the flat names and is quicker to search.

Touch, petting, movement and choosing a face always play the reaction. Faces that
change by themselves speak only now and then, at a random moment set by **Talks by
itself** (1–5 minutes by default), and stay quiet for at least a minute after an
answer. In car mode they are silent unless **Talks in car** is on.

When a face reaction occurs, Mochi also chooses its existing Bright/Warm/Soft/Bounce/Flat
family and one of its 20 variants. On AMOLED with SD sounds enabled, it tries
one of the `faces/<expression>` files, then
`face-<family>-01.wav` through `face-<family>-20.wav` for that selected variant,
then the legacy `face-<family>.wav`, then `face.wav`, then the expression's generated
melody. Missing or invalid files use this fallback order without trying other
variant numbers. LCD and AMOLED without SD use the generated melodies directly.
These five banks apply to eye reactions only. Separately, charge-start and unplug
each have 20 rising/falling generated variants without consecutive repeats.
Their WAV order is the selected `charging-NN.wav` / `unplugged-NN.wav`, then
`charging.wav` / `unplugged.wav`, then the matching generated melody.
Ambient, menu taps, mood, startup, timer and phone alert cues are unchanged.
Master/night mute, Faces for eye reactions, Charging for both power events,
cooldowns and priorities still apply.

To preview power sounds over USB without unplugging the USB console:

```text
sound charging
sound unplugged
```

These commands keep the real category/mute/priority rules and the independent
30-second cooldowns; they do not simulate a PMU reading or save preferences.

<a id="export-the-140-eye-and-power-wavs"></a>

#### Export the eye, power and expression WAVs

The native exporter reuses the firmware's exact melodies and PCM renderer,
requires only the existing C++17 compiler, and does not build/upload firmware:

```powershell
g++ -std=c++17 -Wall -Wextra -Werror -I tests/stubs tools/export-sounds.cpp -o "$env:TEMP\export-sounds.exe"
if ($LASTEXITCODE -ne 0) { throw "Sound WAV exporter build failed" }
& "$env:TEMP\export-sounds.exe" exports/otabot-sounds
```

```sh
g++ -std=c++17 -Wall -Wextra -Werror -I tests/stubs tools/export-sounds.cpp -o /tmp/export-sounds
/tmp/export-sounds exports/otabot-sounds
```

Copy the generated `exports/otabot-sounds/otabot/` directory to the microSD root.
It holds 140 family and power clips plus 254 expression clips in `faces/`. Expression
files win over family files, so leave out `faces/` to keep the random family variants.
The output is mono 16 kHz / 16-bit PCM with short fades, about 0.13–0.23 seconds
per clip and an 80% peak ceiling before the configured playback level.
The exporter refuses to overwrite existing files; choose a new output directory
to export again. Generated files stay outside Git. You can replace these
electronic chirps with your own compatible recordings using the same filenames.

### Scheduled night and phone-media volume

Automatic night follows the synchronized local-hour interval configured under
DISPLAY. It uses the existing Night mute switch, so local startup, charging,
reaction, SD and other cues remain silent during the interval when Night mute
is on. Manual Night ON also forces this behavior. The Music page's volume
buttons control the phone; they do not change OTA bot's local sound level, and
scheduled night does not mute or pause the phone. See [Settings](SETTINGS.md#automatic-night-schedule-version-nine).

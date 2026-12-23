# ESP-NOW robot and sensor plan

[← README](../README.md) · [Docs index](README.md)

Status: **sensors implemented, robot planned**. The radio, pairing and the SENSORS page
work with [Obbo](https://github.com/camiu01/Obbo) nodes, a separate project; for daily use see
[DESK.md](DESK.md#sensors). There is no ROBOT page yet. Written 2026-12-22, updated 2026-12-23.

## Goal and scope

OTA bot drives a small ESP32 robot and shows readings from ESP32 sensor nodes over
ESP-NOW, without a router, while the phone stays connected over BLE.

Version 1 covers one paired robot, up to six paired sensor nodes, one ROBOT page
and one SENSORS page. It excludes video, firmware updates over ESP-NOW, mesh
routing, battery-powered sleeping sensors and anything that moves a vehicle or
could hurt someone. ESP-NOW is best effort and is not a safety link.

## Constraints found in the code

| Fact | Consequence |
| :--- | :--- |
| `network_service.cpp`, `ntp_sync.cpp` and `ota_update.cpp` all change the Wi-Fi mode; with no saved network the radio is off. | ESP-NOW cannot assume a running station. `network_service` must own the request to keep it on. |
| When the saved network is unreachable, `connect()` retries every 1–15 minutes, and each attempt moves across channels. | Automatic reconnection must pause while a link page is open. |
| A connected station fixes the radio to the router channel. | Peers follow OTA bot's channel; OTA bot never picks one while connected. |
| Wi-Fi and BLE share one radio, and ESP-IDF requires modem sleep while both are active. | Do not call `WiFi.setSleep(false)`. Telemetry can be lost while connected, so every packet carries full state, never a delta. |
| `screens.cpp` enables OBD scanning for every page in `screens_drive()`. | The ROBOT and SENSORS pages must be excluded, or a BLE scan competes with control. |
| DRIVE TOOLS holds six tiles. | SENSORS has the sixth. ROBOT will need another place. |
| `DriveMeter` already provides zeroed roll and pitch, active on Drive pages. | Tilt control reuses it. No new IMU code. |

## Architecture

```text
main loop ── link_want(page) ── network_service: keep STA on, pause reconnect
    │
    ├─ every frame: drain RX queue → LinkState → draw
    └─ every 50 ms: DriveMeter + touch → RobotControl → esp_now_send
                                             ▲
Wi-Fi task callbacks ── copy bounded bytes ── FreeRTOS queue (8 entries)
```

| File | Responsibility | Checked by |
| :--- | :--- | :--- |
| `src/link/link_protocol.h` | Encode, decode, sequence check, control mapping, timeouts. No Arduino headers. | Host tests |
| `src/link/link_espnow.cpp`, `.h` | Init, peers, callbacks, queue, send. | Syntax check with stubs, like `obd_ble.cpp` |
| `src/link/link_store.h` | Paired peers in NVS namespace `otabot-link`. | Host tests for the record codec |
| `src/link/link_sensors.h` | Paired nodes, latest readings, pairing steps. | Host tests |
| `src/ui/context_sensors.h` | SENSORS page. | Host UI tests |
| `src/ui/context_robot.h` | ROBOT page (planned). | Host UI tests |

No worker task is needed: `esp_now_send` only queues a frame, and the callbacks
copy bytes and return. The main loop decodes, draws and decides everything.

Peers and keys stay out of the settings profile, so the profile does not change.

## Radio ownership

`network_service` gains one call, `network_link(bool active)`:

- **Active, connected:** nothing changes; ESP-NOW uses the router channel.
- **Active, not connected:** cancel any attempt in progress, keep `WIFI_STA`
  without associating, set channel 1 and suspend reconnection.
- **Inactive:** deinitialize ESP-NOW, then resume the previous policy, including
  radio off when no network is enabled.

The maintenance portal and firmware update always win: opening either one stops
the link first. The robot then stops through its own timeout.

OTA bot sends at 20 Hz while a link page is visible. A peer that hears nothing for
few seconds scans channels 1–13, waiting 200 ms on each, so it should find OTA bot
in under three seconds. This also covers a router that changes channel.

Every packet carries the channel of its sender, and peers move to **that** channel. In
a bench test with the boards close together, a C3 settled on channels 2–4 while OTA bot
sent on 11: it heard leaked frames about 35 dB weaker and lost up to 25% of them.

## Protocol v1

Fields are little-endian and encoded byte by byte, never by casting a struct. A
receiver drops any packet with the wrong magic, version, length or sender MAC.
There is no extra CRC, because the Wi-Fi frame already has one. Every packet fits
the 250-byte ESP-NOW v1 limit, so older ESP32 peers work.

**Header, 10 bytes**

| Offset | Size | Field |
| ---: | ---: | :--- |
| 0 | 1 | Magic `0x4D` |
| 1 | 1 | Protocol version, `1` |
| 2 | 1 | Type |
| 3 | 1 | Wi-Fi channel of the sender, `0` if unknown |
| 4 | 2 | Session, random at each link start |
| 6 | 4 | Sequence, increasing within a session |

**Payloads**

| Type | Direction | Payload |
| :--- | :--- | :--- |
| 1 `HELLO` | OTA bot → sensor | Empty; lets sensors find the channel |
| 2 `CONTROL` | OTA bot → robot | `int8` throttle and steering (−100 to 100), `uint8` buttons: bit 0 armed, bit 1 horn, bit 2 light |
| 3 `ROBOT` | Robot → OTA bot | `uint16` battery mV, `uint16` distance mm, `int8` RSSI, `uint8` state: bit 0 armed, bit 1 timeout stop, bit 2 low battery |
| 4 `SENSORS` | Sensor → OTA bot | `uint8` count (1–8), then per reading: `uint8` kind, `int32` value × 1000 |
| 5 `PAIR` | Both | Role, 12-byte ASCII name, 16-byte random key |

`0xFFFF` means "not available" for battery and distance. Initial sensor kinds are
temperature (°C), humidity (%), pressure (hPa), distance (m), voltage (V) and generic.
A reading of `INT32_MIN` means that the sensor is fitted but has no value now.

Within a session, a sequence that is not newer than the last one is dropped. A
robot accepts a new session only while disarmed or after its timeout stop. After either, it needs a
disarmed packet before it can arm again. This
rejects late frames, but a recorded old session could still be replayed after a
timeout. V1 accepts that risk for a toy; a challenge from the robot would close it.

## Pairing and security

1. Tap ADD SENSOR on SENSORS to open a 30-second pairing window.
2. Hold the pairing button on the robot or sensor. It broadcasts `PAIR` with its
   role, name and a new random key.
3. OTA bot shows the name and the last two MAC bytes; the user taps to accept.
4. OTA bot stores the peer, adds it with that key as the LMK and repeats the same `PAIR`
   packet in clear until the window closes or the peer sends an encrypted packet. The
   peer cannot decrypt anything earlier, because it does not know OTA bot's address.
5. The peer recognizes its own key, saves the sender's address and switches to
   encrypted packets.

Broadcast frames cannot be encrypted, so the key is readable by anyone listening
during those 30 seconds. Pair at home. After that, control and telemetry are
encrypted unicast. NVS is not encrypted on this device (see
[NETWORK.md](NETWORK.md)), so keys can be read from its flash.

The pinned core encrypts at most seven peers: six sensors and one robot. FORGET removes a
peer from NVS and from the radio. Keys never appear in USB, web or log output.

## Control and stopping

**Dead-man control:** the robot moves only while a finger stays on the DRIVE area.
Touch-down records the current roll and pitch as neutral. Tilting forward or back
sets throttle; tilting sideways sets steering. Lifting the finger sends zero.

- Dead zone 5°, full scale at 30°, throttle capped at 60% until changed on the page.
- Horizontal swipes and scrolling are ignored while the finger is held there.
- Without IMU data, the page shows an error and cannot arm.

| Event | Who stops the robot |
| :--- | :--- |
| Finger lifted, page left, call overlay, screen dimmed, low OTA bot battery | OTA bot sends three disarmed packets, then keeps sending zero while the page is open |
| OTA bot crash, reset, out of range, radio busy | **Robot**, after 300 ms without a valid packet |
| Robot boot or new session | Robot stays disarmed until it receives a disarmed packet, then an armed one |

The robot-side timeout is mandatory and must not depend on its Wi-Fi task: use a
timer that turns the motor driver off. Hardware pull-downs on the driver inputs
keep the motors off during reset. Give the robot a physical power switch.

## Peer firmware

A separate sketch, `examples/espnow-robot/`, includes the same
`link_protocol.h`, so both ends share one definition. It targets any ESP32 with
Wi-Fi and a two-channel motor driver. It starts with fake values, so
the link can be tested without motors. Sensor nodes use the [Obbo](https://github.com/camiu01/Obbo) library.

Motor supply, driver choice and wiring depend on the chosen chassis and are not
specified here. Do not power motors from OTA bot.

## Work plan

Each phase is one PR and leaves the firmware usable.

| Phase | Work | Done when |
| ---: | :--- | :--- |
| 0 | Radio spike on a throwaway branch: fixed peers, 20 Hz send, counters over USB. | The measurements below are recorded and accepted. |
| 1 | `link_protocol.h`, peer record codec, host tests in both runners. | Tests cover bad length, version, replay, sequence wrap, timeout and mapping limits. |
| 2 | `network_link()`, `link_espnow.*`, pairing and NVS. | Two boards pair, survive a restart and recover from a channel change. |
| 3 | ROBOT page, robot sketch, stop rules. | Every row of the stop table passes with the wheels off the ground. |
| 4 | SENSORS page for [Obbo](https://github.com/camiu01/Obbo) nodes. | Six nodes update; a silent node is marked stale after 5 seconds. |

Phases 1, 2 and 4 are written; their hardware checks are in [TODO.md](../TODO.md). Phase 0 must
pass before phase 3: a lost reading is replaced a second later, a lost command is not.

**Phase 0 measurements**, for ten minutes each: phone connected or not, router
connected or not, on both boards.

| Measure | Proposed limit |
| :--- | :--- |
| `CONTROL` packets lost at 3 m | under 5% |
| Longest gap between received packets | under 250 ms, below the 300 ms stop |
| BLE disconnections | none |
| Frame time | still within the 33 ms budget |
| Free internal heap after start | recorded, no downward trend |

**Results so far** (2026-12-22, AMOLED to ESP32-C3, unencrypted, phone and router
connected, 602 seconds, channel fixed, boards close together at about −56 dBm):

| Measure | Result |
| :--- | :--- |
| Packets lost | 0 of 8,040 |
| Longest gap | 245 ms, just inside the limit |
| BLE disconnections | none |
| Free heap | steady at about 74 KB |
| Send rate | about 13 Hz instead of 20: sending waits for the frame to end |
| Longest main-loop pass in each 5 s | median 80 ms, highest 248 ms; not yet compared with the normal firmware |

Still open: 3 m distance, without the phone, without the router, the LCD board, and
the send rate and frame time above.

If the longest gap fails only with the router connected, disconnect from it while
ROBOT is open. If it also fails with only BLE active, the plan needs a rethink
before any UI work.

## Existing code to change

- `screens.h`: add `DriveRobot` after `DriveSensors` and extend the `screens_drive()` range.
- `context_drive.h`: add it to `drive_radios()`, which already excludes SENSORS from OBD.
- `context_hubs.h`, `context_views.cpp`, `page_chrome.h`, `tile_icons.h`, `i18n.h`:
  entry point, navigation, title, icon and EN/IT labels.
- `scripts/test-host.ps1` and `scripts/test-host.sh`: add the new suite to both.

## Open decisions

- **Car sensor hub:** the separate 1992 Eclipse hub was planned over BLE. This
  protocol could carry it, but BLE also works with a phone. Keep BLE unless
  phase 0 shows that ESP-NOW is clearly more reliable.
- **Robot hardware:** chassis, motor driver and battery are not chosen.
- **Touch joystick:** add it only if tilt control proves hard to use.

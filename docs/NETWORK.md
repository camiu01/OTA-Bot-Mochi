# Saved Wi-Fi, automatic time and Internet weather

[← README](../README.md) · [Docs index](README.md)

The ESP32 joins a user-saved 2.4 GHz network at startup using router DHCP
(HTTP port 80, not port forwarding). Connection attempts continue in the
background with a bounded backoff. Startup, missing configuration and connection
failures never open the configuration screen or AP automatically. Open it manually
from Settings; BACK closes it. Disabling a saved network suppresses connection.

Settings → SYSTEM → Wi-Fi settings uses the LAN when connected, otherwise
creates a WPA2 configuration AP. The LAN QR contains the current IP and a
random, five-minute authorization fragment. LAN HTML never embeds the secret.
API calls still require the session token and exact local Host/interface.
Do not share the QR URL. There is no permanent HTTP administration server.
Local administration is HTTP, not HTTPS: use only a trusted private network.
The configuration AP retains its Wi-Fi joining QR and its password protection.
Its `Otabot-…` name and password are generated once per device, in an independent
`mochi-ap/identity` NVS record, shared by settings and firmware mode. Only the
web authorization token changes with each session. Forgetting the saved router
does not reset this identity.

Network preferences are independent of the existing display and face records:
one versioned, checksummed `mochi-net/config` NVS blob. Save is atomic before
changing the live network. Passwords are not returned by APIs or logged.
NVS is NOT encrypted on this development installation. Forget overwrites the
active record but is not forensic secure erasure of flash wear-leveling pages.
No eFuses, partition layout or security-boot settings are changed.

When the saved network is out of reach, each connection attempt lasts up to
20 seconds. The first retry waits one minute, then the wait doubles after each
miss (2, 4, 8 minutes) up to 15 minutes, so the radio rests away from home. A
successful link or a saved change resets the wait.

The saved NTP hostname and UTC/Europe-Rome selection are used at connection and
every six hours (five-minute retry after failures). The same validated main-task
clock setter is used by manual and automatic attempts. Plain NTP is not
authenticated. Rome's civil-time offset is evaluated at every synchronization.

Open-Meteo provides Celsius current weather and three daily forecasts over
verified HTTPS, refreshed every 15 minutes, with five-minute error retries.
A single low-priority worker owns bounded HTTP requests and parsing; the UI
and BLE callbacks never perform HTTP. Failed refreshes retain the old data.
Internet results take precedence over phone weather; phone packets remain
available until an Internet result exists or when Internet weather is disabled.
The existing stale indicator applies to retained data.

City search is explicitly submitted to
`https://geocoding-api.open-meteo.com/v1/search` (`name`, `count=5`,
`language`, `format=json`). Choose a returned name/region/country before saving.
Only the selected city coordinates are sent to
`https://api.open-meteo.com/v1/forecast`, with `current=temperature_2m,weather_code`,
`daily=temperature_2m_max,temperature_2m_min,weather_code`,
`temperature_unit=celsius`, `timezone=auto`, `forecast_days=3`.
The provider necessarily sees the connection's public IP. Wi-Fi credentials
are never sent to either provider. The free endpoints are for non-commercial
use; see https://open-meteo.com/en/terms. Attribution: Open-Meteo; location
search data: GeoNames.

Authenticated form endpoints (no CORS/caching):

- GET `/network`: revision, enabled, SSID, password-set boolean, server, zone,
  weather enabled, selected city/coordinates, link/IP and refresh states.
- POST `/network`: revision in `X-Otabot-Network-Revision`;
  the ten form fields are `enabled`,
  `ssid`, `password`, `password_mode`, `server`, `zone`, `weather`, `city`,
  `latitude` and `longitude` (coordinates are integer millionths of a degree).
  Password mode is
  `keep` (same SSID), `replace` (new password) or `open` (explicit empty).
  200 saved, 400 invalid, 409 stale revision, 507 storage failure (old config
  and connection retained). Saving schedules reconnection after the response.
- POST `/network/forget`: `revision`; overwrite with disabled defaults.
- POST `/network/scan`: `action=scan`; explicit asynchronous scan, 202 accepted,
  409 while busy/associating, 429 within 15 seconds, 503 if the radio rejects it.
  GET `/network/scan`: `status` and at most 24 distinct validated SSIDs.
  Scans have a 15-second deadline and stop on session close or firmware entry.
  Hidden networks still require manual SSID entry. Native tests do not establish
  radio coexistence or scan range.
- POST `/locations`: `query`; 202 starts a bounded search, 409 busy/offline.
  GET `/locations`: status and up to five validated choices, no credentials.
- POST `/ntp` with `action=sync`: one refresh using the saved connected network.
  The legacy four-field manual form is allowed only without managed Wi-Fi.
- POST `/weather/refresh` with `action=refresh`: rate-limited immediate refresh.

API/provider discovery: Orbit resource
`urn:orbit:endpoint:v1:aNKmUgk3uYy5i1taIVP6MwPEabMnwjSd:open-meteo:open-meteo-weather-forec`,
checked against https://open-meteo.com/en/docs and its geocoding documentation.
Native transport fixtures and builds do not verify physical Wi-Fi/BLE coexistence,
router DHCP, TLS, QR scanning, power consumption or real provider availability.

## Release check

When Internet weather is on, the HTTPS worker requests
`https://github.com/camiu01/OTA-Bot-Mochi/releases/latest` once after
connecting and then every 24 hours (hourly after a failure). It does not follow
the redirect: it reads only the release tag from the `Location` header and
compares it with `OTABOT_FIRMWARE_VERSION` in `src/update/release_check.h`,
which must be bumped with every release tag. This request reveals the device's
public IP address to GitHub. Nothing is downloaded or installed; updates stay
manual (browser OTA, SD or USB). Diagnostics and USB `update` show the result,
and a newer tag posts one NEW FIRMWARE alert per boot. USB `update check` asks
for a check at the next idle worker slot (still rate-limited to one per 30 s).

The authorized `GET /status` endpoint returns battery history, the error log,
release-check state, the alarm and today's counters as JSON; the browser settings
page shows it under Device status. It contains no credentials or phone content.

TLS needs about 45 KiB of contiguous memory. On AMOLED V2 those buffers live in
PSRAM, and the weather worker only asks for 16 KiB of contiguous internal memory.
A board without PSRAM must have the whole 45 KiB free internally. Below the
threshold the worker emits a structured warning and returns a failed reply; the
automatic weather policy retries after its existing five-minute failure backoff.
An explicit request remains subject to its existing thirty-second rate limit.
The same gate applies to location searches and the release check.

Measured on AMOLED V2 on 2026-12-23, with BLE and Wi-Fi connected: the largest
internal block was 32 KiB, so the former 45 KiB rule blocked every request. With TLS
in PSRAM the forecast arrived in 2 seconds and internal free memory never fell
below 63 KB; with TLS in internal memory it fell to 13 KB. The LCD board has no PSRAM
and has not been measured: weather can still fail there.

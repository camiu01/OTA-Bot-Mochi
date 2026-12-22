# OTA bot documentation

[← README](../README.md)

**OTA bot** is the project and the device. **Mochi** is the character on it: the eyes, their
moods and the opponent in the games. Some stored names, such as update files, still say
`mochi` so that existing devices keep working.

## Reading paths

- **First install:** [Boards](BOARDS.md), then [Installing](INSTALLING.md).
- **Everyday use:** [UI](UI.md), [Settings](SETTINGS.md), [Desk and Drive tools](DESK.md).
- **Connect it:** [Chronos](CHRONOS.md) for Android, [Network](NETWORK.md) for Wi-Fi.
- **Develop:** [Contributing](../CONTRIBUTING.md), [Testing](TESTING.md), [Adding a face](ADDING_A_FACE.md).

## Documents

| Document | What it covers |
| :--- | :--- |
| [Installing a release](INSTALLING.md) | USB flashing of a published release |
| [Boards and panels](BOARDS.md) | The two supported Waveshare boards, their pins and limits, and how to add another |
| [Companion UI](UI.md) | Pages, gestures, quick panel, eye styles and iPhone mode |
| [Settings](SETTINGS.md) | Touch menu, USB console, saved profile and diagnostics |
| [Browser settings](WEB_SETTINGS.md) | The local settings page over Wi-Fi |
| [Desk and Drive tools](DESK.md) | Timers, games, lean and G-meter, OBD-II data |
| [Android phone tools](CHRONOS.md) | What the Chronos app adds |
| [Network](NETWORK.md) | Saved Wi-Fi, automatic time and Internet weather |
| [Sound, motion and language](SOUND.md) | Expression sounds, microSD WAVs, motion presets, English and Italian |
| [Face library](FACE_LIBRARY.md) | All expressions, favorites and excluded faces |
| [Colored animations](ANIMATIONS.md) | The original procedural scenes |
| [Adding a face](ADDING_A_FACE.md) | How to edit an expression or create one |
| [GIF export](GIF_EXPORT.md) | Rendering animations to GIF on a PC |
| [Firmware updates](OTA.md) | Browser and microSD updates, integrity checks and rollback |
| [Build and test](TESTING.md) | Native tests, emulator, firmware builds and the device checklist |
| [Continuous integration](CI.md) | The GitHub Actions workflow and release files |
| [Hardware validation](HARDWARE_VALIDATION.md) | Repeatable checks on real boards and what counts as evidence |
| [Dependencies](DEPENDENCIES.md) | Library versions, licenses and provenance |
| [Obbo sensors](OBBO.md) | Library for building ESP32-C3 sensor nodes; OTA bot cannot pair with them yet |
| [ESP-NOW robot and sensors](ESPNOW.md) | Plan; only the protocol and its tests exist |
| [Audit follow-up, 2026-11-02](AUDIT_REMEDIATION.md) | Historical record of the fixes made after an audit |

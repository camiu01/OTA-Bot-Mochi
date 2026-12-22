# Obbo: add your own sensors

[← README](../README.md) · [Docs index](README.md)

**Obbo** is an Arduino library that turns an ESP32-C3 mini into a wireless sensor for
OTA bot. You write the function that reads your sensor; Obbo handles the radio,
channel search, pairing and encryption.

> **Status: early.** The library compiles and its logic has native tests, but OTA bot
> has no SENSORS page or pairing screen yet, so a node cannot pair today. Until then
> it prints its readings over USB, which is enough to build and check a sensor. See
> the [ESP-NOW plan](ESPNOW.md).

## What you need

- An ESP32-C3 board with a BOOT button on GPIO9, such as a C3 mini or SuperMini.
  Other ESP32 boards with Wi-Fi should work, but only the C3 build is checked.
- Arduino IDE with the **esp32** core by Espressif, 3.3 or later.
- USB power. Obbo keeps the radio on and has no battery-saving mode.

## First node

1. Copy `libraries/Obbo` from this repository into your Arduino `libraries` folder,
   then restart the IDE.
2. Open **File → Examples → Obbo → Basic**. It sends the chip's own temperature, so
   it needs no wiring.
3. Select **ESP32C3 Dev Module** and set **USB CDC On Boot** to **Enabled**.
4. Upload, then open the serial monitor at 115200. An unpaired node prints a line such
   as `not paired: 31.200` every second.

## Add a sensor

Write a function that returns a `float`, then register it before `begin()`:

```cpp
#include <Obbo.h>

Obbo node("GREENHOUSE");

float soil() {
	const int raw = analogRead(3);
	return raw > 0 ? raw / 40.95f : NAN;	// NAN means "not available now".
}

void setup() {
	Serial.begin(115200);
	node.add(LinkKind::Humidity, soil);
	node.add(LinkKind::Temperature, [] { return temperatureRead(); });
	node.debug(true);
	if (!node.begin(2000)) { Serial.println("Obbo: start failed"); }
}

void loop() { node.poll(); }
```

Sensors that use a library work the same way: start the sensor in `setup()` and return
its value from the function. `examples/Distance` shows an HC-SR04 and a battery voltage.

### Kinds and units

The kind tells OTA bot which unit to show, so return the value in that unit.

| Kind | Unit |
| :--- | :--- |
| `LinkKind::Temperature` | °C |
| `LinkKind::Humidity` | % |
| `LinkKind::Pressure` | hPa |
| `LinkKind::Distance` | m |
| `LinkKind::Voltage` | V |
| `LinkKind::Generic` | None |

Values keep three decimals and must stay within about ±2,147,483.

### Limits

- Up to eight readings per node and four sensor nodes per OTA bot.
- Names have 1 to 12 plain ASCII characters.
- The shortest interval is 100 ms; the default is one second.
- `loop()` must keep running. Avoid long `delay()` calls and slow sensor reads, or the
  node reacts late to the button and to channel changes.

## Functions

| Call | Effect |
| :--- | :--- |
| `Obbo node(name, button = 9)` | Describes the node. The button connects its pin to ground. |
| `add(kind, function)` | Adds a reading. Returns `false` when eight are already present. |
| `begin(interval_ms = 1000)` | Starts the radio. Returns `false` on a bad name or a radio error. |
| `poll()` | Does all the work; call it from `loop()`. |
| `pair()` | Opens the 30-second pairing window. |
| `paired()`, `connected()` | An OTA bot is saved; it is in range and listening. |
| `debug(true)` | Prints readings and state over USB. |

## Pairing

This is how pairing will work once OTA bot supports it:

1. Open the pairing window on OTA bot.
2. Hold BOOT on the node for 1.5 seconds. Press it only after the board has started:
   holding BOOT during reset enters upload mode.
3. Check the name on OTA bot and accept it.

The node saves that OTA bot and finds it again after a restart. To move the node to
another OTA bot, pair it again; if nobody answers within 30 seconds, the old pairing stays.

The encryption key travels in clear during those 30 seconds, so pair at home. It is
then stored unencrypted in the node's flash: anyone holding the board can read it.

## Wiring safety

- C3 pins accept **3.3 V at most**. A 5 V output, such as ECHO on an HC-SR04, needs a
  voltage divider.
- Avoid GPIO2, GPIO8 and GPIO9 for sensors, because they select the boot mode. GPIO18
  and GPIO19 are the USB port.
- Do not connect a node directly to a car's 12 V line. Use a suitable automotive
  converter, and never rely on Obbo for anything safety-related.

## Troubleshooting

| Message or symptom | What to do |
| :--- | :--- |
| `Obbo: start failed` | Check the name length and that nothing else in the sketch controls Wi-Fi. |
| `not paired` | Expected for now; see the status above. |
| `searching` | OTA bot is out of range, off, or its page is closed. The node tries all 13 channels in under three seconds. |
| `--` instead of a value | Your function returned `NAN`. Check the wiring and the read. |
| Nothing on the serial monitor | Enable **USB CDC On Boot** and upload again. |

## For contributors

`src/link_protocol.h` is a copy of `OTA-bot-Mochi/src/link/link_protocol.h`, because an
Arduino library cannot include files outside its folder. Edit the firmware file, then
copy it; `tests/obbo_test.cpp` fails when they differ. `src/obbo_core.h` holds the logic
that needs no hardware, and the same test covers it.

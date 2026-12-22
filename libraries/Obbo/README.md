# Obbo

Turns an ESP32-C3 mini into a wireless sensor for [OTA bot](https://github.com/camiu01/OTA-Bot-Mochi).

```cpp
#include <Obbo.h>
Obbo node("CHIP");
void setup() {
	node.add(LinkKind::Temperature, [] { return temperatureRead(); });
	node.begin();
}
void loop() { node.poll(); }
```

OTA bot cannot pair with nodes yet. Read the
[full guide](https://github.com/camiu01/OTA-Bot-Mochi/blob/main/docs/OBBO.md) for the
current status, units, pairing and wiring limits.

License: GPL-3.0-or-later.

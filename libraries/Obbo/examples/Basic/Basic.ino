/**
 * @file Basic.ino
 * @brief Smallest node: the chip's own temperature, so no sensor or wiring is needed.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <Obbo.h>

Obbo node("CHIP");	// Up to 12 characters.

void setup() {
	Serial.begin(115200);
	node.add(LinkKind::Temperature, [] { return temperatureRead(); });
	node.debug(true);	// Print the readings over USB; remove it when everything works.
	if (!node.begin()) { Serial.println("Obbo: start failed"); }
}

void loop() { node.poll(); }

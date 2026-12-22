/**
 * @file Distance.ino
 * @brief HC-SR04 distance and a battery voltage, sent five times per second.
 * @details A 5 V HC-SR04 needs a divider on ECHO: C3 pins accept 3.3 V at most.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <Obbo.h>

constexpr uint8_t TRIG = 5, ECHO = 6, BATTERY = 3;
constexpr float DIVIDER = 2;	// Two equal resistors halve the battery voltage.

Obbo node("PARKING");

/** @brief Distance in meters, or NAN without an echo within about 4 m. */
float distance() {
	digitalWrite(TRIG, HIGH); delayMicroseconds(10); digitalWrite(TRIG, LOW);
	const uint32_t us = pulseIn(ECHO, HIGH, 25000);
	return us ? us * 0.0001715f : NAN;	// Half of 343 m/s.
}

void setup() {
	Serial.begin(115200);
	pinMode(TRIG, OUTPUT); pinMode(ECHO, INPUT);
	node.add(LinkKind::Distance, distance);
	node.add(LinkKind::Voltage, [] { return analogReadMilliVolts(BATTERY) * DIVIDER / 1000; });
	node.debug(true);
	if (!node.begin(200)) { Serial.println("Obbo: start failed"); }
}

void loop() { node.poll(); }

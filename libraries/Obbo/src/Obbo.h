/**
 * @file Obbo.h
 * @brief Wireless sensor node for OTA bot: add readings, call begin() once and poll() in loop().
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "obbo_core.h"
#include <Arduino.h>

class Obbo {
public:
	/** @brief Describe the node. @param name 1-12 ASCII characters shown on OTA bot. @param button Pairing button to ground; GPIO9 is BOOT on C3 boards. */
	explicit Obbo(const char *name, uint8_t button = 9) : label(name), pin(button) {}
	/** @brief Add a reading before begin(). @param kind Kind and unit. @param read Function returning the value, or NAN. @return False when eight are already present. */
	bool add(LinkKind kind, SensorRead read) { return list.add(kind, read); }
	/** @brief Start the radio and load the saved pairing. @param interval_ms Time between readings, at least 100. @return False on a bad name or radio error. */
	bool begin(uint32_t interval_ms = 1000);
	/** @brief Service the radio, button and readings. Call it often; do not block loop() for long. */
	void poll();
	/** @brief Is an OTA bot saved? */
	bool paired() const { return saved; }
	/** @brief Is the paired OTA bot in range and listening? */
	bool connected() const { return saved && !pairing && search.found(); }
	/** @brief Open the 30-second pairing window; holding the button for 1.5 s does the same. */
	void pair();
	/** @brief Print readings and state to USB at each interval. @param on Enabled. */
	void debug(bool on) { verbose = on; }

private:
	const char *label;
	uint8_t pin;
	SensorList list;
	ChannelSearch search;
	LinkPair identity;	/**< Name and key; the key is never printed. */
	uint8_t owner[6] = {};
	bool saved = false, pairing = false, verbose = false, started = false, pressed = false;
	uint32_t interval = 1000, sent_at = 0, pair_at = 0, offered_at = 0, pressed_at = 0, sequence = 0;
	uint16_t session = 0;

	void load();
	bool trust();
	void finish_pairing(const uint8_t *mac);
	void receive(uint32_t now);
	void button(uint32_t now);
	void offer(uint32_t now);
	void report(uint32_t now);
	LinkHeader header();
};

/**
 * @file link_log.h
 * @brief Counters and recent events of the sensor radio, kept in RAM for the USB command `link`.
 * @details Holds no address, key or reading. Main task only, except the atomics written by the Wi-Fi callback.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <atomic>
#include <stdint.h>

namespace link_log {
/** @brief What changed. Lost and Back carry the node number. */
enum class Kind : uint8_t { Started, Failed, Stopped, Lost, Back, Channel, Wifi, Obd };
/** @brief Radio conditions copied into each event. */
struct Radio { uint8_t channel = 0, wifi = 0, obd = 0; int8_t rssi = 0; };
struct Event { uint32_t at = 0, heard = 0, taken = 0; Kind kind = Kind::Stopped; uint8_t node = 0; Radio radio; };

struct State {
	static constexpr uint8_t CAPACITY = 24;
	std::atomic<uint32_t> heard{0}, full{0};	/**< Frames from the radio, and frames lost to a full queue. */
	std::atomic<int8_t> rssi{0};
	uint32_t hello = 0, hello_failed = 0;
	int hello_error = 0;	/**< Last esp_now_send() error. */
	bool running = false;
	Radio radio;
	Event events[CAPACITY];
	uint8_t next = 0, count = 0;

	/** @brief Remember an event, dropping the oldest. @param kind Kind. @param now Time. @param taken Accepted packets so far. @param node Node, from 1. */
	void add(Kind kind, uint32_t now, uint32_t taken, uint8_t node = 0) {
		Event &e = events[next];
		e.at = now; e.heard = heard.load(); e.taken = taken; e.kind = kind; e.node = node; e.radio = radio;
		next = uint8_t((next + 1) % CAPACITY);
		if (count < CAPACITY) { ++count; }
	}
	/** @brief Oldest-first access. @param i Index below count. @return Event. */
	const Event &event(uint8_t i) const { return events[(next + CAPACITY - count + i) % CAPACITY]; }
	/** @brief Record each condition that changed. @param seen Conditions now. @param now Time. @param taken Accepted packets. */
	void observe(const Radio &seen, uint32_t now, uint32_t taken) {
		const Radio old = radio;
		radio = seen;
		if (seen.channel != old.channel) { add(Kind::Channel, now, taken); }
		if (seen.wifi != old.wifi) { add(Kind::Wifi, now, taken); }
		if (seen.obd != old.obd) { add(Kind::Obd, now, taken); }
	}
};
/** @brief Shared state. @return State. */
inline State &state() { static State value; return value; }
/** @brief Event name for USB. @param kind Kind. @return Name. */
inline const char *name(Kind kind) {
	static const char *const names[] = {"started", "start-failed", "stopped", "lost", "back", "channel", "wifi", "obd"};
	return names[uint8_t(kind)];
}
}

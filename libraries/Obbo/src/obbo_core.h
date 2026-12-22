/**
 * @file obbo_core.h
 * @brief Readings and channel search of a sensor node; no Arduino headers, so the host tests cover it.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "link_protocol.h"

/** @brief Returns one value in the unit of its kind, or NAN when it is not available. */
using SensorRead = float (*)();

/** @brief Convert to thousandths. @param value Reading. @return LINK_NO_READING for NAN, infinity or a value that does not fit. */
inline int32_t sensor_milli(float value) {
	const double milli = double(value) * 1000;
	if (!isfinite(value) || milli > 2147483000.0 || milli < -2147483000.0) { return LINK_NO_READING; }
	return int32_t(lround(milli));
}

/** @brief Fixed list of readings, sent in the order they were added. */
class SensorList {
	LinkKind kinds[LINK_MAX_READINGS] = {};
	SensorRead reads[LINK_MAX_READINGS] = {};
	uint8_t count = 0;

public:
	/** @brief Register one reading. @param kind Kind, which also fixes the unit. @param read Function to call. @return False when full or null. */
	bool add(LinkKind kind, SensorRead read) {
		if (!read || count >= LINK_MAX_READINGS) { return false; }
		kinds[count] = kind; reads[count++] = read;
		return true;
	}
	/** @brief Call every reading once. @return Values ready to send. */
	LinkSensors collect() const {
		LinkSensors v; v.count = count;
		for (uint8_t i = 0; i < count; ++i) { v.reading[i].kind = kinds[i]; v.reading[i].milli = sensor_milli(reads[i]()); }
		return v;
	}
};

/** @brief Finds the channel of OTA bot, trusting the channel written in its packets and not the one it was heard on. */
class ChannelSearch {
	uint8_t current = 1;
	bool locked = false;
	uint32_t heard_at = 0, hopped_at = 0;

public:
	static constexpr uint32_t LOST_MS = 3000, DWELL_MS = 200;
	static constexpr uint8_t CHANNELS = 13;
	/** @brief Channel the radio should use. */
	uint8_t channel() const { return current; }
	/** @brief Was OTA bot heard recently? */
	bool found() const { return locked; }
	/** @brief Handle a packet from OTA bot. @param now Time. @param said Channel written in the packet. @return Radio must change channel. */
	bool heard(uint32_t now, uint8_t said) {
		if (!said || said > CHANNELS) { return false; }
		const bool moved = said != current;
		current = said; locked = true; heard_at = now;
		return moved;
	}
	/** @brief Advance the search. @param now Time. @return Radio must change channel. */
	bool poll(uint32_t now) {
		if (locked) {
			if (uint32_t(now - heard_at) < LOST_MS) { return false; }
			locked = false; hopped_at = now;	// Stay one more dwell on the last good channel.
			return false;
		}
		if (uint32_t(now - hopped_at) < DWELL_MS) { return false; }
		hopped_at = now; current = uint8_t(current % CHANNELS + 1);
		return true;
	}
};

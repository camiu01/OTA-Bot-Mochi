/**
 * @file battery_history.h
 * @brief RAM-only battery history (4 h at 5 min) and a discharge-rate runtime estimate.
 * @details The estimate is a straight line over the current discharge segment. It needs
 * 30 minutes and a 2-point drop, and resets on charging or any rise. It inherits every
 * uncertainty of the displayed percentage (see battery.cpp).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>

/** @brief Fixed sample ring plus the current discharge segment. */
struct BatteryHistory {
	static constexpr uint8_t CAPACITY = 48;
	static constexpr uint32_t INTERVAL_MS = 300000;
	static constexpr uint32_t MIN_SEGMENT_MS = 1800000;
	static constexpr uint8_t MIN_DROP = 2;
	uint8_t samples[CAPACITY] = {};
	uint8_t count = 0, next = 0;
	uint32_t sampled_at = 0;
	uint8_t start_percent = 0, latest_percent = 0;
	uint32_t start_ms = 0, latest_ms = 0;
	bool discharging = false;

	/** @brief Fold one trusted reading; values above 100 are ignored. @param now Milliseconds. @param percent 0..100. @param charging Stable charging state. */
	void update(uint32_t now, uint8_t percent, bool charging) {
		if (percent > 100) { return; }
		if (!count || uint32_t(now - sampled_at) >= INTERVAL_MS) {
			samples[next] = percent;
			next = uint8_t((next + 1) % CAPACITY);
			if (count < CAPACITY) { ++count; }
			sampled_at = now;
		}
		if (charging || !discharging || percent > latest_percent) {
			start_percent = percent; start_ms = now;
		}
		discharging = !charging;
		latest_percent = percent; latest_ms = now;
	}
	/** @brief Oldest-first sample. @param index Below count. @return Percent. */
	uint8_t at(uint8_t index) const { return samples[(next + CAPACITY - count + index) % CAPACITY]; }
	/** @brief Discharge rate. @return Tenths of a percent per hour, or 0 while unknown. */
	uint16_t drain_tenths_per_hour() const {
		uint32_t elapsed = latest_ms - start_ms;
		if (!discharging || elapsed < MIN_SEGMENT_MS || start_percent < latest_percent + MIN_DROP) { return 0; }
		uint64_t rate = uint64_t(start_percent - latest_percent) * 36000000ull / elapsed;
		return rate > 65535 ? 65535 : uint16_t(rate ? rate : 1);
	}
	/** @brief Remaining runtime at the current rate. @return Minutes, or 0 while unknown. */
	uint16_t minutes_left() const {
		uint16_t rate = drain_tenths_per_hour();
		if (!rate) { return 0; }
		uint32_t minutes = uint32_t(latest_percent) * 600 / rate;
		return minutes > 65535 ? 65535 : uint16_t(minutes);
	}
};

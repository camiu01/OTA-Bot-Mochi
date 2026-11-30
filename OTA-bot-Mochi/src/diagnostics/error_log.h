/**
 * @file error_log.h
 * @brief Bounded error ring shared by the main task, persisted by error_log.cpp at most once a minute.
 * @details Entries hold only a code, the boot number and seconds since boot: never phone
 * content, URLs or credentials. Recording is main-task only; callbacks must not call add().
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>

namespace error_log {
/** @brief Stored codes; values are persisted, so append new codes only. */
enum class Code : uint8_t { None, ResetPanic, ResetWatchdog, ResetBrownout, WeatherFailed, UpdateCheckFailed,
	ImuMissing, SettingsSaveFailed, ObdLost };

/** @brief One recorded error. */
struct Entry {
	uint16_t boot = 0;		/**< Boot counter when recorded. */
	uint32_t seconds = 0;	/**< Seconds since that boot. */
	Code code = Code::None;	/**< What failed. */
};

/** @brief Fixed ring keeping the newest CAPACITY entries. */
struct Ring {
	static constexpr uint8_t CAPACITY = 8;
	Entry entries[CAPACITY] = {};
	uint8_t next = 0, count = 0;
	/** @brief Append, overwriting the oldest entry when full. @param entry New entry. */
	void add(const Entry &entry) {
		entries[next] = entry;
		next = uint8_t((next + 1) % CAPACITY);
		if (count < CAPACITY) { ++count; }
	}
	/** @brief Newest-first access. @param age 0 is the newest; must be below count. @return Entry. */
	const Entry &recent(uint8_t age) const { return entries[(next + CAPACITY - 1 - age) % CAPACITY]; }
};

/** @brief Shared state; `dirty` asks error_log_poll() to persist. */
struct State {
	Ring ring;
	uint16_t boot = 0;
	bool dirty = false;
};

/** @brief Process-wide state, header-only so host builds need no storage. @return State. */
inline State &state() { static State value; return value; }

/** @brief Record one error on the main task. @param code What failed. @param now_ms millis(). */
inline void add(Code code, uint32_t now_ms) {
	state().ring.add(Entry{state().boot, now_ms / 1000, code});
	state().dirty = true;
}

/** @brief Forget every entry; persisted by the next poll. */
inline void clear() { state().ring = Ring{}; state().dirty = true; }

/** @brief Stable English name for USB output and the device label. @param code Code. @return Name. */
inline const char *name(Code code) {
	switch (code) {
		case Code::ResetPanic: return "panic";
		case Code::ResetWatchdog: return "watchdog";
		case Code::ResetBrownout: return "brownout";
		case Code::WeatherFailed: return "weather";
		case Code::UpdateCheckFailed: return "update-check";
		case Code::ImuMissing: return "imu-missing";
		case Code::SettingsSaveFailed: return "settings-save";
		case Code::ObdLost: return "obd-lost";
		default: return "none";
	}
}

/** @brief Load the ring, bump the boot counter and record an abnormal reset. Device only. */
void begin();
/** @brief Persist pending changes at most once a minute. Device only. @param now_ms millis(). */
void poll(uint32_t now_ms);
}

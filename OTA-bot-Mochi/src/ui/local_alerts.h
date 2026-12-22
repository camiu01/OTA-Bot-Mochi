/**
 * @file local_alerts.h
 * @brief Pure policies for on-device alerts (low battery, new firmware, alarm, sit reminder) and daily stats.
 * @details Every policy is main-task only and returns true once per event; local_alerts.cpp
 * turns events into local notifications and sounds. The alarm minute is the only persisted
 * value (NVS namespace `mochi-alarm`, written only by an explicit USB command).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <Preferences.h>
#include <stdint.h>
#include <string.h>
#include "../update/release_check.h"

namespace local_alerts {
/** @brief Fires once at or below 15 % while not charging; rearms at 20 % or on charging. */
struct LowBattery {
	static constexpr uint8_t LOW_PERCENT = 15, REARM_PERCENT = 20;
	bool armed = true;
	bool saver = false;	/**< Power saver active: dimmer screen and slower frames. */
	/** @brief Fold one reading. @param percent 0..100 or above for unknown. @param charging Stable charging. @return New low-battery event. */
	bool update(uint8_t percent, bool charging) {
		if (percent > 100 || charging) { armed = true; saver = false; return false; }
		saver = percent <= LOW_PERCENT;
		if (percent >= REARM_PERCENT) { armed = true; return false; }
		if (!saver || !armed) { return false; }
		armed = false; return true;
	}
};

/** @brief Fires once per newer tag seen in this boot. */
struct ReleaseNotice {
	char seen[sizeof(release_check::State::tag)] = {};
	/** @brief Fold the release-check state. @param state Current state. @return New-version event. */
	bool update(const release_check::State &state) {
		if (state.status != release_check::Status::Available || !state.tag[0] || strcmp(seen, state.tag) == 0) { return false; }
		memcpy(seen, state.tag, sizeof(seen)); return true;
	}
};

/** @brief Daily alarm at a minute of the day; fires once per day while the clock is valid. */
struct Alarm {
	static constexpr int16_t OFF = -1;
	int16_t minute = OFF;	/**< 0..1439, or OFF. */
	int16_t fired_day = -1;
	/** @brief Fold the clock. @param clock_ok Synced time. @param hour 0..23. @param min 0..59. @param day Day of year. @return Alarm event. */
	bool update(bool clock_ok, uint8_t hour, uint8_t min, int16_t day) {
		if (!clock_ok || minute == OFF || hour * 60 + min != minute || fired_day == day) { return false; }
		fired_day = day; return true;
	}
	static constexpr int16_t STEP = 15, DEFAULT_MINUTE = 7 * 60;
	static constexpr uint32_t SAVE_DELAY_MS = 3000;
	int16_t last_on = DEFAULT_MINUTE;	/**< Time restored when turned back on. */
	bool pending = false;			/**< Touch edit waiting for its delayed NVS write. */
	uint32_t changed_at = 0;
	/** @brief Touch edit: move by whole 15-minute steps, wrapping around midnight; turns the alarm on. @param steps Signed steps. @param now Milliseconds. */
	void adjust(int8_t steps, uint32_t now) {
		int16_t base = minute == OFF ? last_on : minute;
		int16_t next = int16_t(((base / STEP + steps) % (1440 / STEP) + 1440 / STEP) % (1440 / STEP) * STEP);
		minute = last_on = next; fired_day = -1; pending = true; changed_at = now;
	}
	/** @brief Touch edit: switch off, or back on at the last time. @param now Milliseconds. */
	void toggle(uint32_t now) {
		if (minute == OFF) { minute = last_on; fired_day = -1; } else { last_on = minute; minute = OFF; }
		pending = true; changed_at = now;
	}
	/** @brief A touch edit has settled and should be written. @param now Milliseconds. @return Write now. */
	bool save_due(uint32_t now) const { return pending && uint32_t(now - changed_at) >= SAVE_DELAY_MS; }
};

/** @brief "Stand up" after 60 minutes of interaction with no 15-minute pause. */
struct SitReminder {
	static constexpr uint32_t SESSION_MS = 3600000, PAUSE_MS = 900000;
	bool active = false;
	uint32_t started = 0, last = 0;
	/** @brief Fold activity. @param now Milliseconds. @param activity Touch this loop. @return Reminder event. */
	bool update(uint32_t now, bool activity) {
		if (active && uint32_t(now - last) >= PAUSE_MS) { active = false; }
		if (!activity) { return false; }
		if (!active) { active = true; started = now; }
		last = now;
		if (uint32_t(now - started) < SESSION_MS) { return false; }
		started = now; return true;
	}
};

/** @brief OTA bot dozes after half an hour without phone link and without touch; any touch or link wakes it. */
struct Doze {
	static constexpr uint32_t AFTER_MS = 1800000;
	static constexpr uint8_t BRIGHTNESS = 5;	/**< Brightness cap while dozing, percent. */
	bool asleep = false;
	uint32_t quiet_since = 0;
	/** @brief Fold one sample. @param now Milliseconds. @param awake Touch or phone link this sample. @return Changed state. */
	bool update(uint32_t now, bool awake) {
		if (awake) { quiet_since = now; }
		const bool next = !awake && uint32_t(now - quiet_since) >= AFTER_MS;
		if (next == asleep) { return false; }
		asleep = next;
		return true;
	}
};

/** @brief Counters for the current day; reset when the day of year changes. */
struct DailyStats {
	int16_t day = -1;
	uint16_t notifications = 0, active_minutes = 0;
	uint32_t seen_notifications = 0, minute_mark = 0;
	bool touched = false, primed = false;
	/** @brief Fold one loop. @param now Milliseconds. @param today Day of year, or -1 without a clock. @param total Lifetime notification counter. @param activity Touch this loop. */
	void update(uint32_t now, int16_t today, uint32_t total, bool activity) {
		if (today >= 0 && today != day) { day = today; notifications = active_minutes = 0; }
		if (!primed) { primed = true; seen_notifications = total; minute_mark = now; }
		if (total != seen_notifications) {
			uint32_t added = total - seen_notifications;
			seen_notifications = total;
			if (added < 1000) { notifications = uint16_t(notifications + added); }
		}
		touched = touched || activity;
		if (uint32_t(now - minute_mark) >= 60000) {
			minute_mark = now;
			if (touched && active_minutes < 1440) { ++active_minutes; }
			touched = false;
		}
	}
};

/** @brief Shared state read by diagnostics and USB. */
struct State {
	LowBattery battery;
	ReleaseNotice release;
	Alarm alarm;
	SitReminder sit;
	Doze doze;
	DailyStats stats;
};

/** @brief Process-wide state. @return State. */
inline State &state() { static State value; return value; }

/** @brief Load the saved alarm minute; invalid records mean off. */
inline void alarm_load() {
	Preferences storage;
	int16_t minute = Alarm::OFF;
	if (storage.begin("mochi-alarm", true)) {
		if (storage.getBytesLength("minute") == sizeof(minute)) { storage.getBytes("minute", &minute, sizeof(minute)); }
		storage.end();
	}
	state().alarm.minute = minute >= 0 && minute < 1440 ? minute : Alarm::OFF;
	if (state().alarm.minute != Alarm::OFF) { state().alarm.last_on = minute; }
}

/** @brief Set and persist the alarm (explicit user command only). @param minute 0..1439 or OFF. @return Saved. */
inline bool alarm_set(int16_t minute) {
	if (minute != Alarm::OFF && (minute < 0 || minute >= 1440)) { return false; }
	state().alarm.minute = minute; state().alarm.fired_day = -1; state().alarm.pending = false;
	if (minute != Alarm::OFF) { state().alarm.last_on = minute; }
	Preferences storage;
	if (!storage.begin("mochi-alarm", false)) { return false; }
	bool ok = storage.putBytes("minute", &minute, sizeof(minute)) == sizeof(minute);
	storage.end();
	return ok;
}

/** @brief Main-task glue: post alerts and apply the power saver. Device only.
 * @param now Milliseconds. @param clock_ok Synced clock. @param hour Hour. @param minute Minute. @param day Day of year. @param activity Touch this loop. */
void poll(uint32_t now, bool clock_ok, uint8_t hour, uint8_t minute, int16_t day, bool activity);
}

/**
 * @file status_web.h
 * @brief Read-only JSON for the settings page: battery history, error log, release check, alarm and today's stats.
 * @details Contains no credentials, SSIDs, phone content or addresses.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <Arduino.h>
#include "../diagnostics/error_log.h"
#include "../power/battery.h"
#include "../power/charging.h"
#include "../ui/local_alerts.h"
#include "release_check.h"

namespace status_web {
/** @brief Battery fields and the oldest-first sample array. @return JSON members without braces. */
inline String battery() {
	const BatteryHistory &history = battery_history();
	uint8_t percent = battery_percent();
	String json = String("\"battery\":") + (percent > 100 ? String("null") : String(percent)) +
		",\"charging\":" + (charging_active() ? "true" : "false") +
		",\"saver\":" + (local_alerts::state().battery.saver ? "true" : "false") +
		",\"drainTenthsPerHour\":" + String(history.drain_tenths_per_hour()) +
		",\"minutesLeft\":" + String(history.minutes_left()) + ",\"samples\":[";
	for (uint8_t i = 0; i < history.count; ++i) { json += String(i ? "," : "") + String(history.at(i)); }
	return json + "]";
}

/** @brief Error ring newest first. @return JSON member without braces. */
inline String errors() {
	const auto &state = error_log::state();
	String json = String("\"boot\":") + String(state.boot) + ",\"errors\":[";
	for (uint8_t age = 0; age < state.ring.count; ++age) {
		const auto &entry = state.ring.recent(age);
		json += String(age ? "," : "") + "{\"boot\":" + String(entry.boot) + ",\"seconds\":" +
			String(entry.seconds) + ",\"code\":\"" + error_log::name(entry.code) + "\"}";
	}
	return json + "]";
}

/** @brief Complete status object. @return JSON. */
inline String json() {
	static const char *names[] = {"unchecked", "checking", "current", "available", "failed"};
	const auto &release = release_check::state();
	const auto &alerts = local_alerts::state();
	return String("{") + battery() + "," + errors() +
		",\"firmware\":\"" OTABOT_FIRMWARE_VERSION "\",\"release\":\"" + names[uint8_t(release.status)] +
		"\",\"latest\":\"" + release.tag + "\",\"alarmMinute\":" + String(alerts.alarm.minute) +
		",\"notificationsToday\":" + String(alerts.stats.notifications) +
		",\"activeMinutesToday\":" + String(alerts.stats.active_minutes) + "}";
}
}

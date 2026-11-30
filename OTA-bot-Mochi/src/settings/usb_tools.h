/**
 * @file usb_tools.h
 * @brief USB helpers for the alarm, today's stats and settings backup/restore.
 * @details `export` prints the saved-format profile as hex; `import <hex>` decodes it with
 * the same validation as NVS (all supported versions) and changes RAM only, like `set`.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "settings_model.h"
#include "../ui/local_alerts.h"

namespace usb_tools {
/** @brief Parse "HH:MM" or "off". @param text Lowercase token. @param minute Output minute of day or OFF. @return Valid. */
inline bool parse_alarm(const char *text, int16_t &minute) {
	if (strcmp(text, "off") == 0) { minute = local_alerts::Alarm::OFF; return true; }
	unsigned hour = 0, min = 0;
	char tail = 0;
	if (strlen(text) != 5 || text[2] != ':' || sscanf(text, "%2u:%2u%c", &hour, &min, &tail) != 2) { return false; }
	if (hour > 23 || min > 59) { return false; }
	minute = int16_t(hour * 60 + min); return true;
}

/** @brief Decode "import <hex>" into a validated profile. @param line Lowercase command line. @param out Profile. @return True for a complete, valid record. */
inline bool parse_import(const char *line, CompanionSettings &out) {
	static constexpr char prefix[] = "import ";
	if (strncmp(line, prefix, sizeof(prefix) - 1) != 0) { return false; }
	const char *hex = line + sizeof(prefix) - 1;
	size_t length = strlen(hex);
	if (length % 2 || length / 2 > SETTINGS_BYTES || !length) { return false; }
	uint8_t bytes[SETTINGS_BYTES] = {};
	for (size_t i = 0; i < length / 2; ++i) {
		unsigned value = 0;
		if (!isxdigit((unsigned char)hex[i * 2]) || !isxdigit((unsigned char)hex[i * 2 + 1]) ||
			sscanf(hex + i * 2, "%2x", &value) != 1) { return false; }
		bytes[i] = uint8_t(value);
	}
	CompanionSettings decoded = out;
	if (!settings_decode(bytes, length / 2, decoded)) { return false; }
	out = decoded; return true;
}

/** @brief Print the profile in the saved format as one hex line. @param profile Profile. */
inline void print_export(const CompanionSettings &profile) {
	uint8_t bytes[SETTINGS_BYTES];
	settings_encode(profile, bytes);
	Serial.printf("import ");
	for (uint8_t byte : bytes) { Serial.printf("%02x", unsigned(byte)); }
	Serial.printf("\n");
}

/** @brief Print the alarm and today's counters. */
inline void print_stats() {
	const auto &state = local_alerts::state();
	if (state.alarm.minute < 0) { Serial.println("alarm=off"); }
	else { Serial.printf("alarm=%02d:%02d\n", state.alarm.minute / 60, state.alarm.minute % 60); }
	Serial.printf("today: notifications=%u active-minutes=%u power-saver=%s\n", unsigned(state.stats.notifications),
		unsigned(state.stats.active_minutes), state.battery.saver ? "on" : "off");
}
}

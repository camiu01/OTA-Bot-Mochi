/**
 * @file diagnostics_history_test.cpp
 * @brief Verify the error ring, battery history estimate and release-tag comparison.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/diagnostics/error_log.h"
#include "../OTA-bot-Mochi/src/power/battery_history.h"
#include "../OTA-bot-Mochi/src/update/release_check.h"
#include "../OTA-bot-Mochi/src/ui/local_alerts.h"
#include "../OTA-bot-Mochi/src/settings/usb_tools.h"
#include "../OTA-bot-Mochi/src/ui/header_battery.h"
#include <cassert>
#include <cstring>

/** @brief Newest-first order and overwrite of the oldest entry. */
static void error_ring() {
	error_log::state().boot = 3;
	error_log::add(error_log::Code::ResetPanic, 0);
	error_log::add(error_log::Code::WeatherFailed, 65000);
	assert(error_log::state().dirty && error_log::state().ring.count == 2);
	assert(error_log::state().ring.recent(0).code == error_log::Code::WeatherFailed);
	assert(error_log::state().ring.recent(0).seconds == 65 && error_log::state().ring.recent(0).boot == 3);
	for (uint8_t i = 0; i < 10; ++i) { error_log::add(error_log::Code::UpdateCheckFailed, i * 1000u); }
	assert(error_log::state().ring.count == error_log::Ring::CAPACITY);
	assert(error_log::state().ring.recent(0).seconds == 9 && error_log::state().ring.recent(7).seconds == 2);
	error_log::clear();
	assert(!error_log::state().ring.count && strcmp(error_log::name(error_log::Code::ResetBrownout), "brownout") == 0);
}

/** @brief Sampling cadence, ring order and a 4 %/h straight-line estimate. */
static void battery_ring() {
	BatteryHistory history;
	history.update(0, 255, false);
	assert(!history.count);
	history.update(0, 80, false);
	history.update(60000, 80, false);
	assert(history.count == 1 && !history.drain_tenths_per_hour());
	uint32_t now = 0;
	for (uint8_t step = 1; step <= 12; ++step) {
		now = step * BatteryHistory::INTERVAL_MS;
		history.update(now, uint8_t(80 - step / 3), false);
	}
	assert(history.count == 13 && history.at(0) == 80 && history.at(12) == 76);
	assert(history.drain_tenths_per_hour() == 40 && history.minutes_left() == 1140);
	history.update(now + 1000, 76, true);
	assert(!history.drain_tenths_per_hour() && !history.minutes_left());
	history.update(now + 2000, 77, false);
	assert(!history.drain_tenths_per_hour());
	for (uint16_t i = 0; i < 60; ++i) { history.update(now + 3000 + i * BatteryHistory::INTERVAL_MS, 50, false); }
	assert(history.count == BatteryHistory::CAPACITY && history.at(BatteryHistory::CAPACITY - 1) == 50);
}

/** @brief Tag parsing from the redirect and strict newer-than comparison. */
static void release_tags() {
	char tag[24];
	assert(release_check::tag_from_location("https://github.com/camiu01/OTA-Bot-Mochi/releases/tag/v1.9.0", tag, sizeof(tag)));
	assert(strcmp(tag, "v1.9.0") == 0);
	assert(!release_check::tag_from_location("https://github.com/camiu01/OTA-Bot-Mochi/releases", tag, sizeof(tag)));
	assert(!release_check::tag_from_location("https://x/releases/tag/v1<script>", tag, sizeof(tag)));
	assert(!release_check::tag_from_location("https://x/releases/tag/v1.2.3-very-long-prerelease-name", tag, sizeof(tag)));
	assert(release_check::newer("v1.9.0", "1.8.0") && release_check::newer("v2", "1.8.0"));
	assert(release_check::newer("v1.8.1", "1.8.0") && release_check::newer("v1.10.0", "1.9.9"));
	assert(!release_check::newer("v1.8.0", "1.8.0") && !release_check::newer("v.1.1.0", "1.8.0"));
	assert(!release_check::newer("latest", "1.8.0") && !release_check::newer(nullptr, "1.8.0"));
}

/** @brief Low battery fires once, saver follows the threshold, charging rearms. */
static void low_battery() {
	local_alerts::LowBattery policy;
	assert(!policy.update(255, false) && !policy.update(40, false) && !policy.saver);
	assert(policy.update(15, false) && policy.saver);
	assert(!policy.update(14, false) && !policy.update(18, false) && policy.saver == false);
	assert(!policy.update(15, false) && policy.saver);
	assert(!policy.update(10, true) && !policy.saver && policy.update(12, false));
}

/** @brief Release notice, alarm, sit reminder and day counters. */
static void alerts() {
	local_alerts::ReleaseNotice notice;
	release_check::State release;
	assert(!notice.update(release));
	release.status = release_check::Status::Available; strcpy(release.tag, "v9.0.0");
	assert(notice.update(release) && !notice.update(release));
	strcpy(release.tag, "v9.1.0"); assert(notice.update(release));

	local_alerts::Alarm alarm;
	assert(!alarm.update(true, 7, 30, 10));
	alarm.minute = 7 * 60 + 30;
	assert(!alarm.update(false, 7, 30, 10) && !alarm.update(true, 7, 29, 10));
	assert(alarm.update(true, 7, 30, 10) && !alarm.update(true, 7, 30, 10) && alarm.update(true, 7, 30, 11));

	local_alerts::SitReminder sit;
	const uint32_t step = 600000;
	for (uint32_t t = 0; t < local_alerts::SitReminder::SESSION_MS; t += step) { assert(!sit.update(t, true)); }
	assert(sit.update(local_alerts::SitReminder::SESSION_MS, true));
	uint32_t later = local_alerts::SitReminder::SESSION_MS + local_alerts::SitReminder::PAUSE_MS + 1;
	assert(!sit.update(later, false) && !sit.active && !sit.update(later + 1, true));

	// Doze: thirty quiet minutes fall asleep once; a touch or link wakes at once.
	local_alerts::Doze doze;
	assert(!doze.update(0, true) && !doze.update(local_alerts::Doze::AFTER_MS - 1, false) && !doze.asleep);
	assert(doze.update(local_alerts::Doze::AFTER_MS, false) && doze.asleep && !doze.update(local_alerts::Doze::AFTER_MS + 5, false));
	assert(doze.update(local_alerts::Doze::AFTER_MS + 10, true) && !doze.asleep);

	local_alerts::DailyStats stats;
	stats.update(0, 5, 3, true);
	stats.update(60000, 5, 5, false);
	assert(stats.notifications == 2 && stats.active_minutes == 1);
	stats.update(120000, 6, 6, false);
	assert(stats.notifications == 1 && stats.active_minutes == 0);
}

/** @brief Alarm and import parsing, and an export/import round trip. */
static void usb_parsing() {
	int16_t minute = 0;
	assert(usb_tools::parse_alarm("07:30", minute) && minute == 450);
	assert(usb_tools::parse_alarm("off", minute) && minute == local_alerts::Alarm::OFF);
	assert(!usb_tools::parse_alarm("24:00", minute) && !usb_tools::parse_alarm("7:30", minute) && !usb_tools::parse_alarm("07:3x", minute));
	CompanionSettings original, copy;
	original.brightness = 42;
	uint8_t bytes[SETTINGS_BYTES]; settings_encode(original, bytes);
	char line[8 + SETTINGS_BYTES * 2] = "import ";
	for (uint8_t i = 0; i < SETTINGS_BYTES; ++i) { snprintf(line + 7 + i * 2, 3, "%02x", unsigned(bytes[i])); }
	assert(usb_tools::parse_import(line, copy) && copy.brightness == 42);
	line[20] = line[20] == '0' ? '1' : '0';
	CompanionSettings untouched;
	assert(!usb_tools::parse_import(line, untouched) && untouched.brightness == CompanionSettings{}.brightness);
	assert(!usb_tools::parse_import("import zz", untouched) && !usb_tools::parse_import("export", untouched));
}

/** @brief Header label alternation and touch alarm edits. */
static void header_and_alarm() {
	char text[8];
	header_battery::label(text, 255, false, 0, 0); assert(strcmp(text, "--%") == 0);
	header_battery::label(text, 73, false, 200, 0); assert(strcmp(text, "73%") == 0);
	header_battery::label(text, 73, false, 200, 4000); assert(strcmp(text, "~3H2") == 0);
	header_battery::label(text, 73, true, 200, 4000); assert(strcmp(text, "73%") == 0);
	header_battery::label(text, 9, false, 45, 4000); assert(strcmp(text, "~45M") == 0);
	header_battery::label(text, 99, false, 900, 4000); assert(strcmp(text, "~15H") == 0);
	header_battery::label(text, 50, false, 0, 4000); assert(strcmp(text, "50%") == 0);
	assert(header_battery::low(15, false) && !header_battery::low(15, true) && !header_battery::low(16, false));

	local_alerts::Alarm alarm;
	alarm.adjust(1, 100);
	assert(alarm.minute == 7 * 60 + 15 && alarm.pending && !alarm.save_due(3099) && alarm.save_due(3100));
	alarm.toggle(200); assert(alarm.minute == local_alerts::Alarm::OFF);
	alarm.toggle(300); assert(alarm.minute == 7 * 60 + 15);
	alarm.minute = 0; alarm.adjust(-1, 400); assert(alarm.minute == 23 * 60 + 45);
	alarm.adjust(1, 500); assert(alarm.minute == 0);
	alarm.minute = 7 * 60 + 32; alarm.adjust(1, 600); assert(alarm.minute == 7 * 60 + 45);
}

/** @brief Run all fixtures. @return Success. */
int main() {
	error_ring();
	battery_ring();
	release_tags();
	low_battery();
	alerts();
	usb_parsing();
	header_and_alarm();
	return 0;
}

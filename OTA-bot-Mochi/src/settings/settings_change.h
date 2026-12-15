/**
 * @file settings_change.h
 * @brief Value cycling for settings rows, and the hold that steps a row back.
 *
 * Private to settings_menu.cpp: it relies on that file's menu state (tab, first_row,
 * save_failed, slide state) and the grid header, included before this one.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

namespace {
/** @brief Cycle to the next bounded brightness preset. @param value Current. @param night Night range. @return Next. */
uint8_t next_brightness(uint8_t value, bool night) {
	static const uint8_t day[] = {5, 10, 20, 30, 50, 70, 90};
	static const uint8_t dark[] = {1, 3, 5, 8, 12, 20};
	const uint8_t *choices = night ? dark : day;
	uint8_t count = night ? 6 : 7;
	for (uint8_t i = 0; i < count; ++i) { if (choices[i] > value) { return choices[i]; } }
	return choices[0];
}

/** @brief Cycle a schedule endpoint without creating a zero-length interval. @param current Hour. @param other Other endpoint. @return Next hour. */
uint8_t next_hour(uint8_t current, uint8_t other) {
	uint8_t next = (current + 1) % 24;
	return next == other ? (next + 1) % 24 : next;
}
/** @brief Next value in a six-step cycle, wrapping; unknown values restart it. @param steps Ascending values. @param value Current. @return Next. */
uint8_t next_step(const uint8_t (&steps)[6], uint8_t value) {
	for (uint8_t step : steps) { if (step > value) { return step; } }
	return steps[0];
}
/** @brief Edit display comfort and schedule fields in RAM. @param p Candidate. @param index Row. */
void change_light(CompanionSettings &p, uint8_t index) {
	if (index == 0) { p.brightness = next_brightness(p.brightness, false); }
	if (index == 6) { p.night = !p.night; }
	if (index == 5) { p.night_brightness = next_brightness(p.night_brightness, true); }
	if (index == 1) {	// OFF -> 30 S -> 1 MIN -> 2 MIN -> 5 MIN -> OFF.
		if (!p.dim) { p.dim = true; p.dim_delay = 0; }
		else if (p.dim_delay + 1 < DIM_DELAYS) { ++p.dim_delay; }
		else { p.dim = false; p.dim_delay = 1; }
	}
	if (index == 2) { p.night_auto = !p.night_auto; }
	if (index == 3) { p.night_start = next_hour(p.night_start, p.night_end); }
	if (index == 4) { p.night_end = next_hour(p.night_end, p.night_start); }
	static const uint8_t alerts[] = {5, 10, 15, 30, 60, 120}, homes[] = {0, 15, 30, 60, 120, 240};
	if (index == 7) { p.alert_seconds = next_step(alerts, p.alert_seconds); }
	if (index == 8) { p.home_seconds = next_step(homes, p.home_seconds); }
}
/** @brief Format a schedule endpoint with room for the full parameter range. @param hour 24-hour value. @return HH:00. */
String schedule_hour(uint8_t hour) {
	char text[7]; snprintf(text, sizeof(text), "%02u:00", unsigned(hour));
	return String(text);
}

/** @brief Apply one row tap. @param index Row index. */
void change_row(uint8_t index) {
	CompanionSettings p = settings_get();
	if (tab == 0) {
		if (index == 0) { p.style = (p.style + 1) % EYE_STYLE_COUNT; }
		if (index == 1) { p.color = (p.color + 1) % 6; }
		if (index == 3) { p.ui_color = uint8_t((p.ui_color + 1) % 7); }
		if (index == 2) {
			uint8_t focus = uint8_t(p.mood / GRID_COLS);
			grid_open = true;
			filter_open = false;
			grid_first_row = focus > GRID_MAX_FIRST ? GRID_MAX_FIRST : focus;
			return;
		}
	} else if (tab == 1) {
		change_light(p, index);
	} else if (tab == 2) {
		if (index == 0) { p.animation = (p.animation + 1) % 3; }
		if (index == 1) { p.random_faces = !p.random_faces; }
		if (index == 2) { p.face_flow = (p.face_flow + 1) % FACE_FLOW_COUNT; }
		if (index == 3) { grid_open = filter_open = true; keep_one = false; grid_first_row = 0; return; }
		if (index == 4 || index == 5) {
			grid_open = favorites_open = true; favorites_edit = index == 5;
			filter_open = false; grid_first_row = 0; return;
		}
	} else if (tab == 3) {
		if (index == 0) { p.imu_faces = !p.imu_faces; }
		if (index == 1) { p.shake = !p.shake; }
		if (index == 2) { if (!eyes_imu_calibrate()) { imu_orientation().status = ImuCalibration::Failed; } return; }
		if (index == 3) { imu_orientation().enabled = !imu_orientation().enabled; return; }
		if (index == 4) { p.flipped = !p.flipped; }
	} else if (tab == TAB_SYSTEM) {
		if (index == SYS_LANGUAGE) { p.language = (p.language + 1) % 2; }
		if (AMOLED_MENU && index == SYS_FONT) { p.font = ui_font::next(p.font); }
		if (index == SYS_DASHBOARD) { p.dashboard = !p.dashboard; }
		if (index == SYS_ROUTE) { p.route_large = !p.route_large; }
		if (index == SYS_PHONE) { p.phone_ios = !p.phone_ios; }
	} else if (tab == TAB_DRIVE) {
		if (index == 0) { p.obd_scan = !p.obd_scan; }
		if (index == 1) { p.obd_gauge = uint8_t((p.obd_gauge + 1) % OBD_GAUGES); }
		if (index == 2) { p.obd_rpm_max = uint8_t(p.obd_rpm_max >= 120 ? 30 : p.obd_rpm_max + 5); }
		uint8_t *slots[] = {&p.obd_slot1, &p.obd_slot2, &p.obd_slot3, &p.obd_slot4};
		if (index >= 3 && index < 7) { uint8_t &slot = *slots[index - 3]; slot = uint8_t((slot + 1) % OBD_SLOT_CHOICES); }
		if (index == 7) { p.lean_swap = !p.lean_swap; }
	} else if (sound_options) {
		if (index == 0) { p.sound_faces = !p.sound_faces; }
		if (index == 1) { p.sound_timer = !p.sound_timer; }
		if (index == 2) { p.sound_alerts = !p.sound_alerts; }
		if (index == 3) { p.sound_ambient = !p.sound_ambient; }
		if (index == 4) { p.sound_charging = !p.sound_charging; }
	} else {
		if (index == 0) { p.sound = !p.sound; }
		if (index == 1) { p.sound_level = p.sound_level < 5 ? 5 : (p.sound_level >= 30 ? 5 : (p.sound_level >= 25 ? 30 : p.sound_level + 5)); }
		if (index == 2) { p.sound_night_mute = !p.sound_night_mute; }
#if MOCHI_HAS_SD_AUDIO
		if (index == 3) { p.sound_sd = !p.sound_sd; }
#endif
		if (index == SOUND_OPTIONS_ROW) { sound_options = true; first_row = 0; return; }
		if (index == SOUND_TEST_ROW) { sound_request(SoundCue::Test, millis()); return; }
	}
	settings_update(p);
	save_failed = false;
}
}

/**
 * @brief Step a light or drive row back to its previous value by cycling forward to the predecessor.
 * @param x Held X (unused: rows span the width).
 * @param y Held Y.
 * @return True if a value changed.
 */
bool settings_menu_hold(int16_t x, int16_t y) {
	(void)x;
	if (grid_open || diagnostics_open || (tab != TAB_LIGHT && tab != TAB_DRIVE)) { return false; }
	const int16_t design = int16_t(int32_t(y) * 100 / ui_scale());
	if (design < 90 || design >= 90 + 3 * 44) { return false; }
	const uint8_t index = uint8_t(first_row + (design - 90) / 44);
	const CompanionSettings start = settings_get();
	uint8_t origin[SETTINGS_BYTES], before[SETTINGS_BYTES], after[SETTINGS_BYTES];
	settings_encode(start, origin);
	for (uint8_t step = 0; step < 40; ++step) {
		const CompanionSettings previous = settings_get();
		settings_encode(previous, before);
		change_row(index);
		settings_encode(settings_get(), after);
		if (memcmp(after, origin, sizeof(after)) == 0) { settings_update(previous); save_failed = false; return true; }
		if (memcmp(after, before, sizeof(after)) == 0) { break; }
	}
	settings_update(start);
	return false;
}

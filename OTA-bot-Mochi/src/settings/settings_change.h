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
/** @brief Edit display comfort and schedule toggles in RAM. @param p Candidate. @param index Row. */
void change_light(CompanionSettings &p, uint8_t index) {
	if (index == 6) { p.night = !p.night; }
	if (index == 2) { p.night_auto = !p.night_auto; }
}
/** @brief Open the slider, list or color picker of a row that has one. @param index Row. @return Editor opened. */
bool edit_row(uint8_t index) {
	if (tab == TAB_LOOK) {
		static const Text colors[] = {Text::EyesLabel, Text::ColorLabel, Text::Count, Text::UiColorLabel, Text::TextColor, Text::CardColor};
		return index < 6 && value_editor::begin(colors[index]);
	}
	if (tab == TAB_AUDIO) { return !sound_options && index == 1 && value_editor::begin(Text::Level); }
	if (tab == TAB_LIGHT) {
		static const Text rows[] = {Text::DayLevel, Text::IdleDim, Text::Count, Text::NightStart, Text::NightEnd,
			Text::NightLevel, Text::Count, Text::AlertSeconds, Text::HomeSeconds};
		return index < 9 && value_editor::begin(rows[index]);
	}
	static const Text drive[] = {Text::ObdGauge, Text::ObdRpmMax, Text::ObdSlot1, Text::ObdSlot2, Text::ObdSlot3, Text::ObdSlot4};
	return tab == TAB_DRIVE && index >= 2 && index < 8 && value_editor::begin(drive[index - 2]);
}

/** @brief Apply one row tap. @param index Row index. */
void change_row(uint8_t index) {
	if (edit_row(index)) { return; }
	CompanionSettings p = settings_get();
	if (tab == 0) {
		if (index == 2) {
			uint8_t focus = uint8_t(p.mood / GRID_COLS);
			grid_open = true;
			filter_open = false;
			grid_first_row = focus > GRID_MAX_FIRST ? GRID_MAX_FIRST : focus;
			return;
		}
	} else if (tab == 1) {
		if (index == 9) { quick_page::begin(); return; }
		if (index == 10) { standby().enter(millis()); return; }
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
		if (index == 2) { calibration_page::begin(); return; }
		if (index == 3) { imu_orientation().enabled = !imu_orientation().enabled; return; }
		if (index == 4) { p.flipped = !p.flipped; }
	} else if (tab == TAB_SYSTEM) {
		if (index == SYS_LANGUAGE) { p.language = (p.language + 1) % 2; }
		if (AMOLED_MENU && index == SYS_FONT) { p.font = ui_font::next(p.font); }
		if (index == SYS_DASHBOARD) { p.dashboard = !p.dashboard; }
		if (index == SYS_ROUTE) { p.route_large = !p.route_large; }
		if (index == SYS_PHONE) { p.phone_ios = !p.phone_ios; }
	} else if (tab == TAB_DRIVE) {
		if (index == 0) { dash_page::begin(); return; }
		if (index == 9) { dash_page::next_record(); return; }
		if (index == 1) { p.obd_scan = !p.obd_scan; }
		if (index == 8) { p.lean_swap = !p.lean_swap; }
	} else if (sound_options) {
		if (index == 0) { p.sound_faces = !p.sound_faces; }
		if (index == 1) { p.sound_timer = !p.sound_timer; }
		if (index == 2) { p.sound_alerts = !p.sound_alerts; }
		if (index == 3) { p.sound_ambient = !p.sound_ambient; }
		if (index == 4) { p.sound_charging = !p.sound_charging; }
	} else {
		if (index == 0) { p.sound = !p.sound; }
		if (index == 2) { p.talk = uint8_t((p.talk + 1) % TALK_LEVELS); }
		if (index == 3) { p.talk_car = !p.talk_car; }
		if (index == 4) { p.sound_night_mute = !p.sound_night_mute; }
#if OTABOT_HAS_SD_AUDIO
		if (index == 5) { p.sound_sd = !p.sound_sd; }
#endif
		if (index == SOUND_OPTIONS_ROW) { sound_options = true; first_row = 0; return; }
		if (index == SOUND_TEST_ROW) { sound_request(SoundCue::Test, millis()); return; }
	}
	settings_update(p);
	save_failed = false;
}
}

/**
 * @brief Explain the held row in plain words.
 * @param x Held X (unused: rows span the width).
 * @param y Held Y.
 * @return True when the explanation opened.
 */
bool settings_menu_hold(int16_t x, int16_t y) {
	(void)x;
	if (grid_open || diagnostics_open || sections_open || painted_tab != tab || painted_first != first_row) { return false; }
	const int16_t design = int16_t(int32_t(y) * 100 / ui_scale());
	if (design < 90 || design >= 90 + 3 * 44) { return false; }
	const uint8_t visible = uint8_t((design - 90) / 44);
	if (first_row + visible >= row_count()) { return false; }
	help_row = visible;
	return settings_help::find(painted_labels[visible].c_str()) != nullptr || (help_row = NO_ROW, false);
}

/**
 * @file diagnostics_view.h
 * @brief Read-only, paged device diagnostics using existing scaled settings geometry.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../ui/ui_font.h"
#include "device_status.h"
#include "../ui/ui_theme.h"
#include "../ui/i18n.h"
#include "../ui/ui_state.h"
#include "../settings/settings.h"
#include "../eyes/eyes_api.h"
#include "../sound/sound.h"
#include "../power/battery.h"
#include "../power/charging.h"
#include "../update/release_check.h"
#include "error_log.h"
#include "../ui/local_alerts.h"
#include "../../pin_config.h"

namespace diagnostics_view {
inline constexpr uint8_t ROWS = 17;
/** @brief Row whose card also carries the battery sparkline. */
inline constexpr uint8_t DRAIN_ROW = 12;

/** @brief Describe the last worker observation, never implying a card probe when disabled. @return Localized state. */
inline const char *sd_label() {
#if !OTABOT_HAS_SD_AUDIO
	return tr(Text::DiagUnsupported);
#else
	if (!settings_get().sound_sd) { return tr(Text::Off); }
	switch (device_status::sd.load()) {
		case device_status::SdState::Ready: return tr(Text::DiagReady);
		case device_status::SdState::Missing: return tr(Text::DiagMissing);
		case device_status::SdState::Error: return tr(Text::Failed);
		default: return tr(Text::DiagUnchecked);
	}
#endif
}

/** @brief Percent plus remaining runtime, or charging, never a guess without data. @return Bounded value. */
inline String battery_value() {
	uint8_t percent = battery_percent();
	if (percent > 100) { return "--"; }
	String text = String(percent) + "%";
	if (charging_active()) { return text + " " + tr(Text::DiagCharging); }
	if (local_alerts::state().battery.saver) { text += String(" ") + tr(Text::DiagSaver); }
	uint16_t minutes = battery_history().minutes_left();
	if (minutes) { text += String(" ~") + String(minutes / 60) + "H" + String(minutes % 60 / 10) + String(minutes % 10); }
	return text;
}

/** @brief Drain rate, e.g. "-2.5%/H". @return Bounded value. */
inline String drain_value() {
	uint16_t rate = battery_history().drain_tenths_per_hour();
	return rate ? String("-") + String(rate / 10) + "." + String(rate % 10) + "%/H" : String("--");
}

/** @brief Count and newest code of the error ring. @return Bounded value. */
inline String errors_value() {
	const auto &ring = error_log::state().ring;
	if (!ring.count) { return tr(Text::DiagNone); }
	char newest[16] = {};
	const char *name = error_log::name(ring.recent(0).code);
	for (size_t i = 0; i + 1 < sizeof(newest) && name[i]; ++i) { newest[i] = char(toupper((unsigned char)name[i])); }
	return String(ring.count) + " " + newest;
}

/** @brief Running version plus the release-check outcome. @return Bounded value. */
inline String firmware_value() {
	const auto &state = release_check::state();
	String text = String(OTABOT_FIRMWARE_VERSION) + " ";
	switch (state.status) {
		case release_check::Status::Available: return text + tr(Text::DiagNewVersion) + " " + state.tag;
		case release_check::Status::Current: return text + tr(Text::DiagUpToDate);
		case release_check::Status::Failed: return text + tr(Text::Failed);
		default: return text + tr(Text::DiagUnchecked);
	}
}

/** @brief Alarm time as HH:MM, or OFF. @return Bounded value. */
inline String alarm_value() {
	int16_t minute = local_alerts::state().alarm.minute;
	if (minute < 0) { return tr(Text::Off); }
	char text[8];
	snprintf(text, sizeof(text), "%02d:%02d", minute / 60, minute % 60);
	return text;
}

/** @brief Bars for the 5-minute samples, oldest left, inside one card. @param gfx Canvas. @param y Card top in reference pixels. */
inline void sparkline(Arduino_GFX *gfx, int16_t y) {
	const BatteryHistory &history = battery_history();
	const int16_t left = ui_s(120), width = ui_s(96), base = ui_s(y + 35), height = ui_s(26);
	gfx->drawFastHLine(left, base, width, UI_LINE);
	for (uint8_t i = 0; i < history.count; ++i) {
		int16_t x = int16_t(left + width - (history.count - i) * width / BatteryHistory::CAPACITY);
		int16_t bar = int16_t(int32_t(history.at(i)) * height / 100);
		if (bar) { gfx->drawFastVLine(x, int16_t(base - bar), bar, UI_ACCENT); }
	}
}

/** @brief Format one live value without including phone content or network credentials. @param index Row. @param state Platform snapshot. @param connected BLE link. @return Bounded value. */
inline String value(uint8_t index, const device_status::Snapshot &state, bool connected) {
	switch (index) {
		case 0: return OTABOT_BOARD_NAME;
		case 1: return tr(connected ? Text::Connected : Text::Offline);
		case 2: return state.measured ? tr(state.wifi ? Text::Connected : Text::Offline) : "--";
		case 3: return tr(eyes_imu_ready() ? Text::ImuReady : Text::ImuMissing);
		case 4: return sd_label();
		case 5: {
			static const Text states[] = {Text::Off, Text::NightMute, Text::DiagArmed, Text::DiagReady, Text::Failed};
			return tr(states[uint8_t(sound_status())]);
		}
		case 6: return state.measured ? String(state.heap / 1024) + " KiB" : "--";
		case 7: return state.measured ? String(state.minimum_heap / 1024) + " KiB" : "--";
		case 8: return state.measured ? String(state.psram / 1024) + " KiB" : "--";
		case 9: return String(state.uptime / 3600000) + "h " + String(state.uptime / 60000 % 60) + "m";
		case 10: return state.reset;
		case 11: return battery_value();
		case DRAIN_ROW: return drain_value();
		case 13: return errors_value();
		case 14: return firmware_value();
		case 15: return String(local_alerts::state().stats.notifications) + " / " + String(local_alerts::state().stats.active_minutes);
		case 16: return alarm_value();
		default: return "--";
	}
}

/** @brief Draw three read-only rows and a full-width return target. @param gfx Canvas. @param first First row. */
inline void draw(Arduino_GFX *gfx, uint8_t first) {
	static const Text labels[] = {Text::DiagBoard, Text::DiagPhone, Text::DiagWifi,
		Text::DiagImu, Text::DiagSd, Text::Sound, Text::DiagHeap, Text::DiagMinimum,
		Text::DiagPsram, Text::DiagUptime, Text::DiagReset, Text::DiagBattery, Text::DiagDrain,
		Text::DiagErrors, Text::DiagFirmware, Text::DiagToday, Text::DiagAlarm};
	static_assert(sizeof(labels) / sizeof(labels[0]) == ROWS, "One label per diagnostics row");
	const auto state = device_status::snapshot();
	const bool connected = ui_snapshot().connected;
	ui_box(gfx, ui_s(2), ui_s(52), ui_s(236), ui_s(36), UI_CARD, true);
	ui_label(gfx, tr(Text::Diagnostics), ui_s(14), ui_s(60), ui_s(212), 1, UI_ACCENT);
	ui_label(gfx, String(first + 1) + "-" + String(first + 3) + "/" + String(ROWS), ui_s(14), ui_s(75), ui_s(212), 1, UI_MUTED);
	for (uint8_t slot = 0; slot < 3 && first + slot < ROWS; ++slot) {
		uint8_t index = first + slot;
		int16_t y = 90 + slot * 44;
		ui_card(gfx, y, 40);
		ui_font::label(gfx, tr(labels[index]), ui_s(24), ui_s(y + 5), ui_s(192), 1, UI_MUTED, UI_CARD);
		const bool graph = index == DRAIN_ROW;
		ui_font::label(gfx, value(index, state, connected), ui_s(24), ui_s(y + 23), ui_s(graph ? 92 : 192), 1, UI_TEXT, UI_CARD);
		if (graph) { sparkline(gfx, y); }
	}
	gfx->fillRoundRect(ui_s(232), ui_s(92), ui_s(3), ui_s(128), ui_s(1), UI_LINE);
	gfx->fillRect(ui_s(232), ui_s(92 + first * 88 / (ROWS - 3)), ui_s(3), ui_s(40), UI_ACCENT);
	const int16_t band_bottom = (int16_t(LCD_HEIGHT - 4) > ui_s(280)) ? int16_t(LCD_HEIGHT - 4) : ui_s(280);
	ui_button(gfx, ui_s(2), ui_s(224), ui_s(236), int16_t(band_bottom - ui_s(224)), tr(Text::Back));
}
}

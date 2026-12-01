/**
 * @file context_alarm.h
 * @brief Alarm row under BIG CLOCK: [-] ALARM HH:MM [+]; the centre toggles, the sides move 15 minutes.
 * @details Edits change RAM at once and reach NVS 3 s after the last tap (local_alerts::poll).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdio.h>
#include "ui_theme.h"
#include "i18n.h"
#include "local_alerts.h"

namespace context_alarm {
/** @brief Row geometry in design pixels. */
constexpr int16_t TOP = 220, HEIGHT = 34, SIDE = 56, GAP = 4, LEFT = 6, WIDTH = 228;

/** @brief Centre label, e.g. "ALARM 07:30" or "ALARM OFF". @return Label. */
inline String label() {
	int16_t minute = local_alerts::state().alarm.minute;
	if (minute < 0) { return String(tr(Text::AlarmTitle)) + " " + tr(Text::AlarmOff); }
	char time[8];
	snprintf(time, sizeof(time), "%02d:%02d", minute / 60, minute % 60);
	return String(tr(Text::AlarmTitle)) + " " + time;
}

/** @brief Draw the row. @param gfx Canvas. */
inline void draw(Arduino_GFX *gfx) {
	const bool on = local_alerts::state().alarm.minute >= 0;
	ui_button(gfx, ui_s(LEFT), ui_s(TOP), ui_s(SIDE), ui_s(HEIGHT), "-");
	ui_button(gfx, ui_s(LEFT + SIDE + GAP), ui_s(TOP), ui_s(WIDTH - 2 * (SIDE + GAP)), ui_s(HEIGHT), label(), on);
	ui_button(gfx, ui_s(LEFT + WIDTH - SIDE), ui_s(TOP), ui_s(SIDE), ui_s(HEIGHT), "+");
}

/** @brief Handle one tap. @param x Pixel X. @param y Pixel Y. @param now Milliseconds. @return Changed. */
inline bool tap(int16_t x, int16_t y, uint32_t now) {
	if (y < ui_s(TOP) || y >= ui_s(TOP + HEIGHT)) { return false; }
	auto &alarm = local_alerts::state().alarm;
	if (x < ui_s(LEFT + SIDE)) { alarm.adjust(-1, now); }
	else if (x >= ui_s(LEFT + WIDTH - SIDE)) { alarm.adjust(1, now); }
	else { alarm.toggle(now); }
	return true;
}
}

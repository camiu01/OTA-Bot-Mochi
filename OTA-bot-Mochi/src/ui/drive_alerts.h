/**
 * @file drive_alerts.h
 * @brief Banner over the Drive page title: engine hot, low battery, break reminder,
 * or the estimated fuel rate on the OBD page; a new OBD link turns car mode on.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdio.h>
#include "screens.h"
#include "ui_theme.h"
#include "ui_font.h"
#include "i18n.h"
#include "../vehicle/drive_assist.h"

namespace drive_alerts {
/** @brief Shared policy state across Drive pages. */
inline DriveAssist &assist() { static DriveAssist value; return value; }
/** @brief A banner is painted over the header and must be cleared by a full repaint. */
inline bool &shown() { static bool value = false; return value; }

/**
 * @brief Update the policies and paint the most urgent banner.
 * @param gfx Canvas. @param page Visible Drive page. @param now Milliseconds.
 */
inline void draw(Arduino_GFX *gfx, UiPage page, uint32_t now) {
	const DriveAssist::Result r = assist().update(obd_snapshot(), now);
	if (r.link_started) { screens_car_mode = true; }	// Connecting the dongle means driving.
	char text[48] = {};
	uint16_t fill = UI_WARM;
	if (r.hot) { snprintf(text, sizeof(text), "%s %dC", tr(Text::EngineHot), int(r.coolant)); }
	else if (r.low_battery) { snprintf(text, sizeof(text), "%s %.1fV", tr(Text::CarBatteryLow), double(r.battery)); }
	else if (r.break_due) { snprintf(text, sizeof(text), "%s", tr(Text::DriveBreak)); fill = UI_ACCENT; }
	else if (page == UiPage::DriveObd && r.fuel_valid) {
		snprintf(text, sizeof(text), "~%.1f L/100KM", double(r.fuel_l100)); fill = UI_CARD;
	}
	if (!text[0]) {
		if (shown()) { shown() = false; screens_invalidate(); }
		return;
	}
	shown() = true;
	const int16_t y = ui_s(27), h = ui_s(22), room = LCD_WIDTH - ui_s(32);
	gfx->fillRoundRect(ui_s(8), y, LCD_WIDTH - ui_s(16), h, h / 2, fill);
	const String label = ui_font::fit(ui_ascii(text), room, 1);
	const int16_t width = ui_font::width(label, 1);
	ui_label(gfx, label, (LCD_WIDTH - width) / 2, y + (h - ui_font::height(1)) / 2, room, 1, fill == UI_CARD ? UI_TEXT : UI_BG);
}
}

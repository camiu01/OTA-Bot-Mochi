/**
 * @file drive_home.h
 * @brief The Drive home page: chosen values, alerts and recording state.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "drive_record.h"

namespace drive_dash {
/** @brief Paint the chosen Drive home. @param gfx Canvas. @param watch Clock. @param data Phone snapshot. @param now Time. */
inline void draw(Arduino_GFX *gfx, ChronosESP32 &watch, const UiSnapshot &data, uint32_t now) {
	drive_alerts::draw(gfx, UiPage::Drive, now);
	const DashLayout &v = layout();
	drive_record::poll(watch, data, now);
	hero(gfx, v.slot[0], read(v.slot[0], watch, data, now), now);
	for (uint8_t i = 1; i < DASH_SLOTS; ++i) { tile(gfx, uint8_t(i - 1), v.slot[i], read(v.slot[i], watch, data, now), now); }
	ui_label(gfx, drive_record::hint(), ui_s(12), ui_s(240), ui_s(216), 1, UI_MUTED);
}
}

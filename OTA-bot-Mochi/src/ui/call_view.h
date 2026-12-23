/**
 * @file call_view.h
 * @brief Incoming-call page: who is calling, as the largest text.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "i18n.h"
#include "text_layout.h"
#include "ui_theme.h"

namespace call_view {
/** @brief Show the caller on up to two centered lines. @param gfx Canvas. @param name Caller, or the unknown label. */
inline void caller_name(Arduino_GFX *gfx, const String &name) {
	const int16_t room = LCD_WIDTH - ui_s(48);
	const TextLines lines = wrap_text(ui_ascii(name).c_str(), uint8_t(room / (6 * ui_text_size(2))), room, 2);
	if (lines.count < 2) { ui_center(gfx, lines.line[0], 168, 2, UI_TEXT); return; }
	ui_center(gfx, lines.line[0], 157, 2, UI_TEXT);
	ui_center(gfx, lines.count > 2 ? String(lines.line[1]) + "..." : String(lines.line[1]), 181, 2, UI_TEXT);
}

/** @brief Draw the call overlay without claiming on-device answering. @param gfx Canvas. @param caller Caller ID, may be empty. */
inline void draw(Arduino_GFX *gfx, const String &caller) {
	ui_card(gfx, 62, 152);
	gfx->drawCircle(ui_s(120), ui_s(98), ui_s(28), UI_LINE);
	gfx->fillCircle(ui_s(120), ui_s(98), ui_s(22), UI_WARM);
	ui_center(gfx, tr(Text::CallTag), 95, 1, UI_BG);
	ui_center(gfx, tr(Text::Incoming), 135, 1, UI_WARM);
	caller_name(gfx, caller.length() ? caller : String(tr(Text::UnknownCaller)));
	ui_center(gfx, tr(Text::AnswerPhone), 226, 1, UI_MUTED);
}
}

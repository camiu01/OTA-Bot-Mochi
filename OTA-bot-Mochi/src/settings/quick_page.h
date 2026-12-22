/**
 * @file quick_page.h
 * @brief Settings page that chooses the eight shortcuts of the quick panel.
 *
 * Tap a slot, then the shortcut to put there. A shortcut already shown elsewhere swaps
 * places, so the panel never shows one twice. The layout is stored at once in its own record.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "value_editor.h"
#include "../ui/quick_panel.h"

namespace quick_page {
constexpr int8_t SLOTS_VIEW = -1;
constexpr uint8_t ITEM_LAST = uint8_t(quick_panel::Item::Count) - 1;
struct State {
	bool open = false, failed = false;
	int8_t slot = SLOTS_VIEW;	/**< Slot being filled, or SLOTS_VIEW. */
	uint8_t first = 0;			/**< First shortcut row in view. */
};
/** @brief Session state. @return Shared state. */
inline State &state() { static State value; return value; }

/** @brief Open on the eight slots. */
inline void begin() { state() = State{}; state().open = true; quick_panel::load(); }

/** @brief Put a shortcut in a slot, swapping it with its old place, and store the layout. @param slot Slot. @param item Shortcut. */
inline void assign(uint8_t slot, quick_panel::Item item) {
	quick_panel::State &panel = quick_panel::state();
	for (uint8_t i = 0; i < quick_panel::SLOTS; ++i) { if (panel.slot[i] == item) { panel.slot[i] = panel.slot[slot]; } }
	panel.slot[slot] = item;
	state().failed = !quick_panel::save();
}

/** @brief Scroll the shortcut list. @param direction +1 down, -1 back. @return View changed. */
inline bool scroll(int8_t direction) {
	return state().slot != SLOTS_VIEW && value_editor::scroll_rows(state().first, value_editor::last_row(ITEM_LAST), direction);
}

/** @brief Process a released tap. @param x Pixel X. @param y Pixel Y. @return View changed. */
inline bool tap(int16_t x, int16_t y) {
	State &s = state();
	const int16_t dx = int16_t(int32_t(x) * 100 / ui_scale()), dy = int16_t(int32_t(y) * 100 / ui_scale());
	if (dy >= 224) {	// Back: shortcuts, then slots, then Settings.
		if (s.slot == SLOTS_VIEW) { s.open = false; } else { s.slot = SLOTS_VIEW; }
		return true;
	}
	const bool slots = s.slot == SLOTS_VIEW;
	const int16_t entry = value_editor::entry_at(dx, dy, slots ? 0 : s.first);
	if (entry < 0 || entry > (slots ? quick_panel::SLOTS - 1 : ITEM_LAST)) { return false; }
	if (slots) {
		const uint8_t row = uint8_t(uint8_t(quick_panel::state().slot[entry]) / 2), last = value_editor::last_row(ITEM_LAST);
		s.slot = int8_t(entry); s.first = row < last ? row : last;
	} else {
		assign(uint8_t(s.slot), quick_panel::Item(entry)); s.slot = SLOTS_VIEW;
	}
	return true;
}

/** @brief Paint the slots or the shortcut list. @param gfx Canvas. */
inline void draw(Arduino_GFX *gfx) {
	const State &s = state();
	const auto &panel = quick_panel::state().slot;
	gfx->fillRect(0, ui_s(52), LCD_WIDTH, int16_t(LCD_HEIGHT - ui_s(52)), UI_BG);
	const bool slots = s.slot == SLOTS_VIEW;
	ui_center(gfx, tr(s.failed ? Text::Failed : (slots ? Text::QuickPick : Text::QuickPut)), 58, 1, s.failed ? UI_WARM : UI_ACCENT);
	if (slots) {
		value_editor::draw_entries(gfx, quick_panel::SLOTS - 1, 0, -1, [&](uint8_t i) { return String(tr(quick_panel::label(panel[i]))); });
	} else {
		value_editor::draw_entries(gfx, ITEM_LAST, s.first, int16_t(panel[s.slot]),
			[](uint8_t i) { return String(tr(quick_panel::label(quick_panel::Item(i)))); });
	}
	value_editor::draw_footer(gfx, tr(slots ? Text::EditorDone : Text::Back));
}
}

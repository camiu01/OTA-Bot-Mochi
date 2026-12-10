/**
 * @file settings_rows.h
 * @brief Row, category pill and footer drawing of the settings menu.
 *
 * Private to settings_menu.cpp: it relies on that file's menu state (tab, first_row,
 * save_failed, slide state) and the grid header, included before this one.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../eyes/eye_shapes.h"

namespace {
/**
 * @brief Draw two tiny eyes in the selected style and eye color with the real eye renderer.
 * @param gfx Canvas. @param x Center X. @param y Center Y.
 */
void style_preview(Arduino_GFX *gfx, int16_t x, int16_t y) {
	const CompanionSettings &p = settings_get();
	// Width, height and corner radius per style, in design pixels, echoing each style's proportions.
	static const uint8_t w[] = {8, 7, 10, 9, 8, 8, 11, 9, 9, 11, 9}, h[] = {12, 13, 8, 10, 12, 12, 6, 9, 9, 4, 10};
	static const uint8_t r[] = {0, 3, 4, 0, 0, 0, 0, 1, 4, 2, 4};
	const uint8_t style = p.style < EYE_STYLE_COUNT ? p.style : 0;
	EyeConfig cfg{};
	cfg.style = EyeStyle(style); cfg.expression = NEUTRAL;
	cfg.bgColor = UI_CARD; cfg.fgColor = settings_color_rgb(p.color); cfg.pupilColor = UI_CARD; cfg.highlightColor = 0xFFFF;
	cfg.slant = style == TRAPEZ ? 2 : 0;
	const int16_t ew = ui_s(w[style]), eh = ui_s(h[style]), gap = ui_s(3);
	for (uint8_t i = 0; i < 2; ++i) {
		const EyeBox box = {int16_t(i ? x + gap / 2 : x - gap / 2 - ew), int16_t(y - eh / 2), ew, eh, ui_s(r[style]), i == 0};
		eye_body(gfx, cfg, box);
		eye_pupils(gfx, cfg, EyeState{}, box);
	}
}

/** @brief Draw a chevron using the current accent color. */
void chevron(Arduino_GFX *gfx, int16_t x, int16_t y, int16_t size, int8_t direction) {
	const int16_t tail = x - direction * size / 2;
	const int16_t tip = tail + direction * size;
	gfx->drawLine(tail, y - size, tip, y, UI_ACCENT);
	gfx->drawLine(tip, y, tail, y + size, UI_ACCENT);
}

/** @brief Center a label vertically and horizontally, reducing its size if needed. */
void centered_label(Arduino_GFX *gfx, const char *text, int16_t x, int16_t width,
	int16_t mid_y, uint16_t color, uint16_t background) {
	const String ascii = ui_ascii(text);
	const uint8_t size = ui_font::width(ascii, 2) <= width ? 2 : 1;
	const int16_t text_width = ui_font::width(ascii, size);
	const int16_t offset = text_width < width ? (width - text_width) / 2 : 0;
	ui_font::label(gfx, text, x + offset, mid_y - ui_font::height(size) / 2,
		width - offset, size, color, background);
}

/** @brief Draw a compact category pill on the AMOLED panel. */
void category_pill(Arduino_GFX *gfx, const char *label) {
	const int16_t y = ui_s(52), height = ui_s(36), mid = y + height / 2;
	gfx->fillRoundRect(ui_s(20), y, LCD_WIDTH - 2 * ui_s(20), height, height / 2, UI_CARD);
	chevron(gfx, ui_s(44), mid, ui_s(6), -1);
	chevron(gfx, LCD_WIDTH - ui_s(44), mid, ui_s(6), 1);
	const int16_t left = ui_s(72), width = LCD_WIDTH - 2 * left;
	if (!title_direction || slide_pending) { centered_label(gfx, label, left, width, mid, UI_ACCENT, UI_CARD); return; }
	const uint32_t half = SLIDE_MS / 2;
	const bool leaving = slide_elapsed < half;
	const uint32_t motion = leaving ? slide_elapsed : SLIDE_MS - slide_elapsed;
	const int16_t shift = int16_t(ui_s(12) * motion / half) * title_direction * (leaving ? -1 : 1);
	const uint16_t opacity = uint16_t((half - motion) * 256 / half);
	if (opacity) { centered_label(gfx, leaving ? tr_settings_tab(previous_tab) : label,
		left + shift, width, mid, ui_mix(UI_CARD, UI_ACCENT, opacity), UI_CARD); }
}

/** @brief Draw the footer shared by the visible tabs and expression grids. */
void save_band(Arduino_GFX *gfx, const char *right) {
	const int16_t top = ui_s(224), bottom = bottom_band_bottom(), mid = (top + bottom) / 2;
	gfx->fillRect(0, ui_s(222), LCD_WIDTH, int16_t(LCD_HEIGHT - ui_s(222)), UI_BG);
	const Text left = save_failed ? Text::Failed : (AMOLED_MENU || settings_dirty() ? Text::Save : Text::Saved);
	if (AMOLED_MENU) {
		const int16_t height = ui_s(44), side = ui_s(12), gap = ui_s(5);
		const int16_t width = LCD_WIDTH / 2 - gap - side;
		const int16_t right_x = LCD_WIDTH - side - width;
		// SAVE lights up only when there is something to save.
		const bool pending = settings_dirty() || save_failed;
		const uint16_t fill = pending ? (save_failed ? UI_WARM : UI_ACCENT) : UI_CARD;
		gfx->fillRoundRect(side, mid - height / 2, width, height, height / 2, fill);
		gfx->fillRoundRect(right_x, mid - height / 2, width, height, height / 2, UI_LINE);
		centered_label(gfx, tr(pending ? left : Text::Saved), side + ui_s(6), width - 2 * ui_s(6), mid,
			pending ? UI_BG : UI_MUTED, fill);
		centered_label(gfx, right, right_x + ui_s(6), width - 2 * ui_s(6), mid, UI_TEXT, UI_LINE);
		return;
	}
	ui_button(gfx, ui_s(2), top, ui_s(116), bottom - top, tr(left), settings_dirty() || save_failed);
	ui_button(gfx, ui_s(122), top, ui_s(116), bottom - top, right);
}

/** @brief Fit a setting label and right-aligned value on one line with a trailing chevron. */
void row_inline(Arduino_GFX *gfx, uint8_t index, int16_t y, const char *label, const String &value) {
	const int16_t left = ui_s(48), right = LCD_WIDTH - ui_s(33);
	const int16_t unit = ui_font::active() ? 1 : 6 * ui_text_size(1);
	const int16_t mid = y + ui_s(44) / 2, top = mid - ui_font::height(1) / 2;
	const int16_t travel = ui_s(6);
	const int16_t units = (right - left - ui_s(6) - travel) / unit;
	// Rows that only open a screen show the chevron alone, leaving the label the full width.
	const String next = std::strcmp(value.c_str(), tr(Text::Open)) == 0 ? String() : ui_ascii(value);
	int16_t value_units = units - ui_font::width(ui_ascii(label), 1) / unit;
	if (value_units < units / 3) { value_units = units / 3; }
	const bool sliding = !slide_pending && sliding_row == index &&
		std::strcmp(previous_value.c_str(), value.c_str()) != 0;
	const String old = sliding ? ui_font::fit(ui_ascii(previous_value), value_units * unit, 1) : String();
	const String current = ui_font::fit(next, value_units * unit, 1);
	const int16_t old_width = ui_font::width(old, 1), new_width = ui_font::width(current, 1);
	const int16_t largest = old_width > new_width ? old_width : new_width;
	ui_font::label(gfx, label, left, top, units * unit - largest, 1, UI_TEXT, UI_CARD);
	const uint32_t half = SLIDE_MS / 2;
	const bool leaving = sliding && slide_elapsed < half;
	const int16_t width = leaving ? old_width : new_width;
	const uint32_t motion = leaving ? slide_elapsed : (sliding ? SLIDE_MS - slide_elapsed : 0);
	const uint16_t opacity = uint16_t((half - motion) * 256 / half);
	const int16_t shift = int16_t(travel * motion / half) * (leaving ? -1 : 1);
	if (opacity) { ui_font::label(gfx, leaving ? old : current, right - width + shift, top, width, 1,
		ui_mix(UI_CARD, UI_ACCENT, opacity), UI_CARD); }
	chevron(gfx, LCD_WIDTH - ui_s(23), mid, ui_s(4), 1);
	painted_values[index - first_row] = value;
}

/** @brief Draw one editable row. @param gfx Canvas. @param index Row. @param label Field. @param value Choice. */
void row(Arduino_GFX *gfx, uint8_t index, const char *label, const String &value) {
	if (index < first_row || index >= first_row + 3) { return; }
	int16_t design_y = int16_t(90 + (index - first_row) * 44);
	int16_t y = ui_s(design_y);
	const int16_t side = ui_s(12), gutter = ui_s(4);
	const int16_t bottom = ui_s(design_y + 44);
	gfx->fillRoundRect(side, y + gutter / 2, LCD_WIDTH - 2 * side,
		bottom - y - gutter, ui_s(14), UI_CARD);
	if (tab == TAB_LOOK && index == 0) { style_preview(gfx, ui_s(32), y + ui_s(22)); }
	else { settings_icons::draw(gfx, settings_icons::pick(tab, label), ui_s(32), y + ui_s(22), ui_s(7), UI_ACCENT, UI_CARD); }
	const bool on = value == tr(Text::On), off = value == tr(Text::Off);
	if (AMOLED_MENU || (!on && !off)) { row_inline(gfx, index, y, label, value); return; }
	// Toggle rows show a single-line label and a switch instead of a yes/no word.
	const int16_t mid = y + ui_s(22), sw = ui_s(34), sh = ui_s(18);
	const int16_t sx = LCD_WIDTH - ui_s(24) - sw, sy = mid - sh / 2;
	ui_label(gfx, label, ui_s(48), mid - ui_font::height(1) / 2, sx - ui_s(54), 1, UI_TEXT);
	gfx->fillRoundRect(sx, sy, sw, sh, sh / 2, on ? UI_ACCENT : UI_LINE);
	gfx->fillCircle(on ? sx + sw - sh / 2 : sx + sh / 2, mid, sh / 2 - ui_s(3), on ? UI_BG : UI_MUTED);
	painted_values[index - first_row] = value;
}
}

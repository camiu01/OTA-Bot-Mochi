/**
 * @file settings_sections.h
 * @brief Section picker of the settings menu: tap the section title to jump to any of the seven sections.
 *
 * Private to settings_menu.cpp: it relies on that file's tab, previous_tab, first_row,
 * sound_options, TAB_COUNT and bottom_band_bottom(), declared before this header is included.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

namespace {
bool sections_open = false;

/** @brief Section cell geometry in design pixels: two columns, four rows. */
constexpr int16_t SECTION_Y0 = 54, SECTION_ROW = 38, SECTION_H = 34, SECTION_W = 113;

/** @brief Left edge of a section cell. @param i Section. @return Design X. */
int16_t section_x(uint8_t i) { return i % 2 ? 121 : 6; }
/** @brief Top edge of a section cell. @param i Section. @return Design Y. */
int16_t section_y(uint8_t i) { return int16_t(SECTION_Y0 + (i / 2) * SECTION_ROW); }

/** @brief Draw all sections, the current one filled, and a full-width back button. @param gfx Canvas. */
void sections_draw(Arduino_GFX *gfx) {
	for (uint8_t i = 0; i < TAB_COUNT; ++i) {
		ui_button(gfx, ui_s(section_x(i)), ui_s(section_y(i)), ui_s(SECTION_W), ui_s(SECTION_H), tr_settings_tab(i), i == tab);
	}
	settings_help::paragraph(gfx, tr(Text::HelpHint), 208, 1);
	ui_button(gfx, ui_s(2), ui_s(224), ui_s(236), int16_t(bottom_band_bottom() - ui_s(224)), tr(Text::Back));
}

/** @brief Pick a section or close. @param x Pixel X. @param y Pixel Y. @return Something changed. */
bool sections_tap(int16_t x, int16_t y) {
	if (y >= ui_s(224) && y < bottom_band_bottom()) { sections_open = false; return true; }
	for (uint8_t i = 0; i < TAB_COUNT; ++i) {
		const int16_t left = ui_s(section_x(i)), top = ui_s(section_y(i));
		if (x < left || x >= left + ui_s(SECTION_W) || y < top || y >= top + ui_s(SECTION_H)) { continue; }
		previous_tab = tab; tab = i; sound_options = false; first_row = 0; sections_open = false;
		return true;
	}
	return false;
}

/** @brief Small down chevron under the section title, so the title reads as tappable. @param gfx Canvas. */
void sections_hint(Arduino_GFX *gfx) {
	// The AMOLED pill has room under the title; the compact LCD title keeps its 1/7 counter, so go beside it.
	const int16_t x = AMOLED_MENU ? LCD_WIDTH / 2 : ui_s(140), y = AMOLED_MENU ? ui_s(85) : ui_s(81);
	const int16_t w = ui_s(5), h = ui_s(3) < 2 ? 2 : ui_s(3);
	gfx->drawLine(x - w, y - h, x, y, UI_MUTED); gfx->drawLine(x, y, x + w, y - h, UI_MUTED);
}
}

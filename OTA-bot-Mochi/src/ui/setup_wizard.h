/**
 * @file setup_wizard.h
 * @brief First-boot guide: language, phone type, eye color, then a short gesture tip.
 * @details Runs only when no saved profile exists. Every choice is applied to RAM at once so
 * the next step already speaks the chosen language in the chosen color; DONE or SKIP saves,
 * so the guide never returns. Switching phone type needs a restart, like the menu setting.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "ui_theme.h"
#include "i18n.h"
#include "../settings/settings.h"
#include "../../pin_config.h"

namespace setup_wizard {
/** @brief Steps in order. */
enum Step : uint8_t { Language, Phone, Color, Tips, STEPS };
/** @brief Result of a tap. */
enum class Result : uint8_t { None, Changed, Finished };

/** @brief Guide state. */
struct State {
	bool active = false;
	uint8_t step = Language;
};
/** @brief Process-wide state. @return State. */
inline State &state() { static State value; return value; }

/** @brief Start on first boot only. @return Active. */
inline bool begin() { state() = State{}; state().active = settings_first_boot(); return state().active; }

/** @brief Apply one field to the RAM profile. @param edit Field writer. */
template <typename Edit> inline void apply(Edit edit) {
	CompanionSettings value = settings_get();
	edit(value);
	settings_update(value);
}

/** @brief Two large choice buttons in design pixels. @param gfx Canvas. @param a Left label. @param b Right label. @param chosen 0 or 1. */
inline void pair(Arduino_GFX *gfx, const char *a, const char *b, uint8_t chosen) {
	ui_button(gfx, ui_s(6), ui_s(110), ui_s(111), ui_s(70), a, chosen == 0);
	ui_button(gfx, ui_s(123), ui_s(110), ui_s(111), ui_s(70), b, chosen == 1);
}

/** @brief Six eye-color swatches in two rows. @param gfx Canvas. */
inline void swatches(Arduino_GFX *gfx) {
	for (uint8_t i = 0; i < 6; ++i) {
		int16_t x = ui_s(16 + (i % 3) * 72), y = ui_s(100 + (i / 3) * 52);
		if (settings_get().color == i) { gfx->fillRoundRect(x - 4, y - 4, ui_s(64) + 8, ui_s(44) + 8, ui_s(10), UI_TEXT); }
		gfx->fillRoundRect(x, y, ui_s(64), ui_s(44), ui_s(8), settings_color_rgb(i));
	}
}

/** @brief Draw the current step. @param gfx Canvas. */
inline void draw(Arduino_GFX *gfx) {
	static const Text titles[] = {Text::SetupLanguage, Text::SetupPhone, Text::SetupColor, Text::SetupReady};
	const State &s = state();
	gfx->fillScreen(UI_BG);
	ui_center(gfx, String(s.step + 1) + " / " + String(uint8_t(STEPS)), 20, 1, UI_MUTED);
	ui_center(gfx, tr(titles[s.step]), 44, 2, UI_TEXT);
	const CompanionSettings &p = settings_get();
	if (s.step == Language) { pair(gfx, "ENGLISH", "ITALIANO", p.language ? 1 : 0); }
	if (s.step == Phone) { pair(gfx, "ANDROID", "IPHONE", p.phone_ios ? 1 : 0); }
	if (s.step == Color) { swatches(gfx); }
	if (s.step == Tips) {
		ui_center(gfx, tr(Text::SetupTipSwipe), 100, 1, UI_TEXT);
		ui_center(gfx, tr(Text::SetupTipHold), 128, 1, UI_TEXT);
		ui_center(gfx, tr(Text::SetupTipWifi), 156, 1, UI_MUTED);
	}
	ui_button(gfx, ui_s(6), ui_s(212), ui_s(80), ui_s(44), tr(Text::SetupSkip));
	ui_button(gfx, ui_s(92), ui_s(212), ui_s(142), ui_s(44), tr(s.step == Tips ? Text::SetupDone : Text::SetupNext), true);
}

/** @brief Handle a choice tap on the current step. @param x Pixel X. @param y Pixel Y. @return Changed. */
inline bool choose(int16_t x, int16_t y) {
	const State &s = state();
	if ((s.step == Language || s.step == Phone) && y >= ui_s(110) && y < ui_s(180)) {
		const bool second = x >= LCD_WIDTH / 2;
		if (s.step == Language) { apply([second](CompanionSettings &v) { v.language = second ? 1 : 0; }); }
		else { apply([second](CompanionSettings &v) { v.phone_ios = second; }); }
		return true;
	}
	if (s.step == Color && y >= ui_s(96) && y < ui_s(200)) {
		uint8_t column = uint8_t(x * 3 / LCD_WIDTH), row = y >= ui_s(148) ? 1 : 0;
		uint8_t color = uint8_t(row * 3 + (column > 2 ? 2 : column));
		apply([color](CompanionSettings &v) { v.color = color; });
		return true;
	}
	return false;
}

/** @brief Handle one tap. @param x Pixel X. @param y Pixel Y. @return What happened. */
inline Result tap(int16_t x, int16_t y) {
	State &s = state();
	if (!s.active) { return Result::None; }
	if (y >= ui_s(212) && y < ui_s(256)) {
		if (x < ui_s(89) || s.step + 1 >= STEPS) { s.active = false; settings_save(); return Result::Finished; }
		++s.step; return Result::Changed;
	}
	return choose(x, y) ? Result::Changed : Result::None;
}
}

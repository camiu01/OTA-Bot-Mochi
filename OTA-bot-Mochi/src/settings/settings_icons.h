/**
 * @file settings_icons.h
 * @brief Small vector glyphs drawn at the left of each settings row.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <cstring>
#include "../ui/ui_theme.h"
#include "../ui/i18n.h"

namespace settings_icons {

/** @brief Available row glyphs. */
enum class Icon : uint8_t { Eye, Sun, Star, Tilt, Speaker, Car, Gear, Moon, Bell, Home, Dot, Globe, Phone, Arrow, Gauge };

/**
 * @brief Pick a glyph: a row-specific one when the label is known, otherwise the tab's own.
 * @param tab Settings tab (look, light, faces, motion, audio, drive, system).
 * @param label Translated row label, compared by content.
 * @return Glyph.
 */
inline Icon pick(uint8_t tab, const char *label) {
	struct Rule { Text text; Icon icon; };
	static const Rule rules[] = {
		{Text::NightManual, Icon::Moon}, {Text::Standby, Icon::Moon}, {Text::NightLevel, Icon::Moon}, {Text::NightAuto, Icon::Moon},
		{Text::NightStart, Icon::Moon}, {Text::NightEnd, Icon::Moon}, {Text::AlertSeconds, Icon::Bell},
		{Text::HomeSeconds, Icon::Home}, {Text::ColorLabel, Icon::Dot}, {Text::UiColorLabel, Icon::Dot}, {Text::Language, Icon::Globe},
		{Text::PhoneMode, Icon::Phone}, {Text::FirmwareUpdate, Icon::Arrow}, {Text::ObdGauge, Icon::Gauge},
		{Text::ObdRpmMax, Icon::Gauge}, {Text::TalkCar, Icon::Car},
	};
	for (const Rule &rule : rules) { if (std::strcmp(tr(rule.text), label) == 0) { return rule.icon; } }
	static const Icon tabs[] = {Icon::Eye, Icon::Sun, Icon::Star, Icon::Tilt, Icon::Speaker, Icon::Car, Icon::Gear};
	return tab < sizeof(tabs) / sizeof(tabs[0]) ? tabs[tab] : Icon::Gear;
}

/** @brief Draw rays or teeth around a center. @param g Canvas. @param x Center X. @param y Center Y. @param r0 Inner radius. @param r1 Outer radius. @param c Ink. */
inline void spokes(Arduino_GFX *g, int16_t x, int16_t y, int16_t r0, int16_t r1, uint16_t c) {
	static const int8_t dx[] = {10, 7, 0, -7, -10, -7, 0, 7}, dy[] = {0, 7, 10, 7, 0, -7, -10, -7};
	for (uint8_t i = 0; i < 8; ++i) {
		g->drawLine(x + dx[i] * r0 / 10, y + dy[i] * r0 / 10, x + dx[i] * r1 / 10, y + dy[i] * r1 / 10, c);
	}
}

/**
 * @brief Draw a glyph centered at (x, y) on a card background.
 * @param g Canvas. @param icon Glyph. @param x Center X. @param y Center Y. @param s Half size in pixels.
 * @param c Ink. @param bg Card color used to cut shapes.
 */
inline void draw(Arduino_GFX *g, Icon icon, int16_t x, int16_t y, int16_t s, uint16_t c, uint16_t bg) {
	switch (icon) {
	case Icon::Eye: g->fillEllipse(x, y, s, s * 3 / 5, c); g->fillCircle(x, y, s / 3, bg); break;
	case Icon::Sun: g->fillCircle(x, y, s / 2, c); spokes(g, x, y, s * 3 / 4, s, c); break;
	case Icon::Moon: g->fillCircle(x, y, s * 4 / 5, c); g->fillCircle(x + s / 2, y - s / 3, s * 3 / 4, bg); break;
	case Icon::Star: g->fillTriangle(x, y - s, x - s, y + s / 3, x + s, y + s / 3, c);
		g->fillTriangle(x, y + s / 3, x - s * 2 / 3, y + s, x + s * 2 / 3, y + s, c); break;
	case Icon::Tilt: g->fillRoundRect(x - s / 2, y - s, s, 2 * s, s / 3, c); g->fillRect(x - s / 4, y - s * 2 / 3, s / 2, s, bg); break;
	case Icon::Speaker: g->fillRect(x - s, y - s / 3, s / 2, s * 2 / 3, c);
		g->fillTriangle(x - s / 2, y, x + s / 4, y - s, x + s / 4, y + s, c);
		g->drawLine(x + s * 2 / 3, y - s / 2, x + s * 2 / 3, y + s / 2, c); break;
	case Icon::Car: g->fillRoundRect(x - s, y - s / 4, 2 * s, s * 3 / 4, s / 4, c);
		g->fillRoundRect(x - s / 2, y - s * 3 / 4, s, s / 2 + 1, s / 4, c);
		g->fillCircle(x - s / 2, y + s / 2, s / 4, bg); g->fillCircle(x + s / 2, y + s / 2, s / 4, bg); break;
	case Icon::Gear: spokes(g, x, y, s / 2, s, c); g->fillCircle(x, y, s * 2 / 3, c); g->fillCircle(x, y, s / 4, bg); break;
	case Icon::Bell: g->fillRoundRect(x - s * 2 / 3, y - s * 2 / 3, s * 4 / 3, s * 4 / 3, s / 2, c);
		g->fillRect(x - s, y + s / 3, 2 * s, s / 3, c); g->fillCircle(x, y + s * 5 / 6, s / 5 + 1, c); break;
	case Icon::Home: g->fillTriangle(x, y - s, x - s, y, x + s, y, c); g->fillRect(x - s * 2 / 3, y, s * 4 / 3, s, c);
		g->fillRect(x - s / 5, y + s / 3, s * 2 / 5, s * 2 / 3, bg); break;
	case Icon::Dot: g->fillCircle(x, y, s * 3 / 4, c); break;
	case Icon::Globe: g->drawCircle(x, y, s, c); g->drawLine(x, y - s, x, y + s, c); g->drawLine(x - s, y, x + s, y, c); break;
	case Icon::Phone: g->fillRoundRect(x - s / 2, y - s, s, 2 * s, s / 4, c); g->fillRect(x - s / 3, y - s * 2 / 3, s * 2 / 3, s, bg); break;
	case Icon::Arrow: g->fillTriangle(x, y + s, x - s * 2 / 3, y + s / 4, x + s * 2 / 3, y + s / 4, c);
		g->fillRect(x - s / 5, y - s, s * 2 / 5, s * 5 / 4, c); break;
	case Icon::Gauge: g->drawCircle(x, y, s, c); g->fillRect(x - s, y + s / 3, 2 * s + 1, s, bg);
		g->drawLine(x, y, x + s / 2, y - s * 2 / 3, c); g->fillCircle(x, y, s / 5 + 1, c); break;
	}
}

}

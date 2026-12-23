/**
 * @file tile_icons.h
 * @brief Small vector icons for desk, games and drive tiles, drawn from GFX primitives (no bitmaps).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <Arduino_GFX_Library.h>
#include "screens.h"

namespace tile_icons {
/** @brief Clock face with two hands. */
inline void clock(Arduino_GFX *g, int16_t x, int16_t y, int16_t r, uint16_t c) {
	g->drawCircle(x, y, r, c);
	g->drawLine(x, y, x, y - r * 2 / 3, c);
	g->drawLine(x, y, x + r / 2, y + r / 4, c);
}

/** @brief Glyph for one tile page; unknown pages draw nothing. @param g Canvas. @param page Tile destination. @param x Centre X. @param y Centre Y. @param s Box size in pixels. @param c Ink. */
inline void draw(Arduino_GFX *g, UiPage page, int16_t x, int16_t y, int16_t s, uint16_t c) {
	const int16_t r = s / 2, q = s / 4, d = s / 8 > 1 ? s / 8 : 1;
	switch (page) {
		case UiPage::BigClock:
			g->drawRoundRect(x - r, y - q - d, s, r + 2 * d, d * 2, c);
			g->fillRect(x - q - d, y - d, q, 2 * d, c); g->fillRect(x + d, y - d, q, 2 * d, c);
			break;
		case UiPage::Overview:
			for (int8_t i = -1; i <= 1; ++i) { g->fillRect(x - r, y + i * (q + d) - d / 2, s, d, c); }
			break;
		case UiPage::Timer:
			g->drawCircle(x, y + d, r - d, c); g->drawLine(x, y + d, x, y - q + d, c);
			g->fillRect(x - d, y - r - d, 2 * d, d, c);
			break;
		case UiPage::Device:
			g->drawCircle(x, y, r, c); g->fillRect(x - d / 2, y - d, d, q + d, c); g->fillRect(x - d / 2, y - q - d, d, d, c);
			break;
		case UiPage::AnalogClock: clock(g, x, y, r, c); break;
		case UiPage::Tally:
			g->fillRect(x - r, y - d / 2, s, d, c); g->fillRect(x - d / 2, y - r, d, s, c);
			break;
		case UiPage::Score:
			g->drawRoundRect(x - r, y - q - d, r - d, r + 2 * d, d, c); g->drawRoundRect(x + d, y - q - d, r - d, r + 2 * d, d, c);
			break;
		case UiPage::Phone:
			g->drawRoundRect(x - q - d, y - r, r + 2 * d, s, d * 2, c); g->fillCircle(x, y + r - 2 * d, d / 2 + 1, c);
			break;
		case UiPage::Dice:
			g->drawRoundRect(x - r, y - r, s, s, d * 2, c);
			for (int8_t i = -1; i <= 1; ++i) { g->fillCircle(x + i * q, y + i * q, d / 2 + 1, c); }
			break;
		case UiPage::Pong:
			g->fillRect(x - r, y - q, d, r, c); g->fillRect(x + r - d, y - q - d, d, r, c); g->fillCircle(x, y + d, d / 2 + 1, c);
			break;
		case UiPage::Tris:
			g->drawFastVLine(x - q + d / 2, y - r, s, c); g->drawFastVLine(x + q - d / 2, y - r, s, c);
			g->drawFastHLine(x - r, y - q + d / 2, s, c); g->drawFastHLine(x - r, y + q - d / 2, s, c);
			break;
		case UiPage::FlappyBird:
			g->fillCircle(x - d, y, q + d, c); g->fillTriangle(x + q, y - d, x + r, y, x + q, y + d, c);
			break;
		case UiPage::Bubbles:
			g->drawCircle(x - q, y + q - d, q, c); g->drawCircle(x + q, y, q - d, c); g->drawCircle(x - d, y - q - d, d + 1, c);
			break;
		case UiPage::DriveLean:
			g->drawFastHLine(x - r, y + r - d, s, c); g->drawLine(x - q, y + r - d, x + q, y - r, c);
			break;
		case UiPage::DriveG:
			g->drawCircle(x, y, r, c); g->drawFastHLine(x - r, y, s, c); g->drawFastVLine(x, y - r, s, c);
			g->fillCircle(x + q, y - d, d / 2 + 1, c);
			break;
		case UiPage::DriveGraph:
			g->drawLine(x - r, y + q, x - q, y - q, c); g->drawLine(x - q, y - q, x, y + d, c);
			g->drawLine(x, y + d, x + q, y - r + d, c); g->drawLine(x + q, y - r + d, x + r, y, c);
			break;
		case UiPage::DriveTrip:
			g->drawCircle(x, y - q + d, q, c); g->drawLine(x - q, y - q + d, x, y + r, c); g->drawLine(x + q, y - q + d, x, y + r, c);
			break;
		case UiPage::DriveSensors:	// Node with radio waves.
			g->fillCircle(x, y, d, c);
			for (int8_t side = -1; side <= 1; side += 2) {
				g->drawLine(x + side * q, y - q, x + side * (q + d), y, c); g->drawLine(x + side * (q + d), y, x + side * q, y + q, c);
				g->drawLine(x + side * (r - d), y - r, x + side * r, y, c); g->drawLine(x + side * r, y, x + side * (r - d), y + r, c);
			}
			break;
		case UiPage::DriveObd:
			g->drawRoundRect(x - r, y - q + d, s, r, d, c);
			g->fillRect(x - q, y - r, d, q, c); g->fillRect(x + q - d, y - r, d, q, c);
			break;
		default: break;
	}
}
}

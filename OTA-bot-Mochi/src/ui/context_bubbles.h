/**
 * @file context_bubbles.h
 * @brief Scaled BUBBLES game: six bright colors with a glossy highlight, lives as dots.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../play/bubbles.h"
#include "ui_theme.h"
#include "i18n.h"
#include "game_colors.h"

namespace context_bubbles {
/** @brief Court origin in design pixels. */
constexpr int16_t LEFT = 12, TOP = 82;
/** @brief Bubble colors from the shared game palette. @param index Bubble color slot. @return RGB565. */
inline uint16_t color(uint8_t index) { return game_colors::color(index); }
}

/** @brief Draw score, remaining lives, the court with live bubbles and the state hint. @param gfx Canvas. @param now Milliseconds. */
inline void desk_bubbles_draw(Arduino_GFX *gfx, uint32_t now) {
	using namespace context_bubbles;
	auto &game = desk_bubbles(); game.tick(now);
	gfx->fillRect(0, ui_s(56), LCD_WIDTH, ui_s(24), UI_BG);
	ui_label(gfx, String(game.score) + " / " + String(game.best), ui_s(16), ui_s(58), ui_s(150), 2, UI_ACCENT);
	for (uint8_t i = 0; i < Bubbles::LIVES; ++i) {
		const bool left = i >= game.missed;
		const int16_t x = ui_s(200 + i * 12), y = ui_s(66);
		if (left) { gfx->fillCircle(x, y, ui_s(4), color(i)); } else { gfx->drawCircle(x, y, ui_s(4), UI_MUTED); }
	}
	gfx->fillRect(ui_s(LEFT), ui_s(TOP), ui_s(Bubbles::W), ui_s(Bubbles::H), UI_CARD);
	for (const auto &b : game.items) {
		if (!b.live) { continue; }
		const int16_t x = ui_s(int16_t(LEFT + b.x)), y = ui_s(int16_t(TOP + b.y)), r = ui_s(b.r);
		gfx->fillCircle(x, y, r, color(b.color));
		gfx->fillCircle(x - r / 3, y - r / 3, r / 4 > 1 ? r / 4 : 1, 0xFFFF);
	}
	if (game.pop.live && uint32_t(now - game.pop.at) < 240) {
		const int16_t age = int16_t(now - game.pop.at), grow = int16_t(game.pop.r + age / 16);
		const int16_t x = ui_s(int16_t(LEFT + game.pop.x)), y = ui_s(int16_t(TOP + game.pop.y));
		if (game.pop.y - grow > 0 && game.pop.y + grow < Bubbles::H) {
			gfx->drawCircle(x, y, ui_s(grow), color(game.pop.color));
			gfx->drawCircle(x, y, ui_s(grow) + 1, color(game.pop.color));
		}
	}
	ui_label(gfx, tr(game.over ? Text::FlappyRetry : (game.running ? Text::BubblesTap : Text::FlappyStart)),
		ui_s(12), ui_s(250), ui_s(216), 1, UI_TEXT);
}

/** @brief Map a released tap into court coordinates; ignore the header and margins. @param x Pixel X. @param y Pixel Y. @param now Milliseconds. @return Changed. */
inline bool desk_bubbles_tap(int16_t x, int16_t y, uint32_t now) {
	using namespace context_bubbles;
	if (x < ui_s(LEFT) || x >= ui_s(LEFT + Bubbles::W) || y < ui_s(TOP) || y >= ui_s(260)) { return false; }
	const float cx = float(x) * 100.0f / ui_scale() - LEFT, cy = float(y) * 100.0f / ui_scale() - TOP;
	return desk_bubbles().tap(cx, cy, now);
}

/**
 * @file style_preview.h
 * @brief Small sample of the eyes in any shape and color, painted by the real eye renderer.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "settings.h"
#include "../eyes/eye_shapes.h"
#include "../ui/ui_theme.h"

/**
 * @brief Draw two resting eyes.
 * @param gfx Canvas. @param x Center X. @param y Center Y. @param style Eye shape. @param ink Eye color.
 * @param back Color behind them. @param scale Size multiplier.
 */
inline void style_preview(Arduino_GFX *gfx, int16_t x, int16_t y, uint8_t style, uint16_t ink, uint16_t back, uint8_t scale = 1) {
	// Width, height and corner radius per style, in design pixels, echoing each style's proportions.
	static const uint8_t w[] = {8, 7, 10, 9, 8, 8, 11, 9, 9, 11, 9}, h[] = {12, 13, 8, 10, 12, 12, 6, 9, 9, 4, 10};
	static const uint8_t r[] = {0, 3, 4, 0, 0, 0, 0, 1, 4, 2, 4};
	if (style >= EYE_STYLE_COUNT) { style = 0; }
	EyeConfig cfg{};
	cfg.style = EyeStyle(style); cfg.expression = NEUTRAL;
	cfg.bgColor = back; cfg.fgColor = ink; cfg.pupilColor = back; cfg.highlightColor = 0xFFFF;
	cfg.slant = style == TRAPEZ ? 2 * scale : 0;
	const int16_t ew = ui_s(int16_t(w[style] * scale)), eh = ui_s(int16_t(h[style] * scale)), gap = ui_s(int16_t(3 * scale));
	for (uint8_t i = 0; i < 2; ++i) {
		const EyeBox box = {int16_t(i ? x + gap / 2 : x - gap / 2 - ew), int16_t(y - eh / 2), ew, eh, ui_s(int16_t(r[style] * scale)), i == 0};
		eye_body(gfx, cfg, box);
		eye_pupils(gfx, cfg, EyeState{}, box);
	}
}

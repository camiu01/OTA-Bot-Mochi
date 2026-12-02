/**
 * @file touch_ripple.h
 * @brief Short expanding ring at a released tap, painted over the frame and restored after flush.
 * @details Pages redraw only what changed, so the ring is never left on the canvas: the
 * covered square is saved, the ring drawn, the frame flushed, and the square restored.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>
#include "ui_theme.h"
#include "../../pin_config.h"

namespace touch_ripple {
/** @brief Visible duration and ring growth. */
constexpr uint32_t DURATION_MS = 160;
/** @brief Largest radius in design pixels. */
constexpr int16_t MAX_RADIUS = 16;
/** @brief Saved square side for panels scaled up to 160 % (the AMOLED is about 153 %); larger scales clip the ring. */
constexpr int16_t SIDE = MAX_RADIUS * 2 * 8 / 5 + 3;

/** @brief Ring state and the saved pixels under it. */
struct Ripple {
	int16_t x = 0, y = 0;
	uint32_t at = 0;
	bool live = false, saved = false;
	int16_t left = 0, top = 0, side = 0;
	uint16_t backup[SIDE * SIDE] = {};

	/** @brief Start a ring at a tap. @param px Pixel X. @param py Pixel Y. @param now Milliseconds. */
	void start(int16_t px, int16_t py, uint32_t now) { x = px; y = py; at = now; live = true; }
	/** @brief Ring still visible. @param now Milliseconds. @return Active. */
	bool active(uint32_t now) const { return live && uint32_t(now - at) < DURATION_MS; }

	/** @brief Canvas index honoring the 180-degree flip. */
	static size_t index(int16_t px, int16_t py, bool flipped) {
		const size_t pos = size_t(py) * LCD_WIDTH + px;
		return flipped ? size_t(LCD_WIDTH) * LCD_HEIGHT - 1 - pos : pos;
	}
	/** @brief Save the square and draw the ring for this frame. @param pixels Canvas. @param flipped Display flip. @param now Milliseconds. */
	void paint(uint16_t *pixels, bool flipped, uint32_t now) {
		saved = false;
		if (!pixels || !active(now)) { live = false; return; }
		const int16_t max_r = ui_s(MAX_RADIUS), r = int16_t(ui_s(6) + (max_r - ui_s(6)) * int32_t(now - at) / int32_t(DURATION_MS));
		side = int16_t(2 * max_r + 3);
		if (side > SIDE) { side = SIDE; }
		left = int16_t(x - side / 2); top = int16_t(y - side / 2);
		const uint16_t ink = UI_ACCENT;
		for (int16_t row = 0; row < side; ++row) {
			for (int16_t col = 0; col < side; ++col) {
				const int16_t px = left + col, py = top + row;
				if (px < 0 || py < 0 || px >= LCD_WIDTH || py >= LCD_HEIGHT) { continue; }
				uint16_t &cell = pixels[index(px, py, flipped)];
				backup[row * side + col] = cell;
				const int32_t dx = px - x, dy = py - y, d2 = dx * dx + dy * dy;
				if (d2 <= int32_t(r + 1) * (r + 1) && d2 >= int32_t(r - 1) * (r - 1)) { cell = ink; }
			}
		}
		saved = true;
	}
	/** @brief Put the saved square back after the flush. @param pixels Canvas. @param flipped Display flip. */
	void restore(uint16_t *pixels, bool flipped) {
		if (!pixels || !saved) { return; }
		for (int16_t row = 0; row < side; ++row) {
			for (int16_t col = 0; col < side; ++col) {
				const int16_t px = left + col, py = top + row;
				if (px < 0 || py < 0 || px >= LCD_WIDTH || py >= LCD_HEIGHT) { continue; }
				pixels[index(px, py, flipped)] = backup[row * side + col];
			}
		}
		saved = false;
	}
};
}

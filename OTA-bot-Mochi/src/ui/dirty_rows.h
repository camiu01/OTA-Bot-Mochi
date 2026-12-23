/**
 * @file dirty_rows.h
 * @brief Find the band of rows that differ from the last presented frame, so only that band
 * is sent to the panel; whole rows keep the transfer contiguous and column-aligned.
 *
 * One 32-bit hash per row stands in for a copy of the frame: it fits in internal RAM on boards
 * without PSRAM. A collision (about one in four billion per changed row) leaves that row stale
 * only until it changes again.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>

namespace dirty_rows {
/** @brief Half-open row band [top, bottom). Empty when top == bottom. */
struct Band {
	int16_t top = 0, bottom = 0;
	/** @brief Nothing changed. @return Empty. */
	bool empty() const { return top >= bottom; }
};

/** @brief Hash one row; folding the 64-bit product spreads every input bit, so changes in two pixels cannot cancel by position. @param row Pixels. @param width Count. @return Hash. */
inline uint32_t hash(const uint16_t *row, int16_t width) {
	uint32_t value = 0x811C9DC5U;
	for (int16_t x = 0; x < width; x = int16_t(x + 2)) {
		const uint32_t pair = uint32_t(row[x]) | (x + 1 < width ? uint32_t(row[x + 1]) << 16 : 0U);
		const uint64_t mixed = uint64_t(value ^ pair) * 0x9E3779B1U;
		value = uint32_t(mixed) ^ uint32_t(mixed >> 32);
	}
	return value;
}

/**
 * @brief Compare a frame with the presented hashes, record it, and return the changed band.
 * @param frame Current canvas. @param shown One hash per row, updated here. @param width Row pixels. @param height Rows.
 * @return Band covering every differing row; even top and even height for panels that need pairs.
 */
inline Band take(const uint16_t *frame, uint32_t *shown, int16_t width, int16_t height) {
	Band band;
	for (int16_t y = 0; y < height; ++y) {
		const uint32_t value = hash(frame + int32_t(y) * width, width);
		if (value == shown[y]) { continue; }
		shown[y] = value;
		if (band.empty()) { band.top = int16_t(y - y % 2); }
		band.bottom = int16_t(y + 1);
	}
	if (band.bottom % 2 != 0 && band.bottom < height) { ++band.bottom; }
	return band;
}

/** @brief Set at boot and when something else drew to the panel (OTA/SD screens): the next present sends everything. @return Flag. */
inline bool &stale() { static bool value = true; return value; }
}

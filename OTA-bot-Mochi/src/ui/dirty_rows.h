/**
 * @file dirty_rows.h
 * @brief Find the band of rows that differ from the last presented frame, so only that band
 * is sent to the panel; whole rows keep the transfer contiguous and column-aligned.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>
#include <string.h>

namespace dirty_rows {
/** @brief Half-open row band [top, bottom). Empty when top == bottom. */
struct Band {
	int16_t top = 0, bottom = 0;
	/** @brief Nothing changed. @return Empty. */
	bool empty() const { return top >= bottom; }
};

/**
 * @brief Compare two frames from both ends and return the changed band, widened to even rows.
 * @param frame Current canvas. @param shown Last presented copy. @param width Row pixels. @param height Rows.
 * @return Band covering every differing row; even top and even height for panels that need pairs.
 */
inline Band find(const uint16_t *frame, const uint16_t *shown, int16_t width, int16_t height) {
	const size_t row = size_t(width) * sizeof(uint16_t);
	Band band;
	int16_t top = 0;
	while (top < height && memcmp(frame + int32_t(top) * width, shown + int32_t(top) * width, row) == 0) { ++top; }
	if (top == height) { return band; }
	int16_t bottom = height;
	while (bottom > top && memcmp(frame + int32_t(bottom - 1) * width, shown + int32_t(bottom - 1) * width, row) == 0) { --bottom; }
	band.top = int16_t(top & ~1);
	band.bottom = int16_t((bottom + 1) & ~1);
	if (band.bottom > height) { band.bottom = height; }
	return band;
}

/** @brief Set when something drew to the panel without the row copy (OTA/SD screens): the next present sends everything. */
inline bool &stale() { static bool value = false; return value; }

/** @brief Record what was presented. @param frame Canvas. @param shown Copy. @param width Row pixels. @param band Sent rows. */
inline void keep(const uint16_t *frame, uint16_t *shown, int16_t width, Band band) {
	const size_t offset = size_t(band.top) * width;
	memcpy(shown + offset, frame + offset, size_t(band.bottom - band.top) * width * sizeof(uint16_t));
}
}

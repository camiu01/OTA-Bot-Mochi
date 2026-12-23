/**
 * @file dirty_rows_test.cpp
 * @brief Changed-row band: empty when equal, even-aligned bounds, full frame, edge rows and hash quality.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/ui/dirty_rows.h"
#include <assert.h>
#include <iostream>
#include <vector>

/** @brief Every one- and two-pixel single-bit change must alter the row hash. */
static void test_hash() {
	const int16_t w = 24;
	std::vector<uint16_t> row(w, 0x1234);
	const uint32_t base = dirty_rows::hash(row.data(), w);
	for (int a = 0; a < w * 16; ++a) {
		for (int b = a; b < w * 16; ++b) {
			row[a / 16] ^= uint16_t(1 << a % 16);
			if (b != a) { row[b / 16] ^= uint16_t(1 << b % 16); }
			assert(dirty_rows::hash(row.data(), w) != base);
			row.assign(w, 0x1234);
		}
	}
}

int main() {
	const int16_t w = 8, h = 10;
	assert(dirty_rows::stale());	// The first frame after boot is always complete.
	std::vector<uint16_t> frame(w * h, 0);
	std::vector<uint32_t> shown(h, 0);
	dirty_rows::Band band = dirty_rows::take(frame.data(), shown.data(), w, h);
	assert(band.top == 0 && band.bottom == h);
	assert(dirty_rows::take(frame.data(), shown.data(), w, h).empty());
	frame[3 * w + 5] = 1; frame[6 * w] = 2;	// Rows 3 and 6 differ.
	band = dirty_rows::take(frame.data(), shown.data(), w, h);
	assert(band.top == 2 && band.bottom == 8);
	assert(dirty_rows::take(frame.data(), shown.data(), w, h).empty());
	frame[0] = 7; frame[(h - 1) * w + w - 1] = 7;	// First and last rows.
	band = dirty_rows::take(frame.data(), shown.data(), w, h);
	assert(band.top == 0 && band.bottom == h);
	std::vector<uint16_t> odd(w * 9, 0);
	std::vector<uint32_t> odd_shown(9, 0);
	(void)dirty_rows::take(odd.data(), odd_shown.data(), w, 9);
	odd[8 * w] = 1;	// Last row of an odd-height frame never overruns.
	band = dirty_rows::take(odd.data(), odd_shown.data(), w, 9);
	assert(band.top == 8 && band.bottom == 9);
	test_hash();
	std::cout << "dirty rows tests passed\n";
	return 0;
}

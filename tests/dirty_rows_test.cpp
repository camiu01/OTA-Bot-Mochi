/**
 * @file dirty_rows_test.cpp
 * @brief Changed-row band: empty when equal, even-aligned bounds, full frame and edge rows.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/ui/dirty_rows.h"
#include <assert.h>
#include <iostream>
#include <vector>

int main() {
	const int16_t w = 8, h = 10;
	std::vector<uint16_t> frame(w * h, 0), shown(w * h, 0);
	assert(dirty_rows::find(frame.data(), shown.data(), w, h).empty());
	frame[3 * w + 5] = 1; frame[6 * w] = 2;	// Rows 3 and 6 differ.
	dirty_rows::Band band = dirty_rows::find(frame.data(), shown.data(), w, h);
	assert(band.top == 2 && band.bottom == 8 && (band.bottom - band.top) % 2 == 0);
	dirty_rows::keep(frame.data(), shown.data(), w, band);
	assert(dirty_rows::find(frame.data(), shown.data(), w, h).empty());
	frame[0] = 7; frame[(h - 1) * w + w - 1] = 7;	// First and last rows.
	band = dirty_rows::find(frame.data(), shown.data(), w, h);
	assert(band.top == 0 && band.bottom == h);
	std::vector<uint16_t> odd(w * 9, 0), odd_shown(w * 9, 0);
	odd[8 * w] = 1;	// Last row of an odd-height frame never overruns.
	band = dirty_rows::find(odd.data(), odd_shown.data(), w, 9);
	assert(band.top == 8 && band.bottom == 9);
	std::cout << "dirty rows tests passed\n";
	return 0;
}

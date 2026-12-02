/**
 * @file game_colors.h
 * @brief Fixed bright palette shared by the games, independent of the eye accent.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>

namespace game_colors {
/** @brief Palette slots by name. */
enum : uint8_t { CORAL, AMBER, LIME, SKY, VIOLET, PINK, COUNT };
/** @brief RGB565 color of a slot; wraps for any index. @param index Slot. @return Color. */
inline uint16_t color(uint8_t index) {
	static const uint16_t palette[COUNT] = {0xFA8A, 0xFDA0, 0x7FE6, 0x2DBF, 0xA2BF, 0xFB39};
	return palette[index % COUNT];
}
/** @brief Color of a die type, so each die keeps its own color. @param sides Die sides. @return Color. */
inline uint16_t die(uint8_t sides) {
	switch (sides) {
		case 4: return color(CORAL);
		case 6: return color(AMBER);
		case 8: return color(LIME);
		case 10: return color(SKY);
		case 12: return color(VIOLET);
		default: return color(PINK);
	}
}
}

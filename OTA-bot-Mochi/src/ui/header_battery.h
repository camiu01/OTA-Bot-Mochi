/**
 * @file header_battery.h
 * @brief Header battery label: percent, alternating every 4 s with the runtime estimate when one exists.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>
#include <stdio.h>
#include "../power/battery.h"

namespace header_battery {
/** @brief Seconds each label stays before alternating. */
constexpr uint32_t PHASE_MS = 4000;
/** @brief At or below this percent the label uses the warm warning color. */
constexpr uint8_t LOW_PERCENT = 15;

/** @brief Format the header label. @param out At least 8 bytes. @param percent 0..100 or unavailable. @param charging Stable charging. @param minutes Estimated minutes left, 0 when unknown. @param now Milliseconds. */
inline void label(char *out, uint8_t percent, bool charging, uint16_t minutes, uint32_t now) {
	if (percent > 100) { snprintf(out, 8, "--%%"); return; }
	bool estimate = !charging && minutes && (now / PHASE_MS) % 2;
	if (!estimate) { snprintf(out, 8, "%u%%", unsigned(percent)); return; }
	if (minutes >= 600) { snprintf(out, 8, "~%uH", unsigned(minutes / 60 > 99 ? 99 : minutes / 60)); return; }
	if (minutes >= 60) { snprintf(out, 8, "~%uH%u", unsigned(minutes / 60), unsigned(minutes % 60 / 10)); return; }
	snprintf(out, 8, "~%uM", unsigned(minutes));
}

/** @brief True while the label should warn. @param percent Percent. @param charging Charging. @return Low and not charging. */
inline bool low(uint8_t percent, bool charging) { return percent <= LOW_PERCENT && !charging; }
}

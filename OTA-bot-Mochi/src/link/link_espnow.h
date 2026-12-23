/**
 * @file link_espnow.h
 * @brief ESP-NOW radio for paired nodes; on only while the SENSORS page is visible.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>

/**
 * @brief Start, stop and service the radio, then store changed peers. Call it from the main loop.
 * @param now Time. @param allowed False during firmware updates, which own the Wi-Fi radio.
 */
void link_poll(uint32_t now, bool allowed);

/**
 * @file cpu_speed.h
 * @brief CPU clock policy: full speed while used, less when the screen is dimmed or off.
 *
 * 80, 160 and 240 MHz all keep the APB bus at 80 MHz, so SPI, I2C, LEDC and the radios keep
 * their timing. Bluetooth and Wi-Fi need at least 80 MHz.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>

/** @brief What the main loop is doing now. */
struct CpuLoad {
	bool updating = false;	/**< OTA, SD update or the settings web page. */
	bool standby = false;	/**< Nothing is drawn. */
	bool dimmed = false;	/**< Idle-dimmed screen at 10 fps. */
	bool saver = false;	/**< Low-battery saver at 20 fps. */
};

/** @brief Choose the clock. @param load Current work. @return MHz. */
constexpr uint32_t cpu_speed_mhz(const CpuLoad &load) {
	if (load.updating) { return 240U; }
	if (load.standby) { return 80U; }
	return load.dimmed || load.saver ? 160U : 240U;
}

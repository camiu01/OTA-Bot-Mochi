/**
 * @file power_button.h
 * @brief Board-specific PWR-key setup, shutdown requests and wake support.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>

/** @brief AXP2101 timing selected by register 0x27; farewell fills the remaining hold. */
namespace PowerButtonTiming {
constexpr uint32_t LONG_IRQ_MS = 1000;
constexpr uint32_t POWER_OFF_MS = 4000;
constexpr uint32_t STALE_MS = 1000;	/**< Key events older than this (boot, update screens) are not clicks. */
constexpr uint32_t FAREWELL_MS = POWER_OFF_MS - LONG_IRQ_MS;
}

/**
 * @brief Configure AMOLED PMU timing or assert the original LCD power latch.
 * @return True on successful configuration.
 * @note Does not reprogram regulator voltages, battery charging or saved preferences.
 */
bool power_button_init();
/** @brief LCD: request shutdown on release after a four-second hold. AMOLED: no-op. */
bool power_button_poll(uint32_t now);
/** @brief AMOLED: true during a fresh long PWR hold, false after release. LCD: false. */
bool power_button_preview(uint32_t now);
/** @brief Take a released press shorter than LONG_IRQ_MS, on both boards. @return True once per click. */
bool power_button_click();
/** @brief LCD: validate the released key and arm GPIO light-sleep wake. */
bool power_button_prepare_sleep();
/** @brief LCD: drop battery hold and sleep if USB still supplies power; returns on wake/error. */
bool power_button_sleep();

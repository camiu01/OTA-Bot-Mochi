/**
 * @file standby.h
 * @brief Manual standby: screen off and silent until a touch, PWR, BOOT, a call or a timer.
 *
 * The device stays on: Bluetooth, clock, alarm and timers keep running. Nothing is stored,
 * so a restart always comes back awake.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>

struct Standby {
	static constexpr uint32_t SETTLE_MS = 400;	/**< Ignores the gesture that entered or left standby. */
	bool active = false;
	bool waking = false;	/**< The waking gesture has not ended yet. */
	uint32_t changed = 0;	/**< Last entry, or last contact while waking. */

	/** @brief Turn the screen and sounds off. @param now Milliseconds. */
	void enter(uint32_t now) { active = true; waking = false; changed = now; }
	/** @brief Come back; harmless while awake. */
	void wake() { active = false; }
	/**
	 * @brief Consume input so the waking touch never also presses something.
	 * @param now Milliseconds. @param contact Finger or button down. @return Input must be ignored.
	 */
	bool blocks(uint32_t now, bool contact) {
		if (active) {
			if (!contact || uint32_t(now - changed) < SETTLE_MS) { return true; }
			active = false; waking = true; changed = now;
			return true;
		}
		if (!waking) { return false; }
		if (contact) { changed = now; }
		waking = uint32_t(now - changed) < SETTLE_MS;
		return waking;
	}
};
/** @brief Shared state, used from the main loop only. @return State. */
inline Standby &standby() { static Standby value; return value; }

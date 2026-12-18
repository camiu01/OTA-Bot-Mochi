/**
 * @file eye_life.cpp
 * @brief Dashboard/night-safe animation intensity around a portable motion policy.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "eye_life.h"
#include "eyes_api.h"
#include "eyes_faces.h"
#include "../settings/settings.h"
#include <Arduino.h>
static EyeLife life;
static bool low_battery = false;
void eyes_life_notify(uint32_t now) { if (!eyes_state().dizzyUntilMs) { life.notify(now, int8_t(random(2) ? 1 : -1)); } }
void eyes_life_wake(uint32_t now) { life.wake(now); }
void eyes_life_battery(bool low) { low_battery = low; }
/** @brief Reset visual state for direct/native drawing and new sessions. */
void eyes_life_reset() { life.reset(); }
/** @brief Advance expressive pose at bounded dashboard intensity. @param now Time. @param dt Delta. */
void eyes_life_step(uint32_t now, uint32_t dt) {
	const auto &p = settings_get();
	float amount = p.dashboard ? 0.55f : (p.animation == 2 ? 1.2f : 1.0f);
	if (settings_night()) { amount *= 0.7f; }
	// Sleepier late at night, livelier in the morning.
	int8_t hour = settings_hour();
	float energy = hour < 0 ? 1 : (hour >= 22 || hour < 7 ? 0.6f : (hour < 11 ? 1.15f : 1));
	life.set_energy(low_battery ? energy * 0.6f : energy);	// A low battery makes Mochi tired too.
	// Leave room for the longest idle gesture (1500 ms) and the next 33-ms frame.
	life.step(eyes_config(), eyes_state(), now, dt, p.animation, amount,
		uint32_t(random(1000000L)), !eyes_faces_waiting(now + 1550), p.imu_faces);
}
/** @brief Get the immutable renderer pose. @return Pose. */
const EyeLifeFrame &eyes_life_frame() { return life.get(); }

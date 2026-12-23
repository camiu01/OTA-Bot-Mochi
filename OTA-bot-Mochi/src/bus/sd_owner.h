/**
 * @file sd_owner.h
 * @brief SDMMC ownership: sound and the drive log share the card, firmware maintenance needs it alone.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <atomic>
#include <stdint.h>

/** @brief Bits, so the shared owner value can hold more than one user. */
enum class SdOwner : uint8_t { None = 0, Audio = 1, Update = 2, Log = 4 };
inline std::atomic<SdOwner> sd_owner{SdOwner::None};
/** @brief Claim the card without blocking another task. @param owner Intended user, not already holding it. @return Acquired. */
inline bool sd_acquire(SdOwner owner) {
	SdOwner now = sd_owner.load();
	do {
		const uint8_t held = uint8_t(now);
		if (owner == SdOwner::None || (held & uint8_t(owner)) || (held & uint8_t(SdOwner::Update)) || (owner == SdOwner::Update && held)) { return false; }
	} while (!sd_owner.compare_exchange_weak(now, SdOwner(uint8_t(now) | uint8_t(owner))));
	return true;
}
/** @brief Release only the caller's lease, after closing its files. @param owner Current user. @return It was the last user. */
inline bool sd_release(SdOwner owner) {
	SdOwner now = sd_owner.load();
	while (!sd_owner.compare_exchange_weak(now, SdOwner(uint8_t(now) & ~uint8_t(owner)))) {}
	return uint8_t(now) == uint8_t(owner) && owner != SdOwner::None;
}

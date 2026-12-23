/**
 * @file sd_card.h
 * @brief Mount shared by the sound and drive-log workers; the last user unmounts. Blocks: never call from the main task.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../../pin_config.h"
#include "sd_owner.h"
#if OTABOT_HAS_SD_AUDIO
#include <SD_MMC.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace sd_card {
/** @brief Serializes mount and unmount only; the filesystem locks its own file operations. @return Mutex. */
inline SemaphoreHandle_t lock() {
	static StaticSemaphore_t storage;
	static SemaphoreHandle_t value = xSemaphoreCreateMutexStatic(&storage);
	return value;
}
/** @brief Stop using the card. @param owner Holder. */
inline void close(SdOwner owner) {
	xSemaphoreTake(lock(), portMAX_DELAY);
	// Unmount before the lease ends, or firmware maintenance could mount in between.
	if (sd_owner.load() == owner) { SD_MMC.end(); }
	sd_release(owner);
	xSemaphoreGive(lock());
}
/** @brief Mount the card, or join the user that already did. @param owner User. @return Usable card; false leaves nothing held. */
inline bool open(SdOwner owner) {
	xSemaphoreTake(lock(), portMAX_DELAY);
	const bool held = sd_acquire(owner);
	const bool ready = held && (sd_owner.load() != owner ||
		(SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_DATA) && SD_MMC.begin("/sdcard", true, false)));
	if (held && !ready) { SD_MMC.end(); sd_release(owner); }
	xSemaphoreGive(lock());
	return ready;
}
}
#endif

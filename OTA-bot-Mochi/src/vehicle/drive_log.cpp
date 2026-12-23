/**
 * @file drive_log.cpp
 * @brief Low-priority microSD writer of the drive log.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "drive_log.h"
#include "../bus/sd_card.h"
#if OTABOT_HAS_SD_AUDIO
#include <esp_heap_caps.h>
#include <freertos/task.h>

namespace {
bool holding = false;	/**< This worker has a card lease. */

/** @brief Append to a file and close it, so power loss costs only the last batch. @param name Path. @param text Bytes. @param size Length. @return All written. */
bool append(const char *name, const char *text, size_t size) {
	if (!SD_MMC.exists("/otabot")) { SD_MMC.mkdir("/otabot"); }
	if (!SD_MMC.exists("/otabot/logs")) { SD_MMC.mkdir("/otabot/logs"); }
	File file = SD_MMC.open(name, FILE_APPEND);
	if (!file) { return false; }
	const bool ok = file.write(reinterpret_cast<const uint8_t *>(text), size) == size;
	file.close();
	return ok;
}
/** @brief Write a batch every two seconds; once a pass finds nothing and lets go of the card, sleep until the next line. */
void worker(void *memory) {
	char *spare = static_cast<char *>(memory);
	for (;;) {
		if (!drive_log_write(spare)) { (void)ulTaskNotifyTake(pdTRUE, portMAX_DELAY); }
		vTaskDelay(pdMS_TO_TICKS(2000));	// Let lines gather into one write.
	}
}
}

bool drive_log_write(char *&spare) {
	bool any = false, ok = true;
	for (uint8_t i = 0; i < LOG_FILES; ++i) {
		char name[LOG_NAME];
		const size_t size = log_take(LogFile(i), spare, name);
		if (!size) { continue; }
		any = true;
		if (!holding) { holding = sd_card::open(SdOwner::Log); }
		ok = holding && append(name, spare, size) && ok;
	}
	if (any) { log_state = ok ? LogState::Writing : LogState::Failed; }
	// Let go when idle or after an error: a new card can be mounted and an update can start.
	if (holding && (!any || !ok)) { sd_card::close(SdOwner::Log); holding = false; }
	return any;
}

bool drive_log_begin() {
	char *memory = static_cast<char *>(heap_caps_malloc((LOG_FILES + 1) * LOG_BUFFER, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
	if (!memory) { return false; }
	log_memory(memory);
	return xTaskCreate(worker, "otabot-log", 4096, memory + LOG_FILES * LOG_BUFFER, 1, &log_writer) == pdPASS;
}
#else
bool drive_log_begin() { return true; }
bool drive_log_write(char *&) { return false; }
#endif

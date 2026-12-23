/**
 * @file drive_log.h
 * @brief Two bounded text buffers between the Drive page and the low-priority microSD writer.
 *
 * The main task only appends text; the writer creates the files and never deletes one.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <atomic>
#include <stdint.h>
#include <string.h>

/** @brief One file each: the five places, and every sensor reading. */
enum LogFile : uint8_t { LOG_HOME, LOG_SENSORS, LOG_FILES };
/** @brief Last writer result shown on the page. */
enum class LogState : uint8_t { Idle, Writing, Failed };
constexpr size_t LOG_BUFFER = 8192, LOG_NAME = 56;

namespace log_detail {
struct Channel { char *text = nullptr; size_t used = 0; char name[LOG_NAME] = {}; };
struct Shared { Channel file[LOG_FILES]; };
inline SemaphoreHandle_t lock() {
	static StaticSemaphore_t storage;
	static SemaphoreHandle_t value = xSemaphoreCreateMutexStatic(&storage);
	return value;
}
inline Shared &shared() { static Shared value; return value; }
}
inline std::atomic<LogState> log_state{LogState::Idle};
inline TaskHandle_t log_writer = nullptr;	/**< Writer task; set once by drive_log_begin(), before the main loop appends. */

/** @brief Give the buffers their memory, before anything is appended. @param memory LOG_FILES * LOG_BUFFER bytes. */
inline void log_memory(char *memory) {
	for (uint8_t i = 0; i < LOG_FILES; ++i) { log_detail::shared().file[i].text = memory ? memory + i * LOG_BUFFER : nullptr; }
}
/** @brief Append whole lines and wake the writer, or do nothing. @param file File. @param name Path; a new one waits until the old lines are written. @param text Lines. @return Accepted. */
inline bool log_append(LogFile file, const char *name, const char *text) {
	xSemaphoreTake(log_detail::lock(), portMAX_DELAY);
	log_detail::Channel &c = log_detail::shared().file[file];
	const size_t size = strlen(text);
	const bool same = !strcmp(c.name, name), ok = c.text && strlen(name) < LOG_NAME && c.used + size <= LOG_BUFFER && (same || !c.used);
	if (ok) {
		if (!same) { strcpy(c.name, name); }
		memcpy(c.text + c.used, text, size); c.used += size;
	}
	xSemaphoreGive(log_detail::lock());
	if (ok && log_writer) { xTaskNotifyGive(log_writer); }
	return ok;
}
/** @brief Take the waiting lines by swapping buffers. @param file File. @param spare Empty buffer in, full buffer out. @param name Path out. @return Bytes. */
inline size_t log_take(LogFile file, char *&spare, char (&name)[LOG_NAME]) {
	xSemaphoreTake(log_detail::lock(), portMAX_DELAY);
	log_detail::Channel &c = log_detail::shared().file[file];
	const size_t size = c.used;
	if (size) { char *full = c.text; c.text = spare; spare = full; c.used = 0; strcpy(name, c.name); }
	xSemaphoreGive(log_detail::lock());
	return size;
}
/** @brief Allocate the buffers and start the writer; does nothing without a card slot. @return Ready. */
bool drive_log_begin();
/** @brief One writer pass: append what waits, or let go of the card. @param spare Spare buffer. @return Bytes were waiting. */
bool drive_log_write(char *&spare);

/**
 * @file task.h
 * @brief Capture the PCM worker for deterministic native execution.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <driver/i2s_std.h>
#define pdMS_TO_TICKS(ms) (ms)
#define pdPASS 1
#ifndef pdTRUE
#define pdTRUE 1
#endif
using TaskHandle_t = void *;
inline unsigned test_audio_notifications = 0;
inline bool test_task_failure = false;
inline unsigned test_audio_tasks = 0;
inline void (*test_audio_task)(void *) = nullptr;
inline int xTaskCreate(void (*entry)(void *), const char *, unsigned, void *, unsigned, TaskHandle_t *handle) {
	if (test_task_failure) { return 0; }
	test_audio_task = entry;
	if (handle) { *handle = &test_audio_tasks; }
	++test_audio_tasks;
	return pdPASS;
}
inline void vTaskDelay(unsigned) { throw TestAudioYield{}; }
inline void xTaskNotifyGive(TaskHandle_t) { ++test_audio_notifications; }
/** @brief A pending notification returns at once; otherwise the worker sleeps, which ends the test pump. */
inline unsigned ulTaskNotifyTake(int, unsigned) {
	if (!test_audio_notifications) { throw TestAudioYield{}; }
	const unsigned value = test_audio_notifications;
	test_audio_notifications = 0;
	return value;
}

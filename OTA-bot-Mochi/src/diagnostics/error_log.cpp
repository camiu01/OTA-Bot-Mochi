/**
 * @file error_log.cpp
 * @brief NVS persistence and reset-reason capture for the error ring (namespace `mochi-log`).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "error_log.h"
#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>

namespace error_log {
namespace {
constexpr uint8_t RECORD_VERSION = 1;
constexpr uint32_t SAVE_INTERVAL_MS = 60000;
uint32_t saved_at = 0;
bool saved_once = false;

/** @brief Fixed-layout record; a different size or version is discarded. */
struct Record {
	uint8_t version = RECORD_VERSION;
	uint16_t boot = 0;
	Ring ring;
};

/** @brief Write the ring and boot counter. @return Success. */
bool save() {
	Preferences storage;
	if (!storage.begin("mochi-log", false)) { return false; }
	Record record;
	record.boot = state().boot;
	record.ring = state().ring;
	bool ok = storage.putBytes("ring", &record, sizeof(record)) == sizeof(record);
	storage.end();
	return ok;
}
}

void begin() {
	Preferences storage;
	Record record;
	if (storage.begin("mochi-log", true)) {
		if (storage.getBytesLength("ring") == sizeof(record)) { storage.getBytes("ring", &record, sizeof(record)); }
		storage.end();
	}
	if (record.version != RECORD_VERSION || record.ring.count > Ring::CAPACITY || record.ring.next >= Ring::CAPACITY) {
		record = Record{};
	}
	state().ring = record.ring;
	state().boot = uint16_t(record.boot + 1);
	switch (esp_reset_reason()) {
		case ESP_RST_PANIC: add(Code::ResetPanic, 0); break;
		case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: add(Code::ResetWatchdog, 0); break;
		case ESP_RST_BROWNOUT: add(Code::ResetBrownout, 0); break;
		default: break;
	}
	// The boot counter itself must survive, so the first poll always saves.
	state().dirty = true;
}

void poll(uint32_t now_ms) {
	if (!state().dirty || (saved_once && uint32_t(now_ms - saved_at) < SAVE_INTERVAL_MS)) { return; }
	saved_at = now_ms; saved_once = true;
	if (save()) { state().dirty = false; }
}
}

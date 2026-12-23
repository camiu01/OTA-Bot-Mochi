/**
 * @file weather_memory.h
 * @brief Keep TLS startup away from a fragmented or nearly exhausted internal heap.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <esp_heap_caps.h>

/** @brief Does the board have room for the TLS buffers outside internal memory? @return 64 KiB contiguous PSRAM block. */
inline bool weather_memory_external() {
	return heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) >= 64u * 1024u;
}
/** @brief Require 45 KiB of contiguous internal memory for TLS, or 16 KiB when PSRAM holds its buffers. @return Safe to try. */
inline bool weather_memory_ready() {
	if (weather_memory_external()) { return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) >= 16u * 1024u; }
	return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) >= 45u * 1024u;
}

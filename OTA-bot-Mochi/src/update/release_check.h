/**
 * @file release_check.h
 * @brief Firmware version and the notify-only GitHub release check state.
 * @details The network worker reads the `Location` of the public
 * `/releases/latest` redirect, so no API token or JSON body is needed. Nothing is
 * downloaded or installed: updates stay manual (browser OTA, SD or USB).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/** @brief Running firmware version; bump with every release tag. */
#define OTABOT_FIRMWARE_VERSION "1.13.0"
/** @brief Public redirect whose Location names the newest release tag. */
#define OTABOT_RELEASES_LATEST_URL "https://github.com/camiu01/OTA-Bot-Mochi/releases/latest"

namespace release_check {
/** @brief Check outcome shown in diagnostics and over USB. */
enum class Status : uint8_t { Unchecked, Checking, Current, Available, Failed };

/** @brief Main-task state written by network_service.cpp. */
struct State {
	Status status = Status::Unchecked;
	char tag[24] = {};
	bool requested = false;	/**< USB `update check`: run on the next idle worker slot. */
};

/** @brief Process-wide state, header-only so host UI builds link without the network. @return State. */
inline State &state() { static State value; return value; }

/** @brief Parse up to three dotted numbers after any non-digit prefix ("v1.2", "v.1.1.0"). @param text Version. @param out Major, minor, patch. @return True when at least one number was read. */
inline bool parse(const char *text, uint16_t out[3]) {
	out[0] = out[1] = out[2] = 0;
	while (text && *text && (*text < '0' || *text > '9')) { ++text; }
	if (!text || !*text) { return false; }
	for (uint8_t part = 0; part < 3; ++part) {
		uint32_t value = 0;
		if (*text < '0' || *text > '9') { return part > 0; }
		while (*text >= '0' && *text <= '9') { value = value * 10 + uint32_t(*text++ - '0'); if (value > 65535) { return false; } }
		out[part] = uint16_t(value);
		if (*text != '.') { return true; }
		++text;
	}
	return true;
}

/** @brief Compare two versions. @param candidate Release tag. @param current Running version. @return True only when candidate parses and is strictly newer. */
inline bool newer(const char *candidate, const char *current) {
	uint16_t a[3], b[3];
	if (!parse(candidate, a) || !parse(current, b)) { return false; }
	for (uint8_t i = 0; i < 3; ++i) { if (a[i] != b[i]) { return a[i] > b[i]; } }
	return false;
}

/** @brief Copy the tag after "/releases/tag/", accepting only [0-9A-Za-z._-]. @param location Header value. @param out Buffer. @param size Buffer size. @return True for a non-empty, complete tag. */
inline bool tag_from_location(const char *location, char *out, size_t size) {
	static constexpr char marker[] = "/releases/tag/";
	const char *start = location ? strstr(location, marker) : nullptr;
	if (!start || !size) { return false; }
	start += sizeof(marker) - 1;
	size_t used = 0;
	for (; start[used]; ++used) {
		char c = start[used];
		bool safe = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '_' || c == '-';
		if (!safe || used + 1 >= size) { out[0] = 0; return false; }
		out[used] = c;
	}
	out[used] = 0;
	return used > 0;
}
}

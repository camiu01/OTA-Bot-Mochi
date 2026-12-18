/**
 * @file quick_web.h
 * @brief Read and replace the quick panel layout from the settings session.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "face_web.h"
#include "../ui/quick_panel.h"

namespace quick_web {
/** @brief Send the eight slots and every shortcut name. @param s Server. @param code HTTP status. */
inline void state(WebServer &s, int code = 200) {
	quick_panel::load();
	String json = "{\"slots\":[";
	for (uint8_t i = 0; i < quick_panel::SLOTS; ++i) { if (i) { json += ','; } json += String(uint8_t(quick_panel::state().slot[i])); }
	json += "],\"items\":[";
	for (uint8_t i = 0; i < uint8_t(quick_panel::Item::Count); ++i) {
		if (i) { json += ','; }
		json += face_web::quoted(tr(quick_panel::label(quick_panel::Item(i))));
	}
	face_web::headers(s); s.send(code, "application/json", json + "]}");
}

/**
 * @brief Check a form of slots s0-s7: each a known shortcut, none twice.
 * @param s Server. @param out Parsed layout. @return Valid.
 */
inline bool parse(WebServer &s, quick_panel::Item (&out)[quick_panel::SLOTS]) {
	uint16_t seen = 0;
	for (uint8_t i = 0; i < quick_panel::SLOTS; ++i) {
		const char key[3] = {'s', char('0' + i), 0};
		const String raw = s.arg(key);
		if (!s.hasArg(key) || raw.length() < 1 || raw.length() > 2) { return false; }
		uint8_t value = 0;
		for (size_t c = 0; c < raw.length(); ++c) {
			if (raw[c] < '0' || raw[c] > '9') { return false; }
			value = uint8_t(value * 10 + (raw[c] - '0'));
		}
		if (value >= uint8_t(quick_panel::Item::Count) || (seen & (1u << value))) { return false; }
		seen |= uint16_t(1u << value); out[i] = quick_panel::Item(value);
	}
	return true;
}

/** @brief Replace and store the layout. @param s Server. */
inline void save(WebServer &s) {
	quick_panel::Item next[quick_panel::SLOTS];
	if (!parse(s, next)) { s.send(400, "application/json", "{\"error\":\"Invalid quick panel\"}"); return; }
	quick_panel::load();
	for (uint8_t i = 0; i < quick_panel::SLOTS; ++i) { quick_panel::state().slot[i] = next[i]; }
	state(s, quick_panel::save() ? 200 : 507);
}
}

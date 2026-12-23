/**
 * @file dash_layout.h
 * @brief What the five places of the Drive home show, with sensor names, scales and warnings.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../link/link_protocol.h"
#include "obd_state.h"
#include <string.h>

/** @brief Stored sources: append only. OBD values follow DASH_OBD in ObdValue order. */
enum DashSource : uint8_t {
	DASH_NONE, DASH_LEAN, DASH_PITCH, DASH_G, DASH_TIME, DASH_TRIP, DASH_TURN,
	DASH_SPEED = 16, DASH_RPM = 17, DASH_OBD = 17, DASH_OBD_LAST = 33, DASH_SENSOR = 64
};
/** @brief Stored sensor names: append only. Auto shows the kind of reading. */
enum class DashName : uint8_t { Auto, Oil, Fuel, Boost, Battery, Water, OilTemp, Air, Rpm, Speed, Mixture, Level, Count };
constexpr uint8_t DASH_SLOTS = 5, DASH_OFF = 255;
/** @brief Stored gauge looks: append only. The first four match the RPM gauge setting; Auto follows it. */
enum class DashStyle : uint8_t { Bar, Shift, Dial, Number, Auto, Count };
constexpr size_t DASH_SLOT_BYTES = 15, DASH_BYTES = 3 + DASH_SLOTS * DASH_SLOT_BYTES;

/** @brief One place. Limits are steps of dash_scale(); only sensors use the address, reading, kind and name. */
struct DashSlot {
	uint8_t source = DASH_NONE;
	uint8_t mac[LINK_MAC_BYTES] = {};
	uint8_t reading = 0;
	LinkKind kind = LinkKind::Generic;
	DashName name = DashName::Auto;
	uint8_t least = 0, most = 0, low = DASH_OFF, high = DASH_OFF;	/**< Gauge ends, then warnings or DASH_OFF. */
	DashStyle style = DashStyle::Auto;
};
/** @brief CSV recording on microSD: append only. */
enum class DashRecord : uint8_t { Off, Home, All, Count };
/** @brief Slot 0 is the large one. */
struct DashLayout { DashSlot slot[DASH_SLOTS]; bool imperial = false; DashRecord record = DashRecord::Off; };	/**< imperial changes only what is shown: mph, F, psi, ft. */

/** @brief How a reading is shown and which limits can be chosen. */
struct DashScale { float base, step; uint8_t steps, decimals; float unit_milli; const char *unit; };

/** @brief Does this place have a gauge style? @param v Slot. @return OBD value or sensor. */
inline bool dash_gauged(const DashSlot &v) { return v.source >= DASH_SPEED; }
/** @brief Can the user set its ends and warnings? RPM follows the MAX RPM setting. @param v Slot. @return Ranged. */
inline bool dash_ranged(const DashSlot &v) { return dash_gauged(v) && v.source != DASH_RPM; }
/** @brief Scale of an engine value. @param source Source. @return Scale. */
inline DashScale dash_engine_scale(uint8_t source) {
	switch (source == DASH_SPEED ? 0 : source - DASH_OBD) {
		case 0: return {0, 1, 250, 0, 1000, "KM/H"};
		case OBD_V_COOLANT: case OBD_V_INTAKE: case OBD_V_AMBIENT: return {-40, 1, 250, 0, 1000, "C"};
		case OBD_V_BATTERY: case OBD_V_ECU: return {0, 0.1f, 200, 1, 1000, "V"};
		case OBD_V_MAP: case OBD_V_BARO: return {0, 1, 250, 0, 1000, "KPA"};
		case OBD_V_TIMING: return {-64, 1, 128, 0, 1000, ""};
		case OBD_V_STFT: case OBD_V_LTFT: return {-100, 1, 200, 0, 1000, "%"};
		case OBD_V_O2: return {0, 0.01f, 130, 2, 1000, "V"};
		case OBD_V_MAF: return {0, 2, 250, 0, 1000, "G/S"};
		case OBD_V_RUNTIME: return {0, 1, 250, 0, 1000, "MIN"};
		default: return {0, 1, 100, 0, 1000, "%"};
	}
}
/** @brief Scale of a place. @param v Slot; the name decides the range of plain sensor numbers. @return Scale. */
inline DashScale dash_scale(const DashSlot &v) {
	if (v.source != DASH_SENSOR) { return dash_engine_scale(v.source); }
	switch (v.kind) {
		case LinkKind::Temperature: return {-40, 1, 250, 0, 1000, "C"};
		case LinkKind::Humidity: return {0, 1, 100, 0, 1000, "%"};
		case LinkKind::Pressure: return {-1, 0.05f, 250, 2, 1000000, "BAR"};	// Nodes send hPa.
		case LinkKind::Distance: return {0, 0.05f, 200, 2, 1000, "M"};
		case LinkKind::Voltage: return {0, 0.1f, 200, 1, 1000, "V"};
		default: break;
	}
	if (v.name == DashName::Rpm) { return {0, 50, 200, 0, 1000, ""}; }
	if (v.name == DashName::Mixture) { return {0, 0.1f, 250, 1, 1000, ""}; }
	return {0, 1, 250, 0, 1000, ""};
}
/** @brief Convert a shown value and its scale to imperial units; others stay. @param s Scale, changed. @param shown Value. @return Converted value. */
inline float dash_imperial(DashScale &s, float shown) {
	if (!strcmp(s.unit, "C")) { s.unit = "F"; return shown * 1.8f + 32; }
	if (!strcmp(s.unit, "KM/H")) { s.unit = "MPH"; return shown * 0.621371f; }
	if (!strcmp(s.unit, "BAR")) { s.unit = "PSI"; s.decimals = 0; return shown * 14.5038f; }
	if (!strcmp(s.unit, "M")) { s.unit = "FT"; s.decimals = 1; return shown * 3.28084f; }
	return shown;
}
/** @brief Value of a limit. @param s Scale. @param at Step. @return Shown unit. */
inline float dash_limit(const DashScale &s, uint8_t at) { return s.base + s.step * at; }
/** @brief Give a place its usual ends and no warnings. @param v Slot whose source, kind and name are set. */
inline void dash_defaults(DashSlot &v) {
	v.least = v.most = 0; v.low = v.high = DASH_OFF;
	if (!dash_ranged(v)) { return; }
	const DashScale s = dash_scale(v);
	v.most = s.steps;
	const char unit = s.unit[0];
	if (unit == 'C') { v.least = 80; v.most = 170; }	// 40 to 130 C.
	if (unit == 'V' && s.steps == 200) { v.least = 100; v.most = 160; }	// 10 to 16 V.
	if (unit == 'B') { v.least = v.name == DashName::Boost ? 0 : 20; v.most = v.name == DashName::Boost ? 60 : 220; }	// -1 to 2, or 0 to 10 bar.
	if (v.source == DASH_SPEED) { v.most = 200; }
}
/** @brief New place for a source that needs no address. @param source Source. @return Slot. */
inline DashSlot dash_slot(uint8_t source) { DashSlot v; v.source = source; dash_defaults(v); return v; }
/** @brief Is this place inside its limits? @param v Slot. @return Valid. */
inline bool dash_valid(const DashSlot &v) {
	if (v.style >= DashStyle::Count || (v.source > DASH_TURN && v.source < DASH_SPEED) || (v.source > DASH_OBD_LAST && v.source != DASH_SENSOR)) { return false; }
	if (v.source == DASH_SENSOR && (v.reading >= LINK_MAX_READINGS || v.kind > LinkKind::Voltage || v.name >= DashName::Count || (v.mac[0] & 1))) { return false; }
	if (!dash_ranged(v)) { return true; }
	const uint8_t steps = dash_scale(v).steps;
	return v.least < v.most && v.most <= steps && (v.low == DASH_OFF || v.low <= steps) && (v.high == DASH_OFF || v.high <= steps);
}
/** @brief Is a reading outside its warnings? @param v Slot. @param shown Value in the shown unit. @return Warn. */
inline bool dash_warns(const DashSlot &v, float shown) {
	const DashScale s = dash_scale(v);
	return (v.low != DASH_OFF && shown < dash_limit(s, v.low)) || (v.high != DASH_OFF && shown > dash_limit(s, v.high));
}
/** @brief Position on the bar. @param v Slot. @param shown Value in the shown unit. @return 0 to 1000. */
inline int32_t dash_permille(const DashSlot &v, float shown) {
	const DashScale s = dash_scale(v);
	const float least = dash_limit(s, v.least), share = (shown - least) / (dash_limit(s, v.most) - least);
	return share <= 0 ? 0 : (share >= 1 ? 1000 : int32_t(share * 1000));
}
/** @brief Does any place need this radio? @param v Layout. @param sensors ESP-NOW instead of OBD. @return Needed. */
inline bool dash_needs(const DashLayout &v, bool sensors) {
	for (const DashSlot &s : v.slot) { if (sensors ? s.source == DASH_SENSOR : s.source >= DASH_SPEED && s.source <= DASH_OBD_LAST) { return true; } }
	return false;
}
/** @brief Ready-made layouts. */
enum DashPreset : uint8_t { DASH_CLASSIC, DASH_BIKE, DASH_CAR, DASH_NO_OBD, DASH_PRESETS };
/** @brief Build a ready-made layout. @param preset Preset. @return Layout in metric units. */
inline DashLayout dash_preset(uint8_t preset) {
	static const uint8_t sources[DASH_PRESETS][DASH_SLOTS] = {
		{DASH_LEAN, DASH_PITCH, DASH_G, DASH_SPEED, DASH_RPM},
		{DASH_LEAN, DASH_G, DASH_PITCH, DASH_TIME, DASH_TRIP},
		{DASH_RPM, DASH_SPEED, DASH_OBD + OBD_V_COOLANT, DASH_OBD + OBD_V_FUEL, DASH_OBD + OBD_V_BATTERY},
		{DASH_TIME, DASH_TRIP, DASH_TURN, DASH_G, DASH_PITCH}
	};
	DashLayout v;
	for (uint8_t i = 0; i < DASH_SLOTS; ++i) { v.slot[i] = dash_slot(sources[preset < DASH_PRESETS ? preset : 0][i]); }
	return v;
}
/** @brief Look used until the user chooses: the former Drive home. @return Layout. */
inline DashLayout dash_default() { return dash_preset(DASH_CLASSIC); }

namespace dash_detail {
inline uint8_t checksum(const uint8_t *bytes) {
	uint8_t sum = 0x5A;
	for (size_t i = 0; i + 1 < DASH_BYTES; ++i) { sum = uint8_t((sum << 1 | sum >> 7) ^ bytes[i]); }
	return sum;
}
}
/** @brief Encode a layout. @param v Layout. @param out Record. @return False when a place is invalid. */
inline bool dash_encode(const DashLayout &v, uint8_t (&out)[DASH_BYTES]) {
	uint8_t *p = out;
	*p++ = 1; *p++ = uint8_t(v.imperial | uint8_t(v.record) << 1);
	for (const DashSlot &s : v.slot) {
		if (!dash_valid(s)) { return false; }
		*p++ = s.source; memcpy(p, s.mac, LINK_MAC_BYTES); p += LINK_MAC_BYTES;
		*p++ = s.reading; *p++ = uint8_t(s.kind); *p++ = uint8_t(s.name);
		*p++ = s.least; *p++ = s.most; *p++ = s.low; *p++ = s.high; *p++ = uint8_t(s.style);
	}
	*p = dash_detail::checksum(out);
	return true;
}
/** @brief Decode a record. @param in Bytes. @param size Length. @param v Changed only on success. @return Valid. */
inline bool dash_decode(const uint8_t *in, size_t size, DashLayout &v) {
	if (size != DASH_BYTES || in[0] != 1 || in[1] >= uint8_t(DashRecord::Count) << 1 || in[DASH_BYTES - 1] != dash_detail::checksum(in)) { return false; }
	DashLayout read;
	read.imperial = in[1] & 1; read.record = DashRecord(in[1] >> 1);
	const uint8_t *p = in + 2;
	for (DashSlot &s : read.slot) {
		s.source = *p++; memcpy(s.mac, p, LINK_MAC_BYTES); p += LINK_MAC_BYTES;
		s.reading = *p++; s.kind = LinkKind(*p++); s.name = DashName(*p++);
		s.least = *p++; s.most = *p++; s.low = *p++; s.high = *p++; s.style = DashStyle(*p++);
		if (!dash_valid(s)) { return false; }
	}
	v = read;
	return true;
}

/**
 * @file drive_dash.h
 * @brief Drive home chosen by the user: one large value and four tiles from motion, OBD, sensors and phone.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../vehicle/dash_layout.h"
#include <Preferences.h>

namespace drive_dash {
struct State { DashLayout layout = dash_default(); bool loaded = false, browsing = false; };	/**< browsing: Settings lists live sensors. */
/** @brief Session state. @return Shared state. */
inline State &state() { static State value; return value; }
/** @brief Current layout, read from NVS once; an invalid record keeps the defaults. @return Layout. */
inline DashLayout &layout() {
	State &s = state();
	if (s.loaded) { return s.layout; }
	s.loaded = true;
	uint8_t bytes[DASH_BYTES] = {};
	Preferences store;
	if (!store.begin("otabot-dash", true)) { return s.layout; }
	if (store.getBytesLength("layout") == DASH_BYTES && store.getBytes("layout", bytes, DASH_BYTES) == DASH_BYTES) {
		dash_decode(bytes, DASH_BYTES, s.layout);
	}
	store.end();
	return s.layout;
}
/** @brief Store the layout after an explicit choice. @return Written. */
inline bool save() {
	uint8_t bytes[DASH_BYTES];
	Preferences store;
	if (!dash_encode(layout(), bytes) || !store.begin("otabot-dash", false)) { return false; }
	const bool ok = store.putBytes("layout", bytes, DASH_BYTES) == DASH_BYTES;
	store.end();
	return ok;
}

/** @brief Name of a sensor place. @param v Slot. @return Text. */
inline Text sensor_name(const DashSlot &v) {
	static const Text names[] = {Text::SensorValue, Text::DashOil, Text::DashFuel, Text::DashBoost, Text::DashBattery, Text::DashWater,
		Text::DashOilTemp, Text::DashAir, Text::DashRpm, Text::DashSpeed, Text::DashMixture, Text::DashLevel};
	return v.name == DashName::Auto ? sensor_label(v.kind) : names[uint8_t(v.name)];
}
/** @brief Label of a place, also used by Settings. @param v Slot. @return Text. */
inline String label(const DashSlot &v) {
	static const Text names[] = {Text::DashEmpty, Text::DriveLean, Text::DashPitch, Text::DashG, Text::DashTime, Text::DriveTrip, Text::DashTurn};
	if (v.source == DASH_SENSOR) { return tr(sensor_name(v)); }
	if (v.source == DASH_SPEED) { return tr(Text::DashSpeed); }
	if (v.source == DASH_RPM) { return tr(Text::DashRpm); }
	return v.source > DASH_RPM ? String(tr_choice(6, uint8_t(v.source - DASH_OBD))) : String(tr(names[v.source <= DASH_TURN ? v.source : 0]));
}
/** @brief Format a value or limit in the chosen units. @param v Place. @param shown Metric value. @param unit Append the unit. @return Text. */
inline String amount(const DashSlot &v, float shown, bool unit = true) {
	DashScale s = dash_scale(v);
	if (layout().imperial) { shown = dash_imperial(s, shown); }
	char text[20];
	snprintf(text, sizeof(text), "%.*f%s%s", int(s.decimals), double(shown), unit && s.unit[0] ? " " : "", unit ? s.unit : "");
	return text;
}

/** @brief One place ready to paint. */
struct Value { String text = "--"; int32_t permille = -1; bool fresh = false, warn = false; };
/** @brief Latest reading of a sensor place, found by address. @param v Slot. @param now Time. @return Value. */
inline Value sensor(const DashSlot &v, uint32_t now) {
	Value out;
	const LinkHub &hub = link_hub();
	for (uint8_t i = 0; i < hub.peers().count; ++i) {
		if (memcmp(hub.peers().peer[i].mac, v.mac, LINK_MAC_BYTES) || !hub.live(i, now) || v.reading >= hub.node(i).data.count) { continue; }
		const LinkReading r = hub.node(i).data.reading[v.reading];
		if (r.milli == LINK_NO_READING || r.kind != v.kind) { return out; }	// Another sketch may have changed the order.
		const float shown = float(r.milli) / dash_scale(v).unit_milli;
		out.text = amount(v, shown); out.permille = dash_permille(v, shown); out.fresh = true; out.warn = dash_warns(v, shown);
	}
	return out;
}
/** @brief Speed, rpm or a selectable engine value. @param v Slot. @param now Time. @return Value. */
inline Value engine(const DashSlot &v, uint32_t now) {
	Value out;
	const VehicleData d = obd_snapshot();
	const CompanionSettings &prefs = settings_get();
	if (!prefs.obd_scan) { out.text = tr(Text::Off); return out; }	// Switched off in Settings, not missing.
	const uint32_t bit = v.source == DASH_SPEED ? OBD_SPEED : (v.source == DASH_RPM ? OBD_RPM : obd_bit(uint8_t(v.source - DASH_OBD)));
	if (d.status != ObdStatus::Live || uint32_t(now - d.updated) > 3000 || !(d.valid & bit)) { return out; }
	out.fresh = true;
	if (v.source == DASH_RPM) { out.text = String(int(lroundf(d.rpm))); out.permille = int32_t(d.rpm * 10 / prefs.obd_rpm_max); return out; }
	const float shown = v.source == DASH_SPEED ? d.speed : d.value[v.source - DASH_OBD];
	out.text = amount(v, shown); out.permille = dash_permille(v, shown); out.warn = dash_warns(v, shown);
	return out;
}
/** @brief Resolve a place. @param v Slot. @param watch Clock. @param data Phone snapshot. @param now Time. @return Value. */
inline Value read(const DashSlot &v, ChronosESP32 &watch, const UiSnapshot &data, uint32_t now) {
	if (v.source == DASH_SENSOR) { return sensor(v, now); }
	if (dash_gauged(v)) { return engine(v, now); }
	Value out;
	const DriveMeter &m = drive_meter();
	char text[24];
	if (v.source == DASH_TIME) { out.fresh = clock_ready(); if (out.fresh) { out.text = watch.getHourZ() + watch.getTime(":%M"); } return out; }
	if (v.source == DASH_TURN) { out.fresh = data.navigation.active && data.navigation.distance.length(); if (out.fresh) { out.text = data.navigation.distance; } return out; }
	if (!eyes_imu_ready() || !m.tared) { return out; }
	out.fresh = true;
	if (v.source == DASH_LEAN) { drive_lean_text(text, sizeof(text), m.roll); }
	else if (v.source == DASH_PITCH) { drive_pitch_text(text, sizeof(text), m.pitch); }
	else if (v.source == DASH_G) { snprintf(text, sizeof(text), "%.2f G", double(drive_g(m))); out.warn = drive_g(m) > 0.5f; }
	else { const uint32_t s = m.trip_seconds(now); snprintf(text, sizeof(text), "%lu:%02lu", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60)); }
	out.text = text;
	return out;
}

/** @brief Lean scale to 60 degrees with the session maxima. @param gfx Canvas. @param m Meter. */
inline void lean_scale(Arduino_GFX *gfx, const DriveMeter &m) {
	const int16_t left = ui_s(40), width = LCD_WIDTH - 2 * ui_s(40), mid = left + width / 2;
	gfx->fillRoundRect(left, ui_s(119), width, ui_s(4), ui_s(2), UI_LINE);
	gfx->drawFastVLine(mid, ui_s(116), ui_s(10), UI_MUTED);
	const float lean = m.roll > 60 ? 60 : (m.roll < -60 ? -60 : m.roll);
	gfx->fillCircle(mid + int16_t(lean * (width / 2) / 60), ui_s(121), ui_s(5), UI_ACCENT);
	char text[32];
	snprintf(text, sizeof(text), "MAX L%d R%d", int(m.max_left), int(m.max_right));
	drive_center(gfx, text, 128, 1, UI_MUTED);
}
/** @brief Look of a place; Auto follows RPM GAUGE in Settings. @param v Slot. @return Style. */
inline DashStyle style(const DashSlot &v) { return v.style == DashStyle::Auto ? DashStyle(settings_get().obd_gauge) : v.style; }
/** @brief Bar or shift light in panel pixels. @param gfx Canvas. @param look Style. @param out Value. @param x Left. @param y Top. @param w Width. @param h Height. @param now Time. */
inline void strip(Arduino_GFX *gfx, DashStyle look, const Value &out, int16_t x, int16_t y, int16_t w, int16_t h, uint32_t now) {
	const uint16_t lit = out.warn ? UI_BG : (out.permille > 850 ? UI_WARM : UI_ACCENT);
	if (look == DashStyle::Bar) { ui_bar(gfx, x, y, w, h, out.permille, lit); return; }
	const bool blink = out.permille > 950 && (now / 125) % 2;	// Ten blocks, the top two warm; all blink at the end.
	for (int16_t i = 0; i < 10; ++i) {
		const bool on = out.permille >= (i + 1) * 100 - 50 && !blink;
		const uint16_t ink = out.warn ? UI_BG : (i >= 8 ? UI_WARM : UI_ACCENT);
		gfx->fillRoundRect(x + w * i / 10, y, w / 10 - ui_s(2), h, h / 4, on ? ink : UI_LINE);
	}
}
/** @brief Dial of dots on a 270 degree sweep. @param gfx Canvas. @param out Value. @param cx Center X. @param cy Center Y. @param r Radius. @param dots Last dot index. */
inline void dial(Arduino_GFX *gfx, const Value &out, int16_t cx, int16_t cy, int16_t r, int16_t dots) {
	const int16_t dot = ui_s(2) < 2 ? 2 : ui_s(2);
	for (int16_t i = 0; i <= dots; ++i) {
		const float a = (135.0f + i * 270.0f / dots) * 3.14159265f / 180.0f;
		const uint16_t ink = out.warn ? UI_BG : (i * 100 > dots * 84 ? UI_WARM : UI_ACCENT);
		gfx->fillCircle(int16_t(cx + r * cosf(a)), int16_t(cy + r * sinf(a)), dot, out.permille >= i * 1000 / dots ? ink : UI_LINE);
	}
}
/** @brief Large place at the top. @param gfx Canvas. @param v Slot. @param out Value. @param now Time. */
inline void hero(Arduino_GFX *gfx, const DashSlot &v, const Value &out, uint32_t now) {
	ui_box(gfx, ui_s(6), ui_s(56), ui_s(228), ui_s(86), out.warn ? UI_WARM : UI_CARD, !out.warn);
	if (v.source == DASH_NONE) { return; }
	const bool motion = v.source >= DASH_LEAN && v.source <= DASH_G;
	const bool waiting = motion && !out.fresh;	// Say why motion values are missing.
	const String name = waiting ? String(tr(eyes_imu_ready() ? Text::DriveHint : Text::DriveNoSensor)) : label(v);
	const uint16_t quiet = out.warn ? UI_BG : UI_MUTED, ink = out.warn ? UI_BG : (out.fresh ? UI_TEXT : UI_MUTED);
	const DashStyle look = style(v);
	if (out.permille >= 0 && look == DashStyle::Dial) {
		const uint8_t size = ui_font::width(out.text, 4) <= ui_s(136) ? 4 : 2;
		ui_label(gfx, name, ui_s(18), ui_s(64), ui_s(136), 1, quiet);
		ui_label(gfx, out.text, ui_s(18), ui_s(size == 4 ? 86 : 92), ui_s(140), size, ink);
		dial(gfx, out, ui_s(192), ui_s(102), ui_s(30), 20);
		return;
	}
	drive_center(gfx, name, 61, 1, quiet);
	const uint8_t size = ui_font::width(out.text, 5) <= ui_s(212) ? 5 : 3;
	drive_center(gfx, out.text, size == 5 ? 78 : 84, size, ink);
	if (v.source == DASH_LEAN && out.fresh) { lean_scale(gfx, drive_meter()); }
	if (out.permille >= 0 && look != DashStyle::Number) { strip(gfx, look, out, ui_s(24), ui_s(121), ui_s(192), ui_s(look == DashStyle::Shift ? 12 : 8), now); }
}
/** @brief One of the four small places. @param gfx Canvas. @param at 0 to 3. @param v Slot. @param out Value. @param now Time. */
inline void tile(Arduino_GFX *gfx, uint8_t at, const DashSlot &v, const Value &out, uint32_t now) {
	const int16_t x = ui_s(at % 2 ? 122 : 6), y = ui_s(int16_t(146 + at / 2 * 46));
	ui_box(gfx, x, y, ui_s(112), ui_s(43), out.warn ? UI_WARM : UI_CARD, !out.warn);
	if (v.source == DASH_NONE) { return; }
	const DashStyle look = out.permille < 0 ? DashStyle::Number : style(v);
	const int16_t room = ui_s(look == DashStyle::Dial ? 68 : 98);
	ui_label(gfx, label(v), x + ui_s(10), y + ui_s(3), room, 1, out.warn ? UI_BG : UI_MUTED);
	const uint8_t size = ui_font::width(out.text, ui_text_size(2)) <= room ? 2 : 1;
	ui_label(gfx, out.text, x + ui_s(10), y + ui_s(size == 2 ? 16 : 19), room, size, out.warn ? UI_BG : (out.fresh ? UI_TEXT : UI_MUTED));
	if (look == DashStyle::Dial) { dial(gfx, out, x + ui_s(92), y + ui_s(23), ui_s(13), 10); }
	else if (look != DashStyle::Number) { strip(gfx, look, out, x + ui_s(10), y + ui_s(35), ui_s(92), ui_s(4), now); }
}
}

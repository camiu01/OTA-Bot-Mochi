/**
 * @file drive_record.h
 * @brief Optional CSV recording of the Drive home, once a second while it is on screen.
 *
 * Italian uses semicolons and decimal commas, English commas and points, as Excel expects.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "drive_dash.h"
#include "../vehicle/drive_log.h"

namespace drive_record {
struct State { String header; char home[LOG_NAME] = {}, sensors[LOG_NAME] = {}; uint32_t last = 0, rows = 0; bool running = false; };
/** @brief Session state. @return Shared state. */
inline State &state() { static State value; return value; }
/** @brief Column separator of the selected language. @return Character. */
inline char separator() { return settings_get().language == 1 ? ';' : ','; }
/** @brief Make one safe CSV cell: phone text may hold separators or a formula. @param text Text. @return Cell. */
inline String cell(const String &text) {
	String out;
	for (size_t i = 0; i < text.length(); ++i) {
		const char c = text.c_str()[i];
		if (c == ',' || c == ';' || c == '"' || uint8_t(c) < ' ' || (!out.length() && strchr("=+@", c))) { continue; }
		out += c;
	}
	return out;
}
/** @brief Number with the decimal mark of the language. @param v Value. @param decimals Digits. @return Cell. */
inline String number(float v, uint8_t decimals) {
	char text[24];
	snprintf(text, sizeof(text), "%.*f", int(decimals), double(v));
	if (char *dot = separator() == ';' ? strchr(text, '.') : nullptr) { *dot = ','; }
	return text;
}
/** @brief Unit of a place in the chosen system. @param v Slot. @return Unit, or empty. */
inline String unit(const DashSlot &v) {
	if (v.source == DASH_LEAN || v.source == DASH_PITCH) { return "DEG"; }
	if (v.source == DASH_G) { return "G"; }
	if (!dash_ranged(v)) { return ""; }
	DashScale s = dash_scale(v);
	if (drive_dash::layout().imperial) { dash_imperial(s, 0); }
	return s.unit;
}
/** @brief Value of a place; empty when it has no recent data. @param v Slot. @param out Value on screen. @return Cell. */
inline String value(const DashSlot &v, const drive_dash::Value &out) {
	const DriveMeter &m = drive_meter();
	if (!out.fresh) { return ""; }
	if (v.source == DASH_LEAN) { return number(m.roll, 1); }	// Positive right, negative left.
	if (v.source == DASH_PITCH) { return number(m.pitch, 1); }	// Negative when the front is lower.
	if (v.source == DASH_G) { return number(drive_g(m), 2); }
	if (!dash_gauged(v)) { return cell(out.text); }
	const char *text = out.text.c_str(), *dot = strchr(text, '.');
	return number(strtof(text, nullptr), dot ? uint8_t(strspn(dot + 1, "0123456789")) : 0);
}
/** @brief First line and column names. @return Header; a different one starts a new file. */
inline String header() {
	const char s = separator();
	String out = "sep=";
	out += s; out += s == ';' ? "\r\nORA" : "\r\nTIME";
	for (const DashSlot &v : drive_dash::layout().slot) {
		if (v.source == DASH_NONE) { continue; }
		const String u = unit(v);
		out += s; out += cell(drive_dash::label(v)); if (u.length()) { out += " ("; out += u; out += ")"; }
	}
	return out + "\r\n";
}
/** @brief Name a new pair of files after the clock, or a random number before it is set. @param watch Clock. */
inline void name_files(ChronosESP32 &watch) {
	State &s = state();
	char stamp[24];
	if (clock_ready()) { snprintf(stamp, sizeof(stamp), "%s", watch.getTime("%Y%m%d-%H%M%S").c_str()); }
	else { snprintf(stamp, sizeof(stamp), "noclock-%06lu", (unsigned long)random(1000000L)); }
	for (char *c = stamp; *c; ++c) { if (*c == ' ' || *c == '/' || *c == ':') { *c = '-'; } }
	snprintf(s.home, sizeof(s.home), "/otabot/logs/drive-%s.csv", stamp);
	snprintf(s.sensors, sizeof(s.sensors), "/otabot/logs/sensors-%s.csv", stamp);
}
/** @brief Time cell. @param watch Clock. @param now Time. @return Date and time, or seconds since power on. */
inline String stamp(ChronosESP32 &watch, uint32_t now) { return clock_ready() ? cell(watch.getTime("%Y-%m-%d %H:%M:%S")) : String((unsigned long)(now / 1000)); }

/** @brief Append one line for every live sensor reading. @param when Time cell. @param first Write the column names. @param now Time. */
inline void sensors(const String &when, bool first, uint32_t now) {
	const LinkHub &hub = link_hub();
	const char s = separator();
	String out;
	if (first) { out = s == ';' ? "sep=;\r\nORA;NODO;NUMERO;TIPO;VALORE;UNITA'\r\n" : "sep=,\r\nTIME,NODE,NUMBER,KIND,VALUE,UNIT\r\n"; }
	for (uint8_t i = 0; i < hub.peers().count; ++i) {
		if (hub.peers().peer[i].id.role != LinkRole::Sensor || !hub.live(i, now)) { continue; }
		const LinkSensors &data = hub.node(i).data;
		for (uint8_t k = 0; k < data.count; ++k) {
			if (data.reading[k].milli == LINK_NO_READING) { continue; }
			DashSlot v; v.source = DASH_SENSOR; v.kind = data.reading[k].kind;
			DashScale scale = dash_scale(v);
			float shown = float(data.reading[k].milli) / scale.unit_milli;
			if (drive_dash::layout().imperial) { shown = dash_imperial(scale, shown); }
			out += when; out += s; out += cell(hub.peers().peer[i].id.name); out += s; out += String(int(k + 1)); out += s;
			out += cell(tr(sensor_label(v.kind))); out += s; out += number(shown, 3); out += s; out += scale.unit; out += "\r\n";
		}
	}
	if (out.length()) { log_append(LOG_SENSORS, state().sensors, out.c_str()); }
}
/** @brief Record one second of the visible Drive home when Settings asks for it. @param watch Clock. @param data Phone snapshot. @param now Time. */
inline void poll(ChronosESP32 &watch, const UiSnapshot &data, uint32_t now) {
	State &s = state();
	const DashLayout &layout = drive_dash::layout();
	if (layout.record == DashRecord::Off) { s.running = false; return; }
	if (s.running && uint32_t(now - s.last) < 1000) { return; }
	const String names = header();
	const bool fresh = !s.running || !(names == s.header) || uint32_t(now - s.last) > 600000;	// Ten minutes away is another trip.
	s.last = now;
	if (fresh) { name_files(watch); s.header = names; s.rows = 0; s.running = true; }
	const String when = stamp(watch, now);
	String row = (s.rows ? String("") : names) + when;
	for (const DashSlot &v : layout.slot) {
		if (v.source != DASH_NONE) { row += separator(); row += value(v, drive_dash::read(v, watch, data, now)); }
	}
	row += "\r\n";
	if (!log_append(LOG_HOME, s.home, row.c_str())) { return; }
	if (layout.record == DashRecord::All) { sensors(when, !s.rows, now); }
	++s.rows;
}
/** @brief Bottom line of the page: recording state, or the usual hint. @return Text. */
inline String hint() {
	if (drive_dash::layout().record == DashRecord::Off) { return tr(Text::DriveMore); }
	return tr(log_state.load() == LogState::Failed ? Text::RecordFailed : Text::Recording);
}
}

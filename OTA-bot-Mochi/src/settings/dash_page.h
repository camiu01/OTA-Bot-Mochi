/**
 * @file dash_page.h
 * @brief Settings pages that compose the Drive home and set the style, scale and warnings of each value.
 *
 * Tap a place, a group and a value. Every choice is stored at once in its own record.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "value_editor.h"
#include "../ui/context_drive.h"

namespace dash_page {
enum class View : uint8_t { Closed, Places, Presets, Groups, Items, Detail, Names, Styles, Limit };
enum Group : uint8_t { EMPTY, MOTION, ENGINE, SENSORS, OTHER, GROUPS };
struct State { View view = View::Closed; bool failed = false; int8_t armed = -1; uint8_t slot = 0, group = 0, first = 0, limit = 0; };
/** @brief Session state. @return Shared state. */
inline State &state() { static State value; return value; }
/** @brief Whether the page covers Settings. @return Open. */
inline bool open() { return state().view != View::Closed; }
/** @brief Change view; the radio runs only while sensors are listed. @param view View. */
inline void show(View view) {
	state().view = view; state().first = 0; state().armed = -1;
	drive_dash::state().browsing = view == View::Items && state().group == SENSORS;
}
/** @brief Open on the five places. */
inline void begin() { state() = State{}; drive_dash::layout(); show(View::Places); }
/** @brief Leave from any view. */
inline void close() { show(View::Closed); }
/** @brief Next recording choice: off, the five places, then every sensor too. Stored at once. */
inline void next_record() {
	DashRecord &v = drive_dash::layout().record;
	v = DashRecord((uint8_t(v) + 1) % uint8_t(DashRecord::Count));
	log_state = LogState::Idle; drive_dash::save();
}
/** @brief Recording choice as text. @return Text. */
inline const char *record_text() {
	static const Text names[] = {Text::Off, Text::Drive, Text::RecordAll};
	return tr(names[uint8_t(drive_dash::layout().record)]);
}
/** @brief Place being edited. @return Slot. */
inline DashSlot &slot() { return drive_dash::layout().slot[state().slot]; }

/** @brief Value offered at a list position. @param group Group. @param at Position. @param out Slot. @return False past the end. */
inline bool item(uint8_t group, uint8_t at, DashSlot &out) {
	out = DashSlot{};
	if (group == MOTION && at < 3) { out = dash_slot(uint8_t(DASH_LEAN + at)); return true; }
	if (group == OTHER && at < 3) { out = dash_slot(uint8_t(DASH_TIME + at)); return true; }
	if (group == ENGINE && at <= DASH_OBD_LAST - DASH_SPEED) { out = dash_slot(uint8_t(DASH_SPEED + at)); return true; }
	if (group != SENSORS) { return false; }
	const LinkHub &hub = link_hub();
	for (uint8_t i = 0; i < hub.peers().count; ++i) {
		const LinkSensors &data = hub.node(i).data;
		if (at >= data.count) { at = uint8_t(at - data.count); continue; }
		out.source = DASH_SENSOR; out.reading = at; out.kind = data.reading[at].kind;
		memcpy(out.mac, hub.peers().peer[i].mac, LINK_MAC_BYTES);
		dash_defaults(out);
		return true;
	}
	return false;
}
/** @brief Number of values in a group. @param group Group. @return Count. */
inline uint8_t items(uint8_t group) { DashSlot v; uint8_t n = 0; while (item(group, n, v)) { ++n; } return n; }
/** @brief List text; sensors show the node and its reading now. @param v Slot. @return Text. */
inline String item_text(const DashSlot &v) {
	if (v.source != DASH_SENSOR) { return drive_dash::label(v); }
	const LinkHub &hub = link_hub();
	for (uint8_t i = 0; i < hub.peers().count; ++i) {
		if (memcmp(hub.peers().peer[i].mac, v.mac, LINK_MAC_BYTES)) { continue; }
		const LinkReading &r = hub.node(i).data.reading[v.reading];
		return String(hub.peers().peer[i].id.name) + "  " + (r.milli == LINK_NO_READING ? String("--") :
			drive_dash::amount(v, float(r.milli) / dash_scale(v).unit_milli));
	}
	return "--";
}

/** @brief Limit being edited. @param v Slot. @return Stored step. */
inline uint8_t &limit(DashSlot &v) { uint8_t *all[] = {&v.least, &v.most, &v.low, &v.high}; return *all[state().limit & 3]; }
/** @brief Last first-row position of the value list; sensors take a whole row each. @param count Values. @return Row. */
inline uint8_t items_last(uint8_t count) {
	if (state().group != SENSORS) { return count ? value_editor::last_row(uint8_t(count - 1)) : 0; }
	return count > value_editor::LIST_ROWS ? uint8_t(count - value_editor::LIST_ROWS) : 0;
}
/** @brief Limit as text. @param v Slot. @param at Step or DASH_OFF. @return Text. */
inline String limit_text(const DashSlot &v, uint8_t at) {
	return at == DASH_OFF ? String(tr(Text::Off)) : drive_dash::amount(v, dash_limit(dash_scale(v), at));
}
/** @brief Store the edited limit if the place stays valid. @param at Step or DASH_OFF. @return Changed. */
inline bool set_limit(int16_t at) {
	DashSlot next = slot();
	const uint8_t steps = dash_scale(next).steps;
	const bool off = at == DASH_OFF;
	limit(next) = off ? DASH_OFF : uint8_t(at < 0 ? 0 : (at > steps ? steps : at));
	if (!dash_valid(next) || limit(next) == limit(slot())) { return false; }
	slot() = next; state().failed = !drive_dash::save();
	return true;
}
constexpr int16_t STEP_Y = 122, BAR_Y = 168, OFF_Y = 192;
/** @brief Tap on the limit view: minus, plus, bar or OFF. @param dx Design X. @param dy Design Y. @return Changed. */
inline bool limit_tap(int16_t dx, int16_t dy) {
	const uint8_t old = limit(slot()), steps = dash_scale(slot()).steps;
	const int16_t from = old == DASH_OFF ? steps / 2 : old;
	if (dy >= STEP_Y && dy < STEP_Y + 36) { return set_limit(int16_t(old == DASH_OFF ? from : from + (dx < 120 ? -1 : 1))); }
	if (dy >= BAR_Y - 6 && dy < OFF_Y - 2) { return set_limit(int16_t(int32_t(dx - 20) * steps / 200)); }
	return state().limit >= 2 && dy >= OFF_Y && dy < 222 && set_limit(DASH_OFF);
}

/** @brief One step back. */
inline void back() {
	State &s = state();
	const bool gauged = dash_gauged(slot());
	if (s.view == View::Places) { close(); }
	else if (s.view == View::Items) { show(View::Groups); }
	else if (s.view == View::Names || s.view == View::Styles || s.view == View::Limit) { show(View::Detail); }
	else { show(s.view == View::Groups && gauged ? View::Detail : View::Places); }
}
/** @brief Put a value in the place; a value with a gauge continues to its style and scale. @param v Slot. */
inline void assign(const DashSlot &v) {
	slot() = v; state().failed = !drive_dash::save();
	show(dash_gauged(v) ? View::Detail : View::Places);
}
/** @brief Choices of the open place: RPM has no limits and only sensors have a name. @return Count. */
inline uint8_t details() { return slot().source == DASH_SENSOR ? 7 : (dash_ranged(slot()) ? 6 : 2); }
/** @brief Tap on the detail view. @param entry List position. @return Changed. */
inline bool detail_tap(int16_t entry) {
	if (entry >= details()) { return false; }
	if (entry >= 2 && entry < 6) { state().limit = uint8_t(entry - 2); }
	show(entry == 0 ? View::Groups : (entry == 1 ? View::Styles : (entry == 6 ? View::Names : View::Limit)));
	return true;
}
/** @brief Process a released tap. @param x Pixel X. @param y Pixel Y. @return View changed. */
inline bool tap(int16_t x, int16_t y) {
	State &s = state();
	const int16_t dx = int16_t(int32_t(x) * 100 / ui_scale()), dy = int16_t(int32_t(y) * 100 / ui_scale());
	if (dy >= 224) { back(); return true; }
	if (s.view == View::Limit) { return limit_tap(dx, dy); }
	int16_t entry = value_editor::entry_at(dx, dy, s.first);
	if (entry < 0) { return false; }
	if (s.view == View::Items && s.group == SENSORS) { entry /= 2; }
	if (s.view == View::Places) {
		if (entry == 6) { show(View::Presets); return true; }
		if (entry == 7) { drive_dash::layout().imperial = !drive_dash::layout().imperial; s.failed = !drive_dash::save(); return true; }
		s.slot = uint8_t(entry < 2 ? 0 : entry - 1);	// The large place spans both columns.
		show(dash_gauged(slot()) ? View::Detail : View::Groups);
		return true;
	}
	if (s.view == View::Presets) {
		if (entry >= DASH_PRESETS) { return false; }
		if (s.armed != entry) { s.armed = int8_t(entry); return true; }	// It replaces all five places: ask twice.
		const DashLayout old = drive_dash::layout();
		drive_dash::layout() = dash_preset(uint8_t(entry));
		drive_dash::layout().imperial = old.imperial; drive_dash::layout().record = old.record;
		s.failed = !drive_dash::save(); show(View::Places);
		return true;
	}
	if (s.view == View::Groups) {
		if (entry >= GROUPS) { return false; }
		if (entry == EMPTY) { assign(DashSlot{}); } else { s.group = uint8_t(entry); show(View::Items); }
		return true;
	}
	if (s.view == View::Detail) { return detail_tap(entry); }
	DashSlot v;
	if (s.view == View::Items) { if (entry > 250 || !item(s.group, uint8_t(entry), v)) { return false; } assign(v); return true; }
	v = slot();
	if (s.view == View::Styles) {
		v.style = DashStyle(entry / 4 * 2 + entry % 2); assign(v);	// Four large tiles, two list rows each.
		return true;
	}
	if (entry >= int16_t(DashName::Count)) { return false; }
	v.name = DashName(entry);
	const DashScale was = dash_scale(slot()), is = dash_scale(v);
	if (was.step != is.step || was.steps != is.steps || (v.name == DashName::Boost) != (slot().name == DashName::Boost)) { dash_defaults(v); }
	assign(v);
	return true;
}
/** @brief Scroll the value or name list. @param direction +1 down, -1 back. @return View changed. */
inline bool scroll(int8_t direction) {
	State &s = state();
	if (s.view == View::Items) { return value_editor::scroll_rows(s.first, items_last(items(s.group)), direction); }
	return s.view == View::Names && value_editor::scroll_rows(s.first, value_editor::last_row(uint8_t(DashName::Count) - 1), direction);
}

/** @brief Paint the limit view. @param gfx Canvas. */
inline void draw_limit(Arduino_GFX *gfx) {
	const uint8_t at = limit(slot()), steps = dash_scale(slot()).steps;
	ui_center(gfx, limit_text(slot(), at), 80, 3, at == DASH_OFF ? UI_MUTED : UI_TEXT);
	ui_button(gfx, ui_s(4), ui_s(STEP_Y), ui_s(112), ui_s(36), "-");
	ui_button(gfx, ui_s(119), ui_s(STEP_Y), ui_s(112), ui_s(36), "+");
	ui_bar(gfx, ui_s(20), ui_s(BAR_Y), ui_s(200), ui_s(14), at == DASH_OFF ? 0 : int32_t(at) * 1000 / steps, UI_ACCENT);
	if (state().limit >= 2) { ui_button(gfx, ui_s(60), ui_s(OFF_Y), ui_s(120), ui_s(28), tr(Text::Off), at == DASH_OFF); }
}
/** @brief Paint the five places in the shape of the Drive home. @param gfx Canvas. */
inline void draw_places(Arduino_GFX *gfx) {
	const DashLayout &v = drive_dash::layout();
	ui_button(gfx, ui_s(4), ui_s(value_editor::LIST_Y), ui_s(227), ui_s(value_editor::LIST_TALL), drive_dash::label(v.slot[0]), true);
	for (uint8_t i = 1; i < DASH_SLOTS; ++i) {
		const int16_t y = int16_t(value_editor::LIST_Y + (i + 1) / 2 * value_editor::LIST_STEP);
		ui_button(gfx, ui_s(i % 2 ? 4 : 119), ui_s(y), ui_s(112), ui_s(value_editor::LIST_TALL), drive_dash::label(v.slot[i]));
	}
	const int16_t y = int16_t(value_editor::LIST_Y + 3 * value_editor::LIST_STEP);
	ui_button(gfx, ui_s(4), ui_s(y), ui_s(112), ui_s(value_editor::LIST_TALL), tr(Text::DashReady));
	ui_button(gfx, ui_s(119), ui_s(y), ui_s(112), ui_s(value_editor::LIST_TALL), v.imperial ? "MPH F PSI" : "KM/H C BAR");
}
/** @brief Title of the current view. @return Text. */
inline String title() {
	static const Text limits[] = {Text::DashMin, Text::DashMax, Text::DashLow, Text::DashHigh};
	const State &s = state();
	if (s.failed) { return tr(Text::Failed); }
	if (s.view == View::Places) { return tr(Text::QuickPick); }
	if (s.view == View::Presets) { return tr(s.armed < 0 ? Text::DashReady : Text::DashReplace); }
	if (s.view == View::Detail) { return drive_dash::label(slot()); }
	if (s.view == View::Limit) { return drive_dash::label(slot()) + ": " + tr(limits[s.limit & 3]); }
	if (s.view == View::Styles) { return drive_dash::label(slot()) + ": " + tr(Text::DashStyle); }
	return tr(s.view == View::Names ? Text::DashName : Text::QuickPut);
}
/** @brief Paint the choices of one place. @param gfx Canvas. */
inline void draw_detail(Arduino_GFX *gfx) {
	value_editor::draw_entries(gfx, uint8_t(details() - 1), 0, -1, [](uint8_t i) -> String {
		static const Text names[] = {Text::DashChange, Text::DashStyle, Text::DashMin, Text::DashMax, Text::DashLow, Text::DashHigh, Text::DashName};
		const DashSlot &v = slot();
		if (i < 2 || i == 6) { return String(tr(names[i])); }
		const uint8_t limits[] = {v.least, v.most, v.low, v.high}, at = limits[i - 2];
		if (at == DASH_OFF) { return String(tr(names[i])) + " " + tr(Text::Off); }
		return String(tr(names[i])) + " " + drive_dash::amount(v, dash_limit(dash_scale(v), at), false);	// No room for the unit.
	});
}
/** @brief Paint the values of a group. @param gfx Canvas. */
inline void draw_items(Arduino_GFX *gfx) {
	State &s = state();
	const uint8_t count = items(s.group), last = items_last(count);
	if (s.first > last) { s.first = last; }
	if (!count) {
		ui_center(gfx, tr(link_hub().sensors() ? Text::DashWaiting : Text::SensorNone), 120, 1, UI_TEXT);
		ui_center(gfx, tr(Text::DashPairHint), 140, 1, UI_MUTED);
		return;
	}
	auto name = [&](uint8_t i) { DashSlot v; item(s.group, i, v); return item_text(v); };
	if (s.group != SENSORS) { value_editor::draw_entries(gfx, uint8_t(count - 1), s.first, -1, name); return; }
	for (uint8_t row = 0; row < value_editor::LIST_ROWS && s.first + row < count; ++row) {
		ui_button(gfx, ui_s(4), ui_s(int16_t(value_editor::LIST_Y + row * value_editor::LIST_STEP)), ui_s(227), ui_s(value_editor::LIST_TALL), name(uint8_t(s.first + row)));
	}
	if (!last) { return; }
	gfx->fillRoundRect(ui_s(234), ui_s(value_editor::LIST_Y), ui_s(3), ui_s(145), ui_s(1), UI_LINE);
	gfx->fillRoundRect(ui_s(234), ui_s(int16_t(value_editor::LIST_Y + s.first * 80 / last)), ui_s(3), ui_s(65), ui_s(1), UI_ACCENT);
}
/** @brief Paint the current view. @param gfx Canvas. */
inline void draw(Arduino_GFX *gfx) {
	State &s = state();
	gfx->fillRect(0, ui_s(52), LCD_WIDTH, int16_t(LCD_HEIGHT - ui_s(52)), UI_BG);
	ui_center(gfx, title(), 58, 1, s.failed ? UI_WARM : UI_ACCENT);
	if (s.view == View::Places) { draw_places(gfx); }
	if (s.view == View::Limit) { draw_limit(gfx); }
	if (s.view == View::Detail) { draw_detail(gfx); }
	if (s.view == View::Presets) {
		value_editor::draw_entries(gfx, DASH_PRESETS - 1, 0, s.armed, [](uint8_t i) {
			static const Text names[] = {Text::DashClassic, Text::DashBike, Text::DashCar, Text::DashNoObd};
			return String(tr(names[i]));
		});
	}
	if (s.view == View::Groups) {
		value_editor::draw_entries(gfx, GROUPS - 1, 0, -1, [](uint8_t i) {
			static const Text names[] = {Text::DashEmpty, Text::DashMotion, Text::DriveObd, Text::Sensors, Text::DashOther};
			return String(tr(names[i]));
		});
	}
	if (s.view == View::Styles) {
		for (uint8_t i = 0; i < OBD_GAUGES; ++i) { value_editor::draw_gauge_tile(gfx, i, i == uint8_t(drive_dash::style(slot()))); }
	}
	if (s.view == View::Names) {
		value_editor::draw_entries(gfx, uint8_t(DashName::Count) - 1, s.first, int16_t(slot().name), [](uint8_t i) {
			DashSlot v = slot(); v.name = DashName(i);
			return String(tr(drive_dash::sensor_name(v)));
		});
	}
	if (s.view == View::Items) { draw_items(gfx); }
	value_editor::draw_footer(gfx, tr(s.view == View::Places ? Text::EditorDone : Text::Back));
}
}

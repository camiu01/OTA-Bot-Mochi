/**
 * @file value_editor.h
 * @brief Full-screen slider, choice list and color picker shared by Settings and the quick panel.
 *
 * Values change in RAM while the finger slides; SAVE in Settings persists them. The editor
 * owns every gesture while it is open, so dragging a bar never changes page.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <Arduino_GFX_Library.h>
#include "settings.h"
#include "settings_help.h"
#include "style_preview.h"
#include "../power/backlight.h"
#include "../ui/i18n.h"
#include "../ui/ui_font.h"
#include "../ui/ui_theme.h"

namespace value_editor {
enum class Format : uint8_t { Percent, Seconds, Hour, Rpm, List };
enum class Bar : uint8_t { None, Value, Hue, Intensity, Outside };
struct Spec {
	Text label;
	uint8_t least, most, step;	/**< On a list, step is the tr_choice group of its names. */
	Format format;
	uint8_t CompanionSettings::*value;	/**< Null on IdleDim, which joins a switch and its delay. */
};
/** Numeric settings; the order is private, callers look them up by label. */
static const Spec specs[] = {
	{Text::DayLevel, 5, 90, 1, Format::Percent, &CompanionSettings::brightness},
	{Text::NightLevel, 1, 20, 1, Format::Percent, &CompanionSettings::night_brightness},
	{Text::Level, 0, VOLUME_MAX, 1, Format::Percent, &CompanionSettings::sound_level},
	{Text::AlertSeconds, 5, 120, 5, Format::Seconds, &CompanionSettings::alert_seconds},
	{Text::HomeSeconds, 0, 240, 5, Format::Seconds, &CompanionSettings::home_seconds},
	{Text::NightStart, 0, 23, 1, Format::Hour, &CompanionSettings::night_start},
	{Text::NightEnd, 0, 23, 1, Format::Hour, &CompanionSettings::night_end},
	{Text::ObdRpmMax, 30, 120, 5, Format::Rpm, &CompanionSettings::obd_rpm_max},
	{Text::ObdSlot1, 0, OBD_SLOT_CHOICES - 1, 6, Format::List, &CompanionSettings::obd_slot1},
	{Text::ObdSlot2, 0, OBD_SLOT_CHOICES - 1, 6, Format::List, &CompanionSettings::obd_slot2},
	{Text::ObdSlot3, 0, OBD_SLOT_CHOICES - 1, 6, Format::List, &CompanionSettings::obd_slot3},
	{Text::ObdSlot4, 0, OBD_SLOT_CHOICES - 1, 6, Format::List, &CompanionSettings::obd_slot4},
	{Text::EyesLabel, 0, EYE_STYLE_COUNT - 1, 0, Format::List, &CompanionSettings::style},
	{Text::ObdGauge, 0, OBD_GAUGES - 1, 7, Format::List, &CompanionSettings::obd_gauge},
	{Text::IdleDim, 0, DIM_DELAYS, 0, Format::List, nullptr},
};
struct ColorSpec {
	Text label;
	bool standard;	/**< The first choice is the default look, not a preset. */
	uint8_t CompanionSettings::*choice, CompanionSettings::*hue, CompanionSettings::*sat;
	/** @brief Choice index of the custom color. @return Index. */
	uint8_t custom() const { return uint8_t(COLOR_PRESETS + standard); }
};
static const ColorSpec color_specs[] = {
	{Text::ColorLabel, false, &CompanionSettings::color, &CompanionSettings::eye_hue, &CompanionSettings::eye_sat},
	{Text::UiColorLabel, true, &CompanionSettings::ui_color, &CompanionSettings::ui_hue, &CompanionSettings::ui_sat},
	{Text::TextColor, true, &CompanionSettings::text_color, &CompanionSettings::text_hue, &CompanionSettings::text_sat},
	{Text::CardColor, true, &CompanionSettings::card_color, &CompanionSettings::card_hue, &CompanionSettings::card_sat},
};
/** Choice list: two columns, four rows in view, scrolled by swipes. */
constexpr uint8_t LIST_ROWS = 4;
struct State {
	const Spec *spec = nullptr;
	const ColorSpec *color = nullptr;
	Bar grab = Bar::None;
	uint8_t first = 0;	/**< First list row in view. */
};
/** @brief Session state. @return Shared state. */
inline State &state() { static State value; return value; }
/** @brief Whether the editor covers the page. @return Open. */
inline bool open() { return state().spec || state().color; }

/** @brief Whether the open setting picks from named choices. @return List view. */
inline bool list() { return state().spec && state().spec->format == Format::List; }
/** @brief Last first-row position of a list. @param most Last index. @return Row, 0 when everything fits. */
inline uint8_t last_row(uint8_t most) { return most / 2 + 1 > LIST_ROWS ? uint8_t(most / 2 + 1 - LIST_ROWS) : 0; }
/** @brief Last first-row position of the open list. @return Row. */
inline uint8_t list_last() { return last_row(state().spec->most); }
/** @brief Stored value of a setting. @param spec Setting. @return Value or list index. */
inline uint8_t current(const Spec &spec) {
	const CompanionSettings &p = settings_get();
	return spec.value ? p.*(spec.value) : uint8_t(p.dim ? p.dim_delay + 1 : 0);
}

/** @brief Open the editor of a setting. @param label Its row label. @return False when it has none. */
inline bool begin(Text label) {
	state() = State{};
	for (const Spec &spec : specs) {
		if (spec.label != label) { continue; }
		state().spec = &spec;
		if (list()) { state().first = current(spec) / 2 < list_last() ? uint8_t(current(spec) / 2) : list_last(); }
		return true;
	}
	for (const ColorSpec &spec : color_specs) { if (spec.label == label) { state().color = &spec; return true; } }
	return false;
}
/** @brief Close and bring back the brightness that applies now. */
inline void close() { state() = State{}; settings_apply(); }

/** @brief Display text of a numeric setting. @param spec Setting. @param v Stored value. @return Text with unit. */
inline String text(const Spec &spec, uint8_t v) {
	if (spec.format == Format::Percent) { return String(settings_percent(v, spec.least, spec.most)) + "%"; }
	if (spec.format == Format::Seconds) { return v ? String(v) + " S" : String(tr(Text::Off)); }
	if (spec.format == Format::Rpm) { return String(unsigned(v) * 100); }
	if (!spec.value) {
		const uint16_t s = v ? settings_dim_seconds(uint8_t(v - 1)) : 0;
		return !v ? String(tr(Text::Off)) : (s < 60 ? String(s) + " S" : String(s / 60) + " MIN");
	}
	if (spec.format == Format::List) { return tr_choice(spec.step, v); }
	return String(v < 10 ? "0" : "") + String(v) + ":00";
}
/** @brief Display text looked up by row label. @param label Row label. @return Text, empty when unknown. */
inline String text(Text label) {
	for (const Spec &spec : specs) { if (spec.label == label) { return text(spec, current(spec)); } }
	return "";
}

/** @brief Store a value and light the screen with it when it is a brightness. @param v Stored value. @return Accepted. */
inline bool store(uint8_t v) {
	const Spec &spec = *state().spec;
	CompanionSettings p = settings_get();
	if (spec.value) { p.*(spec.value) = v; } else { p.dim = v; if (v) { p.dim_delay = uint8_t(v - 1); } }
	if (!settings_update(p)) { return false; }
	if (spec.label == Text::DayLevel || spec.label == Text::NightLevel) {
		backlight_configure(v, p.dim, uint32_t(settings_dim_seconds(p.dim_delay)) * 1000);
	}
	return true;
}
/** @brief Move by one button press: 5% on percentages, one step elsewhere. @param direction -1 or 1. @return Changed. */
inline bool nudge(int8_t direction) {
	const Spec &spec = *state().spec;
	const int16_t span = spec.most - spec.least;
	const int16_t step = spec.format == Format::Percent ? (span + 10) / 20 : spec.step;
	int16_t v = settings_get().*(spec.value);
	// A refused value (night start equal to its end) is skipped, not a dead button.
	for (uint8_t tries = 0; tries < 2; ++tries) {
		v = int16_t(v + direction * step);
		if (spec.format == Format::Hour) { v = int16_t((v + 24) % 24); }
		v = v < spec.least ? spec.least : (v > spec.most ? spec.most : v);
		if (store(uint8_t(v))) { return true; }
	}
	return false;
}

/** @brief Move a list view by three rows. @param first First row in view. @param last Its limit. @param direction +1 down, -1 back. @return View changed. */
inline bool scroll_rows(uint8_t &first, uint8_t last, int8_t direction) {
	if (direction > 0 ? first >= last : !first) { return false; }
	const int16_t next = int16_t(first + direction * 3);
	first = uint8_t(next < 0 ? 0 : (next > last ? last : next));
	return true;
}
/** @brief Scroll the choice list. @param direction +1 down the list, -1 back. @return View changed. */
inline bool scroll(int8_t direction) { return list() && scroll_rows(state().first, list_last(), direction); }
constexpr int16_t LIST_Y = 72, LIST_STEP = 37, LIST_TALL = 34;
/** @brief List entry under a point. @param dx Design X. @param dy Design Y. @param first First row in view. @return Index, possibly past the end, or -1. */
inline int16_t entry_at(int16_t dx, int16_t dy, uint8_t first) {
	if (dy < LIST_Y || (dy - LIST_Y) % LIST_STEP >= LIST_TALL || (dy - LIST_Y) / LIST_STEP >= LIST_ROWS) { return -1; }
	return int16_t((first + (dy - LIST_Y) / LIST_STEP) * 2 + (dx >= 118));
}
/** @brief Whether the open list shows four large tiles with a drawing. @return RPM gauge list. */
inline bool tiles() { return state().spec && state().spec->label == Text::ObdGauge; }
constexpr int16_t TILE_TALL = LIST_STEP + LIST_TALL;	/**< A tile covers two list rows. */
/** @brief Pick a list entry and close. @param dx Design X. @param dy Design Y. @return Changed. */
inline bool list_tap(int16_t dx, int16_t dy) {
	int16_t index = entry_at(dx, dy, state().first);
	if (tiles() && index >= 0) { index = int16_t(index / 4 * 2 + index % 2); }
	if (index < 0 || index > state().spec->most || !store(uint8_t(index))) { return false; }
	close();
	return true;
}

constexpr int16_t BAR_X = 20, BAR_W = 200, BAR_H = 26, VALUE_Y = 140, HUE_Y = 146, INTENSITY_Y = 188;
/** @brief Bar under a design row. @param y Design Y. @return Bar, or Outside. */
inline Bar bar_at(int16_t y) {
	if (state().spec) { return y >= VALUE_Y - 8 && y < VALUE_Y + BAR_H + 8 ? Bar::Value : Bar::Outside; }
	if (y >= HUE_Y - 12 && y < HUE_Y + BAR_H + 4) { return Bar::Hue; }
	return y >= INTENSITY_Y - 12 && y < INTENSITY_Y + BAR_H + 8 ? Bar::Intensity : Bar::Outside;
}
/** @brief Follow a held finger along the bar it first touched. @param pressed Contact. @param x Pixel X. @param y Pixel Y. @return Value changed. */
inline bool drag(bool pressed, int16_t x, int16_t y) {
	State &s = state();
	if (!pressed || list()) { s.grab = Bar::None; return false; }
	if (s.grab == Bar::None) { s.grab = bar_at(int16_t(int32_t(y) * 100 / ui_scale())); }
	if (s.grab == Bar::Outside) { return false; }
	int32_t at = int32_t(x - ui_s(BAR_X)) * 1000 / ui_s(BAR_W);
	at = at < 0 ? 0 : (at > 1000 ? 1000 : at);
	if (s.grab == Bar::Value) {
		const Spec &spec = *s.spec;
		const int32_t steps = (spec.most - spec.least) / spec.step;
		const uint8_t v = uint8_t(spec.least + (at * steps + 500) / 1000 * spec.step);
		return v != settings_get().*(spec.value) && store(v);
	}
	CompanionSettings p = settings_get();
	uint8_t &choice = p.*(s.color->choice), &hue = p.*(s.color->hue), &sat = p.*(s.color->sat);
	const uint8_t old_choice = choice, old_hue = hue, old_sat = sat;
	choice = s.color->custom();
	if (s.grab == Bar::Hue) { hue = uint8_t(at * 255 / 1000); if (sat < 20) { sat = 100; } }	// White has no visible hue.
	else { sat = uint8_t(at / 10); }
	return (choice != old_choice || hue != old_hue || sat != old_sat) && settings_update(p);
}

/** @brief Preset circle geometry; pickers with a default look start with it. @param i Circle. @param count Circles. @return Design center X. */
inline int16_t swatch_x(uint8_t i, uint8_t count) { return int16_t(120 - (count - 1) * 16 + i * 32); }
constexpr int16_t SWATCH_Y = 118, BUTTON_Y = 178, BUTTON_H = 36;

/** @brief Process a released tap. @param x Pixel X. @param y Pixel Y. @return Something changed. */
inline bool tap(int16_t x, int16_t y) {
	const int16_t dx = int16_t(int32_t(x) * 100 / ui_scale()), dy = int16_t(int32_t(y) * 100 / ui_scale());
	if (dy >= 224) { close(); return true; }
	if (list()) { return list_tap(dx, dy); }
	if (state().spec) {
		if (dy >= BUTTON_Y && dy < BUTTON_Y + BUTTON_H) { return nudge(dx < 120 ? -1 : 1); }
	} else if (dy >= SWATCH_Y - 16 && dy < SWATCH_Y + 15) {
		const uint8_t count = state().color->custom();
		for (uint8_t i = 0; i < count; ++i) {
			const int16_t distance = int16_t(dx - swatch_x(i, count));
			if (distance < -16 || distance >= 16) { continue; }
			CompanionSettings p = settings_get();
			p.*(state().color->choice) = i;
			return settings_update(p);
		}
	}
	const bool changed = drag(true, x, y);	// A quick tap on a bar jumps there.
	state().grab = Bar::None;
	return changed;
}

/** Painted height of the hue and intensity bars; their touch band is taller. */
constexpr int16_t COLOR_H = 20;
/** @brief Round knob of a bar. @param gfx Canvas. @param y Design Y. @param permille Position. @param ink Fill. @param tall Bar height. */
inline void knob(Arduino_GFX *gfx, int16_t y, int32_t permille, uint16_t ink, int16_t tall = BAR_H) {
	const int16_t x = int16_t(ui_s(BAR_X) + ui_s(BAR_W) * permille / 1000), mid = int16_t(ui_s(y) + ui_s(tall) / 2), r = ui_s(int16_t(tall / 2));
	gfx->fillCircle(x, mid, r + ui_s(3), UI_BG); gfx->fillCircle(x, mid, r + ui_s(1), 0xFFFF); gfx->fillCircle(x, mid, r - ui_s(3), ink);
}
/** @brief Two-column entries with a scroll mark. @param gfx Canvas. @param most Last index. @param first First row in view. @param chosen Highlighted index or -1. @param name Label of an index. @param eyes Entries are eye shapes, shown beside their name. */
template <typename Name> void draw_entries(Arduino_GFX *gfx, uint8_t most, uint8_t first, int16_t chosen, Name name, bool eyes = false) {
	for (uint8_t i = 0; i < LIST_ROWS * 2; ++i) {
		const uint8_t index = uint8_t(first * 2 + i);
		if (index > most) { break; }
		const int16_t x = ui_s(i % 2 ? 119 : 4), y = ui_s(int16_t(LIST_Y + i / 2 * LIST_STEP));
		if (!eyes) { ui_button(gfx, x, y, ui_s(112), ui_s(LIST_TALL), name(index).c_str(), index == chosen); continue; }
		const uint16_t fill = index == chosen ? UI_ACCENT : UI_CARD;
		ui_box(gfx, x, y, ui_s(112), ui_s(LIST_TALL), fill);
		style_preview(gfx, x + ui_s(22), y + ui_s(17), index, index == chosen ? UI_BG : settings_eye_rgb(settings_get()), fill);
		ui_label(gfx, name(index), x + ui_s(40), y + ui_s(13), ui_s(70), 1, index == chosen ? UI_BG : UI_TEXT);
	}
	const uint8_t last = last_row(most);
	if (!last) { return; }
	gfx->fillRoundRect(ui_s(234), ui_s(LIST_Y), ui_s(3), ui_s(145), ui_s(1), UI_LINE);
	gfx->fillRoundRect(ui_s(234), ui_s(int16_t(LIST_Y + first * 80 / last)), ui_s(3), ui_s(65), ui_s(1), UI_ACCENT);
}
/** @brief Large tile that draws an RPM gauge at two thirds, like the Drive page. @param gfx Canvas. @param style Gauge. @param chosen Current one. */
inline void draw_gauge_tile(Arduino_GFX *gfx, uint8_t style, bool chosen) {
	const int16_t x = ui_s(style % 2 ? 119 : 4), y = ui_s(int16_t(LIST_Y + style / 2 * 2 * LIST_STEP)), mid = x + ui_s(56), line = y + ui_s(28);
	if (chosen) { gfx->fillRoundRect(x - ui_s(2), y - ui_s(2), ui_s(116), ui_s(TILE_TALL + 4), ui_s(17), UI_ACCENT); }
	ui_box(gfx, x, y, ui_s(112), ui_s(TILE_TALL), UI_CARD);
	if (style == 0) { ui_bar(gfx, x + ui_s(14), line - ui_s(5), ui_s(84), ui_s(10), 660, UI_ACCENT); }
	if (style == 1) {
		for (int16_t i = 0; i < 8; ++i) {
			gfx->fillRoundRect(x + ui_s(int16_t(13 + i * 11)), line - ui_s(6), ui_s(9), ui_s(12), ui_s(2), i < 5 ? UI_ACCENT : UI_LINE);
		}
	}
	if (style == 2) {	// Eleven dots of a 270 degree sweep, in tenths of the radius.
		static const int8_t dx[] = {-7, -10, -10, -8, -5, 0, 5, 8, 10, 10, 7}, dy[] = {7, 3, -2, -6, -9, -10, -9, -6, -2, 3, 7};
		for (uint8_t i = 0; i < 11; ++i) {
			gfx->fillCircle(mid + dx[i] * ui_s(18) / 10, line + ui_s(2) + dy[i] * ui_s(18) / 10, ui_s(2), i < 7 ? UI_ACCENT : UI_LINE);
		}
	}
	if (style == 3) { ui_label(gfx, "4600", mid - ui_s(26), line - ui_s(8), ui_s(60), 2, UI_TEXT); }
	const String name = tr_choice(7, style);
	const int16_t width = ui_font::width(name, 1);
	ui_label(gfx, name, mid - width / 2, y + ui_s(54), ui_s(108), 1, UI_TEXT);
}
/** @brief Full-width button at the bottom. @param gfx Canvas. @param label Text. */
inline void draw_footer(Arduino_GFX *gfx, const char *label) {
	const int16_t bottom = LCD_HEIGHT - 4 > ui_s(280) ? int16_t(LCD_HEIGHT - 4) : ui_s(280);
	ui_button(gfx, ui_s(12), ui_s(226), ui_s(216), int16_t(bottom - ui_s(230)), label, true);
}
/** @brief Slider page body. @param gfx Canvas. */
inline void draw_value(Arduino_GFX *gfx) {
	const Spec &spec = *state().spec;
	const uint8_t v = settings_get().*(spec.value);
	const String shown = text(spec, v);
	settings_help::paragraph(gfx, settings_help::find(tr(spec.label)), 74, 2);
	ui_center(gfx, shown, 106, shown.length() > 6 ? 2 : 3, UI_TEXT);
	const int32_t permille = int32_t(v - spec.least) * 1000 / (spec.most - spec.least);
	ui_bar(gfx, ui_s(BAR_X), ui_s(VALUE_Y), ui_s(BAR_W), ui_s(BAR_H), permille, UI_ACCENT);
	knob(gfx, VALUE_Y, permille, UI_ACCENT);
	ui_button(gfx, ui_s(12), ui_s(BUTTON_Y), ui_s(104), ui_s(BUTTON_H), "-");
	ui_button(gfx, ui_s(124), ui_s(BUTTON_Y), ui_s(104), ui_s(BUTTON_H), "+");
}
/** @brief Color page body: sample, presets, hue and intensity. @param gfx Canvas. */
inline void draw_color(Arduino_GFX *gfx) {
	const CompanionSettings &p = settings_get();
	const ColorSpec &spec = *state().color;
	const uint8_t count = spec.custom(), chosen = p.*(spec.choice), hue = p.*(spec.hue), sat = p.*(spec.sat);
	const uint16_t standard = spec.label == Text::UiColorLabel ? settings_eye_rgb(p) : (spec.label == Text::TextColor ? 0xEF5D : 0x4A69);
	if (spec.label == Text::ColorLabel) {
		style_preview(gfx, LCD_WIDTH / 2, ui_s(86), p.style, settings_eye_rgb(p), UI_BG, 2);
	} else {	// A sample row with the three menu colors.
		ui_box(gfx, ui_s(50), ui_s(73), ui_s(140), ui_s(26), UI_CARD);
		gfx->fillCircle(ui_s(66), ui_s(86), ui_s(5), UI_ACCENT);
		ui_label(gfx, tr(Text::ColorSample), ui_s(80), ui_s(82), ui_s(106), 1, UI_TEXT);
	}
	for (uint8_t i = 0; i < count; ++i) {
		const int16_t x = ui_s(swatch_x(i, count)), y = ui_s(SWATCH_Y);
		const bool follow = spec.standard && !i;
		if (chosen == i) { gfx->fillCircle(x, y, ui_s(15), UI_TEXT); gfx->fillCircle(x, y, ui_s(13), UI_BG); }
		gfx->fillCircle(x, y, ui_s(11), follow ? standard : settings_color_rgb(uint8_t(i - spec.standard)));
		if (follow) { gfx->fillCircle(x, y, ui_s(4), UI_BG); }	// Ring: the default look.
	}
	ui_label(gfx, tr(Text::ColorHue), ui_s(BAR_X), ui_s(HUE_Y - 12), ui_s(BAR_W), 1, UI_MUTED);
	ui_label(gfx, tr(Text::ColorIntensity), ui_s(BAR_X), ui_s(INTENSITY_Y - 12), ui_s(BAR_W), 1, UI_MUTED);
	const int16_t width = ui_s(BAR_W), left = ui_s(BAR_X);
	for (int16_t i = 0; i < width; ++i) {
		gfx->drawFastVLine(left + i, ui_s(HUE_Y), ui_s(COLOR_H), settings_hue_rgb(uint8_t(int32_t(i) * 255 / width), 100));
		gfx->drawFastVLine(left + i, ui_s(INTENSITY_Y), ui_s(COLOR_H), settings_hue_rgb(hue, uint8_t(int32_t(i) * 100 / width)));
	}
	if (chosen != count) { return; }	// A preset is not on the wheel.
	knob(gfx, HUE_Y, int32_t(hue) * 1000 / 255, settings_hue_rgb(hue, 100), COLOR_H);
	knob(gfx, INTENSITY_Y, int32_t(sat) * 10, settings_hue_rgb(hue, sat), COLOR_H);
}
/** @brief Paint the open editor over the area below the page header. @param gfx Canvas. @param whole Also clear the header. */
inline void draw(Arduino_GFX *gfx, bool whole = false) {
	const int16_t top = whole ? 0 : ui_s(52);
	gfx->fillRect(0, top, LCD_WIDTH, int16_t(LCD_HEIGHT - top), UI_BG);
	const Text title = state().spec ? state().spec->label : state().color->label;
	ui_center(gfx, tr(title), 58, 1, UI_ACCENT);
	if (tiles()) {
		for (uint8_t i = 0; i < OBD_GAUGES; ++i) { draw_gauge_tile(gfx, i, i == settings_get().obd_gauge); }
	} else if (list()) {
		const Spec &spec = *state().spec;
		draw_entries(gfx, spec.most, state().first, current(spec), [&](uint8_t i) { return text(spec, i); }, spec.label == Text::EyesLabel);
	} else if (state().spec) { draw_value(gfx); } else { draw_color(gfx); }
	draw_footer(gfx, tr(Text::EditorDone));
}
}

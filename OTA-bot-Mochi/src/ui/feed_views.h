/**
 * @file feed_views.h
 * @brief Pages under Music, Route and Alerts: recent tracks, trip summary, alert counts and muted apps.
 * @details Also the music equalizer, the route leg bar, the arrival card and the unread badge.
 * Everything reads the render task's snapshot; taps call the locked ui_state actions.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "ui_theme.h"
#include "ui_state.h"
#include "game_colors.h"
#include <ctype.h>
#include <string.h>
#include "i18n.h"
#include "../../pin_config.h"

namespace feed_views {
/** @brief Stable palette color for an app name, so each app keeps its color everywhere. @param app Name. @return Color. */
inline uint16_t app_color(const String &app) {
	uint32_t hash = 0;
	for (unsigned i = 0; i < app.length(); ++i) { hash = hash * 31 + uint8_t(app[i]); }
	return game_colors::color(uint8_t(hash % game_colors::COUNT));
}

/** @brief Guess the turn side from instruction text when the phone sends no icon. @param text Directions. @return -1, 0 or +1. */
inline int8_t turn_side(const String &text) {
	String lower;
	for (unsigned i = 0; i < text.length(); ++i) { lower += char(tolower(uint8_t(text[i]))); }
	if (strstr(lower.c_str(), "left") || strstr(lower.c_str(), "sinistra")) { return -1; }
	if (strstr(lower.c_str(), "right") || strstr(lower.c_str(), "destra")) { return 1; }
	return 0;
}

/** @brief Color for a temperature: cold sky, mild lime, warm amber, hot coral. @param celsius Temperature. @return Color. */
inline uint16_t temp_color(int celsius) {
	if (celsius < 8) { return game_colors::color(game_colors::SKY); }
	if (celsius < 20) { return game_colors::color(game_colors::LIME); }
	if (celsius < 28) { return game_colors::color(game_colors::AMBER); }
	return game_colors::color(game_colors::CORAL);
}

/**
 * @brief Draw where one day's min..max sits within the whole forecast spread.
 * @param gfx Canvas. @param x Left edge. @param day Day. @param days Forecast. @param count Days.
 */
inline void forecast_range(Arduino_GFX *gfx, int16_t x, const Weather &day, const Weather *days, uint8_t count) {
	int lowest = days[0].low, highest = days[0].high;
	for (uint8_t i = 1; i < count; ++i) {
		if (days[i].low < lowest) { lowest = days[i].low; }
		if (days[i].high > highest) { highest = days[i].high; }
	}
	const int span = highest > lowest ? highest - lowest : 1;
	const int16_t track = ui_s(50), h = ui_s(3) < 2 ? 2 : ui_s(3), y = ui_s(216);
	gfx->fillRoundRect(x, y, track, h, h / 2, UI_LINE);
	const int16_t from = int16_t(track * (day.low - lowest) / span), to = int16_t(track * (day.high - lowest) / span);
	gfx->fillRoundRect(x + from, y, to - from > h ? to - from : h, h, h / 2, temp_color(day.high));
}

/** @brief Large temperature with a drawn degree ring (the fonts are ASCII-only). @param gfx Canvas. @param celsius Value. @param x Left. @param y Top. */
inline void temperature(Arduino_GFX *gfx, int celsius, int16_t x, int16_t y) {
	const String digits = String(celsius);
	const int16_t width = ui_font::width(digits, 4), ring = ui_s(5) < 3 ? 3 : ui_s(5);
	const uint16_t ink = temp_color(celsius);
	ui_label(gfx, digits, x, y, width + 1, 4, ink);
	gfx->drawCircle(x + width + ring + ui_s(3), y + ring + 1, ring, ink);
	gfx->drawCircle(x + width + ring + ui_s(3), y + ring + 1, ring - 1, ink);
	ui_label(gfx, "C", x + width + 2 * ring + ui_s(8), y, ui_s(40), 4, ink);
}

/** @brief One label/value row of the weather detail card. */
inline void weather_row(Arduino_GFX *gfx, uint8_t index, Text label, const String &value, uint16_t color) {
	const int16_t y = ui_s(int16_t(60 + index * 38)), h = ui_s(34);
	gfx->fillRoundRect(ui_s(12), y, LCD_WIDTH - ui_s(24), h, ui_s(14), UI_CARD);
	const int16_t mid = y + (h - ui_font::height(1)) / 2, width = ui_font::width(ui_ascii(value), 1);
	ui_label(gfx, tr(label), ui_s(24), mid, ui_s(120), 1, UI_MUTED);
	ui_label(gfx, value, LCD_WIDTH - ui_s(24) - width, mid, width + 1, 1, color);
}

/** @brief Today's extremes, UV and pressure under Weather; unknown values show as --. @param gfx Canvas. @param data Snapshot. */
inline void weather_detail(Arduino_GFX *gfx, const UiSnapshot &data) {
	if (!data.has_weather) { ui_empty(gfx, tr(Text::WeatherMissing), tr(Text::WeatherHint), EmptyIcon::Cloud); return; }
	const Weather &w = data.weather[0];
	weather_row(gfx, 0, Text::WeatherHigh, String(w.high) + "C", temp_color(w.high));
	weather_row(gfx, 1, Text::WeatherLow, String(w.low) + "C", temp_color(w.low));
	weather_row(gfx, 2, Text::WeatherUv, w.uv > 0 ? String(w.uv) : String("--"), w.uv >= 6 ? UI_WARM : UI_TEXT);
	weather_row(gfx, 3, Text::WeatherPressure, w.pressure > 0 ? String(w.pressure) + " hPa" : String("--"), UI_TEXT);
	weather_row(gfx, 4, Text::Updated, data.weather_time.length() ? data.weather_time : String("--"), UI_MUTED);
}

/** @brief Six-color strip along the bottom of a card. @param gfx Canvas. @param y Design Y. */
inline void color_strip(Arduino_GFX *gfx, int16_t y) {
	for (uint8_t i = 0; i < game_colors::COUNT; ++i) {
		gfx->fillRect(ui_s(int16_t(28 + i * 31)), ui_s(y), ui_s(29), ui_s(3) < 2 ? 2 : ui_s(3), game_colors::color(i));
	}
}

/** @brief Five bouncing color bars beside the playback status. @param gfx Canvas. @param now Millis. */
inline void equalizer(Arduino_GFX *gfx, uint32_t now) {
	for (uint8_t i = 0; i < 5; ++i) {
		const uint32_t phase = (now / (60 + i * 17) + i * 5) % 16;
		const int16_t h = int16_t(3 + 2 * (phase < 8 ? phase : 16 - phase));
		gfx->fillRect(ui_s(int16_t(170 + i * 9)), ui_s(int16_t(90 - h)), ui_s(6), ui_s(h), game_colors::color(i));
	}
}

/** @brief Minutes since a millis timestamp as a short label. @param at Then. @param now Millis. @return "NOW" or "N MIN". */
inline String ago(uint32_t at, uint32_t now) {
	const uint32_t minutes = uint32_t(now - at) / 60000;
	return minutes ? String(minutes) + " MIN" : String(tr(Text::Now));
}

/** @brief Recent tracks, newest first. @param gfx Canvas. @param data Snapshot. @param now Millis. */
inline void music_history(Arduino_GFX *gfx, const UiSnapshot &data, uint32_t now) {
	const feed_log::MusicLog &log = data.music_log;
	if (!log.count) { ui_empty(gfx, tr(Text::NoTracks), tr(Text::MusicOpen), EmptyIcon::Note); return; }
	for (uint8_t i = 0; i < log.count; ++i) {
		const int16_t y = int16_t(60 + i * 32);
		const uint16_t ink = game_colors::color(i);
		gfx->fillRoundRect(ui_s(10), ui_s(y + 3), ui_s(4), ui_s(22), ui_s(2), ink);
		ui_label(gfx, ui_ascii(log.items[i].title), ui_s(20), ui_s(y + 2), ui_s(156), 1, i ? UI_TEXT : ink);
		ui_label(gfx, ui_ascii(log.items[i].artist), ui_s(20), ui_s(y + 16), ui_s(156), 1, UI_MUTED);
		ui_label(gfx, ago(log.items[i].at, now), ui_s(180), ui_s(y + 2), ui_s(54), 1, UI_MUTED);
	}
}

/** @brief Thin bar that fills while the next turn gets closer. @param gfx Canvas. @param trip Trip. @param y Design Y. */
inline void leg_bar(Arduino_GFX *gfx, const feed_log::RouteTrip &trip, int16_t y) {
	const int16_t progress = trip.progress();
	if (progress < 0) { return; }
	ui_bar(gfx, ui_s(28), ui_s(y), ui_s(184), ui_s(5) < 4 ? 4 : ui_s(5), progress, UI_ACCENT);
}

/** @brief One label/value row of the trip card. */
inline void trip_row(Arduino_GFX *gfx, Text label, const String &value, int16_t y) {
	ui_label(gfx, tr(label), ui_s(28), ui_s(y), ui_s(90), 1, UI_MUTED);
	ui_label(gfx, value.length() ? ui_ascii(value) : String("--"), ui_s(120), ui_s(y), ui_s(92), 1, UI_TEXT);
}

/** @brief Trip summary: time on the road, ETA, distance left, turns passed. */
inline void route_trip(Arduino_GFX *gfx, const feed_log::RouteTrip &trip, const UiSnapshot &data, uint32_t now) {
	if (!trip.active && !trip.arrived(now)) { ui_empty(gfx, tr(Text::NoRoute), tr(Text::RouteHint), EmptyIcon::Arrow); return; }
	ui_card(gfx, 60, 186);
	ui_label(gfx, tr(trip.active ? Text::RouteDriving : Text::RouteArrived), ui_s(28), ui_s(70), ui_s(184), 1, UI_ACCENT);
	ui_label(gfx, String(trip.minutes(now)) + " MIN", ui_s(28), ui_s(88), ui_s(184), 3, UI_TEXT);
	const Navigation &nav = data.navigation;
	trip_row(gfx, Text::RouteEta, nav.active ? nav.eta : trip.last_eta, 134);
	trip_row(gfx, Text::RouteLeft, nav.active ? nav.distance : String(""), 158);
	trip_row(gfx, Text::RouteTurns, String(trip.legs), 182);
	if (trip.active) {
		ui_label(gfx, tr(Text::RouteNext), ui_s(28), ui_s(206), ui_s(184), 1, UI_MUTED);
		leg_bar(gfx, trip, 222);
	}
}

/** @brief Arrival card shown on Route for a short while after a trip ends. */
inline void arrival(Arduino_GFX *gfx, const feed_log::RouteTrip &trip, uint32_t now) {
	ui_card(gfx, 62, 180);
	const int16_t cx = LCD_WIDTH / 2, cy = ui_s(112), r = ui_s(28);
	gfx->fillCircle(cx, cy, r, UI_ACCENT);
	for (int16_t t = -1; t <= 1; ++t) {
		gfx->drawLine(cx - ui_s(12), cy + t, cx - ui_s(3), cy + ui_s(9) + t, UI_BG);
		gfx->drawLine(cx - ui_s(3), cy + ui_s(9) + t, cx + ui_s(13), cy - ui_s(9) + t, UI_BG);
	}
	ui_center(gfx, tr(Text::RouteArrived), 156, 2, UI_TEXT);
	ui_center(gfx, String(tr(Text::RouteTrip)) + " " + String(trip.minutes(now)) + " MIN  /  " +
		String(trip.legs) + " " + tr(Text::RouteTurns), 192, 1, UI_MUTED);
}

/** @brief Clear-all button geometry in design pixels. */
constexpr int16_t CLEAR_TOP = 216, CLEAR_H = 36;

/** @brief Alerts today per app as colored bars, plus CLEAR ALL. @param gfx Canvas. @param data Snapshot. */
inline void alert_stats(Arduino_GFX *gfx, const UiSnapshot &data) {
	const feed_log::AlertLog &log = data.alert_log;
	ui_label(gfx, tr(Text::AlertsToday), ui_s(12), ui_s(66), ui_s(150), 1, UI_MUTED);
	ui_label(gfx, String(log.total), ui_s(170), ui_s(58), ui_s(64), 3, UI_TEXT);
	if (!log.app_count) { ui_label(gfx, tr(Text::Quiet), ui_s(12), ui_s(120), ui_s(216), 1, UI_MUTED); }
	for (uint8_t i = 0; i < log.app_count && i < 5; ++i) {
		const int16_t y = int16_t(96 + i * 23);
		const uint16_t ink = log.is_muted(log.apps[i]) ? UI_MUTED : app_color(log.apps[i]);
		ui_label(gfx, ui_ascii(log.apps[i].length() ? log.apps[i] : String(tr(Text::Phone))), ui_s(12), ui_s(y), ui_s(86), 1, UI_TEXT);
		ui_bar(gfx, ui_s(100), ui_s(y + 2), ui_s(96), ui_s(9), int32_t(log.counts[i]) * 1000 / log.peak(), ink);
		ui_label(gfx, String(log.counts[i]), ui_s(202), ui_s(y), ui_s(32), 1, UI_TEXT);
	}
	ui_button(gfx, ui_s(6), ui_s(CLEAR_TOP), ui_s(228), ui_s(CLEAR_H), tr(Text::ClearAll));
}

/** @brief CLEAR ALL tap. @param y Pixel Y. @return Cleared. */
inline bool alert_stats_tap(int16_t y) {
	if (y < ui_s(CLEAR_TOP) || y >= ui_s(CLEAR_TOP + CLEAR_H)) { return false; }
	ui_alerts_clear();
	return true;
}

/** @brief Muted apps as buttons; a tap unmutes. @param gfx Canvas. @param data Snapshot. */
inline void alert_muted(Arduino_GFX *gfx, const UiSnapshot &data) {
	const feed_log::AlertLog &log = data.alert_log;
	if (!log.muted_count) { ui_empty(gfx, tr(Text::NoMuted), tr(Text::MuteHint), EmptyIcon::Bell); return; }
	for (uint8_t i = 0; i < log.muted_count; ++i) {
		ui_button(gfx, ui_s(6), ui_s(int16_t(60 + i * 30)), ui_s(228), ui_s(26), ui_ascii(log.muted[i]));
	}
	ui_label(gfx, tr(Text::UnmuteHint), ui_s(12), ui_s(244), ui_s(216), 1, UI_MUTED);
}

/** @brief Unmute the tapped app. @param data Snapshot. @param y Pixel Y. @return Changed. */
inline bool alert_muted_tap(const UiSnapshot &data, int16_t y) {
	if (y < ui_s(60)) { return false; }
	const int16_t row = int16_t((y - ui_s(60)) / ui_s(30));
	if (row >= data.alert_log.muted_count) { return false; }
	ui_alert_unmute(uint8_t(row));
	return true;
}

/** @brief Unread alert count pill in the header. @param gfx Canvas. @param unread Count. */
inline void unread_badge(Arduino_GFX *gfx, uint16_t unread) {
	if (!unread) { return; }
	const String text = unread > 9 ? String("9+") : String(unread);
	gfx->fillRoundRect(ui_s(112), ui_s(9), ui_s(24), ui_s(15), ui_s(7), UI_ACCENT);
	ui_label(gfx, text, ui_s(text.length() > 1 ? 117 : 121), ui_s(13), ui_s(18), 1, UI_BG);
}
}

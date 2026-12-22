/**
 * @file feed_log.h
 * @brief Session-only phone feed history: recent tracks, alert counts per app, muted apps and the route leg.
 * @details Plain data with no locking; ui_state owns the music and alert logs under its mutex,
 * the render task owns the route trip. Nothing here reaches NVS.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <Arduino.h>
#include <ctype.h>

namespace feed_log {
/** @brief One played track and when it started (millis). */
struct Track { String title, artist; uint32_t at = 0; };

/** @brief Last tracks, newest first; a repeated title is not added twice. */
struct MusicLog {
	static constexpr uint8_t CAPACITY = 6;
	Track items[CAPACITY];
	uint8_t count = 0;
	uint32_t changes = 0;	/**< Bumped on every new title, for the track banner. */

	/** @brief Record a title if it changed. @param title Title. @param artist Artist. @param now Millis. @return Added. */
	bool add(const String &title, const String &artist, uint32_t now) {
		if (!title.length() || (count && items[0].title == title)) { return false; }
		if (count < CAPACITY) { ++count; }
		for (uint8_t i = count - 1; i > 0; --i) { items[i] = items[i - 1]; }
		items[0] = Track{title, artist, now};
		++changes;
		return true;
	}
};

/** @brief Alerts received per app today, unread count and apps that no longer wake OTA bot. */
struct AlertLog {
	static constexpr uint8_t APPS = 8, MUTED = 6;
	String apps[APPS];
	uint16_t counts[APPS] = {};
	uint8_t app_count = 0;
	uint16_t total = 0, unread = 0;
	int16_t day = -1;
	String muted[MUTED];
	uint8_t muted_count = 0;

	/** @brief Muted app. @param app Name. @return Muted. */
	bool is_muted(const String &app) const {
		for (uint8_t i = 0; i < muted_count; ++i) { if (muted[i] == app) { return true; } }
		return false;
	}
	/** @brief Count one alert; muted apps do not raise the unread badge. @param app Name. @return Not muted. */
	bool add(const String &app) {
		++total;
		uint8_t i = 0;
		while (i < app_count && !(apps[i] == app)) { ++i; }
		if (i == app_count) {
			if (app_count < APPS) { ++app_count; } else { i = APPS - 1; counts[i] = 0; }
			apps[i] = app;
		}
		++counts[i];
		if (is_muted(app)) { return false; }
		++unread;
		return true;
	}
	/** @brief Reset the per-app counts when the phone date changes. @param today Day of year. @return Reset. */
	bool new_day(int16_t today) {
		if (today == day) { return false; }
		const bool reset = day >= 0;
		day = today;
		if (reset) { app_count = 0; total = 0; for (auto &c : counts) { c = 0; } }
		return reset;
	}
	/** @brief Mute or unmute an app; a full list drops the oldest. @param app Name. @return Now muted. */
	bool toggle_mute(const String &app) {
		for (uint8_t i = 0; i < muted_count; ++i) {
			if (!(muted[i] == app)) { continue; }
			unmute(i);
			return false;
		}
		if (!app.length()) { return false; }
		if (muted_count == MUTED) { unmute(0); }
		muted[muted_count++] = app;
		return true;
	}
	/** @brief Remove one muted app. @param index Position. */
	void unmute(uint8_t index) {
		if (index >= muted_count) { return; }
		for (uint8_t i = index; i + 1 < muted_count; ++i) { muted[i] = muted[i + 1]; }
		muted[--muted_count] = "";
	}
	/** @brief Largest per-app count, for bar scaling. @return Count, at least 1. */
	uint16_t peak() const {
		uint16_t best = 1;
		for (uint8_t i = 0; i < app_count; ++i) { if (counts[i] > best) { best = counts[i]; } }
		return best;
	}
};

/**
 * @brief Parse a phone distance such as "350 m", "1.2 km", "0,4 mi" or "800 ft" into meters.
 * @param text Distance text. @return Meters, or -1 when no number is found.
 */
inline int32_t parse_meters(const String &text) {
	int32_t whole = 0, frac = 0, scale = 1;
	bool digits = false, dot = false;
	unsigned i = 0;
	for (; i < text.length(); ++i) {
		const char c = text[i];
		if (c >= '0' && c <= '9') {
			digits = true;
			if (dot) { if (scale < 100) { frac = frac * 10 + (c - '0'); scale *= 10; } }
			else if (whole < 1000000) { whole = whole * 10 + (c - '0'); }
		} else if ((c == '.' || c == ',') && digits && !dot) { dot = true; }
		else if (digits) { break; }
	}
	if (!digits) { return -1; }
	while (i < text.length() && text[i] == ' ') { ++i; }
	const char u0 = i < text.length() ? char(tolower(text[i])) : 'm';
	const char u1 = i + 1 < text.length() ? char(tolower(text[i + 1])) : ' ';
	int32_t factor = 1000;	// millimeters per unit, so fractions stay integer
	if (u0 == 'k') { factor = 1000000; }
	else if (u0 == 'm' && u1 == 'i') { factor = 1609344; }
	else if (u0 == 'f') { factor = 305; }
	else if (u0 == 'y') { factor = 914; }
	return int32_t((int64_t(whole) * factor + int64_t(frac) * factor / scale) / 1000);
}

/** @brief Route session seen by the render task: leg progress, legs passed and arrival. */
struct RouteTrip {
	static constexpr uint32_t ARRIVAL_MS = 20000, MIN_TRIP_MS = 60000;
	bool active = false;
	uint32_t started = 0, ended = 0, arrived_at = 0;
	uint16_t legs = 0;
	int32_t leg_max = -1, leg_now = -1;
	String leg_key, last_eta, last_distance;

	/**
	 * @brief Follow the route snapshot.
	 * @param on Route active. @param next Distance to the next turn. @param key Turn identity (directions/icon).
	 * @param eta ETA text. @param left Distance to destination. @param now Millis.
	 */
	void update(bool on, const String &next, const String &key, const String &eta, const String &left, uint32_t now) {
		if (!on) {
			if (active && uint32_t(now - started) >= MIN_TRIP_MS) { arrived_at = now; }
			if (active) { ended = now; }
			active = false;
			return;
		}
		if (!active) { active = true; started = now; legs = 0; leg_key = ""; arrived_at = 0; }
		if (!(key == leg_key)) { if (leg_key.length()) { ++legs; } leg_key = key; leg_max = -1; }
		leg_now = parse_meters(next);
		if (leg_now > leg_max) { leg_max = leg_now; }
		last_eta = eta; last_distance = left;
	}
	/** @brief Leg progress toward the next turn. @return 0..1000, or -1 when unknown. */
	int16_t progress() const {
		if (leg_now < 0 || leg_max <= 0) { return -1; }
		return int16_t(1000 - int32_t(int64_t(leg_now) * 1000 / leg_max));
	}
	/** @brief Arrival card still showing. @param now Millis. @return Visible. */
	bool arrived(uint32_t now) const { return arrived_at && uint32_t(now - arrived_at) < ARRIVAL_MS; }
	/** @brief Trip length. @param now Millis. @return Minutes. */
	uint32_t minutes(uint32_t now) const { return uint32_t((active ? now : ended) - started) / 60000; }
};
}

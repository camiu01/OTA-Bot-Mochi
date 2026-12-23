/**
 * @file screens.h
 * @brief Companion utility screens and incoming-call overlay.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "ui_state.h"
#include <Arduino_GFX_Library.h>

enum class UiPage : uint8_t {
	Eyes, Clock, Music, Navigation, Notification, Weather, Drive, Settings,
	Desk, BigClock, Overview, Timer, Device, Pong, AnalogClock, Tris, Phone, Games, Dice, FlappyBird, Tally, Score, Bubbles,
	DriveHub, DriveLean, DriveG, DriveGraph, DriveTrip, DriveObd, DriveSensors,
	MusicHistory, RouteTrip, AlertStats, AlertMuted, WeatherDetail, Count
};

/** @brief Drive page or one of its contextual tools. @param page Page. @return Drive family. */
inline bool screens_drive(UiPage page) {
	return page == UiPage::Drive || (uint8_t(page) >= uint8_t(UiPage::DriveHub) && uint8_t(page) <= uint8_t(UiPage::DriveSensors));
}
/** @brief Page under Music, Route or Alerts. @param page Page. @return Feed layer. */
inline bool screens_feed(UiPage page) { return uint8_t(page) >= uint8_t(UiPage::MusicHistory) && page != UiPage::Count; }
/** @brief Number of horizontally swiped main pages; contextual tools follow them. */
constexpr uint8_t SCREENS_PRIMARY = uint8_t(UiPage::Desk);
/** @brief Find the primary carousel parent. @param page Page. @return One of the main pages. */
inline UiPage screens_parent(UiPage page) {
	if (screens_drive(page)) { return UiPage::Drive; }
	if (page == UiPage::MusicHistory) { return UiPage::Music; }
	if (page == UiPage::RouteTrip) { return UiPage::Navigation; }
	if (page == UiPage::WeatherDetail) { return UiPage::Weather; }
	if (page == UiPage::AlertStats || page == UiPage::AlertMuted) { return UiPage::Notification; }
	return uint8_t(page) >= uint8_t(UiPage::Desk) ? UiPage::Clock : page;
}
/** @brief A swipe down opens another layer (desk tools, games, drive tools). @param page Page. @return Layer below. */
inline bool screens_has_below(UiPage page) {
	return page == UiPage::Clock || page == UiPage::Desk || page == UiPage::Drive || page == UiPage::Music ||
		page == UiPage::Navigation || page == UiPage::Notification || page == UiPage::AlertStats || page == UiPage::Weather;
}
/** @brief A swipe up returns to a parent layer. @param page Page. @return Layer above. */
inline bool screens_has_above(UiPage page) {
	return screens_drive(page) ? page != UiPage::Drive : uint8_t(page) >= uint8_t(UiPage::Desk);
}
/** @brief Simplified car mode (RAM-only): a short carousel and no automatic alert page. Toggled by a hold on DRIVE TOOLS. */
inline bool screens_car_mode = false;
/** @brief Main pages kept in car mode. @param page Primary page. @return Reachable by swipe. */
inline bool screens_car_page(UiPage page) {
	return page == UiPage::Eyes || page == UiPage::Music || page == UiPage::Navigation || page == UiPage::Drive;
}
/** @brief Swipe the main carousel, not all contextual tools; car mode skips the other pages. @param page Page. @param step Direction. @return Page. */
inline UiPage screens_swipe(UiPage page, int8_t step) {
	if (!step) { return page; }
	int next = int(screens_parent(page));
	for (uint8_t i = 0; i < SCREENS_PRIMARY; ++i) {
		next = (next + (step > 0 ? 1 : -1) + SCREENS_PRIMARY) % SCREENS_PRIMARY;
		if (!screens_car_mode || screens_car_page(static_cast<UiPage>(next))) { break; }
	}
	return static_cast<UiPage>(next);
}
/** @brief Dispatch short parked-use utility taps. @param page Page. @param x X. @param y Y. @param now Time. @return Target. */
UiPage screens_tap(UiPage page, int16_t x, int16_t y, uint32_t now);
/**
 * @brief Apply a stationary hold: Route restores its default layout, Timer resets, Drive pages ZERO.
 * @param page Current page. @param now Timestamp. @return Hold consumed (redraw needed).
 */
bool screens_hold(UiPage page, uint32_t now);
/** @brief Default idle time after which secondary pages return to Eyes (settings home_seconds). */
constexpr uint32_t SCREENS_HOME_IDLE_MS = 60000;
/**
 * @brief Decide whether an idle page should return to Eyes.
 *
 * Drive pages, an active route, a running timer, an incoming call and Settings
 * with unsaved changes stay put; everything else returns after the configured home_seconds (0 disables).
 * @param page Current page. @param idle Milliseconds since the last touch or BOOT input.
 * @return Switch to Eyes now.
 */
bool screens_auto_home(UiPage page, uint32_t idle);

/** @brief Dispatch vertical gestures through the contextual layers. @param page Page. @param scroll +1 up, -1 down. @return Target. */
UiPage screens_scroll(UiPage page, int8_t scroll);

/** @brief Force utility screen redraw on entry. */
void screens_invalidate();
/** @brief Act only on the displayed snapshot, ignoring taps overtaken by incoming data. @param action Newer (-1), dismiss (0), older (+1). */
void screens_alert_action(int8_t action);
/**
 * @brief Render changed utility content, respecting the dashboard call policy.
 * @param gfx Canvas.
 * @param watch Chronos clock.
 * @param page Selected page.
 * @param now Millisecond timestamp.
 * @return True when the canvas changed.
 */
bool screens_draw(Arduino_GFX *gfx, ChronosESP32 &watch, UiPage page, uint32_t now,
	uint16_t *pixels = nullptr, bool flipped = false);
/** @brief Check for an explicitly displayed call view. @return Visible call overlay. */
bool screens_calling();
/** @brief Keep routes and incoming calls readable. @return Whether idle dimming is inhibited. */
bool screens_keep_awake();

/**
 * @file page_chrome.h
 * @brief Page titles and the layer chevrons beside the page dots.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "screens.h"
#include "ui_theme.h"
#include "i18n.h"

/** @brief Header title of a page. @param page Page. @return Text id. */
inline Text page_title(UiPage page) {
	static const Text titles[] = {Text::Eyes, Text::Clock, Text::Music, Text::Route, Text::Alerts, Text::Weather, Text::Drive, Text::Settings,
		Text::Desk, Text::BigClock, Text::Overview, Text::Timer, Text::Device, Text::Pong, Text::AnalogClock, Text::Tris, Text::CompanionTitle,
		Text::Games, Text::Dice, Text::FlappyBird, Text::Tally, Text::Score, Text::Bubbles,
		Text::DriveHubTitle, Text::DriveBigLean, Text::DriveGMeter, Text::DriveGraphTitle, Text::DriveTrip, Text::DriveObd, Text::Sensors,
		Text::RecentTracks, Text::RouteTrip, Text::AlertStatsTitle, Text::MutedApps, Text::WeatherDetails};
	static_assert(sizeof(titles) / sizeof(titles[0]) == uint8_t(UiPage::Count), "Every page needs a title");
	return titles[uint8_t(page)];
}

/** @brief Chevrons beside the page dots: a swipe down pulls the layer above into view, so it shows as up; returning shows as down. @param gfx Canvas. @param page Page. */
inline void layer_arrows(Arduino_GFX *gfx, UiPage page) {
	const int16_t y = ui_s(267), w = ui_s(6), h = ui_s(4) < 3 ? 3 : ui_s(4);
	if (screens_has_below(page)) {
		const int16_t x = ui_s(190);
		gfx->drawLine(x - w, y + h / 2, x, y - h / 2, UI_ACCENT); gfx->drawLine(x, y - h / 2, x + w, y + h / 2, UI_ACCENT);
		gfx->drawLine(x - w, y + h / 2 + 1, x, y - h / 2 + 1, UI_ACCENT); gfx->drawLine(x, y - h / 2 + 1, x + w, y + h / 2 + 1, UI_ACCENT);
	}
	if (screens_has_above(page)) {
		const int16_t x = ui_s(50);
		gfx->drawLine(x - w, y - h / 2, x, y + h / 2, UI_ACCENT); gfx->drawLine(x, y + h / 2, x + w, y - h / 2, UI_ACCENT);
		gfx->drawLine(x - w, y - h / 2 + 1, x, y + h / 2 + 1, UI_ACCENT); gfx->drawLine(x, y + h / 2 + 1, x + w, y - h / 2 + 1, UI_ACCENT);
	}
}


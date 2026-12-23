/**
 * @file context_hubs.h
 * @brief Shared desk/game tiles with explicit destinations and identical drawing/tap geometry.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "screens.h"
#include "ui_theme.h"
#include "i18n.h"
#include "text_layout.h"
#include "tile_icons.h"
#include "../settings/settings.h"

struct ContextTile { UiPage page; Text label; };
struct ContextHub { const ContextTile *tiles; uint8_t count; };
/** @brief Choose the visible tiles; phone tools are Android-only. @param page Desk, Games or DriveHub. @return Stable tile list. */
inline ContextHub context_hub(UiPage page) {
	static constexpr ContextTile desk[] = {
		{UiPage::BigClock, Text::BigClock}, {UiPage::Overview, Text::Overview},
		{UiPage::Timer, Text::TimerMenu}, {UiPage::Device, Text::Device},
		{UiPage::AnalogClock, Text::AnalogClock}, {UiPage::Tally, Text::Tally},
		{UiPage::Score, Text::Score}, {UiPage::Phone, Text::CompanionTitle}
	};
	static constexpr ContextTile play[] = {
		{UiPage::Dice, Text::Dice}, {UiPage::Pong, Text::Pong}, {UiPage::Tris, Text::Tris},
		{UiPage::FlappyBird, Text::FlappyBird}, {UiPage::Bubbles, Text::Bubbles}
	};
	static constexpr ContextTile drive[] = {
		{UiPage::DriveLean, Text::DriveBigLean}, {UiPage::DriveG, Text::DriveGMeter},
		{UiPage::DriveGraph, Text::DriveGraphTitle}, {UiPage::DriveTrip, Text::DriveTrip},
		{UiPage::DriveObd, Text::DriveObd}, {UiPage::DriveSensors, Text::Sensors}
	};
	if (page == UiPage::DriveHub) { return ContextHub{drive, 6}; }
	return page == UiPage::Games ? ContextHub{play, 5} : ContextHub{desk, uint8_t(settings_get().phone_ios ? 7 : 8)};
}
/** @brief Render scaled tiles and the adjacent layer's navigation hint. @param gfx Canvas. @param page Hub page. */
inline void context_hub_draw(Arduino_GFX *gfx, UiPage page) {
	const auto hub = context_hub(page);
	uint8_t columns = uint8_t((ui_s(80) - 4) / (6 * ui_text_size(1)));
	for (uint8_t i = 0; i < hub.count; ++i) {
		int16_t x = ui_s(i % 2 ? 126 : 6), y = ui_s(56 + (i / 2) * 45);
		ui_box(gfx, x, y, ui_s(108), ui_s(40), UI_CARD, true);
		tile_icons::draw(gfx, hub.tiles[i].page, x + ui_s(15), y + ui_s(20), ui_s(14), UI_ACCENT);
		TextLines lines = wrap_text(tr(hub.tiles[i].label), columns, ui_s(80) - 4);
		int16_t top = y + ui_s(22) - int16_t(lines.count ? lines.count : 1) * ui_s(8);
		for (uint8_t l = 0; l < lines.count && l < 2; ++l) {
			ui_label(gfx, lines.line[l], x + ui_s(27), top + l * ui_s(16), ui_s(80), 1, UI_TEXT);
		}
	}
	if (page == UiPage::DriveHub) {	// Car mode state and how to toggle it.
		ui_label(gfx, tr(screens_car_mode ? Text::CarModeOn : Text::CarModeOff), ui_s(12), ui_s(222), ui_s(216), 1,
			screens_car_mode ? UI_ACCENT : UI_MUTED);
	}
	ui_label(gfx, tr(page == UiPage::DriveHub ? Text::DriveBack2 : (page == UiPage::Games ? Text::BackDesk : Text::GamesHint)), ui_s(12), ui_s(238), ui_s(216), 1, UI_MUTED);
}
/** @brief Ignore card gaps, hidden entries and the footer hint. @param page Hub page. @param x Pixel X. @param y Pixel Y. @return Selected page or hub. */
inline UiPage context_hub_tap(UiPage page, int16_t x, int16_t y) {
	const auto hub = context_hub(page);
	for (uint8_t i = 0; i < hub.count; ++i) {
		int16_t left = ui_s(i % 2 ? 126 : 6), top = ui_s(56 + (i / 2) * 45);
		if (x >= left && x < left + ui_s(108) && y >= top && y < top + ui_s(40)) { return hub.tiles[i].page; }
	}
	return page;
}

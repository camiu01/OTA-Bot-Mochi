/**
 * @file quick_panel.h
 * @brief Semi-transparent quick panel over the eyes: eight customizable shortcut tiles.
 *
 * A downward drag that starts at the top edge of Eyes opens it; a swipe up, a
 * horizontal swipe or 15 s without input closes it. Toggles change settings in
 * RAM only, like the menu (SAVE persists them). A hold on a tile swaps it for the
 * next shortcut not already shown; that layout is kept in NVS namespace
 * `mochi-quick`, outside the profile.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "screens.h"
#include "ui_theme.h"
#include "i18n.h"
#include "tile_icons.h"
#include "../settings/settings.h"
#include <Preferences.h>
#include <string.h>

namespace quick_panel {
/** @brief Shortcut catalog; saved layouts store these values, so append only. */
enum class Item : uint8_t { Brightness, Night, Dim, Sound, Timer, Settings, Desk, Weather, Music, Drive, Games, Device, Volume, Count };
constexpr uint8_t SLOTS = 8;
constexpr uint32_t IDLE_CLOSE_MS = 15000;
/** @brief Start band of the opening drag, in design pixels from the top edge. */
constexpr int16_t EDGE = 60;

struct State {
	Item slot[SLOTS] = {Item::Brightness, Item::Night, Item::Dim, Item::Sound,
		Item::Volume, Item::Timer, Item::Settings, Item::Desk};
	bool open = false, loaded = false;
	bool frosted = false;	/**< The backdrop is already blurred and shaded; only the tiles repaint. */
};
/** @brief Session state. @return Shared state. */
inline State &state() { static State value; return value; }

/** @brief Read the saved layout once; an invalid or duplicate record keeps the defaults. */
inline void load() {
	State &s = state();
	if (s.loaded) { return; }
	s.loaded = true;
	uint8_t bytes[SLOTS] = {};
	Preferences store;
	if (!store.begin("mochi-quick", true)) { return; }
	const bool ok = store.getBytesLength("slots") == SLOTS && store.getBytes("slots", bytes, SLOTS) == SLOTS;
	store.end();
	if (!ok) { return; }
	uint16_t seen = 0;
	for (uint8_t i = 0; i < SLOTS; ++i) {
		if (bytes[i] >= uint8_t(Item::Count) || (seen & (1u << bytes[i]))) { return; }
		seen |= uint16_t(1u << bytes[i]);
	}
	for (uint8_t i = 0; i < SLOTS; ++i) { s.slot[i] = Item(bytes[i]); }
}
/** @brief Persist the layout after an explicit hold. @return Written. */
inline bool save() {
	uint8_t bytes[SLOTS];
	for (uint8_t i = 0; i < SLOTS; ++i) { bytes[i] = uint8_t(state().slot[i]); }
	Preferences store;
	if (!store.begin("mochi-quick", false)) { return false; }
	const bool ok = store.putBytes("slots", bytes, SLOTS) == SLOTS;
	store.end();
	return ok;
}

/** @brief Tile label. @param item Shortcut. @return Text key. */
inline Text label(Item item) {
	static const Text names[] = {Text::QuickLight, Text::QuickNight, Text::QuickDim, Text::QuickSound,
		Text::QuickTimer, Text::Settings, Text::QuickDesk, Text::Weather, Text::Music, Text::Drive,
		Text::Games, Text::QuickDevice, Text::Level};
	return names[uint8_t(item) < uint8_t(Item::Count) ? uint8_t(item) : 0];
}
/** @brief Destination page of a navigation tile. @param item Shortcut. @return Page, or Eyes for toggles. */
inline UiPage target(Item item) {
	static const UiPage pages[] = {UiPage::Eyes, UiPage::Eyes, UiPage::Eyes, UiPage::Eyes, UiPage::Timer,
		UiPage::Settings, UiPage::Desk, UiPage::Weather, UiPage::Music, UiPage::Drive, UiPage::Games, UiPage::Device, UiPage::Eyes};
	return pages[uint8_t(item) < uint8_t(Item::Count) ? uint8_t(item) : 0];
}
/** @brief Current value of a toggle tile. @param item Shortcut. @return Value text, empty for pages. */
inline String value(Item item) {
	const CompanionSettings &p = settings_get();
	if (item == Item::Brightness) { return String(p.brightness) + "%"; }
	if (item == Item::Night) { return tr(p.night ? Text::On : Text::Off); }
	if (item == Item::Sound) { return tr(p.sound ? Text::On : Text::Off); }
	if (item == Item::Volume) { return String(p.sound_level) + "%"; }
	if (item == Item::Dim) {
		if (!p.dim) { return tr(Text::Off); }
		const uint16_t s = settings_dim_seconds(p.dim_delay);
		return s < 60 ? String(s) + " S" : String(s / 60) + " MIN";
	}
	return ">";
}

/** @brief Apply one toggle in RAM, like the menu: SAVE in Settings persists it. @param item Shortcut. @return Changed. */
inline bool toggle(Item item) {
	CompanionSettings p = settings_get();
	if (item == Item::Brightness) {
		static const uint8_t steps[] = {5, 10, 20, 30, 50, 70, 90};
		uint8_t next = steps[0];
		for (uint8_t step : steps) { if (step > p.brightness) { next = step; break; } }
		p.brightness = next;
	} else if (item == Item::Night) { p.night = !p.night; }
	else if (item == Item::Sound) { p.sound = !p.sound; }
	else if (item == Item::Volume) { p.sound_level = settings_next_volume(p.sound_level); }
	else if (item == Item::Dim) {	// OFF -> 30 S -> 1 -> 2 -> 5 MIN -> OFF, as in Settings.
		if (!p.dim) { p.dim = true; p.dim_delay = 0; }
		else if (p.dim_delay + 1 < DIM_DELAYS) { ++p.dim_delay; }
		else { p.dim = false; p.dim_delay = 1; }
	} else { return false; }
	return settings_update(p);
}

/** @brief Tile rectangle, the same 2x4 grid as the desk hub. @param i Slot. @param x Left. @param y Top. */
inline void tile(uint8_t i, int16_t &x, int16_t &y) { x = ui_s(i % 2 ? 126 : 6); y = ui_s(int16_t(56 + (i / 2) * 45)); }
/** @brief Slot under a point. @param x Pixel X. @param y Pixel Y. @return Slot, or -1 for gaps and the hint. */
inline int8_t slot_at(int16_t x, int16_t y) {
	for (uint8_t i = 0; i < SLOTS; ++i) {
		int16_t left, top; tile(i, left, top);
		if (x >= left && x < left + ui_s(108) && y >= top && y < top + ui_s(40)) { return int8_t(i); }
	}
	return -1;
}

/** @brief Small vector glyph for a tile, centred in an s-pixel box. @param g Canvas. @param item Shortcut. @param x Centre X. @param y Centre Y. @param s Size. @param c Ink. */
inline void icon(Arduino_GFX *g, Item item, int16_t x, int16_t y, int16_t s, uint16_t c) {
	const int16_t r = s / 2, q = s / 4, d = s / 8 > 1 ? s / 8 : 1;
	switch (item) {
		case Item::Brightness:	// Sun: disc and four rays.
			g->fillCircle(x, y, q, c);
			g->drawFastHLine(x - r, y, d * 2, c); g->drawFastHLine(x + r - d * 2, y, d * 2, c);
			g->drawFastVLine(x, y - r, d * 2, c); g->drawFastVLine(x, y + r - d * 2, d * 2, c);
			break;
		case Item::Night:	// Crescent moon.
			g->fillCircle(x, y, r - d, c); g->fillCircle(x + q, y - q / 2, r - d, UI_CARD);
			break;
		case Item::Dim:	// Half-lit disc.
			g->drawCircle(x, y, r - d, c); g->fillRect(x - r + d, y, s - 2 * d, 1, c);
			for (int16_t i = 0; i < r - d; ++i) { g->drawFastHLine(x - (r - d), y + i, r - d, c); }
			break;
		case Item::Sound:	// Speaker cone and one wave.
			g->fillRect(x - r, y - q / 2, q, q, c);
			g->fillTriangle(x - r + q, y - q / 2, x - r + q, y + q / 2, x, y, c);
			g->fillTriangle(x - r + q, y - r + d, x - r + q, y + r - d, x, y, c);
			g->drawFastVLine(x + q, y - q, q * 2, c);
			break;
		case Item::Volume:	// Rising level bars.
			for (int16_t i = 0; i < 4; ++i) { g->fillRect(x - r + i * q, y + r - (i + 1) * q, q - d, (i + 1) * q, c); }
			break;
		case Item::Settings:	// Gear: ring and four teeth.
			g->drawCircle(x, y, q + d, c); g->fillCircle(x, y, d, c);
			g->fillRect(x - d, y - r, d * 2, d * 2, c); g->fillRect(x - d, y + r - d * 2, d * 2, d * 2, c);
			g->fillRect(x - r, y - d, d * 2, d * 2, c); g->fillRect(x + r - d * 2, y - d, d * 2, d * 2, c);
			break;
		case Item::Desk:	// Four tiles.
			for (uint8_t i = 0; i < 4; ++i) { g->fillRect(x - r + (i % 2) * (r + d), y - r + (i / 2) * (r + d), r - d, r - d, c); }
			break;
		case Item::Weather:	// Cloud.
			g->fillCircle(x - q, y + d, q, c); g->fillCircle(x + d, y - d, q + d, c); g->fillRect(x - q, y + d, r + q, q, c);
			break;
		case Item::Music:	// Note.
			g->fillCircle(x - q, y + q, q - d / 2, c); g->fillRect(x - d / 2, y - r, d, r + q, c); g->fillRect(x - d / 2, y - r, q + d, d, c);
			break;
		case Item::Drive:	// Gauge and needle.
			g->drawCircle(x, y + q, r, c); g->fillRect(x - r, y + q + 1, s + 1, r, UI_CARD); g->drawLine(x, y + q, x + q, y - q / 2, c);
			break;
		case Item::Games: tile_icons::draw(g, UiPage::Dice, x, y, s, c); break;
		default: tile_icons::draw(g, target(item), x, y, s, c); break;	// Timer, Device.
	}
}

/** @brief Halve every pixel toward black: the eyes stay visible behind the tiles. @param pixels Canvas. */
inline void shade(uint16_t *pixels) {
	if (!pixels) { return; }
	const size_t count = size_t(LCD_WIDTH) * LCD_HEIGHT;
	for (size_t i = 0; i < count; ++i) { pixels[i] = uint16_t((pixels[i] >> 2) & 0x39E7); }
}

/**
 * @brief Box-blur one line of RGB565 pixels in place with running channel sums.
 * @param line First pixel. @param count Pixels. @param stride Distance between pixels. @param radius Box half-width.
 */
inline void blur_line(uint16_t *line, int16_t count, int16_t stride, int16_t radius) {
	static uint16_t copy[LCD_WIDTH > LCD_HEIGHT ? LCD_WIDTH : LCD_HEIGHT];
	for (int16_t i = 0; i < count; ++i) { copy[i] = line[int32_t(i) * stride]; }
	auto at = [&](int16_t i) { return copy[i < 0 ? 0 : (i >= count ? count - 1 : i)]; };
	uint32_t r = 0, g = 0, b = 0;
	for (int16_t i = -radius; i <= radius; ++i) { uint16_t p = at(i); r += p >> 11; g += (p >> 5) & 0x3F; b += p & 0x1F; }
	const uint32_t n = uint32_t(radius) * 2 + 1;
	for (int16_t i = 0; i < count; ++i) {
		line[int32_t(i) * stride] = uint16_t(((r / n) << 11) | ((g / n) << 5) | (b / n));
		const uint16_t in = at(i + radius + 1), out = at(i - radius);
		r += (in >> 11) - (out >> 11); g += ((in >> 5) & 0x3F) - ((out >> 5) & 0x3F); b += (in & 0x1F) - (out & 0x1F);
	}
}
/** @brief Downscale factor of the frosted backdrop. */
constexpr int16_t FROST_STEP = 4;
/**
 * @brief Frosted glass: average 4x4 blocks into a small internal buffer, blur it there, then write it back
 * shaded. Reads and writes the framebuffer only in row order, so it takes milliseconds even in PSRAM.
 * @param pixels Canvas.
 */
inline void frost(uint16_t *pixels) {
	if (!pixels) { return; }
	constexpr int16_t W = LCD_WIDTH / FROST_STEP, H = LCD_HEIGHT / FROST_STEP;
	static uint16_t small[W * H];
	static uint32_t sum[W][3];
	for (int16_t by = 0; by < H; ++by) {
		memset(sum, 0, sizeof(sum));
		for (int16_t y = by * FROST_STEP; y < (by + 1) * FROST_STEP; ++y) {
			const uint16_t *row = pixels + int32_t(y) * LCD_WIDTH;
			for (int16_t x = 0; x < W * FROST_STEP; ++x) {
				const uint16_t p = row[x]; uint32_t *c = sum[x / FROST_STEP];
				c[0] += p >> 11; c[1] += (p >> 5) & 0x3F; c[2] += p & 0x1F;
			}
		}
		constexpr uint32_t n = FROST_STEP * FROST_STEP;
		for (int16_t bx = 0; bx < W; ++bx) { small[by * W + bx] = uint16_t(((sum[bx][0] / n) << 11) | ((sum[bx][1] / n) << 5) | (sum[bx][2] / n)); }
	}
	for (uint8_t pass = 0; pass < 2; ++pass) {
		for (int16_t y = 0; y < H; ++y) { blur_line(small + y * W, W, 1, 2); }
		for (int16_t x = 0; x < W; ++x) { blur_line(small + x, H, W, 2); }
	}
	for (int16_t y = 0; y < LCD_HEIGHT; ++y) {
		const uint16_t *src = small + (y / FROST_STEP < H ? y / FROST_STEP : H - 1) * W;
		uint16_t *row = pixels + int32_t(y) * LCD_WIDTH;
		for (int16_t x = 0; x < LCD_WIDTH; ++x) { row[x] = uint16_t((src[x / FROST_STEP < W ? x / FROST_STEP : W - 1] >> 2) & 0x39E7); }
	}
}

/** @brief Paint the tiles over the frosted eyes (frozen while open). @param gfx Canvas. @param pixels Framebuffer. */
inline void draw(Arduino_GFX *gfx, uint16_t *pixels) {
	load();
	if (!state().frosted) { frost(pixels); state().frosted = true; }
	ui_center(gfx, tr(Text::QuickTitle), 34, 1, UI_MUTED);
	for (uint8_t i = 0; i < SLOTS; ++i) {
		int16_t x, y; tile(i, x, y);
		const Item item = state().slot[i];
		ui_box(gfx, x, y, ui_s(108), ui_s(40), UI_CARD, true);
		icon(gfx, item, x + ui_s(15), y + ui_s(20), ui_s(14), UI_ACCENT);
		ui_label(gfx, tr(label(item)), x + ui_s(27), y + ui_s(7), ui_s(78), 1, UI_TEXT);
		ui_label(gfx, value(item), x + ui_s(27), y + ui_s(23), ui_s(78), 1, UI_ACCENT);
	}
	ui_center(gfx, tr(Text::QuickHint), 240, 1, UI_MUTED);
}

/** @brief Run a tap: toggles stay open, pages close the panel. @param x Pixel X. @param y Pixel Y. @return Page to open, Eyes otherwise. */
inline UiPage tap(int16_t x, int16_t y) {
	const int8_t i = slot_at(x, y);
	if (i < 0) { return UiPage::Eyes; }
	const Item item = state().slot[i];
	if (toggle(item)) { return UiPage::Eyes; }
	const UiPage page = target(item);
	if (page != UiPage::Eyes) { state().open = false; }
	return page;
}

/** @brief Swap the held tile for the next shortcut not already shown, and keep the layout. @param x Pixel X. @param y Pixel Y. @return Changed. */
inline bool hold(int16_t x, int16_t y) {
	const int8_t i = slot_at(x, y);
	if (i < 0) { return false; }
	load();
	State &s = state();
	uint8_t next = uint8_t(s.slot[i]);
	for (uint8_t tries = 0; tries < uint8_t(Item::Count); ++tries) {
		next = uint8_t((next + 1) % uint8_t(Item::Count));
		bool used = false;
		for (uint8_t j = 0; j < SLOTS; ++j) { used = used || (j != uint8_t(i) && uint8_t(s.slot[j]) == next); }
		if (!used) { break; }
	}
	if (next == uint8_t(s.slot[i])) { return false; }
	s.slot[i] = Item(next);
	save();
	return true;
}
}

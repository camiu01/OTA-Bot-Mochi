/**
 * @file track_banner.h
 * @brief Short banner over the header for a new track (except on Music) or a phone notification.
 * @details Like the tap ripple, the covered top band is saved, the banner drawn, the frame
 * flushed and the band restored, so pages that redraw only dirty regions stay intact.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdlib.h>
#include <string.h>
#include "ui_theme.h"
#include "ui_state.h"
#include "../../pin_config.h"

namespace track_banner {
/** @brief Visible time of one banner. */
constexpr uint32_t DURATION_MS = 3000;

/** @brief Banner state and the saved band under it. */
struct Banner {
	uint32_t seen = 0, alerts = 0, at = 0;
	bool live = false, saved = false, alert = false;
	String title, artist;
	uint16_t *backup = nullptr;

	/** @brief Band height in pixels. @return Rows. */
	static int16_t rows() { return ui_s(46); }
	/** @brief Start a banner when a new title arrived. @param tracks Track counter. @param allowed Page shows banners. @param now Millis. */
	void update(uint32_t tracks, bool allowed, uint32_t now) {
		if (tracks == seen) { return; }
		seen = tracks;
		if (!allowed) { return; }
		const UiSnapshot data = ui_snapshot();
		title = ui_ascii(data.music.title); artist = ui_ascii(data.music.artist);
		at = now; live = true; alert = false;
	}
	/** @brief Start a banner for a new notification. @param count Notification counter. @param allowed Page shows banners. @param now Millis. @return New notification. */
	bool notify(uint32_t count, bool allowed, uint32_t now) {
		if (count == alerts) { return false; }
		alerts = count;
		if (!allowed) { return true; }
		const UiSnapshot data = ui_snapshot();
		const String &app = data.notification.app;
		title = ui_ascii(data.notification.title.length() ? data.notification.title : app);
		artist = ui_ascii(data.notification.message.length() ? data.notification.message : app);
		at = now; live = true; alert = true;
		return true;
	}
	/** @brief Banner visible. @param now Millis. @return Active. */
	bool active(uint32_t now) const { return live && uint32_t(now - at) < DURATION_MS; }
	/** @brief Saved band start in the framebuffer, honoring the 180-degree flip. */
	static size_t offset(bool flipped) { return flipped ? size_t(LCD_WIDTH) * (LCD_HEIGHT - rows()) : 0; }
	/** @brief Save the band and draw the banner. @param gfx Canvas. @param pixels Framebuffer. @param flipped Flip. @param now Millis. */
	void paint(Arduino_GFX *gfx, uint16_t *pixels, bool flipped, uint32_t now) {
		saved = false;
		if (!pixels || !active(now)) { live = false; return; }
		const size_t bytes = size_t(LCD_WIDTH) * rows() * sizeof(uint16_t);
		if (!backup) { backup = static_cast<uint16_t *>(malloc(bytes)); }
		if (!backup) { live = false; return; }
		memcpy(backup, pixels + offset(flipped), bytes);
		gfx->fillRoundRect(ui_s(6), ui_s(4), LCD_WIDTH - ui_s(12), ui_s(38), ui_s(10), UI_CARD);
		gfx->drawRoundRect(ui_s(6), ui_s(4), LCD_WIDTH - ui_s(12), ui_s(38), ui_s(10), UI_ACCENT);
		if (alert) {	// Bell: dome, rim and clapper.
			gfx->fillRoundRect(ui_s(15), ui_s(12), ui_s(14), ui_s(16), ui_s(6), UI_ACCENT);
			gfx->fillRect(ui_s(12), ui_s(26), ui_s(20), ui_s(3), UI_ACCENT);
			gfx->fillCircle(ui_s(22), ui_s(32), ui_s(2) < 2 ? 2 : ui_s(2), UI_ACCENT);
		} else {	// Eighth note: head and stem.
			gfx->fillCircle(ui_s(22), ui_s(30), ui_s(5), UI_ACCENT);
			gfx->fillRect(ui_s(25), ui_s(11), ui_s(2) < 2 ? 2 : ui_s(2), ui_s(19), UI_ACCENT);
			gfx->fillRect(ui_s(25), ui_s(11), ui_s(7), ui_s(3), UI_ACCENT);
		}
		ui_label(gfx, title, ui_s(38), ui_s(10), ui_s(188), 1, UI_TEXT);
		ui_label(gfx, artist, ui_s(38), ui_s(26), ui_s(188), 1, UI_MUTED);
		saved = true;
	}
	/** @brief Put the saved band back after the flush. @param pixels Framebuffer. @param flipped Flip. */
	void restore(uint16_t *pixels, bool flipped) {
		if (!pixels || !saved) { return; }
		memcpy(pixels + offset(flipped), backup, size_t(LCD_WIDTH) * rows() * sizeof(uint16_t));
		saved = false;
	}
};
}

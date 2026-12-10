/**
 * @file clock_ui.cpp
 * @brief Quiet clock face with independent time, date, and status regions.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "clock_ui.h"
#include "../ui/ui_theme.h"
#include "../ui/ui_font.h"
#include "../ui/i18n.h"
#include "../settings/settings.h"
#include "../ui/local_alerts.h"
#include "../ui/ui_state.h"
#include "../../pin_config.h"
#include <atomic>

namespace {
std::atomic<bool> synced{false};
bool invalidated = true;
bool previous_ready = false;
String previous[5];

/**
 * @brief Replace only a changed centered field.
 * @param gfx Canvas.
 * @param text New text.
 * @param index Cached field index.
 * @param x Left edge of the field slot (pixels).
 * @param width Slot width (pixels).
 * @param y Top edge in design space.
 * @param size Design font scale.
 * @param color Foreground.
 * @param background Slot fill.
 * @return True if painted.
 */
bool field(Arduino_GFX *gfx, const String &text, uint8_t index, int16_t x, int16_t width, int16_t y,
	uint8_t size, uint16_t color, uint16_t background) {
	if (!invalidated && previous[index] == text) { return false; }
	const String fitted = ui_font::fit(ui_ascii(text), width - ui_s(8), size);
	const int16_t text_width = ui_font::width(fitted, size);
	const int16_t height = ui_font::height(size);
	gfx->fillRect(x + ui_s(4), ui_s(y), width - ui_s(8), ui_font::active() ? height + ui_s(4) : ui_s(height + 4), background);
	ui_label(gfx, fitted, x + (width - text_width) / 2, ui_s(y), width - ui_s(8), size, color);
	previous[index] = text;
	return true;
}

/**
 * @brief Draw the large time: hours in ink, minutes in the accent, a colon that dims on odd seconds.
 * @param gfx Canvas. @param hours Two-digit hours. @param minutes Colon and minutes. @param dim Odd second.
 * @return True if painted.
 */
bool time_digits(Arduino_GFX *gfx, const String &hours, const String &minutes, bool dim) {
	const String key = hours + minutes + (dim ? "." : "");
	if (!invalidated && previous[0] == key) { return false; }
	const uint8_t size = 4;
	const int16_t hour_width = ui_font::width(hours, size), minute_width = ui_font::width(minutes, size);
	const int16_t colon_width = ui_font::width(":", size), y = ui_s(100);
	const int16_t x = (LCD_WIDTH - hour_width - minute_width) / 2;
	const int16_t height = ui_font::active() ? ui_font::height(size) + ui_s(4) : ui_s(ui_font::height(size) + 4);
	gfx->fillRect(ui_s(8), y, LCD_WIDTH - ui_s(16), height, UI_BG);
	ui_label(gfx, hours, x, y, hour_width + 1, size, UI_TEXT);
	ui_label(gfx, ":", x + hour_width, y, colon_width + 1, size, dim ? UI_LINE : UI_TEXT);
	ui_label(gfx, minutes.substring(1, minutes.length()), x + hour_width + colon_width, y,
		minute_width - colon_width + 1, size, UI_ACCENT);
	previous[0] = key;
	return true;
}

/** @brief Uppercase weekday in the device language. @param day 0 Sunday..6. @param italian Language. @return Name. */
const char *weekday(int day, bool italian) {
	static const char *const en[] = {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"};
	static const char *const it[] = {"DOMENICA", "LUNEDI", "MARTEDI", "MERCOLEDI", "GIOVEDI", "VENERDI", "SABATO"};
	day = ((day % 7) + 7) % 7;
	return italian ? it[day] : en[day];
}

/**
 * @brief Morning summary in the status chip: link state, then the alarm and today's weather, four seconds each.
 * @param connected Bluetooth flag. @param second Current second (0-59), or -1 without a clock.
 * @return Label; the dot is lit for a live link or a set alarm.
 */
String summary(bool connected, int second, bool &lit) {
	lit = connected;
	const int16_t alarm = local_alerts::state().alarm.minute;
	const uint8_t slot = second < 0 ? 0 : uint8_t(second / 4 % 3);
	if (slot == 1 && alarm >= 0) {
		char text[24];
		snprintf(text, sizeof(text), "%s %02d:%02d", tr(Text::AlarmTitle), alarm / 60, alarm % 60);
		lit = true;
		return text;
	}
	if (slot == 2) {
		// The snapshot copies every string under a mutex: rebuild the label only when the UI state changes.
		static uint32_t revision = UINT32_MAX;
		static uint8_t language = 255;
		static String weather;
		if (ui_revision() != revision || settings_get().language != language) {
			revision = ui_revision(); language = settings_get().language; weather = String();
			const UiSnapshot data = ui_snapshot();
			if (data.has_weather && data.weather_count) {
				char text[32];
				snprintf(text, sizeof(text), "%s %d / %d", tr(Text::Weather), int(data.weather[0].low), int(data.weather[0].high));
				weather = text;
			}
		}
		if (weather.length()) { return weather; }
	}
	return tr(connected ? Text::Connected : Text::Offline);
}

/** @brief Draw a tonal chip behind a bottom field. @param gfx Canvas. @param x Left. @param width Width. */
void chip(Arduino_GFX *gfx, int16_t x, int16_t width) {
	gfx->fillRoundRect(x, ui_s(200), width, ui_s(34), ui_s(17), UI_CARD);
}
}

/** @brief Mark time valid only after Chronos has set its clock. */
void clock_time_synced() { synced.store(true); }
/** @brief Expose synchronization without inventing an offline clock. @return Ready. */
bool clock_ready() { return synced.load(); }

/** @brief Force repaint after entering the clock screen. */
void clock_invalidate() { invalidated = true; }

/**
 * @brief Draw synchronized time or phone-mode-appropriate setup hints, retaining time across disconnections.
 * @param gfx Canvas.
 * @param watch Chronos time source.
 * @param connected Bluetooth flag.
 * @return Whether the canvas changed.
 */
bool clock_draw(Arduino_GFX *gfx, ChronosESP32 &watch, bool connected) {
	bool ready = synced.load();
	if (ready != previous_ready) { invalidated = true; }
	previous_ready = ready;
	bool changed = invalidated;
	const int16_t side = ui_s(40), wide = LCD_WIDTH - 2 * side;
	if (invalidated) {
		gfx->fillRect(0, ui_s(52), LCD_WIDTH, ui_s(206), UI_BG);
		chip(gfx, side, wide);
	}
	const String seconds = ready ? watch.getTime(":%S") : String();
	const String date = ready ? watch.getTime("%d.%m.%y") : tr(Text::Waiting);
	const String label = ready ? String(weekday(watch.getTime("%w").toInt(), settings_get().language == 1)) + "  " + watch.getAmPmC()
		: tr(settings_get().phone_ios ? Text::IosTimeHint : Text::OpenChronos);
	changed |= field(gfx, label, 4, 0, LCD_WIDTH, 72, 1, UI_MUTED, UI_BG);
	changed |= time_digits(gfx, ready ? watch.getHourZ() : String("--"), ready ? watch.getTime(":%M") : String(":--"),
		ready && seconds.length() > 2 && (seconds[seconds.length() - 1] - '0') % 2);
	if (invalidated || !(previous[1] == seconds)) {
		// Seconds sweep as a slim accent bar under the digits.
		const int16_t width = ui_s(150), x = (LCD_WIDTH - width) / 2, y = ui_s(160), h = ui_s(4) < 3 ? 3 : ui_s(4);
		ui_bar(gfx, x, y, width, h, ready ? int32_t(seconds.substring(1, seconds.length()).toInt()) * 1000 / 59 : 0, UI_ACCENT);
		previous[1] = seconds;
		changed = true;
	}
	changed |= field(gfx, date, 2, 0, LCD_WIDTH, 174, 1, UI_TEXT, UI_BG);
	// Link state: one full-width chip with a status dot left of the centered label.
	bool lit = connected;
	const String status = summary(connected, seconds.length() > 2 ? int(seconds.substring(1, seconds.length()).toInt()) : -1, lit);
	const int16_t mid = ui_s(217) - ui_font::height(1) / 2, dot = ui_s(14);
	if (field(gfx, status, 3, side + dot, wide - dot, mid * 100 / ui_scale(), 1, lit ? UI_TEXT : UI_MUTED, UI_CARD)) {
		const int16_t width = ui_font::width(ui_ascii(status), 1);
		gfx->fillCircle(side + dot + (wide - dot - width) / 2 - ui_s(8), ui_s(217), ui_s(3) < 2 ? 2 : ui_s(3), lit ? UI_ACCENT : UI_MUTED);
		changed = true;
	}
	invalidated = false;
	return changed;
}

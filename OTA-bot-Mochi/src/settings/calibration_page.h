/**
 * @file calibration_page.h
 * @brief Settings page that explains and runs the motion-sensor calibration.
 *
 * START waits a moment so the tap itself does not disturb the measurement.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "value_editor.h"
#include "settings_help.h"
#include "../eyes/eyes_api.h"
#include "../eyes/imu_orientation.h"

namespace calibration_page {
constexpr uint32_t SETTLE_MS = 2000;	/**< Time to take the hand away after START. */
enum class Step : uint8_t { Closed, Intro, Settle, Measure, Done, Failed };
struct State { Step step = Step::Closed; uint32_t since = 0; };
/** @brief Session state. @return Shared state. */
inline State &state() { static State value; return value; }
inline bool open() { return state().step != Step::Closed; }
/** @brief Must the page be drawn continuously? @return Countdown or measurement running. */
inline bool busy() { return state().step == Step::Settle || state().step == Step::Measure; }
inline void begin() { state() = State{Step::Intro, 0}; }
inline void close() { state() = State{}; }

/** @brief Start the measurement after the pause and read its outcome. @param now Time. */
inline void poll(uint32_t now) {
	State &s = state();
	const ImuOrientation &imu = imu_orientation();
	if (s.step == Step::Settle && uint32_t(now - s.since) >= SETTLE_MS) {
		s.step = eyes_imu_calibrate() ? Step::Measure : Step::Failed;
	} else if (s.step == Step::Measure && imu.status != ImuCalibration::Sampling) {
		s.step = imu.status == ImuCalibration::Ready && !imu.save_failed ? Step::Done : Step::Failed;
	}
}
/** @brief Handle the bottom buttons; taps are ignored while busy. @param x Pixel X. @param y Pixel Y. @param now Time. @return View changed. */
inline bool tap(int16_t x, int16_t y, uint32_t now) {
	State &s = state();
	if (busy() || y < ui_s(224)) { return false; }
	if (s.step == Step::Done || x < ui_s(120)) { close(); } else { s = State{Step::Settle, now}; }
	return true;
}
/** @brief Draw the current step. @param gfx Canvas. @param now Time. */
inline void draw(Arduino_GFX *gfx, uint32_t now) {
	const State &s = state();
	const bool italian = settings_get().language;
	gfx->fillRect(0, ui_s(52), LCD_WIDTH, int16_t(LCD_HEIGHT - ui_s(52)), UI_BG);
	ui_box(gfx, ui_s(8), ui_s(54), ui_s(224), ui_s(164), UI_CARD, true);
	ui_center(gfx, tr(Text::CalibrateImu), 66, 1, UI_ACCENT);
	if (busy()) {
		const bool settle = s.step == Step::Settle;
		ui_center(gfx, tr(settle ? Text::HandsOff : Text::Calibrating), 104, 2, UI_TEXT);
		const int32_t done = settle ? int32_t(uint32_t(now - s.since) * 1000 / SETTLE_MS) : imu_orientation().progress();
		ui_bar(gfx, ui_s(28), ui_s(156), ui_s(184), ui_s(12), done > 1000 ? 1000 : done, settle ? UI_MUTED : UI_ACCENT);
		return;
	}
	if (s.step == Step::Done) {
		ui_center(gfx, tr(Text::Saved), 104, 2, UI_ACCENT);
		settings_help::paragraph(gfx, italian ? "Il sensore e' calibrato." : "The sensor is calibrated.", 152, 3, UI_TEXT);
	} else if (s.step == Step::Failed) {
		ui_center(gfx, tr(Text::Failed), 92, 2, UI_WARM);
		const char *why = !eyes_imu_ready() ? (italian ? "Sensore di movimento non trovato." : "Motion sensor not found.") :
			(imu_orientation().save_failed ? (italian ? "Misura riuscita, ma non salvata. Riprova." : "Measured, but not saved. Try again.") :
			(italian ? "Si e' mosso. Appoggialo su un piano stabile e non toccarlo, poi riprova." :
			"It moved. Put it on a steady surface, do not touch it, then try again."));
		settings_help::paragraph(gfx, why, 132, 5, UI_TEXT);
	} else {
		settings_help::paragraph(gfx, italian ? "Mettilo dove lo usi, su un piano stabile. Tocca AVVIA e togli la mano: per 5 secondi deve restare fermo." :
			"Put it where you use it, on a steady surface. Tap START and take your hand away: it must stay still for 5 seconds.", 92, 7, UI_TEXT);
	}
	if (s.step == Step::Done) { value_editor::draw_footer(gfx, tr(Text::EditorDone)); return; }
	ui_button(gfx, ui_s(6), ui_s(226), ui_s(110), ui_s(44), tr(Text::Back));
	ui_button(gfx, ui_s(124), ui_s(226), ui_s(110), ui_s(44), tr(s.step == Step::Failed ? Text::Retry : Text::Start), true);
}
}

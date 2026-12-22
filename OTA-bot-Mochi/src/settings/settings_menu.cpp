/**
 * @file settings_menu.cpp
 * @brief Large row targets, read-only diagnostics and explicit saving without browsing writes.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "settings_menu.h"
#include "settings_icons.h"
#include "../diagnostics/diagnostics_view.h"
#include <cstdio>
#include <cstring>
#include "settings.h"
#include "../ui/ui_theme.h"
#include "../ui/save_glow.h"
#include "../ui/settings_effects.h"
#include "../ui/ui_font.h"
#include "../ui/i18n.h"
#include "../sound/sound.h"
#include "../eyes/imu_orientation.h"
#include "../eyes/eyes_api.h"
#include "../../pin_config.h"

namespace {
uint8_t tab = 0;
bool save_failed = false;
enum class SaveGlow { Idle, Pending, Playing };
SaveGlow save_glow_state = SaveGlow::Idle;
uint32_t save_started = 0;
bool sound_options = false;
bool diagnostics_open = false;
uint8_t diagnostics_first = 0;
uint8_t first_row = 0;
constexpr bool AMOLED_MENU = ui_font::Supported;
constexpr uint8_t NO_ROW = 255;
constexpr uint32_t SLIDE_MS = 220;
uint8_t painted_tab = NO_ROW, painted_first = 0, sliding_row = NO_ROW;
uint8_t previous_tab = 0;
int8_t title_direction = 0;
String painted_values[3], previous_value;
bool slide_pending = false;
uint32_t slide_started = 0, slide_elapsed = 0;

/** @brief Save from either menu footer and start the visual confirmation on success. */
void save_from_menu() {
	save_failed = !settings_save();
	save_glow_state = save_glow::Supported && !save_failed ? SaveGlow::Pending : SaveGlow::Idle;
}

enum MenuTab : uint8_t { TAB_LOOK, TAB_LIGHT, TAB_FACES, TAB_MOTION, TAB_AUDIO, TAB_DRIVE, TAB_SYSTEM, TAB_COUNT };
enum SystemRow : uint8_t {
	SYS_LANGUAGE, SYS_FONT, SYS_DASHBOARD = 1 + AMOLED_MENU, SYS_ROUTE, SYS_PHONE,
	SYS_UPDATE, SYS_WEB, SYS_DIAGNOSTICS, SYS_SD
};

/** SD sounds only appears on the board with an SD slot and codec. */
#if OTABOT_HAS_SD_AUDIO
constexpr bool HAS_SD_ROW = true;
#else
constexpr bool HAS_SD_ROW = false;
#endif
/** Row indices in the main SOUND list, shifted on boards without SD sounds. */
constexpr uint8_t SOUND_OPTIONS_ROW = HAS_SD_ROW ? 4 : 3;
constexpr uint8_t SOUND_TEST_ROW = HAS_SD_ROW ? 5 : 4;

/**
 * @brief Bottom edge of the SAVE/Back band.
 *
 * The band normally ends at the 240x280 design field, but taller panels scale
 * that field short of the physical edge and leave a dead strip. Reaching to the
 * real panel edge (keeping a 4-pixel inert margin) makes the bottom buttons tall
 * enough to hit without turning the whole strip into a target.
 * @return Panel pixel row just past the band.
 */
int16_t bottom_band_bottom() {
	const int16_t design = ui_s(280);
	const int16_t panel = int16_t(LCD_HEIGHT - 4);
	return panel > design ? panel : design;
}

/**
 * @brief Draw the SAVE (primary, or muted once saved) and right-hand action buttons.
 * @param gfx Canvas. @param right Label of the right button.
 */
void save_band(Arduino_GFX *gfx, const char *right);

/** @brief Number of rows in the current panel. */
uint8_t row_count() {
	static const uint8_t counts[] = {4, 9, 6, 5, 5, 8, SYS_SD + HAS_SD_ROW};
	if (tab != TAB_AUDIO) { return counts[tab]; }
	return sound_options ? 5 : (HAS_SD_ROW ? 6 : 5);
}

}

#include "settings_grid.h"
#include "settings_sections.h"
#include "settings_rows.h"
#include "settings_change.h"

namespace {
/** @brief Idle-dim delay label. @param index Choice. @return 30 S, 1 MIN... */
String dim_text(uint8_t index) {
	const uint16_t s = settings_dim_seconds(index);
	return s < 60 ? String(s) + " S" : String(s / 60) + " MIN";
}
/** @brief Localized toggle. @param value Toggle. @return Label. */
const char *on_off(bool value) { return tr(value ? Text::On : Text::Off); }
/** @brief Draw appearance and comfort rows. @param gfx Canvas. @param p Profile. */
void basic_rows(Arduino_GFX *gfx, const CompanionSettings &p) {
	if (tab == 0) {
		row(gfx, 0, tr(Text::EyesLabel), tr_choice(0, p.style));
		row(gfx, 1, tr(Text::ColorLabel), tr_choice(1, p.color));
		row(gfx, 2, tr(Text::MoodLabel), tr_choice(2, p.mood));
		row(gfx, 3, tr(Text::UiColorLabel), tr_choice(8, p.ui_color));
	} else if (tab == 1) {
		// Most used first: brightness and power, then the night schedule, then page timings.
		row(gfx, 0, tr(Text::DayLevel), String(p.brightness) + "%");
		row(gfx, 1, tr(Text::IdleDim), p.dim ? dim_text(p.dim_delay) : String(tr(Text::Off)));
		row(gfx, 2, tr(Text::NightAuto), on_off(p.night_auto));
		row(gfx, 3, tr(Text::NightStart), schedule_hour(p.night_start));
		row(gfx, 4, tr(Text::NightEnd), schedule_hour(p.night_end));
		row(gfx, 5, tr(Text::NightLevel), String(p.night_brightness) + "%");
		row(gfx, 6, tr(Text::NightManual), on_off(p.night));
		row(gfx, 7, tr(Text::AlertSeconds), String(p.alert_seconds) + " S");
		row(gfx, 8, tr(Text::HomeSeconds), p.home_seconds ? String(p.home_seconds) + " S" : String(tr(Text::Off)));
	} else {
		row(gfx, 0, tr(Text::Animation), tr_choice(3, p.animation));
		row(gfx, 1, tr(Text::RandomMood), on_off(p.random_faces));
		row(gfx, 2, tr(Text::FaceFlow), tr_choice(4, p.face_flow));
		row(gfx, 3, tr(Text::FaceLibrary), tr(Text::Open));
		row(gfx, 4, tr(Text::Favorites), tr(Text::Open));
		row(gfx, 5, tr(Text::EditFavorites), String(settings_favorites().count()));
	}
}
/** @brief Draw motion/language or audio options. @param gfx Canvas. @param p Profile. */
void extra_rows(Arduino_GFX *gfx, const CompanionSettings &p) {
	if (tab == 3) {
		row(gfx, 0, tr(Text::ImuMood), on_off(p.imu_faces));
		row(gfx, 1, tr(Text::Shake), on_off(p.shake));
		ImuCalibration status = imu_orientation().status;
		row(gfx, 2, tr(Text::CalibrateImu), tr(status == ImuCalibration::Sampling ? Text::Calibrating :
			(status == ImuCalibration::Ready ? (imu_orientation().save_failed ? Text::Failed :
				(imu_orientation().persisted ? Text::Saved : Text::Calibrated)) :
				(status == ImuCalibration::Failed ? Text::Failed : Text::Calibrate))));
		row(gfx, 3, tr(Text::AutoRotate), on_off(imu_orientation().enabled));
		row(gfx, 4, tr(Text::ScreenFlip), tr(p.flipped ? Text::Flipped : Text::Normal));
	} else if (tab == TAB_SYSTEM) {
		row(gfx, SYS_LANGUAGE, tr(Text::Language), p.language ? "Italiano" : "English");
		if (AMOLED_MENU) { row(gfx, SYS_FONT, tr(Text::Font), ui_font::name(p.font)); }
		row(gfx, SYS_DASHBOARD, tr(Text::Dashboard), on_off(p.dashboard));
		row(gfx, SYS_ROUTE, tr(Text::RouteDefault), tr(p.route_large ? Text::Large : Text::Details));
		row(gfx, SYS_PHONE, tr(Text::PhoneMode), tr(p.phone_ios ? Text::IphoneMode : Text::AndroidMode));
		row(gfx, SYS_UPDATE, tr(Text::FirmwareUpdate), tr(Text::Open));
		row(gfx, SYS_WEB, tr(Text::WebSettings), tr(Text::Open));
		row(gfx, SYS_DIAGNOSTICS, tr(Text::Diagnostics), tr(Text::Open));
#if OTABOT_HAS_SD_AUDIO
		row(gfx, SYS_SD, tr(Text::SdFirmware), tr(Text::Open));
#endif
	} else if (tab == TAB_DRIVE) {
		row(gfx, 0, tr(Text::ObdScan), on_off(p.obd_scan));
		row(gfx, 1, tr(Text::ObdGauge), tr_choice(7, p.obd_gauge));
		row(gfx, 2, tr(Text::ObdRpmMax), String(unsigned(p.obd_rpm_max) * 100));
		const uint8_t slots[] = {p.obd_slot1, p.obd_slot2, p.obd_slot3, p.obd_slot4};
		static const Text names[] = {Text::ObdSlot1, Text::ObdSlot2, Text::ObdSlot3, Text::ObdSlot4};
		for (uint8_t i = 0; i < 4; ++i) { row(gfx, 3 + i, tr(names[i]), tr_choice(6, slots[i])); }
		row(gfx, 7, tr(Text::LeanAxis), tr(p.lean_swap ? Text::LeanFrontBack : Text::LeanLeftRight));
	} else if (sound_options) {
		row(gfx, 0, tr(Text::Faces), on_off(p.sound_faces));
		row(gfx, 1, tr(Text::TimerLabel), on_off(p.sound_timer));
		row(gfx, 2, tr(Text::CallsAlerts), on_off(p.sound_alerts));
		row(gfx, 3, tr(Text::Ambient), on_off(p.sound_ambient));
		row(gfx, 4, tr(Text::Charging), on_off(p.sound_charging));
	} else {
		row(gfx, 0, tr(Text::Sound), on_off(p.sound));
		row(gfx, 1, tr(Text::Level), String(p.sound_level) + "%");
		row(gfx, 2, tr(Text::NightMute), on_off(p.sound_night_mute));
#if OTABOT_HAS_SD_AUDIO
		row(gfx, 3, tr(Text::SoundSd), on_off(p.sound_sd));
#endif
		row(gfx, SOUND_OPTIONS_ROW, tr(Text::SoundOptions), tr(Text::Open));
		SoundStatus status = sound_status();
		Text value = status == SoundStatus::Off ? Text::Off :
			(status == SoundStatus::Night ? Text::NightMute : (status == SoundStatus::Error ? Text::Failed : Text::Test));
		row(gfx, SOUND_TEST_ROW, tr(Text::TestSound), tr(value));
	}
}

}

/** @brief Draw the diagnostic overlay or compact settings tabs. @param gfx Canvas. */
void settings_menu_draw(Arduino_GFX *gfx) {
	painted_tab = NO_ROW;
	if (diagnostics_open) { diagnostics_view::draw(gfx, diagnostics_first); return; }
	if (grid_open) { grid_draw(gfx); return; }
	if (sections_open) { sections_draw(gfx); return; }
	painted_tab = tab;
	painted_first = first_row;
	const CompanionSettings &p = settings_get();
	if (AMOLED_MENU) {
		category_pill(gfx, tr_settings_tab(tab));
	} else {
		ui_box(gfx, ui_s(2), ui_s(52), ui_s(68), ui_s(36), UI_CARD, true);
		ui_box(gfx, ui_s(170), ui_s(52), ui_s(68), ui_s(36), UI_CARD, true);
		ui_label(gfx, "<", ui_s(30), ui_s(62), ui_s(24), 2, UI_ACCENT);
		ui_label(gfx, ">", ui_s(198), ui_s(62), ui_s(24), 2, UI_ACCENT);
		ui_label(gfx, tr_settings_tab(tab), ui_s(78), ui_s(58), ui_s(84), 1, UI_ACCENT);
		ui_label(gfx, String(tab + 1) + "/" + String(uint8_t(TAB_COUNT)), ui_s(108), ui_s(74), ui_s(24), 1, UI_MUTED);
	}
	sections_hint(gfx);
	if (tab < 3) { basic_rows(gfx, p); } else { extra_rows(gfx, p); }
	if (row_count() > 3) {
		uint8_t max_scroll = row_count() - 3;
		gfx->fillRoundRect(ui_s(232), ui_s(92), ui_s(3), ui_s(128), ui_s(1), UI_LINE);
		gfx->fillRoundRect(ui_s(232), ui_s(int16_t(92 + first_row * (128 - 60) / max_scroll)), ui_s(3), ui_s(60), ui_s(1), UI_ACCENT);
	}
	save_band(gfx, tr(tab == 4 && sound_options ? Text::Back : (settings_revertible() ? Text::Undo : Text::EyesButton)));
}

/** @brief Interpret tap coordinates without conflating swipes/holds. @param x X. @param y Y. @return Action. */
MenuAction settings_menu_tap(int16_t x, int16_t y) {
	if (x < 0 || x >= LCD_WIDTH || y < 0 || y >= LCD_HEIGHT) { return MenuAction::None; }
	if (diagnostics_open) {
		if (y < ui_s(224) || y >= bottom_band_bottom()) { return MenuAction::None; }
		diagnostics_open = false; return MenuAction::Changed;
	}
	if (grid_open) {
		if (filter_open && x >= ui_s(170) && y >= ui_s(52) && y < ui_s(88)) { return MenuAction::FacesWeb; }
		if (y >= ui_s(224) && y < bottom_band_bottom()) {
			if (x < ui_s(120)) { save_from_menu(); } else { grid_close(); }
			return MenuAction::Changed;
		}
		return grid_cell(x, y) ? MenuAction::Changed : MenuAction::None;
	}
	if (sections_open) { return sections_tap(x, y) ? MenuAction::Changed : MenuAction::None; }
	if (y >= ui_s(52) && y < ui_s(90)) {
		if (x >= ui_s(72) && x < ui_s(168)) { sections_open = true; return MenuAction::Changed; }
		sliding_row = NO_ROW;
		const int8_t direction = x < ui_s(72) ? -1 : 1;
		previous_tab = tab;
		tab = (tab + TAB_COUNT + direction) % TAB_COUNT;
		if (AMOLED_MENU) { title_direction = direction; slide_pending = true; }
		sound_options = false; first_row = 0;
		return MenuAction::Changed;
	}
	if (y >= ui_s(224) && y < bottom_band_bottom()) {
		if (x >= ui_s(120)) {
			if (tab == 4 && sound_options) { sound_options = false; first_row = 0; return MenuAction::Changed; }
			if (settings_revertible()) { settings_revert(); save_failed = false; return MenuAction::Changed; }
			grid_close();
			return MenuAction::Exit;
		}
		save_from_menu();
		return MenuAction::Changed;
	}
	if (y >= ui_s(90) && y < ui_s(222)) {
		uint8_t visible = 0;
		while (visible < 2 && y >= ui_s(int16_t(90 + (visible + 1) * 44))) { ++visible; }
		uint8_t index = uint8_t(first_row + visible);
		uint8_t count = row_count();
		if (tab == TAB_SYSTEM && HAS_SD_ROW && index == SYS_SD) { return MenuAction::SdUpdate; }
		if (tab == TAB_SYSTEM && index == SYS_UPDATE) { return MenuAction::Update; }
		if (tab == TAB_SYSTEM && index == SYS_WEB) { return MenuAction::FacesWeb; }
		if (tab == TAB_SYSTEM && index == SYS_DIAGNOSTICS) {
			diagnostics_open = true; diagnostics_first = 0; return MenuAction::Changed;
		}
		if (index < count) {
			const bool was_sound_options = sound_options;
			change_row(index);
			if (AMOLED_MENU && painted_tab == tab && painted_first == first_row &&
				!grid_open && was_sound_options == sound_options) {
				previous_value = painted_values[visible];
				sliding_row = index;
				title_direction = 0;
				slide_pending = true;
			}
			return MenuAction::Changed;
		}
	}
	return MenuAction::None;
}

bool settings_menu_scroll(int8_t direction) {
	if (sections_open) { return false; }
	if (diagnostics_open) {
		uint8_t next = diagnostics_first;
		if (direction > 0 && next < diagnostics_view::ROWS - 3) { ++next; }
		if (direction < 0 && next > 0) { --next; }
		if (next == diagnostics_first) { return false; }
		diagnostics_first = next; return true;
	}
	if (grid_open) {
		uint8_t next = grid_first_row;
		if (next > grid_limit()) { next = grid_limit(); }
		if (direction > 0 && next < grid_limit()) { ++next; }
		if (direction < 0 && next > 0) { --next; }
		if (next == grid_first_row) { return false; }
		grid_first_row = next;
		return true;
	}
	uint8_t limit = row_count() > 3 ? row_count() - 3 : 0;
	uint8_t next = first_row;
	if (direction > 0 && next < limit) { ++next; }
	if (direction < 0 && next > 0) { --next; }
	if (next == first_row) { return false; }
	first_row = next;
	return true;
}

/** @brief Report whether the expression grid overlay currently replaces the tabs. @return Grid visible. */
bool settings_menu_grid_open() { return grid_open; }

uint32_t settings_menu_save_elapsed(uint32_t now, bool visible) {
	if (!visible) { save_glow_state = SaveGlow::Idle; }
	if (save_glow_state == SaveGlow::Pending) {
		save_started = now;
		save_glow_state = SaveGlow::Playing;
	}
	const uint32_t elapsed = now - save_started;
	if (elapsed >= save_glow::Duration) { save_glow_state = SaveGlow::Idle; }
	return save_glow_state == SaveGlow::Playing ? elapsed : save_glow::Duration;
}

bool settings_menu_animate(uint32_t now, bool visible) {
	if (!visible || grid_open || diagnostics_open) { sliding_row = NO_ROW; title_direction = 0; }
	if (sliding_row == NO_ROW && !title_direction) { return false; }
	if (slide_pending) { slide_started = now; slide_pending = false; }
	slide_elapsed = now - slide_started;
	if (slide_elapsed >= SLIDE_MS) { sliding_row = NO_ROW; title_direction = 0; }
	return true;
}

/**
 * @file settings.cpp
 * @brief Versioned preferences with explicit persistence and safe color presets.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "settings.h"
#include "../eyes/eyes_faces.h"
#include "../play/drive_meter.h"
#include "../diagnostics/error_log.h"
#include "night_policy.h"
#include "../eyes/eyes_api.h"
#include "../eyes/eye_life.h"
#include "../power/backlight.h"
#include "../ui/ui_theme.h"
#include "../ui/ui_font.h"
#include <Preferences.h>

namespace {
Preferences storage;
CompanionSettings profile;
uint8_t saved[SETTINGS_BYTES] = {};
bool storage_ready = false;
bool has_saved = false;
bool first_boot = false;	/**< No saved profile was found at init. */
uint32_t revision = 0;
bool night_clock_valid = false;
bool remote_night = false;
uint8_t night_hour = 0;
FaceFilter saved_faces;
FaceFavorites favorites, saved_favorites;
uint32_t faces_revision = 0;
}

/** @brief Read a validated NVS blob; malformed profiles fall back to defaults. @return Storage open. */
bool settings_init() {
	profile = CompanionSettings{};
	night_clock_valid = false; night_hour = 0;
	remote_night = false;
	has_saved = false;
	storage_ready = storage.begin("mochi", false);
	face_filter() = FaceFilter{};
	uint8_t faces[FaceFilter::RECORD_BYTES] = {};
	size_t faces_length = storage_ready ? storage.getBytesLength("faces") : 0;
	if (faces_length && faces_length <= sizeof(faces) && storage.getBytes("faces", faces, faces_length) == faces_length) {
		face_filter().decode(faces, faces_length);
	}
	saved_faces = face_filter();
	favorites = FaceFavorites{};
	uint8_t stars[FaceFavorites::RECORD_BYTES] = {};
	size_t stars_length = storage_ready ? storage.getBytesLength("favorites") : 0;
	if (stars_length && stars_length <= sizeof(stars) && storage.getBytes("favorites", stars, stars_length) == stars_length) {
		favorites.decode(stars, stars_length);
	}
	saved_favorites = favorites;
	++faces_revision;
	uint8_t bytes[SETTINGS_BYTES] = {};
	size_t length = storage_ready ? storage.getBytesLength("profile") : 0;
	if ((length == 8 || length == SETTINGS_V4_BYTES || length == SETTINGS_LEGACY_BYTES ||
		length == SETTINGS_V9_BYTES || length == SETTINGS_V10_BYTES || length == SETTINGS_V12_BYTES || length == SETTINGS_V15_BYTES || length == SETTINGS_V17_BYTES || length == sizeof(bytes)) &&
		storage.getBytes("profile", bytes, length) == length &&
		settings_decode(bytes, length, profile)) {
		memcpy(saved, bytes, sizeof(saved));	// Older layouts stay unsaved until SAVE migrates them.
		has_saved = true;
	}
	first_boot = !has_saved;
	profile.mood = uint8_t(face_filter().resolve(Expression(profile.mood)));
	ui_font::select(profile.font);
	++revision;
	return storage_ready;
}

/** @brief Read preferences from the main task. @return Current profile. */
const CompanionSettings &settings_get() { return profile; }

/** @brief Apply preset eye colors on black and the selected backlight profile. */
void settings_apply() {
	ui_theme_color(settings_ui_rgb(profile), settings_text_rgb(profile), settings_card_rgb(profile));
	if (drive_meter().swap != profile.lean_swap) { drive_meter().swap = profile.lean_swap; drive_meter().zero(); }
	ui_font::select(profile.font);
	eyes_set_style(static_cast<EyeStyle>(profile.style));
	if (!profile.shake || !face_filter().allows(DIZZY)) { eyes_state().dizzyUntilMs = 0; }
	eyes_set_expression(static_cast<Expression>(profile.mood));
	eyes_set_eye_colors(0x0000, settings_eye_rgb(profile), 0x0000, 0xFFFF);
	eyes_state().dirtyInit = false;
	backlight_configure(settings_night() ? profile.night_brightness : profile.brightness, profile.dim,
		uint32_t(settings_dim_seconds(profile.dim_delay)) * 1000);
}

/** @brief Update a validated profile in RAM. @param value Settings. @return Accepted values. */
bool settings_update(const CompanionSettings &value) {
	if (!settings_valid(value) || !face_filter().allows(Expression(value.mood))) { return false; }
	uint8_t before[SETTINGS_BYTES], after[SETTINGS_BYTES];
	settings_encode(profile, before);
	settings_encode(value, after);
	if (memcmp(before, after, sizeof(before)) == 0) { return true; }
	const bool new_mood = value.mood != profile.mood;
	profile = value;
	++revision;
	settings_apply();
	if (new_mood) { eyes_face_sound(Expression(profile.mood), millis()); }	// Let the user hear the choice.
	return true;
}

bool settings_revertible() { return has_saved && settings_dirty(); }

void settings_revert() {
	CompanionSettings value = profile;
	if (has_saved && settings_decode(saved, sizeof(saved), value)) { settings_update(value); }
	if (settings_faces_dirty()) { settings_faces_update(saved_faces); }
	if (settings_favorites_dirty()) { settings_favorites_update(saved_favorites); }
}

/** @brief Determine whether a save is needed. @return Active profile differs from saved profile. */
bool settings_first_boot() { return first_boot; }

bool settings_dirty() {
	uint8_t bytes[SETTINGS_BYTES];
	settings_encode(profile, bytes);
	return !has_saved || memcmp(bytes, saved, sizeof(bytes)) != 0 || settings_faces_dirty() || settings_favorites_dirty();
}

/** @brief Persist a complete profile only on explicit request. @return Successful save. */
/** @brief Write the profile and the face records. @return Success. */
static bool settings_store() {
	if (!storage_ready) { return false; }
	uint8_t bytes[SETTINGS_BYTES];
	settings_encode(profile, bytes);
	if (!has_saved || memcmp(bytes, saved, sizeof(bytes)) != 0) {
		if (storage.putBytes("profile", bytes, sizeof(bytes)) != sizeof(bytes)) { return false; }
		memcpy(saved, bytes, sizeof(saved)); has_saved = true; ++revision;
	}
	return settings_faces_save() && settings_favorites_save();
}

bool settings_save() {
	bool ok = settings_store();
	if (!ok) { error_log::add(error_log::Code::SettingsSaveFailed, millis()); }
	return ok;
}

/** @brief Report preferences changes to the renderer. @return Revision counter. */
uint32_t settings_revision() { return revision; }

/** @brief Restore defaults without silently overwriting the saved profile. */
void settings_defaults() {
	settings_faces_update(FaceFilter{});
	settings_favorites_update(FaceFavorites{});
	settings_update(CompanionSettings{});
}

bool settings_faces_update(const FaceFilter &value) {
	if (!value.count()) { return false; }
	if (face_filter() == value) { return true; }
	face_filter() = value; ++faces_revision; ++revision;
	profile.mood = uint8_t(value.resolve(Expression(profile.mood)));
	eyes_state().backdrop = EyeBackdropState{};
	eyes_life_reset();
	settings_apply();
	return true;
}
bool settings_faces_dirty() { return !(face_filter() == saved_faces); }
bool settings_faces_save() {
	if (!storage_ready) { return false; }
	if (!settings_faces_dirty()) { return true; }
	uint8_t bytes[FaceFilter::RECORD_BYTES];
	face_filter().encode(bytes);
	if (storage.putBytes("faces", bytes, sizeof(bytes)) != sizeof(bytes)) { return false; }
	saved_faces = face_filter(); ++revision;
	return true;
}
uint32_t settings_faces_revision() { return faces_revision; }

const FaceFavorites &settings_favorites() { return favorites; }
void settings_favorites_update(const FaceFavorites &value) {
	if (favorites == value) { return; }
	favorites = value; ++revision;
}
bool settings_favorites_dirty() { return !(favorites == saved_favorites); }
bool settings_favorites_save() {
	if (!storage_ready) { return false; }
	if (!settings_favorites_dirty()) { return true; }
	uint8_t bytes[FaceFavorites::RECORD_BYTES]; favorites.encode(bytes);
	if (storage.putBytes("favorites", bytes, sizeof(bytes)) != sizeof(bytes)) { return false; }
	saved_favorites = favorites; ++revision; return true;
}

/** @brief Combine local night policy with the session-only remote quiet/sleep window. @return Effective mode. */
bool settings_night() {
	return remote_night || night_active(profile.night, profile.night_auto, profile.night_start,
		profile.night_end, night_hour, night_clock_valid);
}

void settings_remote_night(bool active) {
	bool before = settings_night();
	remote_night = active;
	if (before == settings_night()) { return; }
	backlight_configure(settings_night() ? profile.night_brightness : profile.brightness, profile.dim,
		uint32_t(settings_dim_seconds(profile.dim_delay)) * 1000);
	++revision;
}

/** @brief Apply schedule edges using the main task's synchronized local clock. @param valid Trusted time. @param hour Local 24-hour value. */
int8_t settings_hour() { return night_clock_valid ? int8_t(night_hour) : int8_t(-1); }

void settings_clock(bool valid, uint8_t hour) {
	bool before = settings_night();
	night_clock_valid = valid && hour < 24; night_hour = hour;
	if (before == settings_night()) { return; }
	backlight_configure(settings_night() ? profile.night_brightness : profile.brightness, profile.dim,
		uint32_t(settings_dim_seconds(profile.dim_delay)) * 1000);
	++revision;
}

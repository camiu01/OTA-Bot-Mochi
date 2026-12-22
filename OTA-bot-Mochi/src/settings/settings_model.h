/**
 * @file settings_model.h
 * @brief Validated, portable dashboard preferences and named choices.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>
#include <string.h>
#include "../eyes/eyes_types.h"
#include "../eyes/face_flow.h"
#include "../ui/font_choice.h"
constexpr uint8_t SETTINGS_V4_BYTES = 12;	/**< Stored size of the retired version-four profile. */
constexpr uint8_t SETTINGS_LEGACY_BYTES = 13; /**< Stored size of version-five through version-eight profiles. */
constexpr uint8_t SETTINGS_V9_BYTES = 16;	/**< Stored size of the retired version-nine profile. */
constexpr uint8_t SETTINGS_V10_BYTES = 17;	/**< Stored size of the legacy 17-byte profiles. */
constexpr uint8_t SETTINGS_V12_BYTES = 25;	/**< Stored size of the 25-byte v12/v14 profiles. */
constexpr uint8_t SETTINGS_V15_BYTES = 26;	/**< Stored size of the v15/v16 profiles (v15 adds the UI color, v16 the idle-dim delay). */
constexpr uint8_t SETTINGS_V17_BYTES = 31;	/**< Stored size of the v17 profile (adds talking and the custom colors). */
constexpr uint8_t SETTINGS_BYTES = 37;		/**< Stored size of the v18 profile (adds the text and box colors). */
constexpr uint8_t COLOR_PRESETS = 6;		/**< Named eye colors; the next index is the custom one. */
constexpr uint8_t TALK_LEVELS = 4;			/**< Spontaneous phrases: never, rare, normal, often. */
constexpr uint8_t VOLUME_MAX = 30;			/**< Hardware amplitude shown as 100%. */
constexpr uint8_t DIM_DELAYS = 4;			/**< Idle-dim delays: 30 s, 1 min, 2 min, 5 min. */
constexpr uint8_t OBD_SLOTS = 4;			/**< Configurable small values on the OBD page. */
constexpr uint8_t OBD_GAUGES = 4;			/**< Tachometer styles: bar, shift light, dial, number only. */
constexpr uint8_t OBD_SLOT_CHOICES = 17;		/**< Hidden plus the sixteen ObdValue readings (vehicle/obd_state.h). */

struct CompanionSettings {
	uint8_t style = 1;
	uint8_t color = 0;
	uint8_t ui_color = 0;	/**< Interface accent: 0 follows the eye color, 1-6 pick a preset, 7 is custom. */
	uint8_t eye_hue = 128, eye_sat = 100;	/**< Custom eye color: hue wheel 0-255, intensity 0 (white) to 100. */
	uint8_t ui_hue = 128, ui_sat = 100;	/**< Custom interface color, same units. */
	uint8_t text_color = 0, text_hue = 128, text_sat = 100;	/**< Menu text: 0 near-white, then as ui_color. */
	uint8_t card_color = 0, card_hue = 128, card_sat = 100;	/**< Boxes behind the text: 0 neutral grey, then as ui_color. */
	uint8_t talk = 2;	/**< How often automatic faces speak, below TALK_LEVELS. */
	bool talk_car = false;	/**< Automatic faces may also speak in car mode. */
	bool lean_swap = false;	/**< Drive lean uses the screen's other axis (stored in bit 7 of v15 byte 24). */
	uint8_t mood = 0;
	uint8_t brightness = 30;
	uint8_t night_brightness = 5;
	bool night = false;
	bool night_auto = false;
	uint8_t night_start = 22, night_end = 7;
	bool dashboard = true;
	bool shake = false;
	bool dim = false;
	uint8_t dim_delay = 1;	/**< Idle-dim delay index (DIM_DELAYS); v16 byte 23 bits 2-3, older profiles mean 1 min. */
	bool random_faces = false;
	uint8_t face_flow = FACE_RETURN;
	bool imu_faces = false;
	bool route_large = true;
	bool sound = false;
	bool sound_faces = true, sound_timer = true, sound_alerts = true, sound_ambient = true;
	bool sound_night_mute = true;
	bool sound_sd = false;
	bool sound_charging = true;
	bool obd_scan = true;	/**< Look for a BLE OBD dongle while Drive is visible. */
	uint8_t obd_rpm_max = 70;	/**< Tachometer full scale in hundreds of RPM (30-120). */
	uint8_t obd_slot1 = 1, obd_slot2 = 2, obd_slot3 = 3, obd_slot4 = 4;	/**< OBD page values, 0 hides a slot. */
	uint8_t obd_gauge = 0;	/**< Tachometer style, below OBD_GAUGES. */
	uint8_t alert_seconds = 60;	/**< Notification page time before returning (5-120 s). */
	uint8_t home_seconds = 60;	/**< Idle time before returning to Eyes (0 = never, up to 240 s). */
	uint8_t sound_level = 10;
	uint8_t animation = 1;
	uint8_t language = 0;
	UiFont font = UiFont::Default;
	bool flipped = false;
	bool phone_ios = false;
};

/** @brief Name an eye shape. @param index Choice index. @return Stable USB/menu name. */
inline const char *settings_style_name(uint8_t index) {
	static const char *names[] = {"normal", "mochi", "bloub", "trapez", "anime", "kitsune", "drl", "pixel", "round", "visor", "kawaii"};
	return index < EYE_STYLE_COUNT ? names[index] : "unknown";
}

/** @brief Name an eye color. @param index Choice index. @return Stable USB/menu name. */
inline const char *settings_color_name(uint8_t index) {
	static const char *names[] = {"white", "mint", "cyan", "amber", "pink", "blue", "custom"};
	return index <= COLOR_PRESETS ? names[index] : "unknown";
}

/** @brief RGB565 ink of an eye color. @param index Choice index. @return Color, white when out of range. */
inline uint16_t settings_color_rgb(uint8_t index) {
	static const uint16_t colors[] = {0xFFFF, 0x6FBA, 0x07FF, 0xFD6C, 0xF9D6, 0x4D7F};
	return index < 6 ? colors[index] : colors[0];
}

/** @brief Full-brightness color from a wheel position. @param hue 0-255. @param sat Intensity, 0 (white) to 100. @return RGB565. */
inline uint16_t settings_hue_rgb(uint8_t hue, uint8_t sat) {
	const uint16_t sector = uint16_t(hue * 6), rise = sector & 255, fall = 255 - rise;
	const uint16_t wheel[6][3] = {{255, rise, 0}, {fall, 255, 0}, {0, 255, rise}, {0, fall, 255}, {rise, 0, 255}, {255, 0, fall}};
	uint16_t c[3];
	for (uint8_t i = 0; i < 3; ++i) { c[i] = uint16_t(255 - (255 - wheel[sector >> 8][i]) * sat / 100); }
	return uint16_t(((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3));
}

/** @brief Name an interface color: "eyes" follows the eye color. @param index 0-7. @return Stable USB name. */
inline const char *settings_ui_color_name(uint8_t index) { return index == 0 ? "eyes" : settings_color_name(uint8_t(index - 1)); }

/** @brief Seconds between spontaneous phrases. @param level Talk level. @param least Shortest gap. @param most Longest gap; 0 means never. */
inline void settings_talk_window(uint8_t level, uint16_t &least, uint16_t &most) {
	static const uint16_t window[TALK_LEVELS][2] = {{0, 0}, {300, 900}, {60, 300}, {20, 60}};
	const uint8_t i = level < TALK_LEVELS ? level : 0;
	least = window[i][0]; most = window[i][1];
}
/** @brief Name a talk level for USB. @param index Choice. @return Name. */
inline const char *settings_talk_name(uint8_t index) {
	static const char *names[] = {"never", "rare", "normal", "often"};
	return index < TALK_LEVELS ? names[index] : "unknown";
}

/** @brief Name the selected expression. @param index Choice index. @return Stable USB/menu name. */
inline const char *settings_mood_name(uint8_t index) {
	return eyes_expression_name(static_cast<Expression>(index));
}
/** @brief Name a motion preset for stable USB commands. @param index Choice. @return Name. */
inline const char *settings_animation_name(uint8_t index) {
	static const char *names[] = {"calm", "dasai", "playful"};
	return index < 3 ? names[index] : "unknown";
}
/** @brief Name a locale. @param index Choice. @return ISO-like code. */
inline const char *settings_language_name(uint8_t index) { return index == 0 ? "en" : (index == 1 ? "it" : "unknown"); }

/** @brief Stable USB playback names. @param index Mode. @return Name. */
inline const char *settings_face_flow_name(uint8_t index) {
	static const char *names[] = {"return", "group5", "sequence", "continuous"};
	return index < FACE_FLOW_COUNT ? names[index] : "unknown";
}

/** @brief Idle-dim delay. @param index Choice. @return Seconds, one minute when out of range. */
inline uint16_t settings_dim_seconds(uint8_t index) {
	static const uint16_t seconds[DIM_DELAYS] = {30, 60, 120, 300};
	return index < DIM_DELAYS ? seconds[index] : 60;
}

/** @brief RGB565 eye color. @param value Settings. @return Preset or custom color. */
inline uint16_t settings_eye_rgb(const CompanionSettings &value) {
	return value.color == COLOR_PRESETS ? settings_hue_rgb(value.eye_hue, value.eye_sat) : settings_color_rgb(value.color);
}
/** @brief Lighten a dark color until menu text and buttons in it stay readable. @param rgb RGB565. @param least Luminance floor. @return RGB565. */
inline uint16_t settings_legible(uint16_t rgb, uint16_t least = 110) {
	uint16_t r = uint16_t((rgb >> 11) * 255 / 31), g = uint16_t(((rgb >> 5) & 63) * 255 / 63), b = uint16_t((rgb & 31) * 255 / 31);
	const uint16_t light = uint16_t((r * 77 + g * 150 + b * 29) >> 8);
	if (light >= least) { return rgb; }
	const uint16_t mix = uint16_t((least - light) * 256 / (255 - light));
	r += (255 - r) * mix / 256; g += (255 - g) * mix / 256; b += (255 - b) * mix / 256;
	return uint16_t(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
/** @brief RGB565 accent of the interface. @param value Settings. @return Eye color, preset or custom color, readable on black. */
inline uint16_t settings_ui_rgb(const CompanionSettings &value) {
	const uint16_t rgb = !value.ui_color ? settings_eye_rgb(value) : (value.ui_color > COLOR_PRESETS ?
		settings_hue_rgb(value.ui_hue, value.ui_sat) : settings_color_rgb(uint8_t(value.ui_color - 1)));
	return settings_legible(rgb);
}

/** @brief RGB565 ink of menu text. @param value Settings. @return Near-white, preset or custom color, readable on boxes. */
inline uint16_t settings_text_rgb(const CompanionSettings &value) {
	if (!value.text_color) { return 0xEF5D; }	// Greys keep green at exactly twice red/blue: no green cast.
	return settings_legible(value.text_color > COLOR_PRESETS ? settings_hue_rgb(value.text_hue, value.text_sat) :
		settings_color_rgb(uint8_t(value.text_color - 1)), 150);
}
/** @brief Full-brightness tint of the boxes behind text; the theme darkens it. @param value Settings. @return RGB565, 0 for the neutral grey. */
inline uint16_t settings_card_rgb(const CompanionSettings &value) {
	if (!value.card_color) { return 0; }
	return value.card_color > COLOR_PRESETS ? settings_hue_rgb(value.card_hue, value.card_sat) : settings_color_rgb(uint8_t(value.card_color - 1));
}

/** @brief Show a hardware level as 0-100%. @param value Level. @param least Level shown as 0%. @param most Level shown as 100%. @return Percent. */
inline uint8_t settings_percent(uint8_t value, uint8_t least, uint8_t most) {
	if (value <= least) { return 0; }
	return value >= most ? 100 : uint8_t(((value - least) * 100 + (most - least) / 2) / (most - least));
}

/** @brief Validate persisted or incoming values. @param value Settings. @return All fields valid. */
inline bool settings_valid(const CompanionSettings &value) {
	return value.style < EYE_STYLE_COUNT && value.color <= COLOR_PRESETS && value.ui_color <= COLOR_PRESETS + 1 &&
		value.eye_sat <= 100 && value.ui_sat <= 100 && value.talk < TALK_LEVELS &&
		value.text_color <= COLOR_PRESETS + 1 && value.text_sat <= 100 && value.card_color <= COLOR_PRESETS + 1 && value.card_sat <= 100 && value.mood < EXPRESSION_COUNT &&
		value.brightness >= 5 && value.brightness <= 90 &&
		value.night_brightness >= 1 && value.night_brightness <= 20 &&
		value.sound_level <= VOLUME_MAX && value.animation < 3 && value.language < 2 &&
		value.font < UiFont::Count &&
		value.face_flow < FACE_FLOW_COUNT && value.night_start < 24 && value.night_end < 24 &&
		value.night_start != value.night_end && value.obd_rpm_max >= 30 && value.obd_rpm_max <= 120 &&
		value.obd_slot1 < OBD_SLOT_CHOICES && value.obd_slot2 < OBD_SLOT_CHOICES &&
		value.obd_slot3 < OBD_SLOT_CHOICES && value.obd_slot4 < OBD_SLOT_CHOICES &&
		value.obd_gauge < OBD_GAUGES && value.dim_delay < DIM_DELAYS && value.alert_seconds >= 5 && value.alert_seconds <= 120 && value.home_seconds <= 240;
}

/**
 * @brief Encode a versioned profile without relying on struct padding.
 * @param value Valid settings.
 * @param bytes Output thirty-seven-byte v18 profile.
 */
inline void settings_encode(const CompanionSettings &value, uint8_t bytes[SETTINGS_BYTES]) {
	bytes[0] = 18;
	bytes[1] = value.style; bytes[2] = value.color; bytes[3] = value.mood;
	bytes[4] = value.brightness; bytes[5] = value.night_brightness;
	bytes[6] = value.night | (value.dashboard << 1) | (value.shake << 2) | (value.dim << 3);
	bytes[6] |= (value.random_faces << 4) | (value.imu_faces << 5);
	bytes[6] |= (value.route_large << 6) | (value.phone_ios << 7);
	bytes[7] = value.sound | (value.sound_faces << 1) | (value.sound_timer << 2) |
		(value.sound_alerts << 3) | (value.sound_ambient << 4) | (value.sound_night_mute << 5) | (value.sound_sd << 6);
	bytes[8] = value.sound_level; bytes[9] = value.animation; bytes[10] = value.language;
	bytes[11] = uint8_t(value.flipped) | (value.face_flow << 1);
	bytes[12] = value.night_auto; bytes[13] = value.night_start; bytes[14] = value.night_end;
	bytes[15] = uint8_t(value.sound_charging) | (value.obd_scan << 1) | (uint8_t(value.font) << 2);
	bytes[16] = value.obd_rpm_max;
	bytes[17] = value.obd_slot1; bytes[18] = value.obd_slot2; bytes[19] = value.obd_slot3; bytes[20] = value.obd_slot4;
	bytes[21] = value.alert_seconds; bytes[22] = value.home_seconds;
	bytes[23] = uint8_t(value.obd_gauge | (value.dim_delay << 2));
	bytes[24] = uint8_t(value.ui_color | (value.lean_swap << 7));
	bytes[25] = uint8_t(value.talk | (value.talk_car << 2));
	bytes[26] = value.eye_hue; bytes[27] = value.eye_sat; bytes[28] = value.ui_hue; bytes[29] = value.ui_sat;
	bytes[30] = value.text_color; bytes[31] = value.text_hue; bytes[32] = value.text_sat;
	bytes[33] = value.card_color; bytes[34] = value.card_hue; bytes[35] = value.card_sat;
	bytes[36] = 0xA5;
	for (uint8_t i = 0; i < 36; ++i) { bytes[36] ^= bytes[i]; }
}

/**
 * @brief Validate and decode a stored profile, leaving output untouched on failure.
 * @param bytes Input profile.
 * @param length Actual buffer length: eight for v1-v3, twelve for v4, thirteen for v5-v8, sixteen for v9, seventeen for v10-v13, twenty-five for v12 or v14, twenty-six for v15 or v16, thirty-one for v17, thirty-seven for v18.
 * @param value Output settings.
 * @return Valid version, checksum, flags, and fields.
 */
inline bool settings_decode(const uint8_t *bytes, size_t length, CompanionSettings &value) {
	if (!bytes || (length != 8 && length != SETTINGS_V4_BYTES && length != SETTINGS_LEGACY_BYTES &&
		length != SETTINGS_V9_BYTES && length != SETTINGS_V10_BYTES && length != SETTINGS_V12_BYTES &&
		length != SETTINGS_V15_BYTES && length != SETTINGS_V17_BYTES && length != SETTINGS_BYTES)) { return false; }
	if ((length == 8 && (bytes[0] < 1 || bytes[0] > 3)) ||
		(length == SETTINGS_V4_BYTES && bytes[0] != 4) ||
		(length == SETTINGS_LEGACY_BYTES && (bytes[0] < 5 || bytes[0] > 8)) ||
		(length == SETTINGS_V9_BYTES && bytes[0] != 9) ||
		(length == SETTINGS_V10_BYTES && (bytes[0] < 10 || bytes[0] > 13)) ||
		(length == SETTINGS_V12_BYTES && bytes[0] != 12 && bytes[0] != 14) ||
		(length == SETTINGS_V15_BYTES && bytes[0] != 15 && bytes[0] != 16) ||
		(length == SETTINGS_V17_BYTES && bytes[0] != 17) ||
		(length == SETTINGS_BYTES && bytes[0] != 18)) { return false; }
	uint8_t checksum = 0xA5;
	for (size_t i = 0; i + 1 < length; ++i) { checksum ^= bytes[i]; }
	if (bytes[length - 1] != checksum) { return false; }
	if (bytes[6] & (bytes[0] == 1 ? 0xF0 : (bytes[0] == 2 ? 0xC0 : (bytes[0] >= 7 ? 0 : 0x80)))) { return false; }
	CompanionSettings next;
	next.style = bytes[1]; next.color = bytes[2]; next.mood = bytes[3];
	next.brightness = bytes[4]; next.night_brightness = bytes[5];
	next.night = bytes[6] & 1; next.dashboard = bytes[6] & 2;
	next.shake = bytes[6] & 4; next.dim = bytes[6] & 8;
	if (bytes[0] >= 2) { next.random_faces = bytes[6] & 16; next.imu_faces = bytes[6] & 32; }
	if (bytes[0] >= 3) { next.route_large = bytes[6] & 64; }
	if (bytes[0] >= 7) { next.phone_ios = bytes[6] & 128; }
	if (bytes[0] >= 4) {
		if (bytes[7] & (bytes[0] >= 8 ? 0x80 : 0xC0)) { return false; }
		next.sound = bytes[7] & 1; next.sound_faces = bytes[7] & 2;
		next.sound_timer = bytes[7] & 4; next.sound_alerts = bytes[7] & 8;
		next.sound_ambient = bytes[7] & 16; next.sound_night_mute = bytes[7] & 32;
		next.sound_sd = bytes[0] >= 8 && (bytes[7] & 64);
		next.sound_level = bytes[8]; next.animation = bytes[9]; next.language = bytes[10];
	}
	if (bytes[0] >= 5) {
		if (bytes[11] & (bytes[0] == 5 ? ~1U : ~7U)) { return false; }
		next.flipped = bytes[11] & 1;
		if (bytes[0] >= 6) { next.face_flow = bytes[11] >> 1; }
	}
	if (bytes[0] >= 9) {
		if (bytes[12] > 1) { return false; }
		next.night_auto = bytes[12]; next.night_start = bytes[13]; next.night_end = bytes[14];
	}
	if (bytes[0] >= 10) {
		const uint8_t version = bytes[0], flags = bytes[15];
		const bool short_font_only = length == SETTINGS_V10_BYTES && version == 12;
		const bool has_font = short_font_only || version >= 13;
		if (!has_font && flags > (version == 10 ? 1 : 3)) { return false; }
		next.sound_charging = flags & 1;
		// Legacy 17-byte v12 used bit 1 for the font and had no OBD flag.
		if (version >= 11 && !short_font_only) { next.obd_scan = flags & 2; }
		if (has_font) {
			const uint8_t font = short_font_only ? flags >> 1 : flags >> 2;
			if (font >= uint8_t(UiFont::Count)) { return false; }
			next.font = UiFont(font);
		}
	}
	if (length >= SETTINGS_V12_BYTES) {
		next.obd_rpm_max = bytes[16];
		next.obd_slot1 = bytes[17]; next.obd_slot2 = bytes[18]; next.obd_slot3 = bytes[19]; next.obd_slot4 = bytes[20];
		next.alert_seconds = bytes[21]; next.home_seconds = bytes[22];
		next.obd_gauge = bytes[23];
		if (bytes[0] >= 16) { next.obd_gauge = bytes[23] & 3; next.dim_delay = bytes[23] >> 2; }
	}
	if (length == SETTINGS_BYTES) {
		next.text_color = bytes[30]; next.text_hue = bytes[31]; next.text_sat = bytes[32];
		next.card_color = bytes[33]; next.card_hue = bytes[34]; next.card_sat = bytes[35];
	}
	if (length >= SETTINGS_V17_BYTES) {
		if (bytes[25] > 7) { return false; }
		next.talk = bytes[25] & 3; next.talk_car = bytes[25] & 4;
		next.eye_hue = bytes[26]; next.eye_sat = bytes[27]; next.ui_hue = bytes[28]; next.ui_sat = bytes[29];
	}
	if (length >= SETTINGS_V15_BYTES) { next.ui_color = bytes[24] & 0x7F; next.lean_swap = bytes[24] & 0x80; }
	if (!settings_valid(next)) { return false; }
	value = next;
	return true;
}

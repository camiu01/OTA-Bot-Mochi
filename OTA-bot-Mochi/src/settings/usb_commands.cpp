/**
 * @file usb_commands.cpp
 * @brief Strict named choices and bounded serial command processing.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "usb_commands.h"
#include "settings.h"
#include "../ui/view_state.h"
#include "../ui/ui_state.h"
#include "../ui/weather_sync.h"
#include "../sound/sound.h"
#include "../power/battery.h"
#include "../power/charging.h"
#include "../power/standby.h"
#include "../diagnostics/error_log.h"
#include "../link/link_report.h"
#include "../update/release_check.h"
#include "usb_tools.h"
#include "../../pin_config.h"
#include <Arduino.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>

namespace {
char line[96] = {};
uint8_t used = 0;
bool overflow = false;

/**
 * @brief Find a named preset.
 * @param name Choice text.
 * @param count Number of choices.
 * @param label Name lookup function.
 * @return Choice index, or -1.
 */
int choice(const char *name, uint8_t count, const char *(*label)(uint8_t)) {
	for (uint8_t i = 0; i < count; ++i) { if (strcmp(name, label(i)) == 0) { return i; } }
	return -1;
}

/** @brief Parse an on/off value. @param text Input. @param value Output. @return Valid toggle. */
bool toggle(const char *text, bool &value) {
	if (strcmp(text, "on") == 0) { value = true; return true; }
	if (strcmp(text, "off") == 0) { value = false; return true; }
	return false;
}

/** @brief Assign named choices. @param field Field. @param value Value. @param profile Candidate. @return Accepted. */
bool assign_choice(const char *field, const char *value, CompanionSettings &profile) {
	int index = -1;
	if (strcmp(field, "style") == 0) {
		index = choice(value, EYE_STYLE_COUNT, settings_style_name);
		if (index >= 0) { profile.style = index; return true; }
	} else if (strcmp(field, "color") == 0) {
		index = choice(value, COLOR_PRESETS + 1, settings_color_name);
		if (index >= 0) { profile.color = index; return true; }
	} else if (strcmp(field, "ui-color") == 0) {
		index = choice(value, COLOR_PRESETS + 2, settings_ui_color_name);
		if (index >= 0) { profile.ui_color = index; return true; }
	} else if (strcmp(field, "text-color") == 0 || strcmp(field, "box-color") == 0) {
		index = strcmp(value, "default") == 0 ? 0 : choice(value, COLOR_PRESETS + 1, settings_color_name) + 1;
		if (!index && strcmp(value, "default")) { return false; }
		(field[0] == 't' ? profile.text_color : profile.card_color) = uint8_t(index);
		return true;
	} else if (strcmp(field, "talk") == 0) {
		index = choice(value, TALK_LEVELS, settings_talk_name);
		if (index >= 0) { profile.talk = index; return true; }
	} else if (strcmp(field, "lean-axis") == 0) {
		if (strcmp(value, "side") == 0 || strcmp(value, "front") == 0) { profile.lean_swap = value[0] == 'f'; return true; }
	} else if (strcmp(field, "mood") == 0) {
		index = choice(value, EXPRESSION_COUNT, settings_mood_name);
		if (index >= 0 && face_filter().allows(Expression(index))) { profile.mood = index; return true; }
	} else if (strcmp(field, "animation") == 0) {
		index = choice(value, 3, settings_animation_name);
		if (index >= 0) { profile.animation = index; return true; }
	} else if (strcmp(field, "language") == 0) {
		index = choice(value, 2, settings_language_name);
		if (index >= 0) { profile.language = index; return true; }
	} else if (strcmp(field, "face-flow") == 0) {
		index = choice(value, FACE_FLOW_COUNT, settings_face_flow_name);
		if (index >= 0) { profile.face_flow = index; return true; }
	} else if (strcmp(field, "route") == 0) {
		if (strcmp(value, "large") == 0) { profile.route_large = true; return true; }
		if (strcmp(value, "details") == 0) { profile.route_large = false; return true; }
	} else if (strcmp(field, "phone") == 0) {
		if (strcmp(value, "android") == 0) { profile.phone_ios = false; return true; }
		if (strcmp(value, "iphone") == 0) { profile.phone_ios = true; return true; }
	}
	return false;
}

/** @brief Assign a toggle or numeric level. @param field Field. @param value Value. @param profile Candidate. @return Valid. */
bool assign(const char *field, const char *value, CompanionSettings &profile) {
	if (assign_choice(field, value, profile)) { return true; }
	if (strcmp(field, "night-auto") == 0) { return toggle(value, profile.night_auto); }
	if (strcmp(field, "dim-delay") == 0) {	// Seconds: 30, 60, 120 or 300.
		for (uint8_t i = 0; i < DIM_DELAYS; ++i) {
			if (strtol(value, nullptr, 10) == settings_dim_seconds(i)) { profile.dim_delay = i; return true; }
		}
		return false;
	}
	if (strcmp(field, "night-start") == 0 || strcmp(field, "night-end") == 0) {
		char *end = nullptr; long hour = strtol(value, &end, 10);
		if (!*value || *end || hour < 0 || hour > 23) { return false; }
		if (strcmp(field, "night-start") == 0) { profile.night_start = uint8_t(hour); }
		else { profile.night_end = uint8_t(hour); }
		return settings_valid(profile);
	}
	static const struct { const char *name; uint8_t CompanionSettings::*member; } wheels[] = {
		{"eye-hue", &CompanionSettings::eye_hue}, {"eye-intensity", &CompanionSettings::eye_sat},
		{"ui-hue", &CompanionSettings::ui_hue}, {"ui-intensity", &CompanionSettings::ui_sat},
		{"text-hue", &CompanionSettings::text_hue}, {"text-intensity", &CompanionSettings::text_sat},
		{"box-hue", &CompanionSettings::card_hue}, {"box-intensity", &CompanionSettings::card_sat},
	};
	for (const auto &wheel : wheels) {
		if (strcmp(field, wheel.name)) { continue; }
		char *end = nullptr; const long number = strtol(value, &end, 10);
		if (!*value || *end || number < 0 || number > 255) { return false; }
		profile.*(wheel.member) = uint8_t(number);
		return settings_valid(profile);
	}
	if (strcmp(field, "talk-car") == 0) { return toggle(value, profile.talk_car); }
	if (strcmp(field, "brightness") == 0 || strcmp(field, "night-brightness") == 0 || strcmp(field, "sound-level") == 0) {
		char *end;
		long number = strtol(value, &end, 10);
		if (!*value || *end || number < 0 || number > 90) { return false; }
		if (strcmp(field, "brightness") == 0) { profile.brightness = number; }
		else if (strcmp(field, "night-brightness") == 0) { profile.night_brightness = number; }
		else { profile.sound_level = number; }
		return settings_valid(profile);
	} else if (strcmp(field, "night") == 0) { return toggle(value, profile.night); }
	else if (strcmp(field, "dashboard") == 0) { return toggle(value, profile.dashboard); }
	else if (strcmp(field, "shake") == 0) { return toggle(value, profile.shake); }
	else if (strcmp(field, "dim") == 0) { return toggle(value, profile.dim); }
	else if (strcmp(field, "random") == 0) { return toggle(value, profile.random_faces); }
	else if (strcmp(field, "imu-face") == 0) { return toggle(value, profile.imu_faces); }
	else if (strcmp(field, "flip") == 0) { return toggle(value, profile.flipped); }
	else if (strcmp(field, "sound") == 0) { return toggle(value, profile.sound); }
	else if (strcmp(field, "sound-faces") == 0) { return toggle(value, profile.sound_faces); }
	else if (strcmp(field, "sound-timer") == 0) { return toggle(value, profile.sound_timer); }
	else if (strcmp(field, "sound-alerts") == 0) { return toggle(value, profile.sound_alerts); }
	else if (strcmp(field, "sound-ambient") == 0) { return toggle(value, profile.sound_ambient); }
	else if (strcmp(field, "sound-charging") == 0) { return toggle(value, profile.sound_charging); }
	else if (strcmp(field, "sound-sd") == 0) { return toggle(value, profile.sound_sd); }
	else if (strcmp(field, "obd-scan") == 0) { return toggle(value, profile.obd_scan); }
	else if (strcmp(field, "sound-night-mute") == 0) { return toggle(value, profile.sound_night_mute); }
	return false;
}

/** @brief Report active, non-sensitive settings over USB. */
void show() {
	const CompanionSettings &p = settings_get();
	Serial.printf("style=%s color=%s mood=%s brightness=%u night-brightness=%u\n",
		settings_style_name(p.style), settings_color_name(p.color),
		settings_mood_name(p.mood), p.brightness, p.night_brightness);
	Serial.printf("dashboard=%s night=%s shake=%s dim=%s dim-delay=%u unsaved=%s\n",
		p.dashboard ? "on" : "off", p.night ? "on" : "off", p.shake ? "on" : "off",
		p.dim ? "on" : "off", settings_dim_seconds(p.dim_delay), settings_dirty() ? "yes" : "no");
	Serial.printf("random=%s imu-face=%s flip=%s\n", p.random_faces ? "on" : "off",
		p.imu_faces ? "on" : "off", p.flipped ? "on" : "off");
	Serial.printf("face-flow=%s ui-color=%s\n", settings_face_flow_name(p.face_flow), settings_ui_color_name(p.ui_color));
	Serial.printf("phone=%s (restart after save) obd-scan=%s\n", p.phone_ios ? "iphone" : "android", p.obd_scan ? "on" : "off");
	Serial.printf("route-default=%s route-current=%s\n", p.route_large ? "large" : "details",
		view_route_large(p.route_large) ? "large" : "details");
	Serial.printf("animation=%s language=%s sound=%s sound-level=%u night-mute=%s\n",
		settings_animation_name(p.animation), settings_language_name(p.language),
		p.sound ? "on" : "off", p.sound_level, p.sound_night_mute ? "on" : "off");
	Serial.printf("talk=%s talk-car=%s eye-hue=%u eye-intensity=%u ui-hue=%u ui-intensity=%u\n", settings_talk_name(p.talk),
		p.talk_car ? "on" : "off", p.eye_hue, p.eye_sat, p.ui_hue, p.ui_sat);
	Serial.printf("text-color=%s text-hue=%u text-intensity=%u box-color=%s box-hue=%u box-intensity=%u\n",
		p.text_color ? settings_color_name(uint8_t(p.text_color - 1)) : "default", p.text_hue, p.text_sat,
		p.card_color ? settings_color_name(uint8_t(p.card_color - 1)) : "default", p.card_hue, p.card_sat);
	Serial.printf("sound-faces=%s sound-timer=%s sound-alerts=%s sound-ambient=%s sound-charging=%s\n",
		p.sound_faces ? "on" : "off", p.sound_timer ? "on" : "off",
		p.sound_alerts ? "on" : "off", p.sound_ambient ? "on" : "off",
		p.sound_charging ? "on" : "off");
	Serial.printf("sound-status=%s gpio=%d\n", sound_status_name(), int(BUZZER));
	uint8_t charge = battery_percent();
	if (charge == BATTERY_UNAVAILABLE) { Serial.printf("battery=unavailable charging=%s\n", charging_active() ? "on" : "off"); }
	else { Serial.printf("battery=%u%% charging=%s\n", unsigned(charge), charging_active() ? "on" : "off"); }
}

/** @brief Print the error ring newest first; boot numbers tell restarts apart. */
void print_log() {
	const auto &state = error_log::state();
	Serial.printf("log: boot=%u entries=%u\n", unsigned(state.boot), unsigned(state.ring.count));
	for (uint8_t age = 0; age < state.ring.count; ++age) {
		const auto &entry = state.ring.recent(age);
		Serial.printf("boot=%u t=%lus %s\n", unsigned(entry.boot), (unsigned long)entry.seconds, error_log::name(entry.code));
	}
}

/** @brief Print the 5-minute history oldest first, rate and estimate. */
void print_battery() {
	const BatteryHistory &history = battery_history();
	Serial.printf("battery-history: samples=%u every=5m drain=%u.%u%%/h left=%um\n", unsigned(history.count),
		unsigned(history.drain_tenths_per_hour() / 10), unsigned(history.drain_tenths_per_hour() % 10),
		unsigned(history.minutes_left()));
	for (uint8_t i = 0; i < history.count; ++i) {
		Serial.printf("%u%s", unsigned(history.at(i)), i + 1 < history.count ? " " : "\n");
	}
}

/** @brief Print the running version and the latest release check. */
void print_update() {
	static const char *names[] = {"unchecked", "checking", "current", "available", "failed"};
	const auto &state = release_check::state();
	Serial.printf("firmware=%s release-check=%s latest=%s\n", OTABOT_FIRMWARE_VERSION,
		names[uint8_t(state.status)], state.tag[0] ? state.tag : "-");
}

/** @brief Print every accepted mood name for the USB vocabulary. */
void mood_names() {
	for (uint8_t i = 0; i < EXPRESSION_COUNT; ++i) {
		Serial.printf("%s%s", settings_mood_name(i), i + 1 < EXPRESSION_COUNT ? " " : "\n");
	}
}

/** @brief Explain strict USB vocabulary, unchanged by display locale. */
void help() {
	Serial.println("show | save | defaults | reboot | mood names | set <field> <value>");
	Serial.println("style normal/mochi/bloub/trapez/anime/kitsune/drl; color white/mint/cyan/amber/pink/blue");
	Serial.println("mood <name>: any expression from 'mood names', same as set mood <name>; brightness 5..90; night-brightness 1..20");
	Serial.println("dashboard/night/shake/dim/random/imu-face/flip on/off. Use controls only while parked.");
	Serial.println("face-flow return/group5/sequence/continuous; requires random on");
	Serial.println("set route large/details + save: default; route large/details/default: session only");
	Serial.println("set phone android/iphone + save; restart OTA bot to switch BLE mode");
	Serial.println("animation calm/dasai/playful; language en/it; sound-level 1..30");
	Serial.println("sound/sound-faces/sound-timer/sound-alerts/sound-ambient/sound-charging/sound-night-mute on/off");
	Serial.println("weather: packet counters only; weather sync: request app synchronization");
	Serial.println("log: error log; log clear; battery: 4 h history; update: firmware and release check");
	Serial.println("update check: check now; alarm HH:MM/off; stats: alarm and today; export / import <hex>: settings backup; standby: screen off / on; link: sensor radio log");
	Serial.println("sound: mute/PWM status; sound test: two bench tones (master/night mute respected)");
	Serial.println("sound charging/unplugged: preview a power variant (category/mute/cooldown respected)");
}
/** @brief Execute a parsed command with explicit success/failure feedback. @param command Action. */
void execute(const UsbCommand &command) {
	switch (command.action) {
		case UsbAction::Help: help(); break;
		case UsbAction::Show: show(); break;
		case UsbAction::Set:
			Serial.println(settings_update(command.profile) ? "OK, changed in RAM; use save to persist" : "ERROR");
			break;
		case UsbAction::Save: Serial.println(settings_save() ? "OK, saved" : "ERROR, save failed"); break;
		case UsbAction::Defaults: settings_defaults(); Serial.println("Defaults applied; use save to persist"); break;
		case UsbAction::MoodNames: mood_names(); break;
		case UsbAction::Reboot:
			Serial.println("OK, restarting");
			Serial.flush();
			ESP.restart();
			break;
		case UsbAction::RouteView:
			view_route_temporary(command.route_mode);
			Serial.println("OK, temporary route view; saved default unchanged");
			break;
		case UsbAction::WeatherStatus: {
			UiSnapshot data = ui_snapshot();
			Serial.printf("weather: current-packets=%lu forecast-packets=%lu city-packets=%lu items=%u available=%s\n",
				(unsigned long)data.weather_packets, (unsigned long)data.forecast_packets,
				(unsigned long)data.city_packets, data.weather_count, data.has_weather ? "yes" : "no");
			bool linked = false, ready = false;
			weather_sync_link(linked, ready);
			Serial.printf("weather-link: ble=%s sync=%s\n", linked ? "connected" : "disconnected",
				ready ? "ready" : "waiting");
			break;
		}
		case UsbAction::WeatherSync: weather_request(); Serial.println("App sync queued; requires connection/subscription"); break;
		case UsbAction::SoundStatus:
			Serial.printf("sound-status=%s gpio=%d level=%u\n", sound_status_name(), int(BUZZER), settings_get().sound_level);
			break;
		case UsbAction::SoundTest: {
			SoundStatus status = sound_status();
			if (status == SoundStatus::Off || status == SoundStatus::Night || status == SoundStatus::Error) {
				Serial.printf("Sound test blocked: %s\n", sound_status_name());
			} else {
				sound_request(SoundCue::Test, millis());
				Serial.println("Sound test requested; type sound after one second for PWM status");
			}
			break;
		}
		case UsbAction::ChargingTest:
		case UsbAction::UnpluggedTest:
			Serial.println(sound_request(command.action == UsbAction::ChargingTest ? SoundCue::Charging : SoundCue::Unplugged, millis())
				? "Power sound requested" : "Power sound blocked: mute, category, cooldown, priority or backend");
			break;
		case UsbAction::Log: print_log(); break;
		case UsbAction::LogClear: error_log::clear(); Serial.println("OK, log cleared"); break;
		case UsbAction::Battery: print_battery(); break;
		case UsbAction::Update: print_update(); break;
		case UsbAction::UpdateCheck:
			release_check::state().requested = true;
			Serial.println("Release check queued; needs Wi-Fi with Internet weather on; type update for the result");
			break;
		case UsbAction::Alarm:
			Serial.println(local_alerts::alarm_set(command.alarm_minute) ? "OK, alarm saved" : "ERROR, alarm not saved");
			break;
		case UsbAction::Stats: usb_tools::print_stats(); break;
		case UsbAction::Link: link_report(millis()); break;
		case UsbAction::Standby:
			if (standby().active) { standby().wake(); } else { standby().enter(millis()); }
			Serial.println(standby().active ? "OK, standby" : "OK, awake");
			break;
		case UsbAction::Export: usb_tools::print_export(settings_get()); break;
		default: Serial.println("ERROR, invalid command; type help"); break;
	}
}
}

/**
 * @brief Parse a strict command, normalizing ASCII case.
 * @param input Source command.
 * @param current Active profile.
 * @return Validated candidate or invalid action.
 */
UsbCommand settings_parse(const char *input, const CompanionSettings &current) {
	UsbCommand result;
	result.profile = current;
	if (!input || strlen(input) >= 96) { return result; }
	char text[96], verb[16], field[24], value[24], extra[2];
	for (size_t i = 0; i <= strlen(input); ++i) { text[i] = tolower((unsigned char)input[i]); }
	if (usb_tools::parse_import(text, result.profile)) {
		if (settings_valid(result.profile)) { result.action = UsbAction::Set; }
		return result;
	}
	int tokens = sscanf(text, "%15s %23s %23s %1s", verb, field, value, extra);
	if (tokens == 1) {
		if (strcmp(verb, "help") == 0) { result.action = UsbAction::Help; }
		if (strcmp(verb, "show") == 0) { result.action = UsbAction::Show; }
		if (strcmp(verb, "save") == 0) { result.action = UsbAction::Save; }
		if (strcmp(verb, "defaults") == 0) { result.action = UsbAction::Defaults; }
		if (strcmp(verb, "weather") == 0) { result.action = UsbAction::WeatherStatus; }
		if (strcmp(verb, "sound") == 0) { result.action = UsbAction::SoundStatus; }
		if (strcmp(verb, "reboot") == 0) { result.action = UsbAction::Reboot; }
		if (strcmp(verb, "log") == 0) { result.action = UsbAction::Log; }
		if (strcmp(verb, "battery") == 0) { result.action = UsbAction::Battery; }
		if (strcmp(verb, "update") == 0) { result.action = UsbAction::Update; }
		if (strcmp(verb, "stats") == 0) { result.action = UsbAction::Stats; }
		if (strcmp(verb, "standby") == 0) { result.action = UsbAction::Standby; }
		if (strcmp(verb, "link") == 0) { result.action = UsbAction::Link; }
		if (strcmp(verb, "export") == 0) { result.action = UsbAction::Export; }
	} else if (tokens == 3 && strcmp(verb, "set") == 0 &&
		assign(field, value, result.profile) && settings_valid(result.profile)) {
		result.action = UsbAction::Set;
	} else if (tokens == 2 && strcmp(verb, "route") == 0) {
		if (strcmp(field, "large") == 0) { result.action = UsbAction::RouteView; result.route_mode = 1; }
		if (strcmp(field, "details") == 0) { result.action = UsbAction::RouteView; result.route_mode = 0; }
		if (strcmp(field, "default") == 0) { result.action = UsbAction::RouteView; result.route_mode = -1; }
	} else if (tokens == 2 && strcmp(verb, "mood") == 0) {
		if (strcmp(field, "names") == 0) { result.action = UsbAction::MoodNames; }
		else if (assign_choice("mood", field, result.profile) && settings_valid(result.profile)) {
			result.action = UsbAction::Set;
		}
	} else if (tokens == 2 && strcmp(verb, "update") == 0 && strcmp(field, "check") == 0) {
		result.action = UsbAction::UpdateCheck;
	} else if (tokens == 2 && strcmp(verb, "alarm") == 0 && usb_tools::parse_alarm(field, result.alarm_minute)) {
		result.action = UsbAction::Alarm;
	} else if (tokens == 2 && strcmp(verb, "log") == 0 && strcmp(field, "clear") == 0) {
		result.action = UsbAction::LogClear;
	} else if (tokens == 2 && strcmp(verb, "weather") == 0 && strcmp(field, "sync") == 0) {
		result.action = UsbAction::WeatherSync;
	} else if (tokens == 2 && strcmp(verb, "sound") == 0 && strcmp(field, "test") == 0) {
		result.action = UsbAction::SoundTest;
	} else if (tokens == 2 && strcmp(verb, "sound") == 0 && strcmp(field, "charging") == 0) {
		result.action = UsbAction::ChargingTest;
	} else if (tokens == 2 && strcmp(verb, "sound") == 0 && strcmp(field, "unplugged") == 0) {
		result.action = UsbAction::UnpluggedTest;
	}
	return result;
}

/** @brief Poll at most 32 bytes per loop, rejecting oversized lines until their terminator. */
void settings_usb_poll() {
	for (uint8_t count = 0; count < 32 && Serial.available(); ++count) {
		int c = Serial.read();
		if (c == '\r' || c == '\n') {
			if (overflow) { Serial.println("ERROR, command too long"); }
			else if (used) { line[used] = '\0'; execute(settings_parse(line, settings_get())); }
			used = 0; overflow = false;
		} else if (!overflow) {
			if ((c < 32 && c != '\t') || size_t(used) + 1 >= sizeof(line)) { overflow = true; }
			else { line[used++] = char(c); }
		}
	}
}

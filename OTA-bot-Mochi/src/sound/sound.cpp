/**
 * @file sound.cpp
 * @brief Bounded short sound sequences with opt-in SD reaction families, startup/charging cues, and no main-task file I/O.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "sound.h"
#include "face_sounds.h"
#include "../eyes/eyes_types.h"
#include "power_sounds.h"
#include "buzzer_output.h"
#include "../settings/settings.h"
#include "../power/standby.h"
#include "../../pin_config.h"
#include <Arduino.h>
#if OTABOT_HAS_ES8311
#include "es8311_output.h"
#endif

namespace {
using Note = SoundNote;
#if OTABOT_HAS_ES8311
bool playback_started = false, playback_sd = false;
#endif
struct Sequence { const Note *notes; uint8_t count; };
const Note tap[] = {{2200, 55}, {0, 25}, {2800, 65}};
const Note mood[] = {{1700, 50}, {2300, 80}};
const Note ambient[] = {{1900, 40}, {2400, 45}, {0, 20}, {2800, 45}};
const Note notification[] = {{2500, 75}, {0, 40}, {3000, 75}};
const Note call[] = {{2200, 100}, {0, 80}, {2200, 100}};
const Note rest[] = {{2400, 90}, {0, 45}, {2000, 110}};
const Note done[] = {{1600, 90}, {0, 50}, {2000, 90}, {0, 50}, {2600, 140}};
const Note startup[] = {{1400, 70}, {1800, 70}, {2400, 100}};
const Note test[] = {{1800, 250}, {0, 80}, {2400, 250}};
Note face_notes[3] = {{2400, 55}, {0, 25}, {2800, 70}};
Note queued_face_notes[3] = {{2400, 55}, {0, 25}, {2800, 70}};
uint8_t queued_face_file = uint8_t(SoundCue::Face), active_face_file = uint8_t(SoundCue::Face);
uint8_t queued_face = SOUND_NO_FACE, active_face = SOUND_NO_FACE;
uint8_t last_face_variant[uint8_t(FaceTone::Count)] = {};
Note power_notes[3] = {}, queued_power_notes[3] = {};
uint8_t queued_power_file = 255, active_power_file = 255, last_power_variant[2] = {};
SoundCue queued = SoundCue::Count, active = SoundCue::Count;
uint32_t queued_at = 0, started = 0, ambient_since = 0, ambient_delay = 60000;
uint32_t last[uint8_t(SoundCue::Count)] = {};
bool seen[uint8_t(SoundCue::Count)] = {}, attached = false, failed = false, last_rest = false, last_done = false;
uint32_t notifications = 0, calls = 0;

/** @brief Identify either event controlled by the Charging category. @param cue Cue. @return Power event. */
bool power_cue(SoundCue cue) { return cue == SoundCue::Charging || cue == SoundCue::Unplugged; }
/** @brief Pick a variant without an immediate repeat. @param previous Previous selection, or count. @param count Available variants. @return Selected index. */
uint8_t choose_variant(uint8_t &previous, uint8_t count) {
	uint8_t variant = uint8_t(random(long(count - (previous < count))));
	if (variant >= previous) { ++variant; }
	previous = variant;
	return variant;
}
/** @brief Select immutable notes. @param cue Cue. @return Sequence. */
Sequence sequence(SoundCue cue) {
	switch (cue) {
		case SoundCue::Ambient: return {ambient, 4};
		case SoundCue::Mood: return {mood, 2};
		case SoundCue::Tap: return {tap, 3};
		case SoundCue::Face: return {face_notes, 3};
		case SoundCue::Notification: return {notification, 3};
		case SoundCue::Call: return {call, 3};
		case SoundCue::Rest: return {rest, 3};
		case SoundCue::Done: return {done, 5};
		case SoundCue::Test: return {test, 3};
		case SoundCue::Startup: return {startup, 3};
		case SoundCue::Charging:
		case SoundCue::Unplugged: return {power_notes, 3};
		default: return {nullptr, 0};
	}
}
/** @brief Check latest switches, including night mute. @param cue Cue. @return Allowed. */
bool allowed(SoundCue cue) {
	const auto &p = settings_get();
	if (standby().active) { return false; }
	if (!p.sound || !p.sound_level || (settings_night() && p.sound_night_mute)) { return false; }
	if (cue == SoundCue::Test || cue == SoundCue::Startup) { return true; }
	if (power_cue(cue)) { return p.sound_charging; }
	if (cue == SoundCue::Ambient) { return p.sound_ambient; }
	if (cue == SoundCue::Tap || cue == SoundCue::Mood || cue == SoundCue::Face) { return p.sound_faces; }
	if (cue == SoundCue::Notification || cue == SoundCue::Call) { return p.sound_alerts; }
	return (cue == SoundCue::Rest || cue == SoundCue::Done) && p.sound_timer;
}
/** @brief Keep appended device cues below phone alerts and manual tests. @param cue Cue. @return Relative priority. */
uint8_t priority(SoundCue cue) {
	if (cue == SoundCue::Startup) { return 1; }
	if (power_cue(cue)) { return 2; }
	return uint8_t(cue);
}
/** @brief Clear queued/active notes and release output. */
void stop() { queued = active = SoundCue::Count; buzzer_end(); attached = false; }
/** @brief Submit a complete AMOLED cue, or service the LCD's current PWM note. @param now Time. */
void play(uint32_t now) {
	Sequence s = sequence(active);
#if OTABOT_HAS_ES8311
	(void)now;
	if (!playback_started) {
		if (!attached) { attached = buzzer_begin(); }
		uint8_t level = settings_get().sound_level;
		if (active == SoundCue::Ambient) { level = (level + 1) / 2; }
		playback_sd = settings_get().sound_sd;
		uint8_t file = active == SoundCue::Face ? active_face_file : uint8_t(active);
		if (power_cue(active)) { file = active_power_file; }
		if (!attached || !es8311_play(s.notes, s.count, level, playback_sd ? file : 255,
			active == SoundCue::Face && active_face < EXPRESSION_COUNT ? eyes_expression_name(Expression(active_face)) : nullptr)) { failed = true; stop(); return; }
		playback_started = true;
	}
	if (!es8311_playing()) { active = SoundCue::Count; }
#else
	uint32_t age = now - started;
	for (uint8_t i = 0; i < s.count; ++i) {
		if (age >= s.notes[i].ms) { age -= s.notes[i].ms; continue; }
		if (!attached) { attached = buzzer_begin(); if (!attached) { failed = true; stop(); return; } }
		uint8_t level = settings_get().sound_level;
		if (active == SoundCue::Ambient) { level = (level + 1) / 2; }
		uint32_t edge = age < 5 ? age : (s.notes[i].ms - age < 5 ? s.notes[i].ms - age : 5);
		level = uint32_t(level) * edge / 5;
		if (!buzzer_write(s.notes[i].hz, level)) { failed = true; stop(); }
		return;
	}
	active = SoundCue::Count;
	if (attached) { buzzer_write(0, 0); }
#endif
}
}

/** @brief Reset audio session; never initialize a pin merely because firmware booted. @param now Time. */
void sound_init(uint32_t now) {
	stop(); failed = false;
	for (uint8_t i = 0; i < uint8_t(SoundCue::Count); ++i) { seen[i] = false; last[i] = 0; }
	for (auto &variant : last_face_variant) { variant = SOUND_FACE_VARIANTS; }
	for (auto &variant : last_power_variant) { variant = SOUND_POWER_VARIANTS; }
	notifications = calls = 0; last_rest = last_done = false;
	ambient_since = now; ambient_delay = 60000;
}
/** @brief Request a bounded priority cue. @param cue Cue. @param now Time. @return Accepted. */
bool sound_request(SoundCue cue, uint32_t now) {
	if (cue >= SoundCue::Count || !allowed(cue) || failed) { return false; }
	uint8_t index = uint8_t(cue);
	uint32_t cooldown = 1500;
	if (cue == SoundCue::Ambient) { cooldown = 60000; }
	else if (cue == SoundCue::Tap) { cooldown = 250; }
	else if (power_cue(cue)) { cooldown = 30000; }
	else if (cue == SoundCue::Face) { cooldown = 300; }
	if (seen[index] && uint32_t(now - last[index]) < cooldown) { return false; }
	if ((active != SoundCue::Count && priority(cue) < priority(active)) || (queued != SoundCue::Count && priority(cue) < priority(queued))) { return false; }
	seen[index] = true; last[index] = now;
	queued = cue; queued_at = now;
	if (cue == SoundCue::Face) { queued_face_file = uint8_t(SoundCue::Face); queued_face = SOUND_NO_FACE; }
	if (power_cue(cue)) {
		bool connected = cue == SoundCue::Charging;
		uint8_t variant = choose_variant(last_power_variant[connected ? 0 : 1], SOUND_POWER_VARIANTS);
		power_sound_notes(connected, variant, queued_power_notes);
		queued_power_file = power_sound_file(connected, variant);
	}
	return true;
}

/** @brief Queue matching WAV/chirp variants without consecutive repeats or active-note mutation. A charging cue is never cut short. @param tone Tone family. @param now Time. @param face Expression ordinal. */
void sound_request_face(FaceTone tone, uint32_t now, uint8_t face) {
	if (power_cue(active) || power_cue(queued)) { return; }
	if (!sound_request(SoundCue::Face, now)) { return; }
	uint8_t family = uint8_t(tone) < uint8_t(FaceTone::Count) ? uint8_t(tone) : uint8_t(FaceTone::Bright);
	uint8_t variant = choose_variant(last_face_variant[family], SOUND_FACE_VARIANTS);
	if (face < EXPRESSION_COUNT) { face_expression_notes(FaceTone(family), face, queued_face_notes); }
	else { face_sound_notes(FaceTone(family), variant, queued_face_notes); }
	queued_face = face;
	queued_face_file = face_sound_file(FaceTone(family), variant);
}
/** @brief Service coherent events, keeping spontaneous sounds on idle eyes only. @param now Time. @param events Counters. @param eyesVisible Eyes context. @param resting Rest phase. @param done Timer end. */
void sound_poll(uint32_t now, const UiPageEvents &events, bool eyesVisible, bool resting, bool done) {
	if (attached && !buzzer_healthy()) { failed = true; stop(); }
	if (events.notifications != notifications) { notifications = events.notifications; sound_request(SoundCue::Notification, now); }
	if (events.calls != calls) { calls = events.calls; if (events.call_active) { sound_request(SoundCue::Call, now); } }
	if (done && !last_done) { sound_request(SoundCue::Done, now); }
	else if (resting && !last_rest) { sound_request(SoundCue::Rest, now); }
	last_done = done; last_rest = resting;
	const auto &p = settings_get();
	if (!p.sound || (settings_night() && p.sound_night_mute)) { stop(); failed = false; ambient_since = now; return; }
#if OTABOT_HAS_ES8311
	if (playback_sd && !p.sound_sd) {
		playback_sd = false;
		active = SoundCue::Count; if (attached) { buzzer_write(0, 0); }
	}
#endif
	bool ambient_blocked = !eyesVisible || events.route_active || events.call_active;
	if (active == SoundCue::Ambient && ambient_blocked) { active = SoundCue::Count; if (attached) { buzzer_write(0, 0); } }
	if ((queued == SoundCue::Ambient && ambient_blocked) || (queued == SoundCue::Call && !events.call_active)) { queued = SoundCue::Count; }
	if (active != SoundCue::Count && (!allowed(active) || (active == SoundCue::Call && !events.call_active))) { active = SoundCue::Count; if (attached) { buzzer_write(0, 0); } }
	if (queued != SoundCue::Count && (!allowed(queued) || uint32_t(now - queued_at) > 700)) { queued = SoundCue::Count; }
	if (!eyesVisible || events.route_active || events.call_active) { ambient_since = now; }
	if (eyesVisible && !events.route_active && !events.call_active && uint32_t(now - ambient_since) >= ambient_delay) {
		sound_request(SoundCue::Ambient, now);
		ambient_since = now; ambient_delay = 60000 + uint32_t(random(60001L));
	}
	if (queued != SoundCue::Count) {
		active = queued; queued = SoundCue::Count; started = now;
		if (active == SoundCue::Face) {
			for (uint8_t i = 0; i < 3; ++i) { face_notes[i] = queued_face_notes[i]; }
			active_face_file = queued_face_file; active_face = queued_face;
		}
		if (power_cue(active)) {
			for (uint8_t i = 0; i < 3; ++i) { power_notes[i] = queued_power_notes[i]; }
			active_power_file = queued_power_file;
		}
#if OTABOT_HAS_ES8311
		playback_started = false;
#endif
	}
	if (active != SoundCue::Count) { play(now); }
}
bool sound_busy() { return active != SoundCue::Count || queued != SoundCue::Count; }
/** @brief Status reflects configuration and PWM allocation, not measured sound. @return Status. */
SoundStatus sound_status() {
	const auto &p = settings_get();
	if (!p.sound) { return SoundStatus::Off; }
	if (settings_night() && p.sound_night_mute) { return SoundStatus::Night; }
	return (failed || (attached && !buzzer_healthy())) ? SoundStatus::Error :
		(attached ? SoundStatus::Ready : SoundStatus::Armed);
}

const char *sound_status_name() {
#if OTABOT_HAS_ES8311
	static const char *names[] = {"off", "night-mute", "armed", "i2s-ready", "i2s-error"};
#else
	static const char *names[] = {"off", "night-mute", "armed", "pwm-ready", "pwm-error"};
#endif
	return names[uint8_t(sound_status())];
}

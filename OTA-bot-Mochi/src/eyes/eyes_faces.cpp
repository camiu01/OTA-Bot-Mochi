/**
 * @file eyes_faces.cpp
 * @brief Temporary auto expressions preserve the selected base and never write flash.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "eyes_faces.h"
#include "face_policy.h"
#include "eyes_api.h"
#include "eye_life.h"
#include "../settings/settings.h"
#include "../../pin_config.h"
#include <Arduino.h>

static FacePolicy policy;

FaceTone eyes_face_tone(Expression expr) {
	switch (expr) {
		/** Affectionate faces get a warm mid-range warble. */
		case LOVE: case SHY: case KISS: case FLIRT: case DAYDREAM: case HALO: case MERCIFUL:
		case MUSIC:
			return FaceTone::Warm;
		/** Sleepy and calm faces get a slow, low chirp. */
		case SLEEPY: case SLEEPY_EYES: case TIRED: case DOZE: case LAZY: case GROGGY:
		case ZEN: case MELTING: case DEADPAN: case LOW_BATT: case POWER: case LOADING:
		case PONG: case CLOCK_EYES: case GAUGE:
			return FaceTone::Soft;
		/** Excited and surprised faces get a quick high bounce. */
		case SURPRISED: case SHOCKED: case EXCITED: case GLEE: case STAR: case SPARKLE:
		case BOLT: case MANIC: case CHEEKY: case BEAMING: case WINK: case IDEA:
		case HYPER: case SQUISH: case DERP: case SQUEEZED:
			return FaceTone::Bounce;
		/** Negative and uneasy faces get a short low blip. */
		case SAD: case SAD_DOWN: case SAD_UP: case ANGRY: case ANNOYED: case FRUSTRATED:
		case UNIMPRESSED: case FURIOUS: case SCARED: case TERRIFIED: case DISGUSTED:
		case GLUM: case CRYING: case ZOMBIE: case POUT: case WORRIED: case NERVOUS:
		case GRUMPY: case SKEPTIC: case SQUINT: case SUSPICIOUS: case GLITCH:
		case TWITCH: case SNEEZE: case JUDGE: case QUESTION: case CALCULATING: case CYBORG: case ARC_SAD:
			return FaceTone::Flat;
		default: return FaceTone::Bright;
	}
}

/** @brief Reset automatic reactions after an explicit mood change. @param base Mood. */
void eyes_faces_base(Expression base) { policy.reset(base, millis(), uint32_t(random(1000000L))); }

bool eyes_faces_waiting(uint32_t now) { return settings_get().random_faces && policy.waiting(now); }

/** @brief Use the displayed expression's clock, never the earlier policy-selection time. */
static uint32_t visible_elapsed(uint32_t now) {
	const EyeState &state = eyes_state();
	if (!state.effectClockInit || state.effectExpression != eyes_config().expression ||
		state.dizzyUntilMs || state.tracking || eyes_life_frame().busy) { return 0; }
	return uint32_t(now - state.effectStartMs);
}

bool eyes_faces_automatic_ready(uint32_t now) {
	Expression base = static_cast<Expression>(settings_get().mood);
	if (base == NEUTRAL) { return true; }
	const EyeState &state = eyes_state();
	if (!state.effectClockInit || state.effectExpression != base || state.dizzyUntilMs != 0) { return false; }
	return uint32_t(now - state.effectStartMs) >= FacePolicy::cycle_duration(base);
}

/**
 * @brief Trigger a random temporary face unless dizzy is active, and glance at the tap.
 * @param now Timestamp.
 * @param x Tap X in logical screen coordinates.
 * @param y Tap Y in logical screen coordinates.
 */
void eyes_faces_tap(uint32_t now, int16_t x, int16_t y) {
	if (eyes_state().dizzyUntilMs != 0) { return; }
	policy.tap(now, uint32_t(random(1000000L)));
	eyes_glance(x, y, now);
	eyes_faces_step(now);
	sound_request_face(eyes_face_tone(eyes_config().expression), now);
}

/**
 * @brief Trigger a playful temporary face unless dizzy is active, and glance at the tap.
 * @param now Timestamp.
 * @param x Tap X in logical screen coordinates.
 * @param y Tap Y in logical screen coordinates.
 */
void eyes_faces_double(uint32_t now, int16_t x, int16_t y) {
	if (eyes_state().dizzyUntilMs != 0) { return; }
	policy.play(now, uint32_t(random(1000000L)));
	eyes_glance(x, y, now);
	eyes_faces_step(now);
	sound_request_face(eyes_face_tone(eyes_config().expression), now);
}

/** @brief Trigger an affectionate temporary face and a heart marker unless dizzy is active. @param now Timestamp. @param x Stroke X. @param y Stroke Y. */
void eyes_faces_pet(uint32_t now, int16_t x, int16_t y) {
	if (eyes_state().dizzyUntilMs != 0) { return; }
	bool fresh = policy.pet(now, uint32_t(random(1000000L)));
	eyes_glance(x, y, now);
	eyes_faces_step(now);
	if (fresh) { sound_request_face(eyes_face_tone(eyes_config().expression), now); }
	EyeState &state = eyes_state();
	int16_t w = eyes_config().screenW, h = eyes_config().screenH;
	state.petUntilMs = now + 1200; state.wakeUntilMs = 0;
	state.heartX = int16_t(x < 7 ? 7 : (x > w - 8 ? w - 8 : x));
	state.heartY = int16_t(y < 20 ? 20 : (y > h - 14 ? h - 14 : y));
	state.heartUntilMs = now + 900;
}

namespace {
bool s_tired = false; Expression s_hold = NEUTRAL; uint32_t s_hold_until = 0;
int16_t s_look_x = 0, s_look_y = 0; uint32_t s_look_at = 0;
}
void eyes_faces_tired(bool tired) { s_tired = tired; }
void eyes_faces_hold(Expression face, uint32_t until) { s_hold = face; s_hold_until = until; }

void eyes_faces_flinch(uint32_t now, int16_t x, int16_t y) {
	if (eyes_state().dizzyUntilMs != 0) { return; }
	eyes_faces_hold(SQUEEZED, now + 450);
	eyes_glance(int16_t(eyes_config().screenW - 1 - x), y, now);
	s_look_x = x; s_look_y = y; s_look_at = now + 450;
	eyes_faces_step(now);
	sound_request_face(FaceTone::Bounce, now);
}

/** @brief Select a temporary expression, leaving DIZZY in the foreground. @param now Timestamp. */
void eyes_faces_step(uint32_t now) {
	const CompanionSettings &p = settings_get();
	uint32_t elapsed = visible_elapsed(now);
	bool ready = eyes_faces_automatic_ready(now) && elapsed != 0 &&
		(eyes_config().expression == NEUTRAL || FacePolicy::cycle_complete(eyes_config().expression, elapsed));
	Expression face = policy.update(now, p.random_faces, p.imu_faces, uint32_t(random(1000000L)),
		ready, p.face_flow, elapsed);
	if (s_tired) { face = SLEEPY_EYES; }	// A due break outranks automatic moods.
	if (s_hold_until && int32_t(now - s_hold_until) < 0 && face_filter().allows(s_hold)) { face = s_hold; }
	else { s_hold_until = 0; }
	if (s_look_at && int32_t(now - s_look_at) >= 0) { s_look_at = 0; eyes_glance(s_look_x, s_look_y, now); }
	EyeState &state = eyes_state();
	if (state.dizzyUntilMs != 0) { state.savedExpr = face; }
	else {
		if (eyes_config().expression != face && policy.automatic()) {
			sound_request_face(eyes_face_tone(face), now);
		}
		eyes_config().expression = face;
	}
}

/** @brief Pass bounded sensor data to the mood policy. @param x G. @param y G. @param z G. @param now Timestamp. */
void eyes_faces_motion(float x, float y, float z, uint32_t now) {
	bool ready = !eyes_state().tracking && eyes_faces_automatic_ready(now);
	if (policy.automatic()) { ready = ready && FacePolicy::cycle_complete(eyes_config().expression, visible_elapsed(now)); }
	policy.sample(x, y, z, now, settings_get().imu_faces && ready);
}

/** @brief Silent startup greeting face that preserves the selected mood. @param now Timestamp. */
void eyes_faces_greet(uint32_t now) {
	if (eyes_state().dizzyUntilMs != 0) { return; }
	policy.tap(now, uint32_t(random(1000000L)));
	eyes_faces_step(now);
}

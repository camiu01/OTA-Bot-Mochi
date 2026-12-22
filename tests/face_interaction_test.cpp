/**
 * @file face_interaction_test.cpp
 * @brief Random whole-cycle holds, visible handoff timing and live finger gaze.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/eyes/eyes_api.h"
#include "../OTA-bot-Mochi/src/eyes/eyes_faces.h"
#include "../OTA-bot-Mochi/src/eyes/eye_life.h"
#include "../OTA-bot-Mochi/src/eyes/face_policy.h"
#include "../OTA-bot-Mochi/src/eyes/face_presets.h"
#include "../OTA-bot-Mochi/src/eyes/talk_policy.h"
#include "../OTA-bot-Mochi/src/settings/settings.h"
#include <cassert>
#include <iostream>
#include <Preferences.h>
#include "eye_play_checks.h"

/** @brief Spontaneous phrases stay 1-5 minutes apart, respect car mode and wait a minute after an answer. */
static void talk_checks() {
	for (uint32_t choice : {0u, 1u, 123456u, 240000u, 999999u}) {
		const uint32_t start = UINT32_MAX - 1000;	// Clock wrap included.
		TalkPolicy talk;
		assert(!talk.speak(start, 2, false, choice));	// The first face only starts the clock.
		const uint32_t gap = talk.next - start;
		assert(gap >= 60000 && gap <= 300000);
		assert(!talk.speak(start + gap - 1, 2, false, choice) && !talk.speak(start + gap, 2, true, choice));
		assert(talk.speak(start + gap, 2, false, choice) && !talk.speak(start + gap, 2, false, choice));
	}
	TalkPolicy talk;
	talk.plan(0, 3, 0, false); assert(talk.next == 20000);
	talk.plan(0, 3, 0, true); assert(talk.next == 60000);
	assert(!talk.speak(1000, 0, false, 0) && !talk.speak(4000000, 0, false, 0));	// Never.
	talk.plan(0, 1, 600000, false); assert(talk.next == 900000);
}

/** @brief Contact is edge-triggered, tilt rearms only near center, and priority consumes rather than queues events. */
static void interactive_gestures() {
	for (uint32_t start : {0u, UINT32_MAX - 200}) {
		EyeConfig cfg{}; cfg.expression = NEUTRAL;
		EyeState st{}; EyeLife life, baseline;
		auto step = [&](uint32_t t, bool motion = true) {
			life.step(cfg, st, start + t, 33, 2, 1, 173, false, motion);
			baseline.step(cfg, st, start + t, 33, 2, 1, 173, false, false);
		};
		step(0); st.tracking = true; step(33); step(243);
		assert(life.get().busy && life.get().scaleY > 1.06f);
		step(500); assert(!life.get().busy);
		step(800); assert(!life.get().busy);
		st.tracking = false; step(833);
		st.tiltX = 8; step(866); step(1216);
		assert(life.get().busy && !baseline.get().busy);
		assert(life.get().openL < baseline.get().openL - 0.1f);
		step(1600); assert(!life.get().busy);
		step(2000); assert(!life.get().busy);
		st.tiltX = 0; step(2033); st.tiltX = -8; step(2066); step(2416);
		assert(life.get().openR < baseline.get().openR - 0.1f);
		step(2449, false); assert(!life.get().busy);
		st.tracking = true; st.petUntilMs = start + 4000; step(2482);
		st.petUntilMs = 0;
		for (uint32_t t = 2515; t <= 5000; t += 33) { step(t); }
		assert(!life.get().busy);
		st.tracking = false; step(5100);
		st.dizzyUntilMs = start + 8000; st.tracking = true; step(5133);
		assert(!life.get().busy);
	}
}

/** @brief Emotion changes preserve a single closed handoff and differentiate the reopening. */
static void emotional_handoffs() {
	float opening[4] = {}, stretch[4] = {};
	unsigned i = 0;
	for (Expression expression : {SAD, NEUTRAL, SURPRISED, HAPPY}) {
		EyeLife life; EyeState st{}; EyeConfig cfg{}; cfg.expression = ANGRY;
		life.step(cfg, st, 0, 0, 1, 1, 173);
		cfg.expression = expression;
		st.blinking = true; st.blinkStartMs = 33; st.blinkDurMs = 800;
		life.step(cfg, st, 33, 33, 1, 1, 173);
		life.step(cfg, st, 153, 33, 1, 1, 173);
		assert(life.get().expression == expression && life.get().openL < 0.01f);
		life.step(cfg, st, 245, 33, 1, 1, 173);
		stretch[i] = life.get().scaleY; opening[i++] = life.get().openL;
		life.step(cfg, st, 353, 33, 1, 1, 173);
		assert(!life.get().busy && life.get().openL > 0.95f);
		st.blinkStartMs = 400;
		life.step(cfg, st, 800, 33, 1, 1, 173, false);
		assert(life.get().openL < 0.01f);
	}
	assert(opening[0] < opening[1] && opening[1] < opening[2]);
	assert(stretch[3] > stretch[1] + 0.02f);
	for (Expression face : {MOON, STAR, DIZZY}) {
		EyeLife life; EyeConfig cfg{}; EyeState st{}; cfg.expression = face;
		life.step(cfg, st, 0, 0, 2, 1, 173);
		st.tracking = true; st.tiltX = 9;
		life.step(cfg, st, 33, 33, 2, 1, 173, true, true);
		assert(!life.get().busy);
	}
}

/** @brief All nine spontaneous gestures run and finish; Calm and contact cancel them immediately. */
static void spontaneous_gestures() {
	for (uint32_t choice = 0; choice < 8; ++choice) {
		EyeLife life; EyeConfig cfg{}; EyeState st{};
		life.step(cfg, st, 0, 0, 2, 1, choice);
		uint32_t first = 3000 + choice;
		life.step(cfg, st, first, 33, 2, 1, choice);
		assert(life.get().busy);
		life.step(cfg, st, first + 350, 33, 2, 1, choice);
		auto pose = life.get();
		assert(pose.busy && pose.openL >= 0 && pose.openR >= 0);
		assert(pose.scaleY > 0.8f && pose.scaleY < 1.3f);
		life.step(cfg, st, first + 1300, 33, 2, 1, choice);
		assert(!life.get().busy);
		// Choice zero always starts another gesture once the idle wait has passed.
		life.step(cfg, st, first + 20000, 33, 2, 1, 0);
		assert(life.get().busy);
		st.tracking = true; st.petUntilMs = first + 22000;
		life.step(cfg, st, first + 20033, 33, 2, 1, 0);
		st.petUntilMs = 0; st.tracking = false;
		life.reset(); life.step(cfg, st, 0, 0, 0, 1, choice);
		life.step(cfg, st, 30000, 33, 0, 1, choice);
		assert(!life.get().busy && life.get().scaleY == 1);
	}
}

/** @brief Breathing, low-energy droop, bored yawns and an excited greeting on the next touch. */
static void lively_idle() {
	EyeConfig cfg{}; EyeState st{};
	EyeLife life; life.step(cfg, st, 0, 0, 1, 1, 7);
	float low = 2, high = 0;
	for (uint32_t t = 33; t < 4200; t += 33) {	// Gestures wait at least six seconds.
		life.step(cfg, st, t, 33, 1, 1, 7);
		low = fminf(low, life.get().scaleY); high = fmaxf(high, life.get().scaleY);
	}
	assert(high - low > 0.03f && low > 0.8f && high < 1.2f);	// Breath plus micro-variation.
	EyeLife calm; calm.step(cfg, st, 0, 0, 0, 1, 7); calm.step(cfg, st, 1050, 33, 0, 1, 7);
	assert(calm.get().scaleY == 1);
	EyeLife sleepy; sleepy.set_energy(0.6f); sleepy.step(cfg, st, 0, 0, 1, 1, 7);
	sleepy.step(cfg, st, 33, 33, 1, 1, 7);
	assert(sleepy.get().openL < 0.9f && sleepy.get().openL > 0.8f);
	// Bored: even choices yawn for 1.5 s; the next touch greets with a hop.
	EyeLife bored; bored.step(cfg, st, 0, 0, 1, 1, 2);
	bool yawned = false;
	for (uint32_t t = 180000; t < 200000; t += 33) {
		bored.step(cfg, st, t, 33, 1, 1, 2);
		yawned |= bored.get().busy && bored.get().openL < 0.5f && bored.get().openR < 0.5f;
	}
	assert(yawned);
	st.tracking = true; bored.step(cfg, st, 200000, 33, 1, 1, 2);
	st.tracking = false; bored.step(cfg, st, 200350, 33, 1, 1, 2);
	assert(bored.get().y <= -4);
	bored.step(cfg, st, 201200, 33, 1, 1, 2);
	assert(bored.get().y > -4);
	// A notification pushes down and shuts the eyes, then they rise back.
	EyeLife note; note.step(cfg, st, 0, 0, 0, 1, 3); note.notify(100, 1);
	note.step(cfg, st, 300, 33, 0, 1, 3);
	assert(note.get().y >= 10 && note.get().busy);
	note.step(cfg, st, 460, 33, 0, 1, 3);
	assert(note.get().openL < 0.2f);
	note.step(cfg, st, 1100, 33, 0, 1, 3);
	assert(note.get().y < 2 && note.get().openL > 0.9f);
	// Waking from dim opens from nearly shut with a stretch.
	note.wake(2000); note.step(cfg, st, 2050, 33, 0, 1, 3);
	assert(note.get().openL < 0.3f && note.get().scaleX > 1);
	// Touches raise affection; long neglect lowers it.
	EyeLife fond; fond.step(cfg, st, 0, 0, 1, 1, 3);
	for (int i = 0; i < 5; ++i) {
		st.tracking = true; fond.step(cfg, st, 100 + i * 200, 33, 1, 1, 3);
		st.tracking = false; fond.step(cfg, st, 200 + i * 200, 33, 1, 1, 3);
	}
	assert(fond.fondness() > 0.75f);
	for (uint32_t t = 2000; t < 1500000; t += 100) { fond.step(cfg, st, t, 100, 1, 1, 3); }
	assert(fond.fondness() < 0.1f);
}

/** @brief All faces randomize whole loops; a late renderer, missing frame or rollover cannot cut them. */
static void schedules() {
	for (uint8_t id = 1; id < EXPRESSION_COUNT; ++id) {
		if (id == DIZZY) { continue; }
		Expression face = Expression(id);
		uint32_t cycle = FacePolicy::cycle_duration(face);
		if (face_preset(face)->normalCycle) { assert(cycle == 6000); }
		uint32_t first = FacePolicy::automatic_duration(face, 0);
		assert(first >= 6000 && first % cycle == 0);
		assert(FacePolicy::automatic_duration(face, EXPRESSION_COUNT - 2) == first + cycle);
		assert(!FacePolicy::cycle_complete(face, cycle - 1));
		assert(FacePolicy::cycle_complete(face, cycle + 33));
		assert(!FacePolicy::cycle_complete(face, cycle + 67));
		for (uint32_t start : {12000u, UINT32_MAX - 1000}) {
			FacePolicy p; p.reset(NEUTRAL, start - 12000);
			uint32_t choice = id < DIZZY ? id - 1 : id - 2;
			assert(p.update(start, true, false, choice, true, FACE_RETURN, 0) == face);
			uint32_t hold = FacePolicy::automatic_duration(face, choice);
			// Policy time is up, but the transition delayed the actual visible entry.
			assert(p.update(start + hold, true, false, choice, false, FACE_RETURN, hold - 150) == face);
			assert(p.update(start + hold + 150, true, false, choice, false, FACE_RETURN, 0) == face);
			assert(p.update(start + hold + cycle, true, false, choice, false, FACE_RETURN, hold + 100) == face);
			assert(p.update(start + hold + cycle + 100, true, false, choice, true, FACE_RETURN, hold) == NEUTRAL);
			assert(p.update(start + hold + cycle + 101, false, false, choice, false, FACE_RETURN, 0) == NEUTRAL);
		}
	}
	FacePolicy p; p.reset(NEUTRAL, 0, 9000);
	assert(p.update(12000, true, false, 0) == NEUTRAL);
	assert(p.update(21000, true, false, 0) == HAPPY);
}

/** @brief The first idle gesture varies by entry, not just its later repeat interval. */
static void idle_waits() {
	uint32_t first[2] = {};
	for (uint8_t i = 0; i < 2; ++i) {
		EyeLife life; EyeConfig cfg{}; EyeState state{};
		cfg.style = MOCHI; cfg.expression = NEUTRAL;
		for (uint32_t now = 0; now < 12000; now += 33) {
			life.step(cfg, state, now, 33, 2, 1, i ? 7000 : 0);
			if (life.get().busy) { first[i] = now; break; }
		}
	}
	assert(first[0] >= 3000 && first[0] <= 3033);
	assert(first[1] >= 10000 && first[1] <= 10033);
}

/** @brief Adversarial repeated randomness cannot align idle gestures with every scene boundary forever. */
static void idle_collision() {
	FacePolicy p; p.reset(NEUTRAL, uint32_t(-12000));
	EyeConfig cfg{}; cfg.style = MOCHI; cfg.expression = MECHA;
	EyeState state{}; EyeLife life;
	assert(p.update(0, true, false, 126, true, FACE_CONTINUOUS) == MECHA);
	bool advanced = false;
	for (uint32_t now = 0; now <= 18000; now += 50) {
		Expression face = p.update(now, true, false, 0, true, FACE_CONTINUOUS,
			life.get().busy ? 0 : now);
		if (face != MECHA) { advanced = true; break; }
		life.step(cfg, state, now, 50, 2, 1, 2000, !p.waiting(now));
	}
	assert(advanced);
}

/** @brief A held finger owns damped gaze, not the profile or expression; release resumes idle safely. */
static void following(int w, int h) {
	Arduino_GFX gfx(w, h);
	auto saved = settings_get();
	auto p = saved; p.random_faces = p.imu_faces = p.shake = false; p.dashboard = false;
	assert(settings_update(p));
	for (uint8_t style = 0; style < EYE_STYLE_COUNT; ++style) {
		test_now = UINT32_MAX - 10000;
		eyes_init(&gfx); eyes_set_style(EyeStyle(style)); eyes_set_expression(NEUTRAL);
		for (const auto &point : {std::pair<int16_t, int16_t>{-32768, -32768}, {32767, 32767}}) {
			for (unsigned i = 0; i < 25; ++i) {
				test_now += 33;
				eyes_follow(point.first, point.second, true, test_now); eyes_update(test_now);
				auto pixels = gfx.pixels; eyes_state().dirtyInit = false; eyes_draw();
				assert(pixels == gfx.pixels);
				assert(eyes_state().tracking && eyes_config().expression == NEUTRAL);
				assert(abs(eyes_state().saccadeX) <= 12 && abs(eyes_state().saccadeY) <= 8);
			}
			const auto pose = eyes_life_frame();
			assert(point.first < 0 ? pose.x <= -10 && pose.y <= -6 : pose.x >= 9 && pose.y >= 5);
			auto dirty = gfx.pixels; eyes_state().dirtyInit = false; eyes_draw();
			assert(dirty == gfx.pixels);
		}
		eyes_follow(0, 0, false, test_now);
		assert(!eyes_state().tracking);
		test_now += 600; eyes_update(test_now);
		assert(eyes_state().glanceUntilMs == 0);
		eyes_state().dizzyUntilMs = test_now + 2000;
		eyes_follow(0, 0, true, test_now);
		assert(!eyes_state().tracking);
	}
	assert(settings_get().mood == p.mood && settings_get().style == p.style);
	assert(settings_update(saved));
}

/** @brief Real 33-ms renders chain only at complete displayed loops, including delayed entry and rollover. */
static void rendered(int w, int h) {
	Arduino_GFX gfx(w, h);
	test_now = UINT32_MAX - 50000;
	eyes_init(&gfx);
	auto p = settings_get(); p.mood = NEUTRAL; p.random_faces = true;
	p.imu_faces = p.shake = false; p.face_flow = FACE_CONTINUOUS;
	p.animation = 2; p.dashboard = false; assert(settings_update(p));
	Expression previous = NEUTRAL;
	unsigned changes = 0;
	uint32_t start = test_now;
	for (uint32_t t = 0; t < 150000; t += 33) {
		test_now = start + t;
		bool touching = t >= 30000 && t < 45000;
		eyes_follow(int16_t(w / 2), int16_t(h / 2), touching, test_now);
		uint32_t entry = eyes_state().effectStartMs;
		Expression visible = eyes_state().effectExpression;
		bool busy = eyes_life_frame().busy;
		eyes_update(test_now);
		Expression next = eyes_config().expression;
		if (touching) { assert(next == previous); }
		if (previous != NEUTRAL && next != previous) {
			assert(visible == previous && !busy);
			assert(FacePolicy::cycle_complete(previous, test_now - entry));
				if (uint32_t(test_now - start) < 30000 || uint32_t(entry - start) > 45000) {
					assert(uint32_t(test_now - entry) <= FacePolicy::cycle_duration(previous) + 66);
				}
			++changes;
		}
		previous = next;
	}
	assert(changes >= 3);
}

/** @brief Explicit affection relaxes lids; pickup feedback respects opt-ins and interaction priority. */
static void affection_and_wake(int w, int h) {
	Arduino_GFX gfx(w, h);
	auto p = settings_get(); p.random_faces = false; p.imu_faces = true;
	p.mood = NEUTRAL; p.animation = 0; assert(settings_update(p));
	for (uint8_t style = 0; style < EYE_STYLE_COUNT; ++style) {
		test_now = UINT32_MAX - 2000;
		eyes_init(&gfx); eyes_set_style(EyeStyle(style)); eyes_set_expression(NEUTRAL);
		eyes_state().nextBlinkMs = test_now + 100000;
		for (unsigned i = 0; i < 45; ++i) {
			test_now += 33; eyes_follow(w / 2, h / 2, true, test_now);
			if (i % 10 == 0) { eyes_faces_pet(test_now, w / 2, h / 2); }
			eyes_update(test_now);
		}
		assert(eyes_life_frame().openL < 0.8f && eyes_life_frame().openR < 0.8f);
		eyes_wake(test_now); assert(!eyes_state().wakeUntilMs);
		eyes_follow(0, 0, false, test_now);
		for (unsigned i = 0; i < 150; ++i) { test_now += 33; eyes_update(test_now); }
		assert(eyes_life_frame().openL > 0.99f);
		eyes_wake(test_now); assert(eyes_state().wakeUntilMs);
		test_now += 33; eyes_update(test_now);
		assert(eyes_life_frame().openL < 0.7f);
		auto dirty = gfx.pixels; eyes_state().dirtyInit = false; eyes_draw(); assert(dirty == gfx.pixels);
		eyes_follow(w / 2, h / 2, true, test_now); assert(!eyes_state().wakeUntilMs);
		eyes_follow(0, 0, false, test_now);
		for (unsigned i = 0; i < 60; ++i) { test_now += 33; eyes_update(test_now); }
		assert(eyes_life_frame().openL > 0.99f);
		eyes_state().dizzyUntilMs = test_now + 2000;
		eyes_wake(test_now); assert(!eyes_state().wakeUntilMs);
		eyes_state().dizzyUntilMs = 0;
		assert(settings_get().mood == p.mood && settings_get().style == p.style);
	}
	p.imu_faces = false; assert(settings_update(p));
	eyes_wake(test_now); assert(!eyes_state().wakeUntilMs);
}

int main() {
	assert(settings_init());
	rare_play_checks(); touch_play_checks();
	talk_checks();
	schedules(); idle_waits(); idle_collision(); interactive_gestures(); emotional_handoffs(); spontaneous_gestures(); lively_idle();
	for (const auto &panel : {std::pair<int, int>{240, 280}, {368, 448}}) {
		following(panel.first, panel.second);
		rendered(panel.first, panel.second);
		affection_and_wake(panel.first, panel.second);
		rendered_play_checks(panel.first, panel.second);
		released_tap_play_checks(panel.first, panel.second);
	}
	std::cout << "Random complete loops, delayed visible handoff, rollover and live finger gaze passed\n";
}

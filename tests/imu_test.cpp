/**
 * @file imu_test.cpp
 * @brief Register-level native checks for QMI8658 initialization and scaling.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/eyes/eyes_api.h"
#include "../OTA-bot-Mochi/src/settings/settings.h"
#include "../OTA-bot-Mochi/src/bus/i2c_bus.h"
#include "../OTA-bot-Mochi/src/eyes/imu_orientation.h"
#include "../OTA-bot-Mochi/src/eyes/imu_calibration_store.h"
#include "../OTA-bot-Mochi/src/eyes/imu_gesture_policy.h"
#include "../OTA-bot-Mochi/src/eyes/eyes_faces.h"
#include "../OTA-bot-Mochi/src/play/dice_input.h"
#include <Wire.h>
#include <assert.h>
#include <iostream>

/**
 * @brief Set a raw signed axis in the fake register bank.
 * @param reg Low-byte register.
 * @param value Raw reading.
 */
static void axis(uint8_t reg, int16_t value) {
	i2c_bus().registers[0x6A][reg] = uint16_t(value) & 0xFF;
	i2c_bus().registers[0x6A][reg + 1] = uint16_t(value) >> 8;
}

/** @brief Test absent sensors, identity, failed writes, and the explicit accelerometer range. */
static void detection_tests() {
	eyes_imu_init();
	assert(!eyes_imu_ready());
	i2c_bus().present[0x6B] = true;
	i2c_bus().registers[0x6B][0] = 0xFF;
	eyes_imu_init();
	assert(!eyes_imu_ready());
	i2c_bus().registers[0x6B][0] = 0x05;
	i2c_bus().fail_write_register = 3;
	eyes_imu_init();
	assert(!eyes_imu_ready());
	i2c_bus().fail_write_register = -1;
	i2c_bus().present[0x6B] = false;
	i2c_bus().present[0x6A] = true;
	i2c_bus().registers[0x6A][0] = 0x05;
	eyes_imu_init();
	assert(eyes_imu_ready());
	assert(i2c_bus().registers[0x6A][2] == 0x40);
	assert(i2c_bus().registers[0x6A][3] == 0x36);
	assert(i2c_bus().registers[0x6A][8] == 0x01);
}

/** @brief Stable calibration, turnover debounce, invalid poses, manual override, and timestamp wrap. */
static void orientation_tests() {
	ImuOrientation p;
	assert(!p.target(false));
	p.calibrate(0, false);
	for (uint32_t now = 50; now <= 1000; now += 50) { p.sample(0, 1, 0, now); }
	assert(p.status == ImuCalibration::Ready && !p.target(false));
	for (uint32_t now = 1050; now < 1650; now += 50) { p.sample(0, -1, 0, now); }
	assert(!p.target(false));
	p.sample(0, -1, 0, 1650);
	assert(p.target(false));
	for (uint32_t now = 1700; now < 3000; now += 50) { p.sample(0, 0, 1, now); }
	assert(p.target(false));
	p.enabled = false; assert(!p.target(false));
	p.enabled = true;
	assert(p.target(true) && p.status == ImuCalibration::Idle);
	p.calibrate(3000, false);
	for (uint32_t now = 3050; now <= 8000; now += 50) { p.sample(0, now % 100 ? 1 : -1, 0, now); }
	assert(p.status == ImuCalibration::Failed);
	p.manual_at_calibration = false;
	p.calibrate(UINT32_MAX - 500, false);
	for (uint32_t i = 1; i <= 20; ++i) { p.sample(0, 1, 0, uint32_t(UINT32_MAX - 500 + i * 50)); }
	assert(p.status == ImuCalibration::Ready);
	for (uint32_t now = 550; now <= 1150; now += 50) { p.sample(0, -1, 0, now); }
	assert(p.target(false));
}

/** @brief Exercise save/reload, replacement, unchanged-write suppression, and storage failure isolation. */
static void calibration_storage_tests() {
	ImuOrientation p, loaded;
	test_nvs.clear();
	assert(!imu_calibration_load(loaded, false));
	assert(!imu_calibration_save(p));
	p.calibrate(0, true);
	for (uint32_t now = 50; now <= 1000; now += 50) { p.sample(0, -1, 0, now); }
	auto profile = test_profile;
	unsigned int writes = test_flash_writes;
	assert(imu_calibration_save(p) && test_flash_writes == writes + 1);
	assert(imu_calibration_save(p) && test_flash_writes == writes + 1);
	assert(test_profile == profile);
	assert(imu_calibration_load(loaded, false) && loaded.persisted && loaded.target(false));
	assert(loaded.gravity(1) == -1);
	p.calibrate(2000, false);
	for (uint32_t now = 2050; now <= 3000; now += 50) { p.sample(0.6f, 0.8f, 0, now); }
	test_save_fails = true;
	assert(!imu_calibration_save(p) && test_flash_writes == writes + 1);
	assert(imu_calibration_load(loaded, false) && loaded.gravity(1) == -1);
	test_save_fails = false;
	assert(imu_calibration_save(p) && test_flash_writes == writes + 2);
	assert(imu_calibration_load(loaded, true) && !loaded.target(true));
	assert(fabsf(loaded.gravity(0) - 0.6f) < 0.0001f && fabsf(loaded.gravity(1) - 0.8f) < 0.0001f);
	test_storage_ready = false;
	assert(!imu_calibration_load(loaded, false) && !imu_calibration_save(p));
	test_storage_ready = true;
	auto saved = test_nvs["mochi-imu/zero"];
	for (uint8_t byte : {uint8_t(0), uint8_t(1), uint8_t(3), uint8_t(8)}) {
		test_nvs["mochi-imu/zero"] = saved;
		test_nvs["mochi-imu/zero"][byte] ^= 0x80;
		assert(!imu_calibration_load(loaded, false));
	}
	uint8_t zero[IMU_CALIBRATION_BYTES] = {1, IMU_CALIBRATION_BOARD};
	zero[8] = uint8_t(0xA5 ^ 1 ^ IMU_CALIBRATION_BOARD);
	assert(!imu_calibration_decode(zero, sizeof(zero), loaded, false));
	assert(!imu_calibration_decode(saved.data(), saved.size() - 1, loaded, false));
	assert(!imu_calibration_decode(nullptr, saved.size(), loaded, false));
	test_nvs.clear();
}

/** @brief Shake expires after two seconds and continuous playback advances after repeated overrides. */
static void continuous_shake_recovery() {
	test_now = 50000;
	CompanionSettings p = settings_get();
	p.mood = NEUTRAL; p.random_faces = p.imu_faces = p.shake = true; p.face_flow = FACE_CONTINUOUS;
	assert(settings_update(p));
	// Sensor read failures must not prevent an already-started override from expiring.
	i2c_bus().read_ok = false;
	Expression previous = NEUTRAL;
	unsigned changes = 0, before_quiet = 0;
	for (uint32_t elapsed = 0; elapsed <= 240000; elapsed += 50) {
		test_now = 50000 + elapsed;
		bool shaking = elapsed <= 120000;
		if (shaking && elapsed % 10000 == 0) { eyes_imu_trigger_shake(test_now); }
		eyes_update(test_now);
		if (shaking && elapsed % 10000 == 1950) { assert(eyes_state().dizzyUntilMs != 0); }
		if (elapsed % 10000 >= 2000) {
			assert(eyes_state().dizzyUntilMs == 0 && eyes_config().expression != DIZZY);
			if (eyes_config().expression != previous && eyes_config().expression != NEUTRAL) { ++changes; }
			previous = eyes_config().expression;
		}
		if (elapsed == 120000) { before_quiet = changes; }
	}
	// Repeated explicit shakes can restart a long scene; after they stop it must finish and advance.
	assert(before_quiet > 0 && changes - before_quiet >= 3);
	i2c_bus().read_ok = true;
}

/** @brief Replay a pickup through the actual shared-bus driver, preserving settings and flash. */
static void pickup_driver_tests() {
	for (bool flipped : {false, true}) {
		for (bool enabled : {false, true}) {
			test_now = 300000;
			test_nvs.clear(); imu_orientation() = ImuOrientation{};
			eyes_init(nullptr);
			auto p = settings_get(); p.random_faces = p.shake = false;
			p.mood = NEUTRAL; p.imu_faces = enabled; p.flipped = flipped;
			assert(settings_update(p)); eyes_imu_init();
			unsigned writes = test_flash_writes;
			for (uint32_t t = 50; t <= 2200; t += 50) {
				int16_t x = t >= 1550 ? 819 : 0;
				int16_t z = t == 1450 || t == 1500 ? 2662 : (t >= 1550 ? 1877 : 2048);
				axis(0x35, x); axis(0x37, 0); axis(0x39, z);
				test_now = 300000 + t; eyes_imu_poll(test_now);
				if (t < 1400) { assert(!eyes_state().wakeUntilMs); }
			}
			assert(bool(eyes_state().wakeUntilMs) == enabled);
			assert(settings_get().mood == NEUTRAL && settings_get().flipped == flipped);
			assert(test_flash_writes == writes);
			eyes_state().petUntilMs = test_now + 1200;
			eyes_imu_trigger_shake(test_now);
			assert(!eyes_state().wakeUntilMs && !eyes_state().petUntilMs);
		}
	}
}

/** @brief Feed one 50 ms sample and return the gesture. */
static ImuGesture feed(ImuGesturePolicy &p, uint32_t &t, float x, float y, float z, bool on = true) {
	t += 50; return p.update(x, y, z, t, on);
}

/** @brief Upside-down, knock and fall heuristics on synthetic vectors, including disabled and noisy cases. */
static void gesture_policy_tests() {
	ImuGesturePolicy p; uint32_t t = 1000;
	for (int i = 0; i < 50; ++i) { assert(feed(p, t, 0, 0, 1) == ImuGesture::None); }
	// Lying on its side is not upside down, and becomes the new rest pose.
	for (int i = 0; i < 50; ++i) { assert(feed(p, t, 1, 0, 0) == ImuGesture::None); }
	for (int i = 0; i < 14; ++i) { assert(feed(p, t, -1, 0.15f, 0.1f) == ImuGesture::None); }
	assert(feed(p, t, -1.1f, 0, 0) == ImuGesture::Inverted);
	assert(feed(p, t, -1, 0, 0) == ImuGesture::Inverted);
	assert(feed(p, t, 1, 0, 0) == ImuGesture::None);
	// Held upside down for four seconds, the pose becomes the new rest.
	for (int i = 0; i < 81; ++i) { feed(p, t, -1, 0, 0); }
	assert(feed(p, t, -1, 0, 0) == ImuGesture::None && feed(p, t, -1, 0, 0) == ImuGesture::None);
	// A small 0.2 g jolt that settles back is a knock too.
	t += 2000;
	for (int i = 0; i < 3; ++i) { feed(p, t, -1, 0, 0); }
	assert(feed(p, t, -1, 0.2f, 0) == ImuGesture::None);
	assert(feed(p, t, -1, 0, 0) == ImuGesture::Knock && p.knock_side() == 0);
	t += 2000;
	// Knock: one isolated spike from rest, side from the lateral change, then a cooldown.
	for (int i = 0; i < 5; ++i) { feed(p, t, 0, 0, 1); }
	assert(feed(p, t, 0.7f, 0, 1.5f) == ImuGesture::None);
	assert(feed(p, t, 0, 0, 1) == ImuGesture::Knock && p.knock_side() == 1);
	feed(p, t, 0, 0, 1);
	assert(feed(p, t, -0.7f, 0, 1.5f) == ImuGesture::None);
	assert(feed(p, t, 0, 0, 1) == ImuGesture::None);
	t += 2000;
	for (int i = 0; i < 3; ++i) { feed(p, t, 0, 0, 1); }
	// A sustained push is not a knock, and neither is a hard hit beyond 1.2 g.
	feed(p, t, 0, 0, 1.7f); assert(feed(p, t, 0, 0, 1.7f) == ImuGesture::None);
	for (int i = 0; i < 3; ++i) { feed(p, t, 0, 0, 1); }
	feed(p, t, 0, 0, 2.5f); assert(feed(p, t, 0, 0, 1) == ImuGesture::None);
	// Free fall, then a landing within one second; a single low sample is not a fall.
	for (int i = 0; i < 3; ++i) { feed(p, t, 0, 0, 1); }
	assert(feed(p, t, 0, 0, 0.1f) == ImuGesture::None);
	assert(feed(p, t, 0, 0, 1) == ImuGesture::None);
	assert(feed(p, t, 0, 0, 0.1f) == ImuGesture::None);
	assert(feed(p, t, 0, 0, 0.1f) == ImuGesture::None);
	assert(feed(p, t, 0, 0, 0.1f) == ImuGesture::Fall);
	assert(feed(p, t, 0, 0, 0.1f) == ImuGesture::None);
	assert(feed(p, t, 0, 0, 3) == ImuGesture::Impact);
	// A landing more than one second after the fall began is not attributed to it.
	for (int i = 0; i < 3; ++i) { feed(p, t, 0, 0, 1); }
	for (int i = 0; i < 2; ++i) { feed(p, t, 0, 0, 0.1f); }
	assert(feed(p, t, 0, 0, 0.1f) == ImuGesture::Fall);
	for (int i = 0; i < 20; ++i) { feed(p, t, 0, 0, 1); }
	assert(feed(p, t, 0, 0, 3) == ImuGesture::None);
	ImuGesturePolicy q; uint32_t u = 1000;	// FIFO: strong short jolt after quiet, confirmed calm at rest.
	auto fifo = [&](float x, float peak, uint8_t active) { u += 50; return q.update(x, 0, 1, u, true, ImuBurst{peak, active, -1}); };
	for (int i = 0; i < 50; ++i) { fifo(0, 0.02f, 0); }	// Learn the rest pose.
	assert(fifo(0.3f, 1.2f, 3) == ImuGesture::None && fifo(0.4f, 1.1f, 3) == ImuGesture::None);	// Ringing.
	assert(fifo(0, 0.3f, 2) == ImuGesture::Knock && q.knock_side() == -1);
	for (int i = 0; i < 40; ++i) { fifo(0, 0.02f, 0); } assert(fifo(0, 0.6f, 2) == ImuGesture::None && fifo(0, 0.02f, 0) == ImuGesture::None);	// Touch.
	for (int i = 0; i < 20; ++i) { fifo(0, 0.02f, 0); } assert(fifo(0, 1.2f, 8) == ImuGesture::None && fifo(0, 0.02f, 0) == ImuGesture::None);	// Handling.
	for (int i = 0; i < 20; ++i) { fifo(0, 0.02f, 0); } fifo(0, 1.2f, 3);
	for (int i = 0; i < 9; ++i) { assert(fifo(0.5f, 0.6f, 4) == ImuGesture::None); }	// Never settles.
	assert(fifo(0, 0.02f, 0) == ImuGesture::None); fifo(0, 0.3f, 3);
	assert(fifo(0, 1.3f, 4) == ImuGesture::None && fifo(0, 0.02f, 0) == ImuGesture::None);	// Set down: no quiet before.
	// Disabled, gaps and invalid samples report nothing.
	assert(feed(p, t, NAN, 0, 1) == ImuGesture::None);
	for (int i = 0; i < 5; ++i) { assert(feed(p, t, 0, 0, 0.1f, false) == ImuGesture::None); }
}

/** @brief The driver holds a confused face upside down and only with IMU faces enabled. */
static void gesture_driver_tests() {
	for (bool enabled : {false, true}) {
		test_now = 500000;
		test_nvs.clear(); imu_orientation() = ImuOrientation{};
		eyes_init(nullptr);
		auto p = settings_get(); p.random_faces = p.shake = p.flipped = false;
		p.mood = NEUTRAL; p.imu_faces = enabled;
		assert(settings_update(p)); eyes_imu_init();
		for (uint32_t t = 50; t <= 5000; t += 50) {
			axis(0x35, 0); axis(0x37, 0); axis(0x39, t > 3000 ? -2048 : 2048);
			test_now = 500000 + t; eyes_imu_poll(test_now); eyes_faces_step(test_now);
		}
		assert((eyes_config().expression == CONFUSED) == enabled);
		axis(0x39, 2048);
		for (uint32_t t = 0; t < 1000; t += 50) { test_now += 50; eyes_imu_poll(test_now); eyes_faces_step(test_now); }
		assert(eyes_config().expression != CONFUSED);
	}
}

/** @brief Dice shakes bypass mood opt-out/protection, retaining deliberate motion and cooldown. */
static void dice_shake_driver_tests() {
	test_now = 400000;
	test_nvs.clear(); imu_orientation() = ImuOrientation{};
	eyes_init(nullptr);
	auto p = settings_get(); p.shake = p.random_faces = p.imu_faces = false; p.flipped = false;
	assert(settings_update(p)); eyes_imu_init();
	axis(0x35, 0); axis(0x37, 0); axis(0x39, 2048);
	eyes_imu_poll(400050);
	dice_input().active = true; dice_input().pending = false;
	eyes_state().effectClockInit = true; eyes_state().effectStartMs = 400100;
	for (uint32_t now = 400100; now <= 400250; now += 50) {
		axis(0x35, ((now / 50) % 2) ? -6144 : 6144); eyes_imu_poll(now);
	}
	assert(dice_input().pending && !eyes_state().dizzyUntilMs);
	dice_input().pending = false;
	for (uint32_t now = 400300; now <= 400450; now += 50) {
		axis(0x35, ((now / 50) % 2) ? -6144 : 6144); eyes_imu_poll(now);
	}
	assert(!dice_input().pending);
	dice_input().active = false;
	for (uint32_t now = 406000; now <= 406150; now += 50) {
		axis(0x35, ((now / 50) % 2) ? -6144 : 6144); eyes_imu_poll(now);
	}
	assert(!dice_input().pending && !eyes_state().dizzyUntilMs);
}

/** @brief Test scale, road-noise handling, shake opt-in, and restoration. @return Success. */
int main() {
	assert(settings_init());
	orientation_tests();
	calibration_storage_tests();
	gesture_policy_tests();
	eyes_init(nullptr);
	settings_apply();
	EyeConfig &config = eyes_config();
	EyeState &state = eyes_state();
	detection_tests();
	axis(0x35, 0);
	axis(0x37, 0);
	axis(0x39, 2048);
	eyes_imu_poll(50);
	assert(state.tiltX == 0);
	axis(0x35, 2048);
	eyes_imu_poll(100);
	assert(state.tiltX > 0 && state.tiltY == 0 && state.dizzyUntilMs == 0);
	axis(0x35, 6144);
	eyes_imu_poll(150);
	assert(config.expression == NEUTRAL && state.dizzyUntilMs == 0);
	CompanionSettings profile = settings_get();
	profile.shake = true; profile.mood = 1;
	settings_update(profile);
	// The selected HAPPY face must finish its three visible seconds before shake can interrupt.
	state.effectClockInit = true; state.effectExpression = HAPPY; state.effectStartMs = 0;
	for (uint32_t now = 200; now <= 350; now += 50) {
		axis(0x35, ((now / 50) % 2) ? -6144 : 6144);
		eyes_imu_poll(now);
	}
	assert(config.expression == HAPPY && state.dizzyUntilMs == 0);
	for (uint32_t now = 3200; now <= 3350; now += 50) {
		axis(0x35, ((now / 50) % 2) ? -6144 : 6144);
		eyes_imu_poll(now);
	}
	assert(config.expression == DIZZY && state.savedExpr == HAPPY && state.dizzyUntilMs == 5350);
	eyes_imu_poll(3400);
	assert(state.dizzyUntilMs == 5350);
	i2c_bus().read_ok = false;
	eyes_update(5350);
	assert(state.dizzyUntilMs == 0 && config.expression == HAPPY);
	assert(state.floatY >= -1 && state.floatY <= 1);
	// A gentle sustained cornering load stays inside the old recenter window, so it used to
	// average itself back to centre; it must now keep the gaze displaced for the whole turn.
	i2c_bus().read_ok = true;
	axis(0x35, 246);
	for (uint32_t now = 10000; now <= 15000; now += 50) { eyes_imu_poll(now); }
	assert(state.tiltX > 0 && state.tiltY == 0);
	// A hard launch saturates instead of throwing the gaze out of its bounded socket.
	axis(0x35, 8192);
	for (uint32_t now = 15050; now <= 16000; now += 50) { eyes_imu_poll(now); }
	assert(state.tiltX == 14);
	axis(0x35, -8192);
	for (uint32_t now = 16050; now <= 17000; now += 50) { eyes_imu_poll(now); }
	assert(state.tiltX == -14);
	// A 180-degree mounting flips the panel axes, so the same physical lean still
	// reads toward the user's side after the filter re-baselines.
	CompanionSettings flipped = settings_get();
	flipped.flipped = true;
	assert(settings_update(flipped));
	axis(0x35, 0);
	axis(0x37, 0);
	axis(0x39, 2048);
	eyes_imu_poll(17050);
	axis(0x35, 8192);
	eyes_imu_poll(17100);
	eyes_imu_poll(17150);
	assert(state.tiltX == -14 && state.tiltY == 0);
	test_now = 18000;
	unsigned int writes = test_flash_writes;
	assert(eyes_imu_calibrate());
	for (uint32_t now = 18050; now <= 19000; now += 50) {
		axis(0x35, 0); axis(0x37, 2048); axis(0x39, 0);
		eyes_imu_poll(now);
	}
	assert(imu_orientation().status == ImuCalibration::Ready);
	assert(imu_orientation().persisted && !imu_orientation().save_failed);
	assert(test_flash_writes == writes + 1);
	auto saved_zero = test_nvs["mochi-imu/zero"];
	assert(state.tiltX == 0 && state.tiltY == 0);
	test_now = 20000;
	assert(eyes_imu_calibrate());
	i2c_bus().read_ok = false;
	eyes_imu_poll(25000);
	assert(imu_orientation().status == ImuCalibration::Failed);
	assert(test_nvs["mochi-imu/zero"] == saved_zero && test_flash_writes == writes + 1);
	i2c_bus().read_ok = true;
	eyes_imu_init(); // Simulate a reboot without discarding the NVS fake.
	assert(imu_orientation().status == ImuCalibration::Ready && imu_orientation().persisted);
	axis(0x35, 819);
	eyes_imu_poll(25050);
	assert(state.tiltX > 0); // Uses saved zero, not the first post-boot sample.
	test_now = 26000;
	assert(eyes_imu_calibrate());
	test_save_fails = true;
	for (uint32_t now = 26050; now <= 27000; now += 50) {
		axis(0x35, 0); axis(0x37, -2048);
		eyes_imu_poll(now);
	}
	assert(imu_orientation().status == ImuCalibration::Ready && imu_orientation().save_failed);
	assert(test_nvs["mochi-imu/zero"] == saved_zero && test_flash_writes == writes + 1);
	test_save_fails = false;
	// The loop timestamp is older than the start, and this chip reads 1.10 g at rest.
	test_now = 28010;
	assert(eyes_imu_calibrate());
	eyes_imu_poll(28000);
	assert(imu_orientation().status == ImuCalibration::Sampling);
	for (uint32_t now = 28200; now <= 32600; now += 200) {
		axis(0x35, -91); axis(0x37, -162); axis(0x39, -2251);
		eyes_imu_poll(now);
	}
	assert(imu_orientation().status == ImuCalibration::Ready && !imu_orientation().save_failed);
	continuous_shake_recovery();
	pickup_driver_tests();
	gesture_driver_tests();
	dice_shake_driver_tests();
	std::cout << "IMU setup, mount-relative gaze, shake opt-in/cooldown, and restoration passed\n";
	return 0;
}

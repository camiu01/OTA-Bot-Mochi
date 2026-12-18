/**
 * @file imu_gesture_policy.h
 * @brief Portable upside-down, knock and free-fall heuristics on ~50 ms accelerometer samples, with no I/O.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>
#include <math.h>

/** @brief Strongest sample-to-sample jolt between two polls, from the sensor FIFO. */
struct ImuBurst {
	float peak = -1;	/**< Largest jolt in g; negative when no FIFO data was read. */
	uint8_t active = 0;	/**< Samples whose jolt exceeded 0.15 g. */
	int8_t side = 0;	/**< Sign of the X change at the peak. */
};

/** @brief One gesture event per sample; Inverted repeats while the pose holds. */
enum class ImuGesture : uint8_t { None, Inverted, Knock, Fall, Impact };

class ImuGesturePolicy {
	bool sampled = false, has_rest = false, still = false, inverted = false;
	bool spike = false, falling = false, fell = false;
	int8_t spike_side = 0;
	uint32_t previous_at = 0, still_at = 0, inverted_at = 0, fall_at = 0, knock_at = 0;
	bool knock_cooling = false, knock_pending = false;
	uint32_t quiet_at = 0, pending_at = 0;
	int8_t pending_side = 0;
	float rest[3] = {}, previous[3] = {}, spike_ref[3] = {}, pending_rest[3] = {};

	/**
	 * @brief FIFO knock: a 0.8 g+ jolt of at most 6 samples after 0.5 s of quiet,
	 * confirmed once a later poll is calm and back within 0.15 g of the rest pose.
	 */
	ImuGesture fifo_knock(const float *axes, float magnitude, uint32_t now, const ImuBurst &burst, bool cooled) {
		bool quiet = uint32_t(now - quiet_at) >= 500;
		if (burst.peak >= 0.1f) { quiet_at = now; }
		if (knock_pending && uint32_t(now - pending_at) > 400) { knock_pending = false; }
		if (knock_pending && burst.peak < 0.5f && distance(axes, pending_rest) < 0.0225f) {
			knock_pending = false; knock_cooling = true; knock_at = now; spike_side = pending_side;
			return ImuGesture::Knock;
		}
		if (!knock_pending && quiet && has_rest && cooled && burst.peak >= 0.8f && burst.active <= 6) {
			knock_pending = true; pending_at = now; pending_side = burst.side;
			for (uint8_t i = 0; i < 3; ++i) { pending_rest[i] = rest[i]; }
		}
		return pose(axes, magnitude, now);
	}

	/** @brief Dot product of two g vectors. */
	static float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

	/** @brief Squared distance between two g vectors. */
	static float distance(const float *a, const float *b) {
		float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
		return dot(d, d);
	}

	/**
	 * @brief Track the latest rest pose; report Inverted from 0.7 s to 4 s upside down, then adopt the new pose.
	 * Hand-held tremor is tolerated while inverted; only learning a rest pose needs a still device.
	 */
	ImuGesture pose(const float *axes, float magnitude, uint32_t now) {
		bool quiet = fabsf(magnitude - 1) < 0.08f;
		if (!quiet) { still = false; }
		else if (!still) { still = true; still_at = now; }
		bool upside = has_rest && fabsf(magnitude - 1) < 0.3f && dot(axes, rest) < -0.5f;
		if (!upside) {
			inverted = false;
			if (still && uint32_t(now - still_at) >= 2000) {
				for (uint8_t i = 0; i < 3; ++i) { rest[i] = axes[i]; }
				has_rest = true;
			}
			return ImuGesture::None;
		}
		if (!inverted) { inverted = true; inverted_at = now; }
		uint32_t held = uint32_t(now - inverted_at);
		if (held >= 4000) {	// Kept this way on purpose: it becomes the rest pose, as after a remount.
			for (uint8_t i = 0; i < 3; ++i) { rest[i] = axes[i]; }
			inverted = false; return ImuGesture::None;
		}
		return held >= 700 ? ImuGesture::Inverted : ImuGesture::None;
	}

	/** @brief Below 0.3 g for 80 ms is a fall; above 1.4 g within a second afterwards is the landing. */
	ImuGesture drop(float magnitude, uint32_t now) {
		if (magnitude < 0.3f) {
			if (!falling) { falling = true; fall_at = now; }
			if (!fell && uint32_t(now - fall_at) >= 80) { fell = true; return ImuGesture::Fall; }
			return ImuGesture::None;
		}
		falling = false;
		if (fell && uint32_t(now - fall_at) > 1000) { fell = false; }
		if (fell && magnitude > 1.4f) { fell = false; return ImuGesture::Impact; }
		return ImuGesture::None;
	}

public:
	/** @brief Clear history on initialization, calibration or orientation changes. */
	void reset() { *this = ImuGesturePolicy{}; }
	/** @brief Lateral side of the last knock: -1 left, 1 right, 0 unknown. */
	int8_t knock_side() const { return spike_side; }

	/**
	 * @brief Classify one mount-relative sample.
	 * @param x Acceleration in g.
	 * @param y Acceleration in g.
	 * @param z Acceleration in g.
	 * @param now Timestamp.
	 * @param enabled IMU faces opt-in and no drive dashboard.
	 * @param burst FIFO samples since the previous poll, when available.
	 * @return Detected gesture.
	 */
	ImuGesture update(float x, float y, float z, uint32_t now, bool enabled, const ImuBurst &burst = ImuBurst{}) {
		float axes[] = {x, y, z};
		if (!enabled || !isfinite(x) || !isfinite(y) || !isfinite(z)) { reset(); return ImuGesture::None; }
		float magnitude = sqrtf(dot(axes, axes));
		bool gap = !sampled || uint32_t(now - previous_at) > 150;
		bool was_still = still;
		float prior[3] = {previous[0], previous[1], previous[2]};
		for (uint8_t i = 0; i < 3; ++i) { previous[i] = axes[i]; }
		previous_at = now; sampled = true;
		if (gap) { still = spike = falling = fell = inverted = false; return ImuGesture::None; }
		ImuGesture fall = drop(magnitude, now);
		if (fall != ImuGesture::None || falling) { still = spike = false; return fall; }
		bool cooled = !(knock_cooling && uint32_t(now - knock_at) < 1500);
		if (burst.peak >= 0) { spike = false; return fifo_knock(axes, magnitude, now, burst, cooled); }
		// Without FIFO data, a 0.15-1.2 g jolt from rest that has settled back by the next sample.
		if (spike) {
			spike = false;
			if (distance(axes, spike_ref) < 0.0036f && cooled) {
				knock_cooling = true; knock_at = now;
				return ImuGesture::Knock;
			}
		}
		float jolt = distance(axes, prior);
		if (was_still && jolt >= 0.0225f && jolt < 1.44f) {
			float dx = x - prior[0];
			for (uint8_t i = 0; i < 3; ++i) { spike_ref[i] = prior[i]; }
			spike = true; spike_side = int8_t(fabsf(dx) < 0.1f ? 0 : (dx > 0 ? 1 : -1));
		}
		return pose(axes, magnitude, now);
	}
};

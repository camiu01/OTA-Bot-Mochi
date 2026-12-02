/**
 * @file bubbles.h
 * @brief Fixed-step bubble-popping game in a 216x160 court: tap rising bubbles before three escape.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <Arduino.h>

struct Bubbles {
	static constexpr int16_t W = 216, H = 160;
	static constexpr uint8_t SLOTS = 6, LIVES = 3, COLORS = 6;
	struct Bubble { float x = 0, y = 0; uint8_t r = 0, color = 0; bool live = false; };
	Bubble items[SLOTS];
	/** @brief Last pop, drawn as a short expanding ring. */
	struct Pop { float x = 0, y = 0; uint8_t r = 0, color = 0; uint32_t at = 0; bool live = false; } pop;
	uint16_t score = 0, best = 0;
	uint8_t missed = 0;
	uint32_t last = 0, remainder = 0, until_spawn = 0;
	bool running = false, over = false;

	/** @brief Rise per 10 ms step; grows with the score up to a cap. @return Court pixels. */
	float speed() const { float s = 0.35f + score * 0.012f; return s > 1.3f ? 1.3f : s; }
	/** @brief Pause between new bubbles; shrinks with the score. @return Milliseconds. */
	uint32_t interval() const { int32_t ms = 900 - int32_t(score) * 12; return uint32_t(ms < 320 ? 320 : ms); }

	/** @brief Restart; the session best survives. @param now Milliseconds. */
	void reset(uint32_t now) {
		uint16_t record = best;
		*this = Bubbles{}; best = record; last = now;
	}
	/** @brief Put one bubble just inside the bottom edge, if a slot is free. */
	void spawn() {
		for (auto &b : items) {
			if (b.live) { continue; }
			b.r = uint8_t(random(11, 18));
			b.x = float(random(b.r, W - b.r));
			b.y = float(H - b.r);
			b.color = uint8_t(random(0, COLORS));
			b.live = true;
			return;
		}
	}
	/** @brief Start, retry, or pop the top-most bubble under the touch. @param x Court X. @param y Court Y. @param now Milliseconds. @return Something changed. */
	bool tap(float x, float y, uint32_t now) {
		if (!running) { reset(now); running = true; spawn(); until_spawn = interval(); return true; }
		Bubble *hit = nullptr;
		for (auto &b : items) {
			// A slightly larger target than the drawing keeps small bubbles fair for fingers.
			const float reach = b.r + 6.0f, dx = x - b.x, dy = y - b.y;
			if (b.live && dx * dx + dy * dy <= reach * reach && (!hit || b.y < hit->y)) { hit = &b; }
		}
		if (!hit) { return false; }
		hit->live = false;
		pop = Pop{hit->x, hit->y, hit->r, hit->color, now, true};
		if (score < UINT16_MAX) { ++score; }
		if (score > best) { best = score; }
		return true;
	}
	/** @brief Advance one 10 ms step: rise, count escapes, spawn on schedule. */
	void step() {
		for (auto &b : items) {
			if (!b.live) { continue; }
			b.y -= speed();
			if (b.y - b.r <= 0) {
				b.live = false;
				if (++missed >= LIVES) { running = false; over = true; return; }
			}
		}
		if (until_spawn > 10) { until_spawn -= 10; return; }
		spawn(); until_spawn = interval();
	}
	/** @brief Bound catch-up and keep sub-step time for a steady speed. @param now Milliseconds. */
	void tick(uint32_t now) {
		uint32_t elapsed = uint32_t(now - last); last = now;
		if (!running) { remainder = 0; return; }
		remainder += elapsed > 100 ? 100 : elapsed;
		while (remainder >= 10 && running) { remainder -= 10; step(); }
	}
	/** @brief Resume without advancing off-page time. @param now Milliseconds. */
	void resume(uint32_t now) { last = now; remainder = 0; }
};
/** @brief Session-only game. @return Game. */
inline Bubbles &desk_bubbles() { static Bubbles game; return game; }

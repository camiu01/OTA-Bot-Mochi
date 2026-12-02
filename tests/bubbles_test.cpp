/**
 * @file bubbles_test.cpp
 * @brief Verify BUBBLES start, popping, scoring, escapes, speed-up and pause behavior.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/play/bubbles.h"
#include <cassert>

/** @brief Exercise the game without any drawing. @return Success. */
int main() {
	Bubbles game;
	assert(!game.running && game.tap(50, 50, 1000) && game.running);
	uint8_t live = 0;
	for (const auto &b : game.items) { live += b.live; }
	assert(live == 1);

	// Pop the first bubble by touching its centre.
	Bubbles::Bubble *first = nullptr;
	for (auto &b : game.items) { if (b.live) { first = &b; } }
	assert(first && first->y + first->r <= Bubbles::H && first->x - first->r >= 0 && first->x + first->r <= Bubbles::W);
	assert(game.tap(first->x, first->y, 1010) && !first->live && game.score == 1 && game.best == 1);
	assert(!game.tap(-100, -100, 1020) && game.score == 1);

	// Spawning follows the interval, and nothing advances while paused off-page.
	game.tick(1030);
	game.resume(50000);
	game.tick(50010);
	assert(game.running && game.missed == 0);

	// Unpopped bubbles escape; the third escape ends the game and keeps the best.
	for (uint32_t t = 50010; game.running && t < 400000; t += 50) { game.tick(t); }
	assert(!game.running && game.over && game.missed == Bubbles::LIVES && game.best == 1);
	assert(game.tap(0, 0, 500000) && game.running && game.score == 0 && game.best == 1 && game.missed == 0);

	// Difficulty grows with the score and stays bounded.
	game.score = 0; float slow = game.speed(); uint32_t calm = game.interval();
	game.score = 500;
	assert(game.speed() > slow && game.speed() <= 1.3f && game.interval() < calm && game.interval() >= 320);
	return 0;
}

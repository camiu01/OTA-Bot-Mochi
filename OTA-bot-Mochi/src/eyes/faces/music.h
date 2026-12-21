/**
 * @file music.h
 * @brief music definition and expression-specific effects.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../face_support.h"

namespace face_defs { namespace music_face {
using namespace face_primitives;

/** @brief Enlarged violet eighth-note pair, bounded during pupil gaze. */
inline bool glyph(Arduino_GFX *gfx, const EyeConfig &cfg, const EyeBox &b, int16_t x, int16_t y, int16_t s, uint16_t color, uint16_t cut) {
	(void)cfg; (void)color; (void)cut;
	s = int16_t(s > (b.w < b.h ? b.w : b.h) / 3 ? s : (b.w < b.h ? b.w : b.h) / 3);
	music_note(gfx, x, y, s, eye_rgb(184, 96, 248));
	return true;
}

/** @brief Groove sideways and bob on the beat. */
inline void reactionMotion(bool left, uint32_t phase, float a, float &sx, float &sy, float &dx, float &dy) {
	(void)left; (void)sx; (void)sy;
	dx = a * 4 * sinf(phase * 0.0062831853f); dy = -a * 3 * fabsf(sinf(phase * 0.0062831853f));
}

/** @brief Immutable music face; C++17 named-field initialization. */
inline constexpr FacePreset preset = [] {
	FacePreset p;
	p.name = "music";
	p.normalCycle = true;
	p.glyph = glyph;
	p.reactionMotion = reactionMotion;
	return p;
}();
static_assert(face_preset_valid(preset), "Invalid music face parameters");
} }

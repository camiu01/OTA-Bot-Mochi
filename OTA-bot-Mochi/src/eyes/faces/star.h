/**
 * @file star.h
 * @brief star definition and expression-specific effects.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../face_support.h"

namespace face_defs { namespace star_face {
using namespace face_primitives;

/** @brief Large star silhouette with configured outline and a bright colored center. */
inline bool glyph(Arduino_GFX *gfx, const EyeConfig &cfg, const EyeBox &b, int16_t x, int16_t y, int16_t s, uint16_t color, uint16_t cut) {
	(void)cfg; (void)b; (void)cut;
	star(gfx, x, y, s, color);
	if (s > 5) { star(gfx, x, y, int16_t(s - 3), eye_rgb(255, 210, 48)); }
	return true;
}

/** @brief Twinkle with a quick size pulse. */
inline void reactionMotion(bool left, uint32_t phase, float a, float &sx, float &sy, float &dx, float &dy) {
	(void)left; (void)dx; (void)dy;
	float s = a * 0.12f * sinf(phase * 0.010471976f); sx += s; sy += s;
}

/** @brief Immutable star face; C++17 named-field initialization. */
inline constexpr FacePreset preset = [] {
	FacePreset p;
	p.name = "star";
	p.left.widthDelta = p.right.widthDelta = 12;
	p.left.heightFromWidth = p.right.heightFromWidth = true;
	p.wholeEye = true;
	p.replacesSolid = true;
	p.glyph = glyph;
	p.reactionMotion = reactionMotion;
	return p;
}();
static_assert(face_preset_valid(preset), "Invalid star face parameters");
} }

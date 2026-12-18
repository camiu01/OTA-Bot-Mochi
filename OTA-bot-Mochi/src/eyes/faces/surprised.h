/**
 * @file surprised.h
 * @brief surprised definition and expression-specific effects.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../face_support.h"

namespace face_defs { namespace surprised_face {
using namespace face_primitives;

/** @brief surprised reactionMotion procedure. */
inline void reactionMotion(bool left, uint32_t phase, float a, float &sx, float &sy, float &dx, float &dy) {
	(void)left; (void)phase; (void)a; (void)sx; (void)sy; (void)dx; (void)dy;
	constexpr Expression expr = SURPRISED; (void)expr;
	float wave = sinf(phase * 0.0062831853f); (void)wave;
	// Pop past full size on the way in, then blink twice.
	float pop = phase >= 300 && phase < 700 ? sinf((phase - 300) * 0.0078539816f) * 0.25f : 0;
	sx += a * 0.12f + pop; sy += a * 0.15f + pop; dy = -a * 5;
	if ((phase >= 1300 && phase < 1390) || (phase >= 1480 && phase < 1570)) { sy *= 0.12f; }
}

/** @brief Immutable surprised face; C++17 named-field initialization. */
inline constexpr FacePreset preset = [] {
	FacePreset p;
	p.name = "surprised";
	p.left.widthDelta = 8;
	p.right.widthDelta = 8;
	p.left.heightDelta = 12;
	p.right.heightDelta = 12;
	p.reactionMotion = reactionMotion;
	return p;
}();
static_assert(face_preset_valid(preset), "Invalid surprised face parameters");
} }

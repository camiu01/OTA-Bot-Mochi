/**
 * @file dizzy.h
 * @brief dizzy definition and expression-specific effects.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../face_support.h"

namespace face_defs { namespace dizzy_face {
using namespace face_primitives;

/** @brief Spin each cross on a small circle, half a turn apart. */
inline void reactionMotion(bool left, uint32_t phase, float a, float &sx, float &sy, float &dx, float &dy) {
	(void)sx; (void)sy;
	float turn = phase * 0.0083775804f + (left ? 0 : 3.1415927f);
	dx = a * 6 * cosf(turn); dy = a * 6 * sinf(turn);
}

/** @brief Immutable dizzy face; C++17 named-field initialization. */
inline constexpr FacePreset preset = [] {
	FacePreset p;
	p.name = "dizzy";
	p.replacesSolid = true;
	p.cross = true;
	p.reactionMotion = reactionMotion;
	return p;
}();
static_assert(face_preset_valid(preset), "Invalid dizzy face parameters");
} }

/**
 * @file derp.h
 * @brief derp definition and expression-specific effects.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../face_support.h"

namespace face_defs { namespace derp_face {
using namespace face_primitives;

/** @brief derp lids procedure. */
inline void lids(Arduino_GFX *gfx, const EyeConfig &cfg, const EyeBox &b) {
	strip(gfx, b, b.h * (b.left ? 10 : 25) / 100, b.left, cfg.bgColor);
}

/** @brief Let each eye wander on its own. */
inline void reactionMotion(bool left, uint32_t phase, float a, float &sx, float &sy, float &dx, float &dy) {
	(void)sx; (void)sy;
	dx = a * 5 * sinf(phase * 0.0069813170f + (left ? 0 : 2)); dy = a * 4 * cosf(phase * 0.0048332195f + (left ? 1 : 0));
}

/** @brief Immutable derp face; C++17 named-field initialization. */
inline constexpr FacePreset preset = [] {
	FacePreset p;
	p.name = "derp";
	p.lids = lids;
	p.reactionMotion = reactionMotion;
	return p;
}();
static_assert(face_preset_valid(preset), "Invalid derp face parameters");
} }

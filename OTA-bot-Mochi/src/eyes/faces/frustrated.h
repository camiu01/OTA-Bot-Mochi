/**
 * @file frustrated.h
 * @brief frustrated definition and expression-specific effects.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../face_support.h"

namespace face_defs { namespace frustrated_face {
using namespace face_primitives;

/** @brief frustrated lids procedure. */
inline void lids(Arduino_GFX *gfx, const EyeConfig &cfg, const EyeBox &b) {
	slope(gfx, cfg, b, false, b.h * (b.left ? 32 : 44) / 100);
}

/** @brief Huff every 1.5 s: squash with a short shake. */
inline void reactionMotion(bool left, uint32_t phase, float a, float &sx, float &sy, float &dx, float &dy) {
	(void)left; (void)dy;
	uint32_t q = phase % 1500; float huff = q < 220 ? sinf(q * 0.014279966f) : 0; sy -= a * 0.16f * huff; sx += a * 0.08f * huff; dx = a * 2 * huff * sinf(phase * 0.06f);
}

/** @brief Immutable frustrated face; C++17 named-field initialization. */
inline constexpr FacePreset preset = [] {
	FacePreset p;
	p.name = "frustrated";
	p.lids = lids;
	p.reactionMotion = reactionMotion;
	return p;
}();
static_assert(face_preset_valid(preset), "Invalid frustrated face parameters");
} }

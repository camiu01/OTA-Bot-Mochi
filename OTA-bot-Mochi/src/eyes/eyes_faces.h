/**
 * @file eyes_faces.h
 * @brief Main-task integration for automatic temporary facial expressions.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "eyes_types.h"
#include "face_tones.h"

/** @brief Reset automatic moods after a manual selection. @param base Selected mood. */
void eyes_faces_base(Expression base);
/** @brief Allow automatic reactions only after the selected mood completes its visible cycle. @param now Timestamp. @return Ready for a new automatic reaction. */
bool eyes_faces_automatic_ready(uint32_t now);
/** @brief Play an expression's own sound under the usual sound switches. @param face Expression. @param now Timestamp. */
void eyes_face_sound(Expression face, uint32_t now);
/**
 * @brief React to a short tap without modifying the base/preferences.
 * @param now Timestamp.
 * @param x Tap X in logical screen coordinates.
 * @param y Tap Y in logical screen coordinates.
 */
void eyes_faces_tap(uint32_t now, int16_t x, int16_t y);
/**
 * @brief React to a double tap with a playful face without modifying the base/preferences.
 * @param now Timestamp.
 * @param x Tap X in logical screen coordinates.
 * @param y Tap Y in logical screen coordinates.
 */
void eyes_faces_double(uint32_t now, int16_t x, int16_t y);
/** @brief React to a petting stroke without modifying the base/preferences. @param now Timestamp. @param x Stroke X in logical screen coordinates. @param y Stroke Y in logical screen coordinates. */
void eyes_faces_pet(uint32_t now, int16_t x, int16_t y);
/** @brief Silent startup greeting face that preserves the selected mood. @param now Timestamp. */
void eyes_faces_greet(uint32_t now);
/** @brief Apply automatic mood unless dizzy has priority. @param now Timestamp. */
void eyes_faces_step(uint32_t now);
/** @brief Tell whether car mode is on; automatic faces stay silent there unless allowed in Settings. @param driving Car mode. */
void eyes_faces_car(bool driving);
/** @brief Hold a tired face while a break is due, without touching the selected mood. @param tired Break pending. */
void eyes_faces_tired(bool tired);
/** @brief Show an allowed face until a deadline, above automatic moods; refresh to keep it. @param face Face. @param until Expiry timestamp. */
void eyes_faces_hold(Expression face, uint32_t until);
/** @brief Flinch at a knock: squeeze, glance away, then look toward the knock. @param now Timestamp. @param x Knock X. @param y Knock Y. */
void eyes_faces_flinch(uint32_t now, int16_t x, int16_t y);
/** @brief Whether an automatic change is due and waiting for a safe displayed boundary. */
bool eyes_faces_waiting(uint32_t now);
/** @brief Feed mount-relative IMU motion. @param x G. @param y G. @param z G. @param now Timestamp. */
void eyes_faces_motion(float x, float y, float z, uint32_t now);

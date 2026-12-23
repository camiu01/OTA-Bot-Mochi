/**
 * @file sound.h
 * @brief Main-task, non-blocking optional chirps with priority, mute, and rate limits.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>
#include "../ui/ui_state.h"
enum class SoundCue : uint8_t { Ambient, Mood, Tap, Face, Notification, Rest, Done, Call, Test, Startup, Charging, Unplugged, Count };
enum class SoundStatus : uint8_t { Off, Night, Armed, Ready, Error };
/** @brief Mood family that shapes the pitch and rhythm of an eye reaction. */
enum class FaceTone : uint8_t { Bright, Warm, Soft, Bounce, Flat, Count };
/** @brief Number of generated and numbered WAV variants in each eye family. */
constexpr uint8_t SOUND_FACE_VARIANTS = 20;
/** @brief Reserved SD file IDs for the five reaction families, separate from cue priority. */
constexpr uint8_t SOUND_SD_FACE_BASE = 32;
/** @brief Twenty variants for each power event, encoded separately from eye families. */
constexpr uint8_t SOUND_POWER_VARIANTS = 20, SOUND_SD_POWER_BASE = 160;
/** @brief Reset session audio without changing preferences. @param now Time. */
void sound_init(uint32_t now);
/** @brief Request one short cue, dropping disallowed/stale/lower-priority work. @param cue Cue. @param now Time. @return Accepted by mute, cooldown and priority policy. */
bool sound_request(SoundCue cue, uint32_t now);
/** @brief No particular expression: use the family sounds only. */
constexpr uint8_t SOUND_NO_FACE = 255;
/**
 * @brief Play an expression's own WAV, else a family WAV, else its own chirp, respecting the Faces switch.
 * @param tone Tone family. @param now Time. @param face Expression ordinal, or SOUND_NO_FACE.
 */
void sound_request_face(FaceTone tone, uint32_t now, uint8_t face = SOUND_NO_FACE);
/** @brief Service events and notes from the main loop. @param now Time. @param events Coherent BLE counters. @param eyesVisible Ambient context. @param resting Timer phase. @param done Timer finished. */
void sound_poll(uint32_t now, const UiPageEvents &events, bool eyesVisible, bool resting, bool done);
/** @brief Whether a cue is waiting or its notes are being timed. @return Busy. */
bool sound_busy();
/** @brief Report configuration/backend status, not physical audibility. @return Status. */
SoundStatus sound_status();
/** @brief Stable USB diagnostic name; not a measurement of audibility. @return Status label. */
const char *sound_status_name();

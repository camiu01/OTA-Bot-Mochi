/**
 * @file settings.h
 * @brief Main-task preferences, explicit flash save, and live eye/backlight application.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "settings_model.h"
#include "../eyes/face_filter.h"
#include "../eyes/face_favorites.h"

/** @brief Load a validated profile or defaults. @return Flash storage available. */
bool settings_init();
/** @brief Read main-task settings. @return Active profile. */
const CompanionSettings &settings_get();
/** @brief Apply selected eye style, expression, palette, and brightness. */
void settings_apply();
/** @brief Change a validated profile without writing flash. @param value Profile. @return Accepted. */
bool settings_update(const CompanionSettings &value);
/** @brief Save only on explicit request. @return Successful flash write or unchanged saved profile. */
bool settings_save();
/** @brief Check pending changes. @return Unsaved profile. */
bool settings_dirty();
/** @brief Drop unsaved changes: restore the saved profile, face filter and favorites in RAM. */
void settings_revert();
/** @brief Unsaved changes exist and a saved profile can restore them. @return UNDO is meaningful. */
bool settings_revertible();
/** @brief No saved profile existed when settings_init() ran. @return First boot. */
bool settings_first_boot();
/** @brief Read a UI revision. @return Current settings revision. */
uint32_t settings_revision();
/** @brief Restore defaults in RAM, requiring an explicit save. */
void settings_defaults();
/** @brief Replace the face allow-list in RAM, preserving at least one allowed expression. */
bool settings_faces_update(const FaceFilter &value);
/** @brief Save only the face allow-list, leaving other unsaved settings untouched. */
bool settings_faces_save();
/** @brief Detect unsaved allow-list changes. */
bool settings_faces_dirty();
/** @brief Read the allow-list revision for optimistic browser updates. */
uint32_t settings_faces_revision();
/** @brief Read starred faces; exclusions still govern selection and automatic playback. */
const FaceFavorites &settings_favorites();
/** @brief Replace favorites in RAM, including an empty list; never writes preferences. */
void settings_favorites_update(const FaceFavorites &value);
/** @brief Detect unsaved stars independently of the profile and allow-list. */
bool settings_favorites_dirty();
/** @brief Save only favorites on explicit request, preserving unrelated pending settings. */
bool settings_favorites_save();

/** @brief Resolve manual night and the synchronized schedule. @return Effective night mode. */
bool settings_night();
/** @brief Feed trusted local time on the main task without writing preferences. @param valid Clock synchronized. @param hour Local 24-hour value. */
void settings_clock(bool valid, uint8_t hour);
/** @brief Trusted local hour from the main task. @return 0-23, or -1 before the clock is synchronized. */
int8_t settings_hour();
/** @brief Apply the session-only phone quiet/sleep schedule without saving preferences. @param active Remote night state. */
void settings_remote_night(bool active);

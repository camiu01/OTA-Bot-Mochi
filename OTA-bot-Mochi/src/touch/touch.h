/*
 * OTA-Bot-Mochi
 * Copyright (c) 2026 Camiu (https://github.com/camiu01)
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdint.h>

/** @brief Initialize the touch controller on its dedicated I2C bus. */
void touch_init();

/**
 * @brief Mirror touch coordinates for a display mounted upside down.
 * @param flipped True when the screen runs at a 180-degree rotation.
 */
void touch_set_flipped(bool flipped);

/**
 * @brief Poll touch coordinates without blocking the animation schedule.
 * @param now Timestamp in milliseconds.
 * @return +1 for the next screen, -1 for the previous screen, zero otherwise.
 */
int8_t touch_poll(uint32_t now);

/** @brief Read the last valid touch contact. @return True while a finger is held down. */
bool touch_pressed();
/** @brief Read the held logical contact without consuming tap, pet, hold or swipe events. */
bool touch_position(int16_t &x, int16_t &y);

/** @brief Consume one short tap. @param x Output X. @param y Output Y. @return Tap available. */
bool touch_take_tap(int16_t &x, int16_t &y);
/** @brief Consume one double tap. @return Double tap available. */
bool touch_take_double();
/** @brief Consume one stationary 1.2-second hold. @return Hold available. */
bool touch_take_hold();
/** @brief Consume one vertical petting stroke. @return Pet available. */
bool touch_take_pet();
/** @brief Consume one vertical petting stroke with the current contact position. @param x Output X. @param y Output Y. @return Pet available. */
bool touch_take_pet(int16_t &x, int16_t &y);
/** @brief Consume one vertical gesture: +1 up, -1 down. @return Scroll direction. */
int8_t touch_take_scroll();
/** @brief Where the current or last contact started, for edge gestures. @return Logical Y. */
int16_t touch_start_y();

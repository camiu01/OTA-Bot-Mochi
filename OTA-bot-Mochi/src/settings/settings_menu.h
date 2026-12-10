/**
 * @file settings_menu.h
 * @brief Parked-use touch controls for appearance and dashboard comfort.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <Arduino_GFX_Library.h>

enum class MenuAction { None, Changed, Exit, Update, FacesWeb, SdUpdate };
/** @brief Draw the selected settings tab. @param gfx Canvas. */
void settings_menu_draw(Arduino_GFX *gfx);
/** @brief Process a released tap. @param x X. @param y Y. @return Menu action. */
MenuAction settings_menu_tap(int16_t x, int16_t y);
/** @brief Scroll rows without changing values or saving. @param direction +1 up, -1 down. @return View changed. */
bool settings_menu_scroll(int8_t direction);
/** @brief Report whether the expression grid overlay currently replaces the tabs. @return Grid visible. */
bool settings_menu_grid_open();
/** @brief Return elapsed save animation time, or its duration when hidden or finished. */
uint32_t settings_menu_save_elapsed(uint32_t now, bool visible);
/** @brief Advance the row slide and request a fresh frame, including at its end. */
bool settings_menu_animate(uint32_t now, bool visible);
/** @brief Hold on a Light or Drive row: step back to the previous value. @param x X. @param y Y. @return Changed. */
bool settings_menu_hold(int16_t x, int16_t y);

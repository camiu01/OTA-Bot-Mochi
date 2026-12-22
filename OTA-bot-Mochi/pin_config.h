/** @file pin_config.h @brief Select one hardware profile; modules depend on capabilities, not board names. */
#pragma once
// The old flags would otherwise be ignored and silently build the default AMOLED profile.
#if defined(MOCHI_BOARD_LCD_169) || defined(MOCHI_BOARD_AMOLED_18) || defined(MOCHI_BOARD_PROFILE)
#error "MOCHI_BOARD_* was renamed: use OTABOT_BOARD_*"
#endif
#if (defined(OTABOT_BOARD_AMOLED_18) + defined(OTABOT_BOARD_LCD_169) + defined(OTABOT_BOARD_PROFILE)) > 1
#error "Select only one OTA bot board profile"
#endif
#if defined(OTABOT_BOARD_PROFILE)
#include OTABOT_BOARD_PROFILE
#elif defined(OTABOT_BOARD_LCD_169)
#include "src/boards/lcd-169.h"
#else
// Preserve the existing Arduino IDE default.
#ifndef OTABOT_BOARD_AMOLED_18
#define OTABOT_BOARD_AMOLED_18
#endif
#include "src/boards/amoled-18-v2.h"
#endif
#ifndef OTABOT_BOARD_LCD_169
#define OTABOT_BOARD_LCD_169 0
#endif
#include "src/boards/validate.h"

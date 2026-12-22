/** @file validate.h @brief Reject unsupported profile combinations before hardware initialization. */
#pragma once
#if (OTABOT_DISPLAY_ST7789 + OTABOT_DISPLAY_CO5300) != 1
#error "Select exactly one supported display driver"
#endif
#if TP_SDA != IIC_SDA || TP_SCL != IIC_SCL || QMI_SDA != IIC_SDA || QMI_SCL != IIC_SCL || RTC_SDA != IIC_SDA || RTC_SCL != IIC_SCL
#error "Touch, IMU and RTC must use the shared I2C bus"
#endif
#if OTABOT_HAS_SD_AUDIO && !OTABOT_HAS_ES8311
#error "SD audio requires the ES8311 backend"
#endif
#if OTABOT_HAS_ES8311 && BUZZER >= 0
#error "Select either ES8311 or a PWM buzzer"
#endif
#if LCD_WIDTH <= 0 || LCD_HEIGHT <= 0
#error "Panel geometry must be positive"
#endif
#if OTABOT_IMU_CALIBRATION_ID < 0 || OTABOT_IMU_CALIBRATION_ID > 254 || (OTABOT_IMU_CALIBRATION_ID & 1)
#error "Calibration identity must be a unique even byte"
#endif
#if !OTABOT_HAS_AXP2101 && !OTABOT_POWER_LATCH
#error "Select an implemented power-button backend"
#endif
#if OTABOT_HAS_AXP2101 && OTABOT_POWER_LATCH
#error "Select only one power-button backend"
#endif

#if OTABOT_BATTERY_EMPTY_PERCENT < 0 || OTABOT_BATTERY_FULL_PERCENT > 100 || OTABOT_BATTERY_EMPTY_PERCENT >= OTABOT_BATTERY_FULL_PERCENT
#error "Battery curve endpoints must be increasing percentages"
#endif
#ifndef OTABOT_BOARD_NAME
#error "Profile must define a board name"
#endif
#ifndef OTABOT_OTA_MARKER
#error "Profile must define a unique board/layout OTA marker"
#endif
#ifndef OTABOT_OTA_FILENAME
#error "Profile must define its release filename"
#endif

/**
 * @file esp_wifi.h
 * @brief Declaration-only channel query for the link_espnow.cpp host syntax check.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>
enum wifi_second_chan_t { WIFI_SECOND_CHAN_NONE };
int esp_wifi_get_channel(uint8_t *primary, wifi_second_chan_t *second);

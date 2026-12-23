/**
 * @file esp_now.h
 * @brief Declaration-only ESP-NOW API for the link_espnow.cpp host syntax check.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stddef.h>
#include <stdint.h>
#define ESP_OK 0
struct wifi_pkt_rx_ctrl_t { signed rssi : 8; };
struct esp_now_recv_info_t { uint8_t *src_addr; wifi_pkt_rx_ctrl_t *rx_ctrl; };
struct esp_now_peer_info_t { uint8_t peer_addr[6], lmk[16], channel; bool encrypt; };
int esp_now_init();
int esp_now_deinit();
int esp_now_register_recv_cb(void (*callback)(const esp_now_recv_info_t *, const uint8_t *, int));
int esp_now_add_peer(const esp_now_peer_info_t *peer);
int esp_now_del_peer(const uint8_t *mac);
int esp_now_send(const uint8_t *mac, const uint8_t *data, size_t size);

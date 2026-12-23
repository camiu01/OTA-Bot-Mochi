/**
 * @file link_espnow.cpp
 * @brief ESP-NOW transport. The Wi-Fi callback only queues bytes; keys never reach a log.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "link_espnow.h"
#include "link_sensors.h"
#include "../network/network_service.h"
#include <Preferences.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_random.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace {
constexpr uint8_t EVERYONE[LINK_MAC_BYTES] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
constexpr uint32_t HELLO_MS = 60, RETRY_MS = 5000;	/**< Nodes listen 200 ms per channel, so each sees some HELLOs. */
constexpr char SPACE[] = "otabot-link", RECORD[] = "peers";
struct Frame { uint8_t mac[LINK_MAC_BYTES], size, bytes[LINK_MAX_BYTES]; };
QueueHandle_t inbox = nullptr;
bool loaded = false, running = false;
LinkPeers registered;	/**< Peers currently known to ESP-NOW. */
uint32_t applied_keys = 0, sent_at = 0, tried_at = 0, sequence = 0;
uint16_t session = 0;

/** @brief Wi-Fi task: copy the bytes and return. */
void received(const esp_now_recv_info_t *info, const uint8_t *data, int size) {
	if (!info || size <= 0 || size > LINK_MAX_BYTES) { return; }
	Frame f; memcpy(f.mac, info->src_addr, LINK_MAC_BYTES); f.size = uint8_t(size); memcpy(f.bytes, data, size_t(size));
	xQueueSend(inbox, &f, 0);
}
/** @brief Read the stored peers once. */
void load() {
	loaded = true;
	uint8_t bytes[LINK_STORE_BYTES]; LinkPeers peers;
	Preferences store;
	if (!store.begin(SPACE, true)) { return; }
	const size_t size = store.getBytesLength(RECORD);
	const bool read = size && size <= sizeof(bytes) && store.getBytes(RECORD, bytes, size) == size;
	store.end();
	if (read && link_store_decode(bytes, size, peers)) { link_hub().load(peers); }
}
/** @brief Store the peers after pairing or forgetting one. */
void save() {
	uint8_t bytes[LINK_STORE_BYTES];
	const size_t size = link_store_encode(link_hub().peers(), bytes);
	link_hub().save = false;
	Preferences store;
	if (size && store.begin(SPACE, false)) { store.putBytes(RECORD, bytes, size); store.end(); }
}
/** @brief Register an encrypted peer, or the clear broadcast address. @param mac Address. @param key LMK, or null. @return Done. */
bool add(const uint8_t *mac, const uint8_t *key) {
	esp_now_peer_info_t peer = {};
	memcpy(peer.peer_addr, mac, LINK_MAC_BYTES);
	if (key) { memcpy(peer.lmk, key, LINK_KEY_BYTES); peer.encrypt = true; }
	return esp_now_add_peer(&peer) == ESP_OK;
}
/** @brief Replace all keys after any change. */
void refresh_keys() {
	for (uint8_t i = 0; i < registered.count; ++i) { esp_now_del_peer(registered.peer[i].mac); }
	applied_keys = link_hub().keys; registered = link_hub().trusted();
	for (uint8_t i = 0; i < registered.count; ++i) { add(registered.peer[i].mac, registered.peer[i].id.key); }
}
void stop() {
	esp_now_deinit(); network_link(false);
	running = false; registered = LinkPeers{};
}
bool start() {
	if (!inbox) { inbox = xQueueCreate(8, sizeof(Frame)); }
	if (!inbox || !network_link(true)) { network_link(false); return false; }
	running = true; registered = LinkPeers{};
	xQueueReset(inbox);
	if (esp_now_init() != ESP_OK || esp_now_register_recv_cb(received) != ESP_OK || !add(EVERYONE, nullptr)) { stop(); return false; }
	session = uint16_t(esp_random());
	refresh_keys();
	return true;
}
/** @brief Tell nodes the current channel, or return the key of the node being paired. @param now Time. */
void announce(uint32_t now) {
	if (uint32_t(now - sent_at) < HELLO_MS) { return; }
	sent_at = now;
	LinkHeader h; h.session = session; h.sequence = ++sequence;
	wifi_second_chan_t second;
	if (esp_wifi_get_channel(&h.channel, &second) != ESP_OK) { h.channel = 0; }
	const bool answer = link_hub().pairing() == LinkPairing::Waiting;
	const LinkPacket p = answer ? link_pack(h, link_hub().found().id) : link_pack(h);
	esp_now_send(EVERYONE, p.bytes, p.size);
}
}

void link_poll(uint32_t now, bool allowed) {
	LinkHub &hub = link_hub();
	if (hub.save) { save(); }
	const bool want = link_wanted && allowed;
	if (!want) {
		if (running) { hub.close(now); stop(); }
		tried_at = 0;
		return;
	}
	if (!loaded) { load(); }
	if (!running) {
		if (tried_at && uint32_t(now - tried_at) < RETRY_MS) { return; }
		tried_at = now ? now : 1;
		const bool ready = start();
		if (ready != hub.radio) { hub.radio = ready; ++hub.revision; }
		if (!ready) { return; }
	}
	Frame f;
	while (xQueueReceive(inbox, &f, 0) == pdTRUE) { hub.receive(f.mac, f.bytes, f.size, now); }
	hub.tick(now);
	if (applied_keys != hub.keys) { refresh_keys(); }
	announce(now);
}

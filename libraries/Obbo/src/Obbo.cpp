/**
 * @file Obbo.cpp
 * @brief ESP-NOW transport, pairing and storage of the sensor node.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "Obbo.h"
#include <Preferences.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_random.h>
#include <esp_wifi.h>

namespace {
constexpr uint8_t EVERYONE[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
constexpr uint32_t PAIR_MS = 30000, HOLD_MS = 1500, OFFER_MS = 60;
constexpr char SPACE[] = "obbo", RECORD[] = "owner";
struct Frame { uint8_t mac[6], size, bytes[LINK_MAX_BYTES]; };
QueueHandle_t inbox = nullptr;

/** @brief Wi-Fi task: copy the bytes and return. */
void received(const esp_now_recv_info_t *info, const uint8_t *data, int size) {
	if (size <= 0 || size > LINK_MAX_BYTES) { return; }
	Frame f; memcpy(f.mac, info->src_addr, 6); f.size = uint8_t(size); memcpy(f.bytes, data, size_t(size));
	xQueueSend(inbox, &f, 0);
}
void tune(uint8_t channel) { esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE); }
}

LinkHeader Obbo::header() {
	LinkHeader h; h.session = session; h.sequence = ++sequence; h.channel = search.channel();
	return h;
}

/** @brief Read the saved owner: six MAC bytes, then the key. */
void Obbo::load() {
	uint8_t record[6 + LINK_KEY_BYTES];
	Preferences store;
	if (!store.begin(SPACE, true)) { return; }
	saved = store.getBytesLength(RECORD) == sizeof(record) && store.getBytes(RECORD, record, sizeof(record)) == sizeof(record);
	store.end();
	if (saved) { memcpy(owner, record, 6); memcpy(identity.key, record + 6, LINK_KEY_BYTES); }
}

/** @brief Register the owner as an encrypted peer. @return Done. */
bool Obbo::trust() {
	esp_now_peer_info_t peer = {};
	memcpy(peer.peer_addr, owner, 6); memcpy(peer.lmk, identity.key, LINK_KEY_BYTES); peer.encrypt = true;
	esp_now_del_peer(owner);
	return esp_now_add_peer(&peer) == ESP_OK;
}

bool Obbo::begin(uint32_t interval_ms) {
	interval = interval_ms < 100 ? 100 : interval_ms;
	identity.role = LinkRole::Sensor;
	if (!label || strlen(label) > LINK_NAME_BYTES) { return false; }
	strncpy(identity.name, label, LINK_NAME_BYTES);
	pinMode(pin, INPUT_PULLUP);
	if (!WiFi.mode(WIFI_STA)) { return false; }
	session = uint16_t(esp_random());
	esp_fill_random(identity.key, LINK_KEY_BYTES);
	if (!link_pair_valid(identity)) { return false; }
	inbox = xQueueCreate(8, sizeof(Frame));
	if (!inbox || esp_now_init() != ESP_OK || esp_now_register_recv_cb(received) != ESP_OK) { return false; }
	esp_now_peer_info_t all = {}; memcpy(all.peer_addr, EVERYONE, 6);
	if (esp_now_add_peer(&all) != ESP_OK) { return false; }
	tune(search.channel());
	load();
	if (saved && !trust()) { return false; }
	return started = true;
}

void Obbo::pair() {
	if (!started) { return; }
	if (saved) { esp_now_del_peer(owner); }	// The answer arrives in clear, also from the same OTA bot.
	esp_fill_random(identity.key, LINK_KEY_BYTES);
	pairing = true; pair_at = millis();
	if (verbose) { Serial.println("pairing for 30 s"); }
}

/** @brief Save the OTA bot that returned our own key. @param mac Its address. */
void Obbo::finish_pairing(const uint8_t *mac) {
	uint8_t record[6 + LINK_KEY_BYTES];
	memcpy(record, mac, 6); memcpy(record + 6, identity.key, LINK_KEY_BYTES);
	Preferences store;
	const bool written = store.begin(SPACE, false) && store.putBytes(RECORD, record, sizeof(record)) == sizeof(record);
	store.end();
	memcpy(owner, mac, 6);
	pairing = false; saved = trust();
	if (verbose) { Serial.println(!saved ? "pairing failed" : written ? "paired" : "paired, but not saved"); }
}

/** @brief Handle the queued packets: a pairing answer, or anything from the owner. */
void Obbo::receive(uint32_t now) {
	Frame f;
	while (xQueueReceive(inbox, &f, 0) == pdTRUE) {
		LinkHeader h; LinkPair answer;
		if (pairing) {
			if (!link_read(f.bytes, f.size, h, answer) || memcmp(answer.key, identity.key, LINK_KEY_BYTES)) { continue; }
			finish_pairing(f.mac);
		} else if (!saved || memcmp(f.mac, owner, 6) || !link_open(f.bytes, f.size, h)) { continue; }
		if (search.heard(now, h.channel)) { tune(search.channel()); }
	}
}

/** @brief Open pairing after a long press. */
void Obbo::button(uint32_t now) {
	const bool down = digitalRead(pin) == LOW;
	if (down && !pressed) { pressed_at = now; }
	pressed = down;
	if (down && !pairing && uint32_t(now - pressed_at) >= HOLD_MS) { pair(); }
}

/** @brief Broadcast the identity while pairing; after 30 seconds go back to the previous owner. */
void Obbo::offer(uint32_t now) {
	if (uint32_t(now - pair_at) >= PAIR_MS) {
		pairing = false; load();
		if (saved) { trust(); }
		if (verbose) { Serial.println("pairing timed out"); }
		return;
	}
	if (uint32_t(now - offered_at) < OFFER_MS) { return; }
	offered_at = now;
	const LinkPacket p = link_pack(header(), identity);
	esp_now_send(EVERYONE, p.bytes, p.size);
}

/** @brief Read the sensors, print them if asked, and send them when OTA bot is listening. */
void Obbo::report(uint32_t now) {
	if (uint32_t(now - sent_at) < interval || (!connected() && !verbose)) { return; }
	sent_at = now;
	const LinkSensors v = list.collect();
	if (connected()) {
		const LinkPacket p = link_pack(header(), v);
		if (p.size) { esp_now_send(owner, p.bytes, p.size); }
	}
	if (!verbose) { return; }
	Serial.printf("%s:", connected() ? "sent" : saved ? "searching" : "not paired");
	for (uint8_t i = 0; i < v.count; ++i) {
		if (v.reading[i].milli == LINK_NO_READING) { Serial.print(" --"); }
		else { Serial.printf(" %.3f", v.reading[i].milli / 1000.0); }
	}
	Serial.println();
}

void Obbo::poll() {
	if (!started) { return; }
	const uint32_t now = millis();
	button(now); receive(now);
	if (search.poll(now)) { tune(search.channel()); }
	if (pairing) { offer(now); } else { report(now); }
}

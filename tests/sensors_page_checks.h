/**
 * @file sensors_page_checks.h
 * @brief SENSORS page: pairing by touch, readings, and a two-tap FORGET.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../OTA-bot-Mochi/src/ui/context_sensors.h"
#include "../OTA-bot-Mochi/src/vehicle/obd_state.h"
#include <cassert>

/** @brief Drive the page through its taps with packets from a fixture node. @param gfx Canvas. @param watch Clock. */
inline void sensors_page_checks(Arduino_GFX &gfx, ChronosESP32 &watch) {
	const UiPage page = UiPage::DriveSensors;
	const uint8_t mac[6] = {0x24, 0, 0, 0, 0xA1, 0xB2};
	uint32_t now = 40000000;
	auto draw = [&] { now += 1000; assert(screens_draw(&gfx, watch, page, now)); };
	auto button = [&] { assert(screens_tap(page, ui_s(120), ui_s(240), now) == page); draw(); };
	LinkHub &hub = link_hub(); hub = LinkHub{};
	CompanionSettings original = settings_get(), scan = original; scan.obd_scan = true; assert(settings_update(scan));
	draw(); assert(link_wanted && !obd_wanted());	// BLE scanning would disturb the radio.
	button(); assert(hub.pairing() == LinkPairing::Open);
	LinkPair id; id.role = LinkRole::Sensor; strcpy(id.name, "TWELVE-CHARS"); id.key[0] = 7;
	LinkHeader h; h.sequence = 1;
	LinkPacket p = link_pack(h, id); hub.receive(mac, p.bytes, p.size, now); draw();
	assert(hub.pairing() == LinkPairing::Found && screens_tap(page, ui_s(120), ui_s(120), now) == page);
	assert(hub.pairing() == LinkPairing::Found);	// Only the button accepts.
	button(); assert(hub.pairing() == LinkPairing::Waiting);
	LinkSensors v; v.count = LINK_MAX_READINGS;
	for (uint8_t i = 0; i < v.count; ++i) { v.reading[i] = LinkReading{LinkKind(i % 6), i == 7 ? LINK_NO_READING : -123456}; }
	p = link_pack(h, v); hub.receive(mac, p.bytes, p.size, now); draw();
	assert(hub.sensors() == 1 && hub.live(0, now));
	screens_tap(page, ui_s(200), ui_s(70), now); assert(sensor_view().open == -1);	// Empty row.
	screens_tap(page, ui_s(60), ui_s(70), now); assert(sensor_view().open == 0); draw();
	button(); assert(sensor_view().sure && hub.sensors() == 1);
	screens_tap(page, ui_s(120), ui_s(100), now); assert(sensor_view().open == -1 && hub.sensors() == 1);
	screens_tap(page, ui_s(60), ui_s(70), now); button(); button(); assert(!hub.sensors() && hub.save);
	char text[20];
	sensor_text(text, sizeof(text), LinkReading{LinkKind::Temperature, 23450}); assert(!strcmp(text, "23.4 C") || !strcmp(text, "23.5 C"));
	sensor_text(text, sizeof(text), LinkReading{LinkKind::Distance, 420}); assert(!strcmp(text, "42 cm"));
	sensor_text(text, sizeof(text), LinkReading{LinkKind::Voltage, LINK_NO_READING}); assert(!strcmp(text, "--"));
	assert(screens_draw(&gfx, watch, UiPage::DriveObd, now + 1000) && !link_wanted && obd_wanted());
	assert(settings_update(original)); hub = LinkHub{};
}

/**
 * @file dash_checks.h
 * @brief Drive home chosen by the user: record, scales, warnings, radios and the Settings page.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../OTA-bot-Mochi/src/settings/dash_page.h"
#include <algorithm>
#include <cassert>
#include <string>

/** @brief Record round trip and rejection, without a panel. */
inline void dash_record_checks() {
	DashLayout v = dash_default(), read;
	DashSlot &s = v.slot[2];
	s = DashSlot{}; s.source = DASH_SENSOR; s.mac[0] = 0x24; s.reading = 7; s.kind = LinkKind::Pressure; s.name = DashName::Oil;
	dash_defaults(s); s.low = 40;	// 1 bar.
	uint8_t bytes[DASH_BYTES];
	assert(dash_encode(v, bytes) && dash_decode(bytes, DASH_BYTES, read) && read.slot[2].low == 40 && read.slot[2].name == DashName::Oil);
	assert(!memcmp(read.slot[2].mac, s.mac, LINK_MAC_BYTES) && read.slot[0].source == DASH_LEAN);
	assert(!dash_decode(bytes, DASH_BYTES - 1, read));
	for (size_t i = 0; i < DASH_BYTES; ++i) { bytes[i] ^= 1; assert(!dash_decode(bytes, DASH_BYTES, read)); bytes[i] ^= 1; }
	assert(dash_warns(s, 0.9f) && !dash_warns(s, 1.1f) && dash_permille(s, 5) == 500 && dash_permille(s, -3) == 0 && dash_permille(s, 99) == 1000);
	const DashSlot oil = s;	// s refers to v, replaced below.
	DashScale unit = dash_scale(s); assert(fabsf(dash_imperial(unit, 1) - 14.5038f) < 0.01f && !strcmp(unit.unit, "PSI"));
	for (uint8_t i = 0; i < DASH_PRESETS; ++i) { v = dash_preset(i); assert(dash_encode(v, bytes) && dash_decode(bytes, DASH_BYTES, read)); }
	assert(dash_needs(dash_preset(DASH_CAR), false) && !dash_needs(dash_preset(DASH_BIKE), false) && !dash_needs(dash_preset(DASH_NO_OBD), false));
	v = dash_default(); v.slot[2] = oil;
	assert(dash_needs(v, true) && dash_needs(v, false));
	DashSlot bad = s; bad.most = bad.least; assert(!dash_valid(bad));
	bad = s; bad.high = 251; assert(!dash_valid(bad));
	bad = s; bad.reading = LINK_MAX_READINGS; assert(!dash_valid(bad));
	bad = dash_slot(DASH_OBD_LAST); assert(dash_valid(bad)); bad.source = DASH_OBD_LAST + 1; assert(!dash_valid(bad));
	bad = s; bad.style = DashStyle::Count; assert(!dash_valid(bad));
	for (uint8_t source = DASH_SPEED; source <= DASH_OBD_LAST; ++source) { assert(dash_valid(dash_slot(source))); }
	bad = dash_slot(DASH_OBD + OBD_V_COOLANT); bad.high = 150;	// 110 C.
	assert(dash_permille(bad, 85) == 500 && dash_warns(bad, 111) && !dash_warns(bad, 109));
	for (uint8_t kind = 0; kind <= uint8_t(LinkKind::Voltage); ++kind) {
		for (uint8_t name = 0; name < uint8_t(DashName::Count); ++name) {
			bad = s; bad.kind = LinkKind(kind); bad.name = DashName(name); dash_defaults(bad); assert(dash_valid(bad));
		}
	}
}
/** @brief Read back what the writer would get. @param file File. @return Text. */
inline std::string dash_log_text(LogFile file) {
	static char extra[LOG_BUFFER]; static char *spare = extra;
	char name[LOG_NAME];
	const size_t size = log_take(file, spare, name);
	return std::string(spare, size);
}
/** @brief Recording is off until chosen, writes one row a second and adds sensors only in ALL. @param gfx Canvas. @param watch Clock. @param now Time, advanced. */
inline void dash_record_file_checks(Arduino_GFX &gfx, ChronosESP32 &watch, uint32_t &now) {
	static char memory[LOG_FILES * LOG_BUFFER];
	log_memory(memory);
	drive_dash::layout() = dash_preset(DASH_CAR);
	auto second = [&] { now += 1000; assert(screens_draw(&gfx, watch, UiPage::Drive, now)); };
	second(); assert(dash_log_text(LOG_HOME).empty());
	dash_page::next_record(); assert(drive_dash::layout().record == DashRecord::Home);
	VehicleData car; car.status = ObdStatus::Live; car.updated = now + 2000; car.rpm = 4200; car.valid = OBD_RPM | obd_bit(OBD_V_BATTERY); car.value[OBD_V_BATTERY] = 14.1f;
	CompanionSettings p = settings_get(); p.obd_scan = true; p.language = 0; assert(settings_update(p)); obd_publish(car);
	second(); assert(!link_wanted); second();
	std::string text = dash_log_text(LOG_HOME);
	assert(text.rfind("sep=,\r\nTIME,RPM,SPEED (KM/H),COOLANT (C),FUEL (%),BATTERY (V)\r\n", 0) == 0);
	assert(std::count(text.begin(), text.end(), '\n') == 4 && text.find(",4200,,,,14.1\r\n") != std::string::npos && dash_log_text(LOG_SENSORS).empty());
	p.language = 1; assert(settings_update(p));
	dash_page::next_record(); assert(drive_dash::layout().record == DashRecord::All);
	LinkSensors data; data.count = 1; data.reading[0] = {LinkKind::Pressure, 4500000};
	LinkHeader h; h.sequence = 900; const LinkPacket packet = link_pack(h, data);
	link_hub().receive(link_hub().peers().peer[0].mac, packet.bytes, packet.size, now);
	second(); assert(link_wanted && obd_wanted());
	text = dash_log_text(LOG_HOME); assert(text.rfind("sep=;", 0) == 0 && text.find(";14,1\r\n") != std::string::npos);
	text = dash_log_text(LOG_SENSORS); assert(text.find(";GAUGES;1;PRESSIONE;4,500;BAR\r\n") != std::string::npos);
	assert(drive_record::cell("=1;2,\"3\n") == "123" && drive_record::cell("300 m") == "300 m");
	dash_page::next_record(); assert(drive_dash::layout().record == DashRecord::Off);
	log_memory(nullptr); obd_publish(VehicleData{});
	drive_dash::layout() = dash_default();
}
/** @brief Compose the home by touch, then check what it draws and which radios it asks for. @param gfx Canvas. @param watch Clock. */
inline void dash_checks(Arduino_GFX &gfx, ChronosESP32 &watch) {
	using namespace dash_page;
	dash_record_checks();
	const CompanionSettings original = settings_get();
	CompanionSettings scan = original; scan.obd_scan = true; assert(settings_update(scan));
	const DashLayout before = drive_dash::layout();
	drive_dash::layout() = dash_default();
	uint32_t now = 50000000;
	auto paint = [&](UiPage page) { now += 1000; assert(screens_draw(&gfx, watch, page, now)); };
	auto tap_at = [&](int16_t x, int16_t y) { const bool changed = dash_page::tap(ui_s(x), ui_s(y)); dash_page::draw(&gfx); return changed; };
	paint(UiPage::Drive); assert(obd_wanted() && !link_wanted);

	LinkHub &hub = link_hub(); hub = LinkHub{};
	LinkPeers peers; peers.count = 1; peers.peer[0].mac[0] = 0x24; peers.peer[0].id.role = LinkRole::Sensor; strcpy(peers.peer[0].id.name, "GAUGES");
	hub.load(peers);
	begin(); assert(tap_at(200, 90) && state().slot == 0 && state().view == View::Groups);
	assert(tap_at(180, 120)); assert(state().view == View::Items && drive_dash::state().browsing && !items(SENSORS));
	paint(UiPage::Settings); assert(link_wanted && !obd_wanted());	// Listing sensors needs the radio.
	LinkSensors data; data.count = 2; data.reading[0] = {LinkKind::Temperature, 62300}; data.reading[1] = {LinkKind::Pressure, 4500000};
	LinkHeader h; h.sequence = 1;
	auto send = [&] { ++h.sequence; const LinkPacket p = link_pack(h, data); hub.receive(peers.peer[0].mac, p.bytes, p.size, now); };
	send(); assert(items(SENSORS) == 2);
	assert(tap_at(200, 128) && state().view == View::Detail && slot().source == DASH_SENSOR && slot().reading == 1);
	paint(UiPage::Settings); assert(!link_wanted);
	assert(tap_at(60, 195) && state().view == View::Names && tap_at(200, 90) && slot().name == DashName::Oil && state().view == View::Detail);
	assert(tap_at(60, 165) && state().limit == 2 && limit(slot()) == DASH_OFF);
	assert(tap_at(200, 140) && slot().low == 125 && tap_at(60, 140) && slot().low == 124);
	assert(tap_at(52, 174) && slot().low >= 38 && slot().low <= 40 && tap_at(120, 205) && slot().low == DASH_OFF && tap_at(52, 174));
	const uint8_t low = slot().low;	// Touch pixels round differently on each panel.
	assert(tap_at(120, 240) && tap_at(60, 128) && state().limit == 0);
	assert(!tap_at(219, 174) && slot().least == 20);	// MIN cannot pass MAX.
	assert(tap_at(120, 240) && tap_at(120, 240) && state().view == View::Places);

	DashLayout stored; drive_dash::state().loaded = false; drive_dash::state().layout = stored;
	assert(drive_dash::layout().slot[0].name == DashName::Oil && drive_dash::layout().slot[0].low == low);	// Survives a restart.
	drive_dash::Value v = drive_dash::sensor(drive_dash::layout().slot[0], now);
	assert(v.fresh && !v.warn && v.permille >= 449 && v.permille <= 450 && v.text == "4.50 BAR");
	data.reading[1].milli = 800000; send(); assert(drive_dash::sensor(drive_dash::layout().slot[0], now).warn);
	paint(UiPage::Drive); assert(link_wanted && obd_wanted());	// Speed and RPM are still there.
	for (uint8_t i = 3; i < 5; ++i) { drive_dash::layout().slot[i] = DashSlot{}; }
	paint(UiPage::Drive); assert(link_wanted && !obd_wanted());
	paint(UiPage::DriveObd); assert(!link_wanted && obd_wanted());
	assert(!drive_dash::sensor(drive_dash::layout().slot[0], now + 60000).fresh);
	data.reading[1].kind = LinkKind::Voltage; send(); assert(!drive_dash::sensor(drive_dash::layout().slot[0], now).fresh);
	assert(tap_at(60, 128) && state().slot == 1 && tap_at(200, 90) && state().group == MOTION && tap_at(60, 90) && slot().source == DASH_LEAN);
	assert(tap_at(200, 128) && state().slot == 2 && tap_at(60, 128) && state().group == ENGINE);
	assert(items(ENGINE) == 18 && dash_page::scroll(1) && state().first == 3);
	assert(dash_page::scroll(-1) && tap_at(200, 165) && slot().source == DASH_OBD + OBD_V_BATTERY && state().view == View::Detail && details() == 6);
	assert(tap_at(200, 90) && state().view == View::Styles && tap_at(200, 90) && slot().style == DashStyle::Shift);
	VehicleData car; car.status = ObdStatus::Live; car.updated = now; car.rpm = 6000; car.valid = OBD_RPM | obd_bit(OBD_V_BATTERY) | obd_bit(OBD_V_COOLANT);
	car.value[OBD_V_BATTERY] = 13; car.value[OBD_V_COOLANT] = 90; obd_publish(car);
	assert(drive_dash::engine(slot(), now).permille == 500 && drive_dash::engine(slot(), now).text == "13.0 V");
	slot() = dash_slot(DASH_RPM); assert(details() == 2 && drive_dash::engine(slot(), now).permille == 60000 / settings_get().obd_rpm_max);
	for (uint8_t look = 0; look < uint8_t(DashStyle::Count); ++look) {	// Every look in the large place and in a tile.
		for (DashSlot &s : drive_dash::layout().slot) { s = dash_slot(DASH_OBD + OBD_V_COOLANT); s.style = DashStyle(look); }
		paint(UiPage::Drive);
	}
	scan.obd_scan = false; assert(settings_update(scan) && !drive_dash::engine(slot(), now).fresh);
	paint(UiPage::Drive); assert(!obd_wanted());
	obd_publish(VehicleData{});
	close(); assert(!open() && !drive_dash::state().browsing);
	dash_record_file_checks(gfx, watch, now);
	begin(); assert(tap_at(200, 195) && drive_dash::layout().imperial && drive_dash::amount(dash_slot(DASH_SPEED), 100) == "62 MPH");
	assert(tap_at(60, 195) && state().view == View::Presets && tap_at(60, 128) && state().view == View::Presets);
	assert(tap_at(200, 90) && slot().source != DASH_RPM && tap_at(60, 128) && tap_at(60, 128) && state().view == View::Places);
	assert(drive_dash::layout().slot[0].source == DASH_RPM && drive_dash::layout().imperial);
	close();
	drive_dash::layout() = before; assert(drive_dash::save() && settings_update(original)); hub = LinkHub{};
}

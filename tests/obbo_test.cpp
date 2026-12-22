/**
 * @file obbo_test.cpp
 * @brief Obbo sensor nodes: readings, channel search and the shared protocol header.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../libraries/Obbo/src/obbo_core.h"
#include <assert.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

/** @brief Read a repository file without carriage returns. */
static std::string text(const std::string &path) {
	const std::string here = __FILE__;
	std::ifstream file(here.substr(0, here.find_last_of("/\\")) + "/../" + path, std::ios::binary);
	std::string all((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>()), out;
	for (char c : all) { if (c != '\r') { out += c; } }
	return out;
}

static void reading_checks() {
	assert(sensor_milli(21.5f) == 21500 && sensor_milli(-0.25f) == -250 && sensor_milli(0) == 0);
	assert(sensor_milli(NAN) == LINK_NO_READING && sensor_milli(INFINITY) == LINK_NO_READING);
	assert(sensor_milli(3e6f) == LINK_NO_READING && sensor_milli(-3e6f) == LINK_NO_READING);
	SensorList list;
	assert(!link_pack(LinkHeader{}, list.collect()).size);	// No readings, no packet.
	assert(!list.add(LinkKind::Voltage, nullptr));
	assert(list.add(LinkKind::Temperature, [] { return 21.5f; }) && list.add(LinkKind::Distance, []() -> float { return NAN; }));
	for (int i = 2; i < LINK_MAX_READINGS; ++i) { assert(list.add(LinkKind::Generic, [] { return 1.0f; })); }
	assert(!list.add(LinkKind::Generic, [] { return 1.0f; }));
	LinkHeader h, got; h.channel = 11;
	const LinkPacket p = link_pack(h, list.collect());
	LinkSensors v;
	assert(p.size == LINK_MAX_BYTES && link_read(p.bytes, p.size, got, v) && v.count == LINK_MAX_READINGS && got.channel == 11);
	assert(v.reading[0].kind == LinkKind::Temperature && v.reading[0].milli == 21500);
	assert(v.reading[1].kind == LinkKind::Distance && v.reading[1].milli == LINK_NO_READING);
}

static void search_checks() {
	ChannelSearch s;
	assert(s.channel() == 1 && !s.found() && !s.poll(100));
	for (uint8_t i = 1; i <= ChannelSearch::CHANNELS; ++i) {	// Every channel once, then back to the first.
		assert(s.poll(i * ChannelSearch::DWELL_MS) && s.channel() == i % ChannelSearch::CHANNELS + 1);
	}
	assert(s.poll(3000) && s.channel() == 2);
	assert(!s.heard(3100, 0) && !s.heard(3100, 14) && !s.found());
	assert(s.heard(3100, 11) && s.channel() == 11 && s.found());	// Heard on 2 through leakage: go to the real one.
	assert(!s.heard(4000, 11) && !s.poll(4000 + ChannelSearch::LOST_MS - 1) && s.found());
	assert(s.heard(5000, 6) && s.channel() == 6);	// The router moved.
	assert(!s.poll(5000 + ChannelSearch::LOST_MS) && !s.found() && s.channel() == 6);
	assert(!s.poll(8100) && s.poll(8200) && s.channel() == 7);
	assert(s.heard(UINT32_MAX - 100, 3) && !s.poll(100) && s.found());	// Clock wrap.
}

int main() {
	reading_checks(); search_checks();
	const std::string own = text("libraries/Obbo/src/link_protocol.h");
	assert(!own.empty() && own == text("OTA-bot-Mochi/src/link/link_protocol.h"));	// Arduino needs a copy inside the library.
	std::cout << "obbo: ok\n";
}

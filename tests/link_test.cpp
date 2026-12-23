/**
 * @file link_test.cpp
 * @brief ESP-NOW wire format, replay and stop rules, tilt mapping and the paired-peer record.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/link/link_log.h"
#include "../OTA-bot-Mochi/src/link/link_sensors.h"
#include <assert.h>
#include <iostream>

static LinkPair identity(LinkRole role, const char *name, uint8_t key) {
	LinkPair v;
	v.role = role; strncpy(v.name, name, LINK_NAME_BYTES); memset(v.key, key, LINK_KEY_BYTES);
	return v;
}

/** @brief Every truncated or extended copy must fail. */
static void length_checks(const LinkPacket &p) {
	LinkHeader h;
	uint8_t bytes[LINK_MAX_BYTES + 1] = {};
	memcpy(bytes, p.bytes, p.size);
	assert(p.size && link_open(bytes, p.size, h));
	for (size_t size = 0; size <= sizeof(bytes); ++size) { assert(link_open(bytes, size, h) == (size == p.size)); }
	for (uint8_t i = 0; i < 2; ++i) {	// Magic, then version.
		bytes[i] ^= 2; assert(!link_open(bytes, p.size, h)); bytes[i] ^= 2;
	}
	bytes[2] = 0; assert(!link_open(bytes, p.size, h));
	bytes[2] = 6; assert(!link_open(bytes, p.size, h));
	assert(!link_open(nullptr, p.size, h));
}

static void control_checks() {
	LinkHeader h, got; h.session = 0xBEEF; h.sequence = 0x01020304; h.channel = 11;
	LinkControl v, out; v.throttle = -100; v.steering = 42; v.buttons = LINK_ARMED | LINK_LIGHT;
	const LinkPacket p = link_pack(h, v);
	const uint8_t golden[] = {0x4D, 1, 2, 11, 0xEF, 0xBE, 4, 3, 2, 1, 0x9C, 42, 5};
	assert(p.size == sizeof(golden) && !memcmp(p.bytes, golden, sizeof(golden)));
	assert(link_read(p.bytes, p.size, got, out) && got.session == 0xBEEF && got.sequence == 0x01020304 && got.channel == 11);
	assert(out.throttle == -100 && out.steering == 42 && out.buttons == v.buttons);
	LinkPacket bad = p;
	bad.bytes[3] = 15; assert(!link_open(bad.bytes, bad.size, got)); bad.bytes[3] = 11;
	bad.bytes[10] = 101; assert(!link_read(bad.bytes, bad.size, got, out) && out.throttle == -100);
	bad.bytes[10] = 0x80; assert(!link_read(bad.bytes, bad.size, got, out));
	v.throttle = 101; assert(!link_pack(h, v).size);
	length_checks(p); length_checks(link_pack(h));
	LinkRobot other; assert(!link_read(p.bytes, p.size, got, other));
}

static void telemetry_checks() {
	LinkHeader h, got;
	LinkRobot r, robot; r.battery_mv = 7400; r.rssi = -71; r.state = LINK_ROBOT_TIMEOUT;
	LinkPacket p = link_pack(h, r);
	assert(link_read(p.bytes, p.size, got, robot) && robot.battery_mv == 7400 && robot.distance_mm == LINK_NO_VALUE);
	assert(robot.rssi == -71 && robot.state == LINK_ROBOT_TIMEOUT);
	length_checks(p);
	LinkSensors s, sensors; assert(!link_pack(h, s).size);
	s.count = LINK_MAX_READINGS + 1; assert(!link_pack(h, s).size);
	s.count = LINK_MAX_READINGS;
	s.reading[0] = {LinkKind::Temperature, -12500}; s.reading[7] = {LinkKind::Voltage, INT32_MIN};
	p = link_pack(h, s);
	assert(p.size == LINK_MAX_BYTES && link_read(p.bytes, p.size, got, sensors) && sensors.count == 8);
	assert(sensors.reading[0].kind == LinkKind::Temperature && sensors.reading[0].milli == -12500);
	assert(sensors.reading[7].milli == INT32_MIN);
	length_checks(p);
	p.bytes[11] = 200; assert(link_read(p.bytes, p.size, got, sensors) && sensors.reading[0].kind == LinkKind::Generic);
	p.bytes[10] = 0; assert(!link_open(p.bytes, p.size, got));
	assert(!link_stale(4999, 0) && link_stale(5000, 0) && !link_stale(100, UINT32_MAX - 100));
}

static void pair_checks() {
	LinkHeader h, got; LinkPair out;
	const LinkPacket p = link_pack(h, identity(LinkRole::Sensor, "TWELVE-CHARS", 7));
	assert(link_read(p.bytes, p.size, got, out) && !strcmp(out.name, "TWELVE-CHARS") && out.key[15] == 7);
	length_checks(p);
	LinkPacket bad = p; bad.bytes[10] = 3; assert(!link_read(bad.bytes, bad.size, got, out));
	bad = p; bad.bytes[12] = 0; assert(!link_read(bad.bytes, bad.size, got, out));	// Text after the end of the name.
	bad = p; bad.bytes[12] = '\n'; assert(!link_read(bad.bytes, bad.size, got, out));
	assert(!link_pack(h, identity(LinkRole::Robot, "", 7)).size && !link_pack(h, identity(LinkRole::Robot, "R", 0)).size);
}

static LinkHeader at(uint16_t session, uint32_t sequence) {
	LinkHeader h; h.type = LinkType::Control; h.session = session; h.sequence = sequence; return h;
}

static void sequence_checks() {
	LinkSequence s;
	assert(s.accept(at(1, 10)) && !s.accept(at(1, 10)) && !s.accept(at(1, 9)) && s.accept(at(1, 15)));
	assert(!s.accept(at(2, 1), false) && s.accept(at(2, 1)));
	LinkSequence wrap;
	assert(wrap.accept(at(1, UINT32_MAX)) && wrap.accept(at(1, 0)) && !wrap.accept(at(1, UINT32_MAX)));
}

static void gate_checks() {
	LinkControl idle, go; go.throttle = 50; go.buttons = LINK_ARMED;
	LinkRobotGate g;
	assert(g.accept(at(1, 1), go, 0) && !g.armed() && !g.output().throttle);	// Boot: armed alone is not enough.
	idle.throttle = 30;
	assert(g.accept(at(1, 2), idle, 10) && !g.output().throttle);	// Disarmed throttle is ignored.
	assert(g.accept(at(1, 3), go, 20) && g.armed() && g.output().throttle == 50);
	assert(!g.accept(at(1, 3), go, 200));	// A replay must not extend the deadline.
	assert(!g.accept(at(9, 1), go, 200));	// Nor may another session take over while driving.
	g.tick(319); assert(g.armed());
	g.tick(320); assert(!g.armed() && g.timed_out() && !g.output().throttle);
	assert(g.accept(at(1, 4), go, 330) && !g.armed() && g.timed_out());
	assert(g.accept(at(1, 5), idle, 340) && !g.timed_out() && g.accept(at(1, 6), go, 350) && g.armed());
	assert(g.accept(at(1, 7), go, 900) && !g.armed());	// Late packet without a tick in between.
	assert(g.accept(at(1, 8), idle, 910) && g.accept(at(2, 1), go, 920) && !g.armed());	// New session starts over.
	LinkRobotGate wrap;
	assert(wrap.accept(at(1, 1), idle, UINT32_MAX - 100) && wrap.accept(at(1, 2), go, UINT32_MAX - 99));
	wrap.tick(100); assert(wrap.armed());
	wrap.tick(200); assert(!wrap.armed());
}

static void mapping_checks() {
	assert(!link_axis(5, 100) && !link_axis(-5, 100) && link_axis(17.5f, 100) == 50 && link_axis(-17.5f, 100) == -50);
	assert(link_axis(30, 100) == 100 && link_axis(90, 100) == 100 && link_axis(90, 60) == 60 && link_axis(-90, 200) == -100);
	assert(!link_axis(NAN, 100) && !link_axis(INFINITY, 100) && link_axis(350, 100) == -20);
	LinkControl v = link_control(true, 30, -40, 0, -10);	// Right and nose down from neutral.
	assert(v.buttons == LINK_ARMED && v.steering == 100 && v.throttle == LINK_THROTTLE_CAP);
	v = link_control(true, 2, 60, 0, 0, 100); assert(v.throttle == -100 && !v.steering);
	v = link_control(false, 30, -40, 0, 0); assert(!v.buttons && !v.throttle && !v.steering);
	v = link_control(true, NAN, -40, 0, 0); assert(!v.buttons && !v.throttle);
}

static LinkPeers full() {
	LinkPeers v; v.count = LINK_MAX_PEERS;
	for (uint8_t i = 0; i < v.count; ++i) {
		v.peer[i].mac[0] = 0x24; v.peer[i].mac[5] = uint8_t(i + 1);
		v.peer[i].id = identity(i ? LinkRole::Sensor : LinkRole::Robot, i ? "SENSOR" : "ROBOT", uint8_t(i + 1));
	}
	return v;
}

static void store_checks() {
	uint8_t bytes[LINK_STORE_BYTES] = {};
	LinkPeers out, v = full();
	size_t size = link_store_encode(v, bytes);
	assert(size == LINK_STORE_BYTES && link_store_decode(bytes, size, out) && out.count == 7);
	assert(out.peer[4].mac[5] == 5 && out.peer[4].id.key[0] == 5 && !strcmp(out.peer[0].id.name, "ROBOT"));
	for (size_t i = 0; i < size; ++i) {	// Any single corrupted byte, then any wrong length.
		bytes[i] ^= 0x10; assert(!link_store_decode(bytes, size, out)); bytes[i] ^= 0x10;
		assert(!link_store_decode(bytes, i, out));
	}
	assert(out.count == 7 && !link_store_decode(nullptr, size, out));
	LinkPeers bad = v; bad.peer[1].id.role = LinkRole::Robot; assert(!link_store_encode(bad, bytes));
	bad = v; bad.peer[0].id.role = LinkRole::Sensor; assert(!link_store_encode(bad, bytes));	// Five sensors.
	bad = v; bad.peer[3].mac[5] = 1; assert(!link_store_encode(bad, bytes));	// Duplicate MAC.
	bad = v; bad.peer[0].mac[0] = 0xFF; assert(!link_store_encode(bad, bytes));	// Broadcast or multicast.
	bad = v; memset(bad.peer[0].mac, 0, LINK_MAC_BYTES); assert(!link_store_encode(bad, bytes));
	bad = v; bad.count = 8; assert(!link_store_encode(bad, bytes));
	size = link_store_encode(LinkPeers{}, bytes);
	assert(size == 3 && link_store_decode(bytes, size, out) && !out.count);
}

static void send(LinkHub &hub, uint8_t from, const LinkPacket &p, uint32_t now) {
	const uint8_t mac[LINK_MAC_BYTES] = {0x24, 0, 0, 0, 0, from};
	hub.receive(mac, p.bytes, p.size, now);
}
/** @brief Offer, accept and confirm one node. */
static void pair_node(LinkHub &hub, uint8_t from, uint8_t key, uint32_t now) {
	LinkSensors v; v.count = 1;
	hub.open(now); send(hub, from, link_pack(at(1, 1), identity(LinkRole::Sensor, "NODE", key)), now);
	hub.accept(now); assert(hub.pairing() == LinkPairing::Waiting);
	send(hub, from, link_pack(at(1, 2), v), now); assert(hub.pairing() == LinkPairing::Closed);
}

static void hub_checks() {
	LinkHub hub; LinkSensors v; v.count = 1; v.reading[0].milli = 5;
	const LinkPacket offer = link_pack(at(1, 1), identity(LinkRole::Sensor, "NODE", 7));
	send(hub, 1, offer, 0); hub.accept(0); assert(hub.pairing() == LinkPairing::Closed);	// Nothing happens unasked.
	hub.open(100);
	send(hub, 1, link_pack(at(1, 1), identity(LinkRole::Robot, "ROBOT", 7)), 100); assert(hub.pairing() == LinkPairing::Open);
	send(hub, 1, offer, 200); send(hub, 2, offer, 201);
	assert(hub.pairing() == LinkPairing::Found && hub.found().mac[5] == 1 && !hub.trusted().count);
	send(hub, 1, link_pack(at(1, 2), v), 202); assert(!hub.sensors());	// Data does not replace the user's answer.
	hub.accept(300); assert(hub.trusted().count == 1 && !hub.sensors() && !hub.save);
	send(hub, 2, link_pack(at(1, 2), v), 301); assert(!hub.sensors());
	send(hub, 1, link_pack(at(1, 3), v), 400);
	assert(hub.sensors() == 1 && hub.save && hub.live(0, 5399) && !hub.live(0, 5400) && hub.node(0).data.reading[0].milli == 5);
	v.reading[0].milli = 9; send(hub, 1, link_pack(at(1, 3), v), 500); assert(hub.node(0).data.reading[0].milli == 5);
	hub.open(1000); hub.tick(30999); assert(hub.pairing() == LinkPairing::Open && hub.seconds(30999) == 1);
	hub.tick(31000); assert(hub.pairing() == LinkPairing::Failed); hub.close(31000);
	hub.open(40000); send(hub, 1, link_pack(at(2, 1), identity(LinkRole::Sensor, "NODE", 8)), 40000); hub.accept(40000);
	assert(hub.trusted().count == 1 && hub.trusted().peer[0].id.key[0] == 8);
	hub.tick(50000); assert(hub.pairing() == LinkPairing::Failed && hub.trusted().peer[0].id.key[0] == 7);	// Old key kept.
	pair_node(hub, 1, 9, 60000); assert(hub.sensors() == 1 && hub.peers().peer[0].id.key[0] == 9);
	for (uint8_t i = 2; i <= 6; ++i) { pair_node(hub, i, i, 60000); }
	hub.open(61000); send(hub, 7, offer, 61000); assert(hub.pairing() == LinkPairing::Full && hub.sensors() == 6);
	pair_node(hub, 3, 33, 62000); assert(hub.sensors() == 6);
	hub.forget(1); assert(hub.sensors() == 5 && hub.peers().peer[1].mac[5] == 3 && hub.node(1).heard && !hub.node(5).heard);
	uint8_t bytes[LINK_STORE_BYTES]; LinkPeers out; const size_t size = link_store_encode(hub.peers(), bytes);
	assert(link_store_decode(bytes, size, out)); LinkHub again; again.load(out); assert(again.sensors() == 5 && !again.live(0, 0));
}

/** @brief Packets are counted by outcome; events keep order, conditions and only the newest 24. */
static void log_checks() {
	LinkHub hub; hub.load(full());
	LinkHeader h; h.session = 3; h.sequence = 1;
	LinkSensors v; v.count = 1;
	const LinkPacket p = link_pack(h, v);
	const uint8_t node[LINK_MAC_BYTES] = {0x24, 0, 0, 0, 0, 2}, stranger[LINK_MAC_BYTES] = {0x24, 0, 0, 0, 0, 99};
	hub.receive(node, p.bytes, p.size, 10); hub.receive(node, p.bytes, p.size, 20);
	hub.receive(stranger, p.bytes, p.size, 30); hub.receive(node, p.bytes, 1, 40);
	assert(hub.counts.taken == 1 && hub.counts.old == 1 && hub.counts.unknown == 1 && hub.counts.unreadable == 1);
	link_log::State log;
	link_log::Radio radio; radio.channel = 6;
	log.observe(radio, 100, 1); log.observe(radio, 200, 1);
	assert(log.count == 1 && log.event(0).kind == link_log::Kind::Channel && log.event(0).at == 100 && log.event(0).radio.channel == 6);
	radio.wifi = 3; radio.obd = 1; log.observe(radio, 300, 2);
	assert(log.count == 3 && log.event(1).kind == link_log::Kind::Wifi && log.event(2).kind == link_log::Kind::Obd);
	for (uint8_t i = 0; i < 30; ++i) { log.add(link_log::Kind::Lost, 1000u + i, 2, 1); }
	assert(log.count == 24 && log.event(0).at == 1006 && log.event(23).at == 1029 && log.event(23).node == 1);
}

int main() {
	control_checks(); telemetry_checks(); pair_checks(); sequence_checks();
	gate_checks(); mapping_checks(); store_checks(); hub_checks(); log_checks();
	std::cout << "link: ok\n";
}

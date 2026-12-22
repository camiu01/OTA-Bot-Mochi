/**
 * @file link_protocol.h
 * @brief ESP-NOW wire format v1 and robot stop rules, shared with peer sketches; no Arduino headers.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

constexpr uint8_t LINK_MAGIC = 0x4D, LINK_VERSION = 1, LINK_HEADER_BYTES = 10;
constexpr uint8_t LINK_NAME_BYTES = 12, LINK_KEY_BYTES = 16, LINK_MAX_READINGS = 8;
constexpr uint8_t LINK_PAIR_BYTES = 1 + LINK_NAME_BYTES + LINK_KEY_BYTES;
constexpr uint8_t LINK_MAX_BYTES = LINK_HEADER_BYTES + 1 + LINK_MAX_READINGS * 5;	/**< Largest packet: eight readings. */
constexpr uint32_t LINK_STOP_MS = 300;	/**< Robot stops after this long without a valid CONTROL. */
constexpr uint32_t LINK_STALE_MS = 5000;	/**< A silent sensor is shown as stale. */
constexpr uint16_t LINK_NO_VALUE = 0xFFFF;	/**< Battery or distance not available. */
constexpr int32_t LINK_NO_READING = INT32_MIN;	/**< Sensor fitted, but its value is not available now. */
constexpr uint8_t LINK_MAX_CHANNEL = 14;
constexpr float LINK_DEAD_DEG = 5, LINK_FULL_DEG = 30;	/**< Tilt from neutral: no output, full output. */
constexpr uint8_t LINK_THROTTLE_CAP = 60;	/**< Default throttle limit in percent. */

enum class LinkType : uint8_t { Hello = 1, Control, Robot, Sensors, Pair };
enum class LinkRole : uint8_t { Robot = 1, Sensor };
/** @brief Reading kinds; the receiver shows unknown ones as Generic. */
enum class LinkKind : uint8_t { Generic, Temperature, Humidity, Pressure, Distance, Voltage };
enum LinkButton : uint8_t { LINK_ARMED = 1, LINK_HORN = 2, LINK_LIGHT = 4 };
enum LinkRobotState : uint8_t { LINK_ROBOT_ARMED = 1, LINK_ROBOT_TIMEOUT = 2, LINK_ROBOT_LOW_BATTERY = 4 };

struct LinkHeader {
	LinkType type = LinkType::Hello;
	uint16_t session = 0;	/**< Random at each link start. */
	uint32_t sequence = 0;	/**< Increases within a session. */
	uint8_t channel = 0;	/**< Sender Wi-Fi channel, 0 if unknown: a close sender is also heard on wrong channels. */
};
struct LinkControl { int8_t throttle = 0, steering = 0; uint8_t buttons = 0; };	/**< Percent, + forward and right. */
struct LinkRobot { uint16_t battery_mv = LINK_NO_VALUE, distance_mm = LINK_NO_VALUE; int8_t rssi = 0; uint8_t state = 0; };
struct LinkReading { LinkKind kind = LinkKind::Generic; int32_t milli = 0; };	/**< Value x 1000. */
struct LinkSensors { uint8_t count = 0; LinkReading reading[LINK_MAX_READINGS]; };
struct LinkPair { LinkRole role = LinkRole::Robot; char name[LINK_NAME_BYTES + 1] = {}; uint8_t key[LINK_KEY_BYTES] = {}; };
struct LinkPacket { uint8_t bytes[LINK_MAX_BYTES] = {}; uint8_t size = 0; };	/**< Size 0 means the content was rejected. */

namespace link_detail {
/** @brief Append little-endian bytes. @param p Packet. @param value Value. @param bytes Width. */
inline void put(LinkPacket &p, uint32_t value, uint8_t bytes) {
	for (uint8_t i = 0; i < bytes; ++i) { p.bytes[p.size++] = uint8_t(value >> (8 * i)); }
}
/** @brief Read a little-endian value. @param at First byte. @param bytes Width. @return Value. */
inline uint32_t get(const uint8_t *at, uint8_t bytes) {
	uint32_t value = 0;
	for (uint8_t i = 0; i < bytes; ++i) { value |= uint32_t(at[i]) << (8 * i); }
	return value;
}
/** @brief Reinterpret two's complement without implementation-defined narrowing. */
inline int32_t get_signed(const uint8_t *at, uint8_t bytes) {
	const uint32_t value = get(at, bytes), sign = uint32_t(1) << (8 * bytes - 1);
	return value & sign ? -int32_t(~value & (sign - 1)) - 1 : int32_t(value);
}
/** @brief Start a packet. @param type Packet type. @param h Session and sequence; its type is ignored. */
inline LinkPacket begin(LinkType type, const LinkHeader &h) {
	LinkPacket p;
	put(p, LINK_MAGIC, 1); put(p, LINK_VERSION, 1); put(p, uint8_t(type), 1); put(p, h.channel, 1);
	put(p, h.session, 2); put(p, h.sequence, 4);
	return p;
}
/** @brief Throttle and steering must stay within +/-100 percent. */
inline bool percent(int32_t value) { return value >= -100 && value <= 100; }
}

/** @brief Check a peer identity: known role, printable name padded with zeros, non-zero key. @param v Identity. @return Valid. */
inline bool link_pair_valid(const LinkPair &v) {
	if (v.role != LinkRole::Robot && v.role != LinkRole::Sensor) { return false; }
	if (!v.name[0] || v.name[LINK_NAME_BYTES]) { return false; }
	bool ended = false;
	for (uint8_t i = 0; i < LINK_NAME_BYTES; ++i) {
		const char c = v.name[i];
		if (!c) { ended = true; } else if (ended || c < ' ' || c > '~') { return false; }
	}
	uint8_t any = 0;
	for (uint8_t b : v.key) { any |= b; }
	return any != 0;
}
/** @brief Write a peer identity in LINK_PAIR_BYTES bytes. @param v Valid identity. @param out Destination. */
inline void link_pair_write(const LinkPair &v, uint8_t *out) {
	out[0] = uint8_t(v.role);
	memcpy(out + 1, v.name, LINK_NAME_BYTES); memcpy(out + 1 + LINK_NAME_BYTES, v.key, LINK_KEY_BYTES);
}
/** @brief Read a peer identity. @param in LINK_PAIR_BYTES bytes. @param v Unchanged on failure. @return Valid. */
inline bool link_pair_read(const uint8_t *in, LinkPair &v) {
	LinkPair next;
	next.role = LinkRole(in[0]);
	memcpy(next.name, in + 1, LINK_NAME_BYTES); memcpy(next.key, in + 1 + LINK_NAME_BYTES, LINK_KEY_BYTES);
	if (!link_pair_valid(next)) { return false; }
	v = next; return true;
}

/** @brief Encode HELLO. @param h Session and sequence. @return Packet. */
inline LinkPacket link_pack(const LinkHeader &h) { return link_detail::begin(LinkType::Hello, h); }
/** @brief Encode CONTROL. @param h Session and sequence. @param v Command. @return Packet, empty if out of range. */
inline LinkPacket link_pack(const LinkHeader &h, const LinkControl &v) {
	if (!link_detail::percent(v.throttle) || !link_detail::percent(v.steering)) { return LinkPacket{}; }
	LinkPacket p = link_detail::begin(LinkType::Control, h);
	link_detail::put(p, uint8_t(v.throttle), 1); link_detail::put(p, uint8_t(v.steering), 1); link_detail::put(p, v.buttons, 1);
	return p;
}
/** @brief Encode ROBOT telemetry. @param h Session and sequence. @param v Telemetry. @return Packet. */
inline LinkPacket link_pack(const LinkHeader &h, const LinkRobot &v) {
	LinkPacket p = link_detail::begin(LinkType::Robot, h);
	link_detail::put(p, v.battery_mv, 2); link_detail::put(p, v.distance_mm, 2);
	link_detail::put(p, uint8_t(v.rssi), 1); link_detail::put(p, v.state, 1);
	return p;
}
/** @brief Encode SENSORS. @param h Session and sequence. @param v One to eight readings. @return Packet, empty if the count is wrong. */
inline LinkPacket link_pack(const LinkHeader &h, const LinkSensors &v) {
	if (!v.count || v.count > LINK_MAX_READINGS) { return LinkPacket{}; }
	LinkPacket p = link_detail::begin(LinkType::Sensors, h);
	link_detail::put(p, v.count, 1);
	for (uint8_t i = 0; i < v.count; ++i) {
		link_detail::put(p, uint8_t(v.reading[i].kind), 1); link_detail::put(p, uint32_t(v.reading[i].milli), 4);
	}
	return p;
}
/** @brief Encode PAIR. @param h Session and sequence. @param v Identity and key. @return Packet, empty if invalid. */
inline LinkPacket link_pack(const LinkHeader &h, const LinkPair &v) {
	if (!link_pair_valid(v)) { return LinkPacket{}; }
	LinkPacket p = link_detail::begin(LinkType::Pair, h);
	link_pair_write(v, p.bytes + p.size); p.size = uint8_t(p.size + LINK_PAIR_BYTES);
	return p;
}

/** @brief Check magic, version, type and exact length. @param in Bytes. @param size Length. @param h Unchanged on failure. @return Accepted. */
inline bool link_open(const uint8_t *in, size_t size, LinkHeader &h) {
	if (!in || size < LINK_HEADER_BYTES || in[0] != LINK_MAGIC || in[1] != LINK_VERSION || in[3] > LINK_MAX_CHANNEL) { return false; }
	size_t payload = 0;
	switch (LinkType(in[2])) {
		case LinkType::Hello: break;
		case LinkType::Control: payload = 3; break;
		case LinkType::Robot: payload = 6; break;
		case LinkType::Pair: payload = LINK_PAIR_BYTES; break;
		case LinkType::Sensors:
			if (size == LINK_HEADER_BYTES || !in[LINK_HEADER_BYTES] || in[LINK_HEADER_BYTES] > LINK_MAX_READINGS) { return false; }
			payload = 1 + size_t(in[LINK_HEADER_BYTES]) * 5; break;
		default: return false;
	}
	if (size != LINK_HEADER_BYTES + payload) { return false; }
	h.type = LinkType(in[2]); h.session = uint16_t(link_detail::get(in + 4, 2)); h.sequence = link_detail::get(in + 6, 4);
	h.channel = in[3];
	return true;
}
/** @brief Decode CONTROL. @param in Bytes. @param size Length. @param h Header. @param v Unchanged on failure. @return Accepted. */
inline bool link_read(const uint8_t *in, size_t size, LinkHeader &h, LinkControl &v) {
	LinkHeader next;
	if (!link_open(in, size, next) || next.type != LinkType::Control) { return false; }
	const uint8_t *at = in + LINK_HEADER_BYTES;
	const int32_t throttle = link_detail::get_signed(at, 1), steering = link_detail::get_signed(at + 1, 1);
	if (!link_detail::percent(throttle) || !link_detail::percent(steering)) { return false; }
	h = next; v.throttle = int8_t(throttle); v.steering = int8_t(steering); v.buttons = at[2];
	return true;
}
/** @brief Decode ROBOT telemetry. @param in Bytes. @param size Length. @param h Header. @param v Unchanged on failure. @return Accepted. */
inline bool link_read(const uint8_t *in, size_t size, LinkHeader &h, LinkRobot &v) {
	LinkHeader next;
	if (!link_open(in, size, next) || next.type != LinkType::Robot) { return false; }
	const uint8_t *at = in + LINK_HEADER_BYTES;
	h = next; v.battery_mv = uint16_t(link_detail::get(at, 2)); v.distance_mm = uint16_t(link_detail::get(at + 2, 2));
	v.rssi = int8_t(link_detail::get_signed(at + 4, 1)); v.state = at[5];
	return true;
}
/** @brief Decode SENSORS. @param in Bytes. @param size Length. @param h Header. @param v Unchanged on failure. @return Accepted. */
inline bool link_read(const uint8_t *in, size_t size, LinkHeader &h, LinkSensors &v) {
	LinkHeader next;
	if (!link_open(in, size, next) || next.type != LinkType::Sensors) { return false; }
	h = next; v = LinkSensors{}; v.count = in[LINK_HEADER_BYTES];
	for (uint8_t i = 0; i < v.count; ++i) {
		const uint8_t *at = in + LINK_HEADER_BYTES + 1 + i * 5;
		v.reading[i].kind = at[0] <= uint8_t(LinkKind::Voltage) ? LinkKind(at[0]) : LinkKind::Generic;
		v.reading[i].milli = link_detail::get_signed(at + 1, 4);
	}
	return true;
}
/** @brief Decode PAIR. @param in Bytes. @param size Length. @param h Header. @param v Unchanged on failure. @return Accepted. */
inline bool link_read(const uint8_t *in, size_t size, LinkHeader &h, LinkPair &v) {
	LinkHeader next;
	if (!link_open(in, size, next) || next.type != LinkType::Pair || !link_pair_read(in + LINK_HEADER_BYTES, v)) { return false; }
	h = next; return true;
}
/** @brief Has a peer been silent too long? @param now Time. @param last Last packet time. @return Stale. */
inline bool link_stale(uint32_t now, uint32_t last) { return uint32_t(now - last) >= LINK_STALE_MS; }

/** @brief Drops repeated and late packets from one peer. */
struct LinkSequence {
	bool started = false;
	uint16_t session = 0;
	uint32_t last = 0;
	/** @brief Accept only newer packets. @param h Header. @param allow_new May the sender start another session now? @return Fresh. */
	bool accept(const LinkHeader &h, bool allow_new = true) {
		if (started && h.session == session) {
			const uint32_t ahead = h.sequence - last;	// Unsigned, so the counter may wrap.
			if (!ahead || ahead >= 0x80000000u) { return false; }
		} else if (started && !allow_new) { return false; }
		started = true; session = h.session; last = h.sequence;
		return true;
	}
};

/** @brief Robot-side gate: drives only while armed by fresh packets. Call tick() from a timer, not from the Wi-Fi task. */
class LinkRobotGate {
	LinkSequence order;
	LinkControl command;
	bool ready = false, on = false, late = false;	/**< Disarmed packet seen; driving; stopped by timeout. */
	uint32_t last = 0;

public:
	/** @brief Stop when packets are late; a disarmed packet is then required again. @param now Time. */
	void tick(uint32_t now) {
		if (on && uint32_t(now - last) >= LINK_STOP_MS) { on = ready = false; late = true; }
	}
	/** @brief Apply one decoded packet. @param h Header. @param v Command. @param now Time. @return Used. */
	bool accept(const LinkHeader &h, const LinkControl &v, uint32_t now) {
		tick(now);
		const bool fresh_session = !order.started || h.session != order.session;
		if (!order.accept(h, !on)) { return false; }
		if (fresh_session) { ready = false; }
		if (!(v.buttons & LINK_ARMED)) { ready = true; on = late = false; }
		else if (ready) { on = true; }
		command = v; last = now;
		return true;
	}
	/** @brief Is the robot allowed to move? */
	bool armed() const { return on; }
	/** @brief Did the last stop come from missing packets? */
	bool timed_out() const { return late; }
	/** @brief Motor command. @return Zero throttle and steering unless armed. */
	LinkControl output() const { return on ? command : LinkControl{}; }
};

/** @brief Map tilt to percent with a dead zone. @param degrees Tilt from neutral. @param cap Largest output, 0-100. @return -cap to cap; 0 for invalid input. */
inline int8_t link_axis(float degrees, uint8_t cap) {
	if (!isfinite(degrees)) { return 0; }
	degrees = remainderf(degrees, 360);	// Neutral and reading may sit on opposite sides of +/-180.
	const float size = fabsf(degrees);
	if (size <= LINK_DEAD_DEG) { return 0; }
	const float limit = cap > 100 ? 100 : cap;
	float value = (size - LINK_DEAD_DEG) * 100 / (LINK_FULL_DEG - LINK_DEAD_DEG);
	value = value > limit ? limit : value;
	return int8_t(lroundf(degrees < 0 ? -value : value));
}
/** @brief Build a command from DriveMeter angles; released or invalid input disarms. @param held Finger on the drive area.
 * @param roll Degrees, + right. @param pitch Degrees, + nose up. @param roll0 Neutral roll. @param pitch0 Neutral pitch.
 * @param cap Throttle limit in percent. @return Command. */
inline LinkControl link_control(bool held, float roll, float pitch, float roll0, float pitch0, uint8_t cap = LINK_THROTTLE_CAP) {
	LinkControl v;
	if (!held || !isfinite(roll) || !isfinite(pitch) || !isfinite(roll0) || !isfinite(pitch0)) { return v; }
	v.buttons = LINK_ARMED;
	v.throttle = link_axis(pitch0 - pitch, cap); v.steering = link_axis(roll - roll0, 100);
	return v;
}

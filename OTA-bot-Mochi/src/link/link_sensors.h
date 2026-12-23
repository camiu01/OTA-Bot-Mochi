/**
 * @file link_sensors.h
 * @brief Paired sensor nodes, their latest readings and the pairing steps; no radio, no Arduino headers.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "link_store.h"

constexpr uint32_t LINK_PAIR_MS = 30000;	/**< Pairing window. */
constexpr uint32_t LINK_CONFIRM_MS = 10000;	/**< Time for the first encrypted packet after the user accepts. */

/** @brief Pairing step. Found waits for the user; Waiting answers the node until it sends an encrypted packet. */
enum class LinkPairing : uint8_t { Closed, Open, Found, Waiting, Failed, Full };
/** @brief Packets by outcome, for the USB report. */
struct LinkCounts { uint32_t taken = 0, unknown = 0, unreadable = 0, old = 0; };
struct LinkNode { LinkSensors data; LinkSequence order; uint32_t seen = 0; bool heard = false; };

/** @brief Main-task state shared by the radio and the SENSORS page. */
class LinkHub {
	LinkPeers list;
	LinkNode nodes[LINK_MAX_PEERS];
	LinkPeer candidate;
	LinkPairing step = LinkPairing::Closed;
	uint32_t since = 0;

	/** @brief Find a peer. @param mac Address. @return Index, or -1. */
	int8_t find(const uint8_t *mac) const {
		for (uint8_t i = 0; i < list.count; ++i) { if (!memcmp(list.peer[i].mac, mac, LINK_MAC_BYTES)) { return int8_t(i); } }
		return -1;
	}
	/** @brief Change the pairing step; the radio must then refresh its keys. */
	void enter(LinkPairing next, uint32_t now) { step = next; since = now; ++keys; ++revision; }
	/** @brief Remember a pairing offer. @param mac Sender. @param id Offered identity. @param now Time. */
	void offered(const uint8_t *mac, const LinkPair &id, uint32_t now) {
		if (id.role != LinkRole::Sensor || (mac[0] & 1)) { return; }
		if (step == LinkPairing::Found) {	// The first node stays on screen; it may only refresh its key.
			if (!memcmp(candidate.mac, mac, LINK_MAC_BYTES)) { candidate.id = id; }
			return;
		}
		if (step != LinkPairing::Open) { return; }
		if (find(mac) < 0 && sensors() >= LINK_MAX_SENSORS) { enter(LinkPairing::Full, now); return; }
		memcpy(candidate.mac, mac, LINK_MAC_BYTES); candidate.id = id;
		enter(LinkPairing::Found, now);
	}
	/** @brief Keep the accepted node, replacing its old key if it was known. @param now Time. @return Index. */
	int8_t confirm(uint32_t now) {
		int8_t at = find(candidate.mac);
		if (at < 0) { at = int8_t(list.count++); }
		list.peer[at] = candidate; nodes[at] = LinkNode{};
		enter(LinkPairing::Closed, now); save = true;
		return at;
	}

public:
	LinkCounts counts;
	uint32_t revision = 0;	/**< Changes whenever the page must be drawn again. */
	uint32_t keys = 0;	/**< Changes whenever trusted() may differ. */
	bool save = false;	/**< Peers changed and must be stored. */
	bool radio = true;	/**< False when the radio could not start. */

	/** @brief Load the stored peers. @param v Valid peers. */
	void load(const LinkPeers &v) { list = v; for (LinkNode &n : nodes) { n = LinkNode{}; } ++keys; ++revision; }
	/** @brief Paired peers; they contain keys. */
	const LinkPeers &peers() const { return list; }
	/** @brief Latest data of a peer. @param i Index in peers(). */
	const LinkNode &node(uint8_t i) const { return nodes[i]; }
	/** @brief Current pairing step. */
	LinkPairing pairing() const { return step; }
	/** @brief Node waiting for the user's answer. */
	const LinkPeer &found() const { return candidate; }
	/** @brief Number of paired sensors, without the robot. */
	uint8_t sensors() const {
		uint8_t count = 0;
		for (uint8_t i = 0; i < list.count; ++i) { count = uint8_t(count + (list.peer[i].id.role == LinkRole::Sensor)); }
		return count;
	}
	/** @brief Peers whose key the radio must use now, including an accepted candidate. @return Peers. */
	LinkPeers trusted() const {
		LinkPeers v = list;
		if (step != LinkPairing::Waiting) { return v; }
		const int8_t at = find(candidate.mac);
		if (at >= 0) { v.peer[at] = candidate; }
		else if (v.count < LINK_MAX_PEERS) { v.peer[v.count++] = candidate; }
		return v;
	}
	/** @brief Is this peer sending? @param i Index. @param now Time. @return Recent packet received. */
	bool live(uint8_t i, uint32_t now) const { return nodes[i].heard && !link_stale(now, nodes[i].seen); }

	/** @brief Start looking for a node. @param now Time. */
	void open(uint32_t now) { enter(LinkPairing::Open, now); }
	/** @brief Leave pairing without changes. @param now Time. */
	void close(uint32_t now) { if (step != LinkPairing::Closed) { enter(LinkPairing::Closed, now); } }
	/** @brief The user confirmed the node on screen. @param now Time. */
	void accept(uint32_t now) { if (step == LinkPairing::Found) { enter(LinkPairing::Waiting, now); } }
	/** @brief Remove a peer and its key. @param i Index. */
	void forget(uint8_t i) {
		if (i >= list.count) { return; }
		for (uint8_t j = i; j + 1 < list.count; ++j) { list.peer[j] = list.peer[j + 1]; nodes[j] = nodes[j + 1]; }
		list.peer[--list.count] = LinkPeer{}; nodes[list.count] = LinkNode{};
		save = true; ++keys; ++revision;
	}
	/** @brief Expire the pairing steps. @param now Time. */
	void tick(uint32_t now) {
		const uint32_t limit = step == LinkPairing::Waiting ? LINK_CONFIRM_MS : LINK_PAIR_MS;
		if (step == LinkPairing::Closed || uint32_t(now - since) < limit) { return; }
		enter(step == LinkPairing::Failed || step == LinkPairing::Full ? LinkPairing::Closed : LinkPairing::Failed, now);
	}
	/** @brief Whole seconds left in this step. @param now Time. @return Seconds. */
	uint8_t seconds(uint32_t now) const {
		const uint32_t gone = now - since;
		return gone >= LINK_PAIR_MS ? 0 : uint8_t((LINK_PAIR_MS - gone + 999) / 1000);
	}
	/** @brief Apply one received packet. @param mac Sender. @param in Bytes. @param size Length. @param now Time. */
	void receive(const uint8_t *mac, const uint8_t *in, size_t size, uint32_t now) {
		LinkHeader h; LinkPair id; LinkSensors v;
		if (link_read(in, size, h, id)) { offered(mac, id, now); return; }
		if (!link_read(in, size, h, v)) { ++counts.unreadable; return; }
		int8_t at = find(mac);
		if (step == LinkPairing::Waiting && !memcmp(mac, candidate.mac, LINK_MAC_BYTES)) { at = confirm(now); }
		if (at < 0 || list.peer[at].id.role != LinkRole::Sensor) { ++counts.unknown; return; }
		if (!nodes[at].order.accept(h)) { ++counts.old; return; }
		++counts.taken;
		nodes[at].data = v; nodes[at].seen = now; nodes[at].heard = true; ++revision;
	}
};

/** @brief Shared hub; use it only from the main loop. */
inline LinkHub &link_hub() { static LinkHub hub; return hub; }
/** @brief True while the SENSORS page needs the radio. */
inline bool link_wanted = false;

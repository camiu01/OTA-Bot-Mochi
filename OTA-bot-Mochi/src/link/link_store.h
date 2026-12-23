/**
 * @file link_store.h
 * @brief Versioned record of paired ESP-NOW peers. It contains keys: never log it or return it from an API.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "link_protocol.h"

constexpr uint8_t LINK_MAX_SENSORS = 6, LINK_MAX_PEERS = LINK_MAX_SENSORS + 1, LINK_MAC_BYTES = 6;	/**< ESP-NOW encrypts seven peers. */
constexpr uint8_t LINK_PEER_BYTES = LINK_MAC_BYTES + LINK_PAIR_BYTES;
constexpr uint8_t LINK_STORE_BYTES = 3 + LINK_MAX_PEERS * LINK_PEER_BYTES;	/**< Version, count, peers, checksum. */

struct LinkPeer { uint8_t mac[LINK_MAC_BYTES] = {}; LinkPair id; };
struct LinkPeers { uint8_t count = 0; LinkPeer peer[LINK_MAX_PEERS]; };

/** @brief Check limits (one robot, six sensors), unicast non-zero MACs and duplicates. @param v Peers. @return Valid. */
inline bool link_peers_valid(const LinkPeers &v) {
	if (v.count > LINK_MAX_PEERS) { return false; }
	uint8_t robots = 0;
	for (uint8_t i = 0; i < v.count; ++i) {
		const LinkPeer &p = v.peer[i];
		uint8_t any = 0;
		for (uint8_t b : p.mac) { any |= b; }
		if (!any || (p.mac[0] & 1) || !link_pair_valid(p.id)) { return false; }
		robots = uint8_t(robots + (p.id.role == LinkRole::Robot));
		for (uint8_t j = 0; j < i; ++j) { if (!memcmp(p.mac, v.peer[j].mac, LINK_MAC_BYTES)) { return false; } }
	}
	return robots <= 1 && v.count - robots <= LINK_MAX_SENSORS;
}
/** @brief Checksum of a record body. @param bytes Record. @param size Bytes covered. @return Checksum. */
inline uint8_t link_store_checksum(const uint8_t *bytes, size_t size) {
	uint8_t sum = 0xA5;
	for (size_t i = 0; i < size; ++i) { sum ^= bytes[i]; }
	return sum;
}
/** @brief Encode the peers. @param v Peers. @param out Destination. @return Bytes used, 0 if invalid. */
inline size_t link_store_encode(const LinkPeers &v, uint8_t (&out)[LINK_STORE_BYTES]) {
	if (!link_peers_valid(v)) { return 0; }
	size_t size = 0;
	out[size++] = 1; out[size++] = v.count;
	for (uint8_t i = 0; i < v.count; ++i) {
		memcpy(out + size, v.peer[i].mac, LINK_MAC_BYTES);
		link_pair_write(v.peer[i].id, out + size + LINK_MAC_BYTES);
		size += LINK_PEER_BYTES;
	}
	out[size] = link_store_checksum(out, size);
	return size + 1;
}
/** @brief Decode an exact-size record. @param bytes Record. @param size Length. @param v Unchanged on failure. @return Valid. */
inline bool link_store_decode(const uint8_t *bytes, size_t size, LinkPeers &v) {
	if (!bytes || size < 3 || bytes[0] != 1 || bytes[1] > LINK_MAX_PEERS ||
		size != 3 + size_t(bytes[1]) * LINK_PEER_BYTES || bytes[size - 1] != link_store_checksum(bytes, size - 1)) { return false; }
	LinkPeers next;
	next.count = bytes[1];
	for (uint8_t i = 0; i < next.count; ++i) {
		const uint8_t *at = bytes + 2 + i * LINK_PEER_BYTES;
		memcpy(next.peer[i].mac, at, LINK_MAC_BYTES);
		if (!link_pair_read(at + LINK_MAC_BYTES, next.peer[i].id)) { return false; }
	}
	if (!link_peers_valid(next)) { return false; }
	v = next; return true;
}

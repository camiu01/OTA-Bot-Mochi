/**
 * @file link_report.h
 * @brief USB report of the sensor radio; prints no address or key.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "link_log.h"
#include "link_sensors.h"
#include <Arduino.h>

/** @brief Print the counters, each node's age and the recent events. @param now Time. */
inline void link_report(uint32_t now) {
	const link_log::State &log = link_log::state();
	const LinkHub &hub = link_hub();
	const LinkCounts &c = hub.counts;
	Serial.printf("link: t=%lu radio=%s wanted=%s channel=%u wifi=%u obd=%u rssi=%d\n", (unsigned long)now,
		log.running ? "on" : "off", link_wanted ? "yes" : "no", log.radio.channel, log.radio.wifi, log.radio.obd, int(log.rssi.load()));
	Serial.printf("link-packets: heard=%lu taken=%lu unknown=%lu unreadable=%lu old=%lu full=%lu hello=%lu hello-failed=%lu error=%d\n",
		(unsigned long)log.heard.load(), (unsigned long)c.taken, (unsigned long)c.unknown, (unsigned long)c.unreadable,
		(unsigned long)c.old, (unsigned long)log.full.load(), (unsigned long)log.hello, (unsigned long)log.hello_failed, log.hello_error);
	for (uint8_t i = 0; i < hub.peers().count; ++i) {
		const LinkNode &n = hub.node(i);
		Serial.printf("link-node %u: %s readings=%u age=%ld\n", unsigned(i + 1), hub.live(i, now) ? "live" : "silent",
			unsigned(n.data.count), n.heard ? long(now - n.seen) : -1L);
	}
	for (uint8_t i = 0; i < log.count; ++i) {
		const link_log::Event &e = log.event(i);
		Serial.printf("link-event t=%lu %s node=%u channel=%u wifi=%u obd=%u rssi=%d heard=%lu taken=%lu\n", (unsigned long)e.at,
			link_log::name(e.kind), e.node, e.radio.channel, e.radio.wifi, e.radio.obd, int(e.radio.rssi),
			(unsigned long)e.heard, (unsigned long)e.taken);
	}
}

/**
 * @file feed_log_test.cpp
 * @brief Verify track history, per-app alert counts, muting, distance parsing and route legs.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/ui/feed_log.h"
#include <cassert>

using namespace feed_log;

/** @brief Exercise the feed logs without drawing. @return Success. */
int main() {
	MusicLog music;
	assert(!music.add("", "x", 1) && music.add("A", "1", 1) && !music.add("A", "1", 2) && music.add("B", "2", 3));
	assert(music.count == 2 && music.items[0].title == "B" && music.changes == 2);
	for (int i = 0; i < 10; ++i) { music.add(String(i), "", 4); }
	assert(music.count == MusicLog::CAPACITY && music.items[0].title == "9");

	AlertLog alerts;
	assert(!alerts.new_day(10) && alerts.add("Mail") && alerts.add("Mail") && alerts.add("Chat"));
	assert(alerts.total == 3 && alerts.app_count == 2 && alerts.counts[0] == 2 && alerts.peak() == 2 && alerts.unread == 3);
	assert(alerts.toggle_mute("Chat") && !alerts.add("Chat") && alerts.unread == 3 && alerts.counts[1] == 2);
	assert(!alerts.toggle_mute("Chat") && !alerts.is_muted("Chat") && !alerts.toggle_mute(""));
	for (int i = 0; i < 8; ++i) { alerts.toggle_mute(String("app") + String(i)); }
	assert(alerts.muted_count == AlertLog::MUTED && !alerts.is_muted("app0") && alerts.is_muted("app7"));
	alerts.unmute(0); assert(alerts.muted_count == AlertLog::MUTED - 1 && !alerts.is_muted("app2"));
	assert(alerts.new_day(11) && alerts.total == 0 && alerts.app_count == 0 && alerts.muted_count == 5);

	assert(parse_meters("350 m") == 350 && parse_meters("1.2 km") == 1200 && parse_meters("0,5km") == 500);
	assert(parse_meters("1 mi") == 1609 && parse_meters("800 ft") == 244 && parse_meters("Via Roma") == -1);
	assert(parse_meters("120") == 120);

	RouteTrip trip;
	trip.update(true, "400 m", "left", "14:30", "2 km", 1000);
	assert(trip.active && trip.progress() == 0);
	trip.update(true, "100 m", "left", "14:30", "2 km", 2000);
	assert(trip.progress() == 750 && trip.legs == 0);
	trip.update(true, "1 km", "right", "14:31", "1 km", 3000);
	assert(trip.legs == 1 && trip.progress() == 0);
	trip.update(false, "", "", "", "", 30000);
	assert(!trip.arrived(30000));	// shorter than a minute: no arrival card
	trip.update(true, "1 km", "a", "", "", 40000);
	trip.update(false, "", "", "", "", 160000);
	assert(trip.arrived(160000) && trip.minutes(170000) == 2 && !trip.arrived(160000 + RouteTrip::ARRIVAL_MS));
	return 0;
}

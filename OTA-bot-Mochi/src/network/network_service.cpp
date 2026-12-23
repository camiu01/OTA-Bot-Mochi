/**
 * @file network_service.cpp
 * @brief Reconnect and refresh without blocking rendering, or changing hardware/OTA layout.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "network_service.h"
#include "../update/ntp_sync.h"
#include "../ui/ui_state.h"
#include "../update/release_check.h"
#include "../diagnostics/error_log.h"
#include <WiFi.h>
#include <string.h>

namespace {
bool initialized = false, portal_ap = false, portal_open = false;
bool link_active = false;	/**< ESP-NOW owns the channel. */
bool online = false, associating = false, worker_ready = false, worker_busy = false;
bool ntp_tried = false, weather_tried = false, release_tried = false, changed = false;
uint32_t seen_revision = 0, changed_at = 0, attempt_at = 0, ntp_at = 0, weather_at = 0, release_at = 0;
const char *status = "unconfigured", *weather_status = "idle", *search_status = "idle";
WeatherReply locations;
constexpr uint32_t CONNECT_MS = 20000, RECONNECT_MS = 60000, RECONNECT_MAX_MS = 900000;
uint8_t misses = 0;	/**< Failed attempts in a row; each one doubles the wait, saving the radio when away from home. */
/** @brief Wait before the next attempt: 1, 2, 4, 8 then 15 minutes. @return Milliseconds. */
uint32_t reconnect_ms() {
	const uint8_t shift = misses > 1 ? (misses - 1 < 4 ? misses - 1 : 4) : 0;
	const uint32_t ms = RECONNECT_MS << shift;
	return ms < RECONNECT_MAX_MS ? ms : RECONNECT_MAX_MS;
}
/** @brief Start one station attempt, preserving only an explicitly opened maintenance AP. */
void connect(uint32_t now) {
	attempt_at = now; associating = false; online = false;
	WiFi.persistent(false); WiFi.setAutoReconnect(false);
	if (!WiFi.mode(portal_ap ? WIFI_AP_STA : WIFI_STA)) { status = "wifi_failed"; return; }
	const auto &config = network_config();
	WiFi.begin(config.ssid, config.password);
	associating = true; status = "connecting";
}
/** @brief Apply saved changes after allowing the HTTP save response to leave the socket. */
void configure(uint32_t now) {
	ntp_sync_stop(); WiFi.disconnect(false, true);
	ui_network_weather_clear();
	seen_revision = network_config_revision(); changed = false;
	online = associating = ntp_tried = weather_tried = false; misses = 0;
	weather_status = search_status = "idle"; locations = WeatherReply{};
	if (network_config().enabled) { connect(now); }
	else {
		status = network_config_exists() ? "disabled" : "unconfigured";
		if (!portal_ap && !link_active) { WiFi.mode(WIFI_OFF); }
	}
}
/** @brief Publish a release-check reply; failures are logged and retried after an hour. */
void released(const WeatherReply &reply, uint32_t now) {
	auto &state = release_check::state();
	if (!reply.ok) {
		state.status = release_check::Status::Failed;
		error_log::add(error_log::Code::UpdateCheckFailed, now);
		return;
	}
	memcpy(state.tag, reply.tag, sizeof(state.tag));
	state.tag[sizeof(state.tag) - 1] = 0;
	state.status = release_check::newer(state.tag, OTABOT_FIRMWARE_VERSION)
		? release_check::Status::Available : release_check::Status::Current;
}
/** @brief Ignore old-generation replies after any configuration change. */
void completed(uint32_t now) {
	WeatherReply reply;
	if (!weather_worker_take(reply)) { return; }
	worker_busy = false;
	if (reply.release) { released(reply, now); return; }
	if (reply.revision != network_config_revision()) { return; }
	if (reply.search) {
		locations = reply; search_status = reply.ok ? (reply.count ? "ready" : "empty") : "failed";
	} else {
		weather_status = reply.ok ? "ready" : "failed";
		if (!reply.ok) { error_log::add(error_log::Code::WeatherFailed, now); }
		if (reply.ok && network_config().weather) {
			ui_network_weather(reply.days, network_config().city, reply.time, now);
		}
	}
}
/** @brief A single queue slot and generation number bound worker ownership. */
bool submit(WeatherJob job) {
	job.revision = network_config_revision();
	if (!worker_ready || worker_busy || !weather_worker_submit(job)) { return false; }
	worker_busy = true; return true;
}
/** @brief Dispatch one automatic time attempt, then weather when its interval expires. */
void automatic(uint32_t now) {
	const auto &config = network_config();
	bool synced = strcmp(ntp_sync_status(), "synced") == 0;
	if (!ntp_sync_busy() && (!ntp_tried || uint32_t(now - ntp_at) >= (synced ? 21600000u : 300000u))) {
		network_sync_now(now);
	}
	if (config.weather && !ntp_sync_busy() && !worker_busy &&
		(!weather_tried || uint32_t(now - weather_at) >= (strcmp(weather_status, "ready") == 0 ? 900000u : 300000u))) {
		network_weather_now(now);
	}
	const auto release = release_check::state().status;
	const bool checked = release == release_check::Status::Current || release == release_check::Status::Available;
	if (config.weather && !ntp_sync_busy() && !worker_busy && (release_check::state().requested ||
		!release_tried || uint32_t(now - release_at) >= (checked ? 86400000u : 3600000u))) {
		if (network_release_now(now) != 429) { release_check::state().requested = false; }
	}
}
}
void network_begin(uint32_t now) {
	network_config_init();
	initialized = true; portal_ap = false;
	worker_ready = weather_worker_begin(); worker_busy = false;
	configure(now);
}
void network_poll(uint32_t now, bool allow_jobs) {
	if (!initialized) { return; }
	completed(now);
	if (seen_revision != network_config_revision()) {
		if (!changed) { changed = true; changed_at = now; }
		if (uint32_t(now - changed_at) >= 500) { configure(now); }
		return;
	}
	ntp_sync_poll(now);
	if (!network_config().enabled) { return; }
	if (WiFi.status() == WL_CONNECTED) {
		if (!online) { online = true; associating = false; ntp_tried = false; misses = 0; status = "connected"; }
		if (allow_jobs) { automatic(now); }
		return;
	}
	if (online) { online = false; associating = false; attempt_at = now; status = "offline"; ntp_sync_stop(); }
	if (associating && uint32_t(now - attempt_at) >= CONNECT_MS) {
		associating = false; attempt_at = now; status = "offline";
		if (misses < 255) { ++misses; }
		WiFi.disconnect(false, true);
	}
	if (!associating && !link_active && uint32_t(now - attempt_at) >= reconnect_ms()) { connect(now); }
}
void network_portal(bool active, bool access_point) {
	portal_open = active; portal_ap = active && access_point;
}
bool network_connected() {
	return initialized && seen_revision == network_config_revision() && network_config().enabled && online && WiFi.status() == WL_CONNECTED;
}
void network_restore_radio() {
	if (initialized && network_config().enabled) { WiFi.mode(WIFI_STA); }
	else { WiFi.mode(WIFI_OFF); }
}
bool network_link(bool active) {
	if (!active) {
		if (link_active && !portal_open) { link_active = false; network_restore_radio(); }
		link_active = false;
		return true;
	}
	if (!initialized || portal_open) { return false; }
	if (!network_config().enabled) { WiFi.persistent(false); }
	if (!WiFi.mode(WIFI_STA)) { return false; }
	return link_active = true;
}
String network_address() { return network_connected() ? WiFi.localIP().toString() : String(""); }
const char *network_status() { return initialized && seen_revision != network_config_revision() ? "updating" : status; }
int network_sync_now(uint32_t now) {
	if (!network_connected()) { return 409; }
	if (ntp_sync_busy()) { return 409; }
	if (ntp_tried && uint32_t(now - ntp_at) < 30000) { return 429; }
	ntp_at = now; ntp_tried = true;
	return ntp_sync_connected(network_config().server, network_config().zone, now);
}
int network_weather_now(uint32_t now) {
	if (!network_connected() || !network_config().weather || ntp_sync_busy() || worker_busy) { return 409; }
	if (weather_tried && uint32_t(now - weather_at) < 30000) { return 429; }
	WeatherJob job; job.latitude = network_config().latitude; job.longitude = network_config().longitude;
	weather_at = now; weather_tried = true;
	if (!submit(job)) { weather_status = "unavailable"; return 503; }
	weather_status = "loading"; return 202;
}
int network_search(const char *query, bool italian) {
	if (!query || strlen(query) < 2 || strlen(query) > 64) { return 400; }
	for (const char *c = query; *c; ++c) { if (uint8_t(*c) < 32 || *c == 127) { return 400; } }
	if (!network_connected() || ntp_sync_busy() || worker_busy) { return 409; }
	WeatherJob job; job.search = true; job.italian = italian; strcpy(job.query, query);
	if (!submit(job)) { search_status = "unavailable"; return 503; }
	locations = WeatherReply{}; search_status = "loading"; return 202;
}
const char *network_weather_status() { return weather_status; }
const char *network_search_status() { return search_status; }
const WeatherReply &network_locations() { return locations; }
int network_release_now(uint32_t now) {
	if (!network_connected() || !network_config().weather || ntp_sync_busy() || worker_busy) { return 409; }
	if (release_tried && uint32_t(now - release_at) < 30000) { return 429; }
	WeatherJob job; job.release = true;
	release_at = now; release_tried = true;
	if (!submit(job)) { release_check::state().status = release_check::Status::Failed; return 503; }
	release_check::state().status = release_check::Status::Checking; return 202;
}

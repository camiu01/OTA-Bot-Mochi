/**
 * @file ui_test.cpp
 * @brief Native screen regression tests; no board or BLE connection required.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/ui/screens.h"
#include "../OTA-bot-Mochi/src/ui/auto_page.h"
#include "../OTA-bot-Mochi/src/ui/ui_theme.h"
#include "../OTA-bot-Mochi/src/ui/text_layout.h"
#include "../OTA-bot-Mochi/src/ui/view_state.h"
#include "../OTA-bot-Mochi/src/ui/context_views.h"
#include "../OTA-bot-Mochi/src/ui/i18n.h"
#include "../OTA-bot-Mochi/src/ui/weather_sync.h"
#include "../OTA-bot-Mochi/src/settings/usb_commands.h"
#include "../OTA-bot-Mochi/src/clock/clock_ui.h"
#include "../OTA-bot-Mochi/src/power/brightness_policy.h"
#include "../OTA-bot-Mochi/src/power/cpu_speed.h"
#include "../OTA-bot-Mochi/src/settings/settings.h"
#include "../OTA-bot-Mochi/src/eyes/eyes_api.h"
#include "../OTA-bot-Mochi/src/play/drive_meter.h"
#include "../OTA-bot-Mochi/src/ui/quick_panel.h"
#include "../OTA-bot-Mochi/src/settings/quick_page.h"
#include "../OTA-bot-Mochi/src/settings/calibration_page.h"
#include <assert.h>
#include <algorithm>
#include <iostream>

/** @brief Test wrapping, clipping, accents, and timestamp rollover. */
static void text_tests() {
	assert(wrap_text(nullptr, 30).count == 0);
	assert(wrap_text("hello", 0).count == 0);
	assert(wrap_text("hello", 35).count == 0);
	TextLines lines = wrap_text("one two three", 7);
	assert(lines.count == 2 && strcmp(lines.line[0], "one two") == 0);
	lines = wrap_text("1234567890\nhello", 4);
	assert(lines.count == 5 && strcmp(lines.line[0], "1234") == 0);
	lines = wrap_text(std::string(1500, 'x').c_str(), 30);
	assert(lines.count == 40 && lines.clipped && strlen(lines.line[39]) <= 30);
	assert(ui_ascii("citt\xC3\xA0, caff\xC3\xA8") == "citta, caffe");
	assert(ui_ascii("hello \xF0\x9F\x98\x80") == "hello ?");
	assert(!weather_stale(100, UINT32_MAX - 100));
	assert(weather_stale(10800000, 0));
}

/** @brief Test idle dimming, touch wake, long holds, and rollover. */
static void brightness_tests() {
	BrightnessPolicy policy;
	assert(policy.output(60000) == 30);
	policy.dim = true;
	assert(policy.output(59999) == 30 && policy.output(60000) == 3);
	policy.update(60001, true, false);
	assert(policy.output(60001) == 30);
	policy.brightness = 1;
	assert(policy.output(120001) == 1);
	policy.last_activity = UINT32_MAX - 100;
	assert(policy.output(100) == 1);
	policy.update(100000, false, true);
	assert(policy.output(100000) == 1);
	BrightnessPolicy quick; quick.dim = true; quick.dim_ms = 30000;
	assert(!quick.dimmed(29999) && quick.dimmed(30000) && quick.output(30000) == 3);
	quick.dim = false;
	assert(!quick.dimmed(600000));
	quick.dim = true; quick.brightness = 3;	// Too low to dim further, yet still idle.
	assert(quick.dimmed(30000) && quick.output(30000) == 3);
}

/** @brief The CPU slows only when nobody needs it, and never below what the radios accept. */
static void cpu_speed_tests() {
	CpuLoad load;
	assert(cpu_speed_mhz(load) == 240);
	load.saver = true; assert(cpu_speed_mhz(load) == 160);
	load.saver = false; load.dimmed = true; assert(cpu_speed_mhz(load) == 160);
	load.standby = true; assert(cpu_speed_mhz(load) == 80);
	load.updating = true; assert(cpu_speed_mhz(load) == 240);
}

/** @brief Check clock fields and 12/24-hour modes. @param gfx Canvas. @param watch Source. */
static void clock_tests(Arduino_GFX &gfx, ChronosESP32 &watch) {
	assert(screens_draw(&gfx, watch, UiPage::Eyes, 0));
	assert(!screens_draw(&gfx, watch, UiPage::Eyes, 33));
	assert(screens_draw(&gfx, watch, UiPage::Clock, 66));
	assert(!screens_draw(&gfx, watch, UiPage::Clock, 99));
	clock_time_synced();
	ui_config(watch, CF_TIME, 1, 0);
	assert(screens_draw(&gfx, watch, UiPage::Clock, 132));
	assert(std::find(gfx.text.begin(), gfx.text.end(), "13") != gfx.text.end());
	assert(std::find(gfx.text.begin(), gfx.text.end(), "45") != gfx.text.end());
	assert(!screens_draw(&gfx, watch, UiPage::Clock, 165));
	watch.seconds = ":31";	// Clock text refreshes at most every 100 ms.
	assert(!screens_draw(&gfx, watch, UiPage::Clock, 198));
	assert(screens_draw(&gfx, watch, UiPage::Clock, 232));
	watch.hour24 = false;
	ui_config(watch, CF_HR24, 0, 0);
	screens_draw(&gfx, watch, UiPage::Clock, 233);
	assert(std::find(gfx.text.begin(), gfx.text.end(), "01") != gfx.text.end());
	ui_connection(false);
	screens_draw(&gfx, watch, UiPage::Clock, 234);
	assert(std::find(gfx.text.begin(), gfx.text.end(), "PHONE OFFLINE") != gfx.text.end());
}

/** @brief Check missing and stale weather. @param gfx Canvas. @param watch Source. */
static void weather_tests(Arduino_GFX &gfx, ChronosESP32 &watch) {
	screens_draw(&gfx, watch, UiPage::Weather, 264);
	assert(std::find(gfx.text.begin(), gfx.text.end(), "WEATHER NOT SYNCED") != gfx.text.end());
	watch.weather_count = 7;
	watch.weather[0].temp = -12;
	test_now = 1000;
	ui_config(watch, CF_WEATHER, 1, 1);
	assert(ui_snapshot().weather_count == 3 && !ui_snapshot().has_forecast);
	ui_config(watch, CF_WEATHER, 2, 0);
	assert(ui_snapshot().has_forecast);
	screens_draw(&gfx, watch, UiPage::Weather, 1000);
	screens_draw(&gfx, watch, UiPage::Weather, 10801000);
	assert(std::find(gfx.text.begin(), gfx.text.end(), "STALE / OPEN CHRONOS") != gfx.text.end());
}

/** @brief Check alerts and call restoration. @param gfx Canvas. @param watch Source. */
static void alert_tests(Arduino_GFX &gfx, ChronosESP32 &watch) {
	screens_draw(&gfx, watch, UiPage::Notification, 10802000);
	Notification notification;
	notification.app = "Messages";
	notification.title = "A long title with multiple words for wrapping on this small display";
	notification.message = std::string(1400, 'x');
	test_now = 10802000;
	ui_notification(notification);
	assert(ui_snapshot().notification.message.length() == 1024);
	screens_draw(&gfx, watch, UiPage::Notification, test_now);
	// The accent dot marks the current text page: first dot, then the second after 6 s.
	assert(gfx.pixels[207 * gfx.w + 32] == UI_ACCENT && gfx.pixels[207 * gfx.w + 41] != UI_ACCENT);
	screens_draw(&gfx, watch, UiPage::Notification, test_now + 6000);
	assert(gfx.pixels[207 * gfx.w + 41] == UI_ACCENT && gfx.pixels[207 * gfx.w + 32] != UI_ACCENT);
	ui_ringer("Test caller", true);
	screens_draw(&gfx, watch, UiPage::Eyes, test_now + 6033);
	assert(!screens_calling() && !screens_keep_awake());
	screens_draw(&gfx, watch, UiPage::Navigation, test_now + 6040);
	assert(!screens_calling());
	screens_draw(&gfx, watch, UiPage::Settings, test_now + 6041);
	assert(!screens_calling());
	screens_draw(&gfx, watch, UiPage::Notification, test_now + 6045);
	assert(screens_calling() && screens_keep_awake());
	CompanionSettings p = settings_get();
	p.dashboard = false;
	settings_update(p);
	screens_draw(&gfx, watch, UiPage::Eyes, test_now + 6050);
	assert(screens_calling());
	p.dashboard = true;
	settings_update(p);
	screens_draw(&gfx, watch, UiPage::Eyes, test_now + 6055);
	assert(!screens_calling());
	ui_ringer("", false);
	assert(!screens_draw(&gfx, watch, UiPage::Eyes, test_now + 6066));
	assert(!screens_calling());
	assert(!screens_draw(&gfx, watch, UiPage::Eyes, test_now + 6099));
}

/** @brief Retain eight bounded alerts; browsing and dismissal stay local and do not create new events. */
static void alert_history_tests(Arduino_GFX &gfx, ChronosESP32 &watch) {
	while (ui_snapshot().has_notification) { ui_notification_dismiss(); }
	for (uint8_t i = 0; i < 10; ++i) {
		Notification n; n.title = String(i);
		ui_notification(n);
	}
	uint32_t events = ui_page_events().notifications;
	assert(ui_snapshot().notification_count == 8 && ui_snapshot().notification.title == "9");
	screens_draw(&gfx, watch, UiPage::Notification, 0);
	screens_tap(UiPage::Notification, ui_s(170), ui_s(235), 0);
	assert(ui_snapshot().notification.title == "8");
	screens_draw(&gfx, watch, UiPage::Notification, 1);
	screens_tap(UiPage::Notification, ui_s(100), ui_s(235), 0);
	assert(ui_snapshot().notification.title == "7" && ui_snapshot().notification_count == 7);
	screens_draw(&gfx, watch, UiPage::Notification, 2);
	screens_tap(UiPage::Notification, ui_s(30), ui_s(235), 0);
	assert(ui_snapshot().notification.title == "9");
	for (int i = 0; i < 20; ++i) { ui_notification_step(1); }
	assert(ui_snapshot().notification.title == "2");
	ui_notification_dismiss();
	assert(ui_snapshot().notification.title == "3");
	ui_connection(false);
	assert(ui_snapshot().notification_count == 6);
	while (ui_snapshot().has_notification) { ui_notification_dismiss(); }
	ui_notification_step(-1); ui_notification_dismiss();
	assert(!ui_snapshot().has_notification && ui_snapshot().notification_index == 0);
	assert(ui_snapshot().notification.title.length() == 0);
	assert(ui_page_events().notifications == events);
	ui_notification(Notification{});
	screens_draw(&gfx, watch, UiPage::Notification, 3);
	ui_notification(Notification{});
	screens_tap(UiPage::Notification, ui_s(100), ui_s(235), 0);
	assert(ui_snapshot().notification_count == 2); // Never delete an unseen incoming alert.
	ui_notification_dismiss(); ui_notification_dismiss();
}

/** @brief Check complete navigation icons and disconnect. @param gfx Canvas. @param watch Source. */
static void navigation_tests(Arduino_GFX &gfx, ChronosESP32 &watch) {
	watch.navigation.active = true;
	watch.navigation.hasIcon = true;
	watch.navigation.iconCRC = 123;
	watch.navigation.directions = "Turn right at the next street";
	ui_config(watch, CF_NAV_DATA, 1, 0);
	ui_config(watch, CF_NAV_ICON, 2, 123);
	assert(!ui_snapshot().has_icon);
	ui_config(watch, CF_NAV_ICON, 0, 123);
	ui_config(watch, CF_NAV_ICON, 1, 123);
	watch.navigation.icon[0] = 0xAA;
	ui_config(watch, CF_NAV_ICON, 2, 123);
	assert(ui_snapshot().has_icon && ui_snapshot().icon[0] == 0xAA);
	screens_draw(&gfx, watch, UiPage::Navigation, test_now + 6132);
	assert(screens_keep_awake());
	ui_connection(false);
	screens_draw(&gfx, watch, UiPage::Navigation, test_now + 6165);
	assert(!screens_keep_awake() && !ui_snapshot().navigation.active);
	assert(std::find(gfx.text.begin(), gfx.text.end(), "NO ACTIVE ROUTE") != gfx.text.end());
	int16_t labelWidth = 18 * ui_text_size(1); // Three glyph columns at the actual panel's text scale.
	ui_label(&gfx, "overflowing label", gfx.width() - labelWidth - 2, 12, labelWidth, 1);
	assert(gfx.text.back() == "...");
	for (int i = 0; i < 9; ++i) { ui_weather_icon(&gfx, i, 180, 120); }
}

/** @brief Test actual Chronos page events, preserving manual choices on route updates. @param watch Source. */
static void auto_page_tests(ChronosESP32 &watch) {
	AutoPagePolicy policy;
	UiPageEvents events = ui_page_events();
	policy.notifications = events.notifications;
	policy.route_starts = events.route_starts;
	ui_notification(Notification{});
	assert(policy.update(UiPage::Eyes, ui_page_events(), false) == UiPage::Notification);
	assert(policy.update(UiPage::Settings, ui_page_events(), false) == UiPage::Settings);
	ui_config(watch, CF_TIME, 1, 0);
	ui_ringer("Caller", true);
	assert(policy.update(UiPage::Weather, ui_page_events(), false) == UiPage::Weather);
	ui_ringer("", false);
	watch.navigation.active = true; watch.navigation.isNavigation = false;
	ui_config(watch, CF_NAV_DATA, 1, 0);
	assert(policy.update(UiPage::Eyes, ui_page_events(), false) == UiPage::Eyes);
	watch.navigation.isNavigation = true;
	ui_config(watch, CF_NAV_DATA, 1, 0);
	assert(policy.update(UiPage::Clock, ui_page_events(), false) == UiPage::Navigation);
	watch.navigation.title = "Next turn";
	ui_config(watch, CF_NAV_DATA, 1, 0);
	assert(policy.update(UiPage::Eyes, ui_page_events(), false) == UiPage::Eyes);
	ui_notification(Notification{});
	assert(policy.update(UiPage::Navigation, ui_page_events(), false) == UiPage::Notification);
	watch.navigation.active = false;
	ui_config(watch, CF_NAV_DATA, 0, 0);
	ui_notification(Notification{});
	watch.navigation.active = true;
	ui_config(watch, CF_NAV_DATA, 1, 0);
	assert(policy.update(UiPage::Clock, ui_page_events(), false) == UiPage::Navigation);
	ui_connection(false);
	assert(policy.update(UiPage::Weather, ui_page_events(), false) == UiPage::Weather);
	ui_notification(Notification{});
	assert(policy.update(UiPage::Settings, ui_page_events(), true) == UiPage::Settings);
	assert(policy.update(UiPage::Settings, ui_page_events(), false) == UiPage::Notification);
	ui_config(watch, CF_NAV_DATA, 1, 0);
	watch.navigation.active = false;
	ui_config(watch, CF_NAV_DATA, 0, 0);
	assert(policy.update(UiPage::Eyes, ui_page_events(), false) == UiPage::Eyes);
	policy.notifications = UINT32_MAX;
	events = {};
	events.route_starts = policy.route_starts;
	assert(policy.update(UiPage::Eyes, events, false) == UiPage::Notification);
}

/** @brief Alert returns preserve the interrupted page, manual choices, and rollover safety. */
static void notification_return_tests() {
	for (uint32_t start : {100u, UINT32_MAX - 1000}) {
		AutoPagePolicy p;
		UiPageEvents events{};
		events.notifications = 1;
		assert(p.update(UiPage::Timer, events, true, start) == UiPage::Timer);
		assert(p.update(UiPage::Timer, events, false, start) == UiPage::Notification);
		assert(p.update(UiPage::Notification, events, false, start + 59999) == UiPage::Notification);
		++events.notifications;
		assert(p.update(UiPage::Notification, events, false, start + 60000) == UiPage::Notification);
		assert(p.update(UiPage::Notification, events, false, start + 119999) == UiPage::Notification);
		assert(p.update(UiPage::Notification, events, true, start + 120000) == UiPage::Notification);
		assert(p.update(UiPage::Notification, events, false, start + 120001) == UiPage::Timer);
		assert(p.update(UiPage::Notification, events, false, start + 180001) == UiPage::Notification);
		++events.notifications;
		assert(p.update(UiPage::Clock, events, false, start) == UiPage::Notification);
		assert(p.update(UiPage::Weather, events, false, start + 1) == UiPage::Weather);
		assert(p.update(UiPage::Notification, events, false, start + 60000) == UiPage::Notification);
		++events.notifications;
		assert(p.update(UiPage::Eyes, events, false, start) == UiPage::Notification);
		events.route_active = true; ++events.route_starts;
		assert(p.update(UiPage::Notification, events, false, start + 1) == UiPage::Navigation);
		assert(p.update(UiPage::Notification, events, false, start + 60000) == UiPage::Notification);
	}
}

/** @brief Session presentation never leaks into saved route defaults; tools stay contextual. */
static void context_tests(Arduino_GFX &gfx, ChronosESP32 &watch) {
	view_reset();
	settings_defaults();
	assert(settings_get().route_large && view_route_large(settings_get().route_large));
	assert(screens_scroll(UiPage::Navigation, -1) == UiPage::RouteTrip && screens_scroll(UiPage::RouteTrip, 1) == UiPage::Navigation);
	assert(screens_scroll(UiPage::Music, -1) == UiPage::MusicHistory && screens_scroll(UiPage::Notification, -1) == UiPage::AlertStats);
	assert(screens_scroll(UiPage::AlertStats, -1) == UiPage::AlertMuted && screens_scroll(UiPage::AlertMuted, 1) == UiPage::AlertStats);
	assert(screens_parent(UiPage::AlertMuted) == UiPage::Notification && screens_has_below(UiPage::Music));
	screens_tap(UiPage::Navigation, LCD_WIDTH / 2, ui_s(120), 0);
	assert(!view_route_large(settings_get().route_large) && settings_get().route_large);
	assert(settings_save() && settings_init() && settings_get().route_large);
	assert(!view_route_large(settings_get().route_large));
	view_reset();
	assert(view_route_large(settings_get().route_large));
	// Car mode: only Eyes, Music, Route and Drive are swiped; leaving it restores the full carousel.
	screens_car_mode = true;
	assert(screens_swipe(UiPage::Eyes, 1) == UiPage::Music && screens_swipe(UiPage::Music, 1) == UiPage::Navigation);
	assert(screens_swipe(UiPage::Navigation, 1) == UiPage::Drive && screens_swipe(UiPage::Drive, 1) == UiPage::Eyes);
	assert(screens_swipe(UiPage::Eyes, -1) == UiPage::Drive && screens_swipe(UiPage::DriveObd, -1) == UiPage::Navigation);
	screens_car_mode = false;
	assert(screens_swipe(UiPage::Eyes, 1) == UiPage::Clock);
	assert(screens_scroll(UiPage::Weather, -1) == UiPage::WeatherDetail && screens_scroll(UiPage::WeatherDetail, 1) == UiPage::Weather);
	assert(screens_scroll(UiPage::AlertMuted, -1) == UiPage::AlertMuted);
	assert(screens_scroll(UiPage::Clock, -1) == UiPage::Desk);
	assert(screens_scroll(UiPage::Clock, 1) == UiPage::Clock);
	assert(screens_scroll(UiPage::Desk, 1) == UiPage::Clock);
	assert(screens_scroll(UiPage::Desk, -1) == UiPage::Games);
	assert(screens_scroll(UiPage::Games, 1) == UiPage::Desk);
	const UiPage tools[] = {UiPage::BigClock, UiPage::Overview, UiPage::Timer, UiPage::Device, UiPage::AnalogClock, UiPage::Tally, UiPage::Score, UiPage::Phone};
	for (uint8_t i = 0; i < 8; ++i) {
		UiPage page = tools[i];
		assert(screens_tap(UiPage::Desk, i % 2 ? 200 : 20, 60 + (i / 2) * 45, 0) == page);
		assert(screens_parent(page) == UiPage::Clock);
		assert(screens_swipe(page, 1) == UiPage::Music);
		assert(screens_swipe(page, -1) == UiPage::Eyes);
		assert(screens_scroll(page, 1) == UiPage::Desk);
		assert(screens_draw(&gfx, watch, page, 20000000 + i * 1000));
	}
	assert(screens_tap(UiPage::Desk, 20, 70, 0) == UiPage::BigClock);
	assert(screens_tap(UiPage::Desk, 200, 95, 0) == UiPage::Overview);
	assert(screens_tap(UiPage::Desk, 200, 98, 0) == UiPage::Desk);
	assert(screens_tap(UiPage::Desk, 239, 211, 0) == UiPage::Desk);
	assert(screens_tap(UiPage::Desk, 240, 98, 0) == UiPage::Desk);
	assert(screens_tap(UiPage::Desk, 20, 252, 0) == UiPage::Desk);
	assert(screens_tap(UiPage::Clock, 120, 250, 0) == UiPage::Clock);
	assert(screens_tap(UiPage::Timer, 120, 180, 0) == UiPage::Timer);
	assert(view_timer().running);
	screens_draw(&gfx, watch, UiPage::Eyes, 1000);
	assert(view_timer().remaining == 1499000 && view_timer().running);
	screens_tap(UiPage::Timer, 20, 180, 1000);
	assert(!view_timer().running && view_timer().remaining == 1499000);
	screens_tap(UiPage::Timer, 20, 230, 1000);
	assert(view_timer().remaining == 1500000);
	for (uint8_t mode = 3; mode <= DeskTimer::STOPWATCH; ++mode) { screens_tap(UiPage::Timer, 150, 230, 1000); }
	assert(view_timer().mode == DeskTimer::STOPWATCH && view_timer().remaining == 0);
	screens_draw(&gfx, watch, UiPage::Timer, 1000);
	screens_tap(UiPage::Timer, 150, 230, 1000);
	assert(view_timer().mode == 0 && view_timer().remaining == 300000);
	view_route_temporary(0);
	screens_draw(&gfx, watch, UiPage::Navigation, 20005000);
	view_route_temporary(1);
	assert(screens_draw(&gfx, watch, UiPage::Navigation, 20005001));
	AutoPagePolicy policy;
	UiPageEvents events; events.route_starts = 1; events.route_active = true;
	assert(policy.update(UiPage::Timer, events, false) == UiPage::Navigation);
	// With banners, alerts never switch the page; routes still do.
	AutoPagePolicy banner; banner.open_on_alert = false;
	UiPageEvents alert; alert.notifications = 1;
	assert(banner.update(UiPage::Eyes, alert, false, 1000) == UiPage::Eyes);
	alert.route_starts = 1; alert.route_active = true;
	assert(banner.update(UiPage::Eyes, alert, false, 2000) == UiPage::Navigation);
}

/** @brief Timers run independently of phone/pages and handle pause, rollover, and large delays. */
static void timer_tests() {
	DeskTimer timer;
	timer.mode = 0; timer.reset(UINT32_MAX - 100); timer.toggle(UINT32_MAX - 100);
	timer.tick(100);
	assert(timer.remaining == 299799);
	timer.toggle(100);
	timer.tick(5000);
	assert(timer.remaining == 299799 && !timer.running);
	timer.toggle(6000); timer.tick(305799);
	assert(timer.finished && !timer.running && timer.remaining == 0);
	timer.mode = 2; timer.reset(0); timer.toggle(0); timer.tick(1500000);
	assert(timer.resting && timer.running && timer.remaining == 300000);
	timer.tick(1800000);
	assert(timer.finished && !timer.running);
	timer.reset(0); timer.toggle(0); timer.tick(2000000);
	assert(timer.finished && timer.remaining == 0);
	timer.cycle(2000001);
	assert(timer.mode == 3 && timer.remaining == 180000);
	timer.mode = DeskTimer::BREAK; timer.reset(0); timer.toggle(0); timer.tick(1800000);
	assert(timer.reminders == 1 && timer.running && !timer.finished && timer.remaining == 1800000);
	timer.tick(1800000 + 3 * 1800000 + 5);	// A long stall fires once, not three times.
	assert(timer.reminders == 2 && timer.running && timer.remaining == 1799995);
	assert(timer.due && timer.acknowledge(1800000 + 3 * 1800000 + 10));
	assert(!timer.due && timer.remaining == 1800000 && !timer.acknowledge(1800000 + 3 * 1800000 + 20));
	timer.running = false;
	assert(timer.adjust(-5, 0) && timer.every == 10 * DeskTimer::MINUTE);	// Clamped at 10 min.
	assert(timer.adjust(3, 0) && timer.every == 25 * DeskTimer::MINUTE && timer.remaining == 1500000);
	timer.mode = DeskTimer::POMODORO; timer.reset(0);
	assert(timer.adjust(5, 0) && timer.focus == 50 * DeskTimer::MINUTE && timer.rest() == 10 * DeskTimer::MINUTE);
	assert(timer.adjust(-20, 0) && timer.focus == 5 * DeskTimer::MINUTE && timer.rest() == DeskTimer::MINUTE);
	const uint16_t done = timer.sessions;
	timer.toggle(0); timer.tick(300000);
	assert(timer.sessions == done + 1 && timer.resting && timer.remaining == 60000 && !timer.adjust(1, 0));
	timer.mode = 0; timer.reset(0);
	assert(!timer.adjust(1, 0));
	timer.mode = DeskTimer::BREAK; timer.every = 30 * DeskTimer::MINUTE;
	timer.cycle(2000001);
	assert(timer.mode == DeskTimer::CUSTOM && timer.remaining == 600000);
	assert(timer.adjust(-20, 0) && timer.custom == DeskTimer::MINUTE);
	assert(timer.adjust(500, 0) && timer.remaining == DeskTimer::CUSTOM_MAX);
	timer.toggle(0); assert(!timer.adjust(1, 0) && timer.running);
	timer.cycle(2000001);
	assert(timer.mode == DeskTimer::STOPWATCH && !timer.running && timer.remaining == 0);
	timer.reset(UINT32_MAX - 10); timer.toggle(UINT32_MAX - 10);
	timer.tick(1990);	// Counts up across millis() rollover.
	assert(timer.remaining == 2001 && timer.running && !timer.finished);
	timer.toggle(2000); timer.tick(9000);
	assert(timer.remaining == 2011 && !timer.running);
	timer.toggle(9000); timer.tick(9000 + DeskTimer::STOPWATCH_MAX);
	assert(timer.remaining == DeskTimer::STOPWATCH_MAX && timer.finished && !timer.running);
	timer.toggle(9001);	// Restart after the cap clears to zero.
	assert(timer.remaining == 0 && timer.running);
	timer.cycle(9002);
	assert(timer.mode == 0 && timer.remaining == 300000);
}

/** @brief Count accent pixels inside the route icon box, excluding the accent distance label. @param gfx Canvas. @return Matching pixels. */
static int route_icon_pixels(const Arduino_GFX &gfx) {
	int count = 0;
	for (int y = 62; y < 158; ++y) {
		for (int x = 72; x < 168; ++x) {
			if (gfx.pixels[size_t(y) * 240 + x] == UI_ACCENT) { ++count; }
		}
	}
	return count;
}

/** @brief Scale only complete matching icon data, without synthesizing arrows. */
static void route_scale_tests() {
	Arduino_GFX gfx;
	UiSnapshot data;
	data.navigation.active = true; data.navigation.hasIcon = true;
	data.navigation.iconCRC = data.icon_crc = 42;
	data.has_icon = true; data.icon[0] = 0x80;
	context_route(&gfx, data);
	assert(gfx.pixels[62 * 240 + 72] == UI_ACCENT);
	assert(gfx.pixels[63 * 240 + 73] == UI_ACCENT);
	assert(route_icon_pixels(gfx) == 4);
	gfx.fillScreen(0);
	data.icon_crc = 43;
	context_route(&gfx, data);
	// A stale icon is not drawn; the generic turn arrow replaces it.
	assert(gfx.pixels[62 * 240 + 72] != UI_ACCENT && route_icon_pixels(gfx) > 4);
}

/** @brief Forecast-first packets survive subsequent current updates; empty/invalid data remains missing. */
static void weather_order_tests(ChronosESP32 &watch) {
	watch.weather_count = 0; test_now = 30000000;
	ui_config(watch, CF_WEATHER, 1, 0);
	watch.weather[0].high = 20; watch.weather[0].low = 10;
	ui_config(watch, CF_WEATHER, 2, 0);
	assert(!ui_snapshot().has_weather && !ui_snapshot().has_forecast);
	watch.weather_count = 1; watch.weather[0].temp = 18;
	++test_now; ui_config(watch, CF_WEATHER, 1, 0);
	assert(ui_snapshot().has_weather && ui_snapshot().has_forecast);
	assert(ui_snapshot().weather[0].high == 20);
	++test_now; ui_config(watch, CF_WEATHER, 1, 0);
	assert(ui_snapshot().has_forecast);
	watch.weather[0].temp = 127;
	ui_config(watch, CF_WEATHER, 1, 0);
	assert(!ui_snapshot().has_weather);
	ui_config(watch, CF_WEATHER, 0, 1);
	Serial.clear(); Serial.feed("weather\n");
	settings_usb_poll();
	assert(Serial.output.find("current-packets=") != std::string::npos);
	if (watch.getWeatherCity().length()) { assert(Serial.output.find(watch.getWeatherCity().c_str()) == std::string::npos); }
	WeatherSyncPolicy sync;
	assert(!sync.update(0, true, false) && !sync.update(3999, true, true));
	assert(sync.update(4000, true, true) && !sync.update(4001, true, true));
	sync.request();
	assert(!sync.update(33999, true, true) && sync.update(34000, true, true));
	WeatherSyncPolicy rollover;
	assert(!rollover.update(UINT32_MAX - 100, true, true));
	assert(rollover.update(4000, true, true));
}

/** @brief Both locales have complete, bounded labels and repaint all pages after a live switch. */
static void locale_tests(Arduino_GFX &gfx, ChronosESP32 &watch) {
	for (uint16_t key = 0; key < uint16_t(Text::Count); ++key) {
		assert(strlen(tr_language(static_cast<Text>(key), 0)) && strlen(tr_language(static_cast<Text>(key), 1)));
	}
	assert(strcmp(tr_language(Text::Clock, 255), "CLOCK") == 0);
	assert(strcmp(tr_language(static_cast<Text>(65535), 0), "?") == 0);
	auto p = settings_get(); p.language = 1; settings_update(p);
	for (uint8_t page = 0; page < uint8_t(UiPage::Count); ++page) {
		screens_draw(&gfx, watch, static_cast<UiPage>(page), 31000000 + page * 1000);
	}
	assert(std::find(gfx.text.begin(), gfx.text.end(), "IMPOSTAZIONI") != gfx.text.end());
	assert(strcmp(tr_choice(1, 0), "BIANCO") == 0);
	assert(settings_save() && settings_init() && settings_get().language == 1);
}

/** @brief Drive tap/hold shortcuts, timer digit/hold controls and the idle return to Eyes. */
static void usage_tests() {
	// First tap on the Drive home opens the tool menu; later taps reopen the last tool.
	assert(screens_tap(UiPage::Drive, 120, 150, 0) == UiPage::DriveHub);
	assert(screens_tap(UiPage::DriveHub, 60, 80, 0) == UiPage::DriveLean);
	assert(screens_tap(UiPage::Drive, 120, 150, 0) == UiPage::DriveLean);
	uint32_t revision = drive_meter().revision;
	assert(screens_hold(UiPage::Drive, 0) && drive_meter().revision != revision);
	revision = drive_meter().revision;
	assert(screens_hold(UiPage::DriveG, 0) && drive_meter().revision != revision);
	assert(!screens_hold(UiPage::DriveObd, 0) && !screens_hold(UiPage::Clock, 0));
	// Timer: the digits toggle like START/PAUSE, a hold resets paused.
	view_timer() = DeskTimer{}; view_timer().reset(0);
	screens_tap(UiPage::Timer, 120, 100, 0);
	assert(view_timer().running);
	view_timer().tick(5000);
	assert(screens_hold(UiPage::Timer, 5000) && !view_timer().running && view_timer().remaining == 1500000);
	// Idle return: only after a minute, never from Eyes, Drive or a running timer.
	assert(!screens_auto_home(UiPage::Clock, SCREENS_HOME_IDLE_MS - 1));
	assert(screens_auto_home(UiPage::Clock, SCREENS_HOME_IDLE_MS) && screens_auto_home(UiPage::Dice, SCREENS_HOME_IDLE_MS));
	assert(!screens_auto_home(UiPage::Eyes, SCREENS_HOME_IDLE_MS * 10));
	assert(!screens_auto_home(UiPage::Drive, SCREENS_HOME_IDLE_MS) && !screens_auto_home(UiPage::DriveObd, SCREENS_HOME_IDLE_MS));
	view_timer().toggle(0);
	assert(!screens_auto_home(UiPage::Timer, SCREENS_HOME_IDLE_MS));
	view_timer().toggle(0);
	assert(screens_auto_home(UiPage::Timer, SCREENS_HOME_IDLE_MS));
	assert(screens_auto_home(UiPage::Settings, SCREENS_HOME_IDLE_MS) == !settings_dirty());
	view_timer() = DeskTimer{};
}

extern bool test_calibrates;
/** @brief The page waits for the hand to leave, then reports success, movement and a missing sensor. */
static void calibration_checks(Arduino_GFX &gfx) {
	using namespace calibration_page;
	const int16_t left = ui_s(60), right = ui_s(180), y = ui_s(245);
	begin(); draw(&gfx, 0); assert(open() && !tap(right, ui_s(120), 0) && !busy());
	assert(tap(left, y, 0) && !open());
	begin(); assert(tap(right, y, 1000) && busy() && !tap(left, y, 1100));
	poll(2999); assert(state().step == Step::Settle); draw(&gfx, 2999);
	poll(3000); assert(state().step == Step::Failed); draw(&gfx, 3000);	// The fake has no sensor.
	test_calibrates = true;
	ImuOrientation saved = imu_orientation(); imu_orientation() = ImuOrientation{};
	assert(tap(right, y, 4000)); imu_orientation().calibrate(6000, false); poll(6000); assert(state().step == Step::Measure);
	// Slow pages leave gaps of a quarter second between readings; that must not restart the measurement.
	uint32_t now = 6000;
	for (uint8_t i = 0; i < 19; ++i) { now += i % 4 == 3 ? 250 : 80; imu_orientation().sample(0, 0, 1, now); }
	assert(imu_orientation().progress() == 950); poll(now); assert(busy()); draw(&gfx, now);
	imu_orientation().sample(0, 0, 1, now + 80); poll(now + 80); assert(state().step == Step::Done); draw(&gfx, now);
	assert(tap(right, y, now) && !open());
	imu_orientation() = saved; test_calibrates = false;
}

/** @brief Run native regression checks. @return Zero on success. */
/** @brief Quick panel toggles stay in RAM, pages close it, the Settings page swaps and persists tiles, shading halves pixels. */
static void quick_panel_tests(Arduino_GFX &gfx) {
	using namespace quick_panel;
	test_nvs["mochi-quick/slots"] = {0, 0, 1, 2, 3, 4, 5, 6};	// Duplicate: defaults stay.
	load();
	assert(state().slot[0] == Item::Brightness && state().slot[4] == Item::Volume && state().slot[7] == Item::Standby);
	const CompanionSettings before = settings_get();
	const unsigned writes = test_flash_writes;
	state().open = true;
	int16_t x, y; tile(1, x, y);	// NIGHT toggles in RAM and keeps the panel open.
	assert(tap(x + 4, y + 4) == UiPage::Eyes && settings_get().night != before.night && state().open);
	assert(test_flash_writes == writes && settings_dirty());
	for (uint8_t slot : {0, 4}) {	// BRIGHTNESS and VOLUME open the slider and keep the panel under it.
		tile(slot, x, y); assert(tap(x + 4, y + 4) == UiPage::Eyes && value_editor::open() && state().open);
		assert(value_editor::tap(ui_s(219), ui_s(150)));
		assert(slot ? settings_get().sound_level == VOLUME_MAX : settings_get().brightness == 90);
		value_editor::close(); assert(!value_editor::open());
	}
	assert(value(Item::Volume) == "100%" && value(Item::Brightness) == "100%");
	tile(7, x, y);	// STANDBY closes the panel; the waking touch is swallowed until released.
	assert(tap(x + 4, y + 4) == UiPage::Eyes && standby().active && !state().open);
	Standby nap; nap.enter(1000);
	assert(nap.blocks(1100, true) && nap.active);	// Still the entering finger.
	assert(nap.blocks(1500, false) && nap.active && nap.blocks(1600, true) && !nap.active);
	assert(nap.blocks(1900, true) && nap.blocks(2200, false) && !nap.blocks(2300, false));
	standby().wake(); state().open = true;
	tile(5, x, y);	// TIMER opens its page and closes the panel.
	assert(tap(x + 4, y + 4) == UiPage::Timer && !state().open);
	assert(tap(ui_s(120), ui_s(250)) == UiPage::Eyes && slot_at(ui_s(116), ui_s(60)) == -1);
	tile(2, x, y);	// DIM has five choices, so it opens the list.
	assert(tap(x + 4, y + 4) == UiPage::Eyes && value_editor::list()); value_editor::close();
	calibration_checks(gfx);
	quick_page::begin(); quick_page::draw(&gfx);
	assert(!quick_page::scroll(1) && quick_page::tap(ui_s(180), ui_s(156)));	// Sixth tile, then WEATHER.
	quick_page::draw(&gfx);
	assert(quick_page::scroll(1) && quick_page::scroll(-1) && quick_page::state().first == 0);
	assert(quick_page::tap(ui_s(180), ui_s(193)) && state().slot[5] == Item::Weather && quick_page::state().open);
	assert(quick_page::tap(ui_s(60), ui_s(88)) && quick_page::tap(ui_s(180), ui_s(193)));	// Already shown: swap places.
	assert(state().slot[0] == Item::Weather && state().slot[5] == Item::Brightness);
	assert(quick_page::tap(ui_s(60), ui_s(88)) && quick_page::tap(ui_s(120), ui_s(250)) && quick_page::state().open);	// Back leaves the list first.
	quick_page::assign(0, Item::Brightness);
	assert(quick_page::tap(ui_s(120), ui_s(250)) && !quick_page::state().open);
	assert(test_nvs["mochi-quick/slots"][5] == uint8_t(Item::Weather));
	state().loaded = false; state().slot[4] = Item::Timer; load();
	assert(state().slot[5] == Item::Weather);
	static uint16_t pixels[LCD_WIDTH * LCD_HEIGHT] = {0xFFFF, 0xF800, 0x07E0, 0x0000};
	shade(pixels);
	assert(pixels[0] == 0x39E7 && pixels[1] == 0x3800 && pixels[2] == 0x01E0 && pixels[3] == 0);
	draw(&gfx, nullptr);
	{	// A flat screen frosts to the same color, shaded to a quarter.
		static uint16_t screen[size_t(LCD_WIDTH) * LCD_HEIGHT];
		for (uint16_t &p : screen) { p = 0xFFFF; }
		frost(screen);
		assert(screen[0] == 0x39E7 && screen[size_t(LCD_WIDTH) * LCD_HEIGHT - 1] == 0x39E7);
	}
	uint16_t row[LCD_WIDTH];	// A flat line stays flat; a single bright dot spreads to its neighbours.
	for (uint16_t &p : row) { p = 0x4208; }
	blur_line(row, LCD_WIDTH, 1, 3);
	assert(row[0] == 0x4208 && row[LCD_WIDTH - 1] == 0x4208);
	for (uint16_t &p : row) { p = 0; }
	row[100] = 0xFFFF; blur_line(row, LCD_WIDTH, 1, 3);
	assert(row[100] != 0 && row[97] == row[100] && row[96] == 0 && row[100] < 0xFFFF);
	settings_update(before);
}

int main() {
	text_tests();
	brightness_tests();
	cpu_speed_tests();
	assert(ui_state_init());
	assert(settings_init());
	ChronosESP32 watch;
	Arduino_GFX gfx;
	eyes_init(&gfx);
	settings_apply();
	clock_tests(gfx, watch);
	weather_tests(gfx, watch);
	alert_tests(gfx, watch);
	alert_history_tests(gfx, watch);
	navigation_tests(gfx, watch);
	screens_draw(&gfx, watch, UiPage::Settings, test_now + 6198);
	assert(screens_draw(&gfx, watch, UiPage::Count, test_now + 6231));
	auto_page_tests(watch);
	notification_return_tests();
	context_tests(gfx, watch);
	timer_tests();
	quick_panel_tests(gfx);
	route_scale_tests();
	weather_order_tests(watch);
	locale_tests(gfx, watch);
	usage_tests();
	std::cout << "UI, text layout, snapshots, and brightness tests passed\n";
	return 0;
}

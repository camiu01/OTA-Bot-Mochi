/**
 * @file ui_shots.cpp
 * @brief Headless capture of every non-eye page with demo data, for visual review without SDL or a board.
 * @details Writes one binary PPM per page into the output folder. Uses the same native raster and
 * built-in 5x7 font as the host tests, so it shows layout and text, not panel color or gamma.
 * Usage: ui-shots <output-folder> [en|it]
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <Arduino_GFX_Library.h>
#include <ChronosESP32.h>
#include "../OTA-bot-Mochi/pin_config.h"
#include "../OTA-bot-Mochi/src/clock/clock_ui.h"
#include "../OTA-bot-Mochi/src/eyes/eyes_api.h"
#include "../OTA-bot-Mochi/src/power/backlight.h"
#include "../OTA-bot-Mochi/src/power/battery.h"
#include "../OTA-bot-Mochi/src/settings/settings.h"
#include "../OTA-bot-Mochi/src/ui/screens.h"
#include "../OTA-bot-Mochi/src/ui/ui_font.h"
#include "../OTA-bot-Mochi/src/ui/ui_state.h"
#include "../OTA-bot-Mochi/src/ui/view_state.h"
#include "../OTA-bot-Mochi/src/companion/companion_state.h"
#include "../OTA-bot-Mochi/src/companion/companion_language.h"
#include "../OTA-bot-Mochi/src/sound/sound.h"
#include "../OTA-bot-Mochi/src/play/bubbles.h"
#include "../OTA-bot-Mochi/src/settings/settings_menu.h"
#include "../OTA-bot-Mochi/src/settings/value_editor.h"
#include "../OTA-bot-Mochi/src/settings/quick_page.h"
#include "../OTA-bot-Mochi/src/settings/dash_page.h"
#include "../OTA-bot-Mochi/src/settings/calibration_page.h"
#include "../OTA-bot-Mochi/src/vehicle/obd_state.h"
#include "../OTA-bot-Mochi/src/ui/context_sensors.h"
#include <cstring>
#include <cstdio>
#include <string>

namespace {
Arduino_GFX gfx;
ChronosESP32 watch;

/** @brief File-safe page names in UiPage order. */
const char *const names[] = {"eyes", "clock", "music", "route", "alerts", "weather", "drive", "settings",
	"desk", "bigclock", "overview", "timer", "device", "pong", "analogclock", "tris", "phone", "games", "dice",
	"flappy", "tally", "score", "bubbles", "drivehub", "drivelean", "driveg", "drivegraph", "drivetrip", "driveobd", "drivesensors",
	"musichistory", "routetrip", "alertstats", "alertmuted", "weatherdetail"};
static_assert(sizeof(names) / sizeof(names[0]) == size_t(UiPage::Count), "One name per page");

/** @brief Same demo content as the SDL emulator, plus one alert. */
void seed() {
	ui_connection(true);
	watch.music = MusicInfo{1, "Midnight City", "M83"};
	ui_config(watch, CF_MUSIC, 0, 1);
	clock_time_synced();
	ui_config(watch, CF_TIME, 1, 0);
	static const int high[] = {21, 19, 17, 20, 22, 18, 16};
	for (uint8_t i = 0; i < 7; ++i) {
		watch.weather[i].icon = i; watch.weather[i].day = i;
		watch.weather[i].temp = high[i] - 5; watch.weather[i].high = high[i]; watch.weather[i].low = high[i] - 9;
	}
	watch.weather_count = 7;
	ui_config(watch, CF_WEATHER, 1, 1);
	ui_config(watch, CF_WEATHER, 2, 0);
	Navigation &nav = watch.navigation;
	nav.active = true; nav.isNavigation = true; nav.title = "Via Roma"; nav.directions = "Turn right at the next street";
	nav.distance = "450 m"; nav.eta = "14:32"; nav.duration = "6 min"; nav.speed = "30 km/h";
	ui_config(watch, CF_NAV_DATA, 0, 0);
	Notification item;
	item.app = "Messages"; item.title = "Anna"; item.message = "See you at seven at the usual place?"; item.time = "14:05";
	// A short history for the pages under Music and Alerts; one app is muted.
	static const char *const tracks[][2] = {{"Intro", "The xx"}, {"Get Lucky", "Daft Punk"}, {"Midnight City", "M83"}};
	for (const auto &track : tracks) { watch.music = MusicInfo{1, track[0], track[1]}; ui_config(watch, CF_MUSIC, 0, 1); }
	static const char *const apps[] = {"WhatsApp", "WhatsApp", "Gmail", "Telegram", "WhatsApp", "Calendar"};
	for (const char *app : apps) { Notification extra = item; extra.app = app; ui_notification(extra); }
	ui_alert_mute_toggle();
	ui_notification(item);
}

/** @brief Write the canvas as binary PPM. @param path File. @return Written. */
bool write_ppm(const std::string &path) {
	FILE *file = std::fopen(path.c_str(), "wb");
	if (!file) { return false; }
	std::fprintf(file, "P6\n%d %d\n255\n", int(LCD_WIDTH), int(LCD_HEIGHT));
	for (uint16_t p : gfx.pixels) {
		uint8_t r = uint8_t(((p >> 11) & 0x1F) * 255 / 31), g = uint8_t(((p >> 5) & 0x3F) * 255 / 63), b = uint8_t((p & 0x1F) * 255 / 31);
		const uint8_t rgb[3] = {r, g, b};
		std::fwrite(rgb, 1, 3, file);
	}
	return std::fclose(file) == 0;
}

/** @brief Draw one page with fresh state and save it. @param page Page. @param now Time. @param path File. @return Written. */
bool capture(UiPage page, uint32_t now, const std::string &path) {
	screens_invalidate();
	screens_draw(&gfx, watch, page, now, gfx.pixels.data());
	screens_draw(&gfx, watch, page, now + 500, gfx.pixels.data());
	return write_ppm(path);
}

/** @brief SENSORS page: search, confirmation, list and one node. @param folder Output. @return Failures. */
int sensors(const std::string &folder) {
	int failures = 0;
	const uint32_t now = 100000;
	const uint8_t mac[6] = {0x24, 0, 0, 0, 0xA1, 0xB2};
	LinkHub &hub = link_hub();
	auto shot = [&](const char *name) { failures += !capture(UiPage::DriveSensors, now, folder + "/sensors-" + name + ".ppm"); };
	hub.open(now); shot("search");
	LinkPair id; id.role = LinkRole::Sensor; std::strcpy(id.name, "OBBO"); id.key[0] = 1;
	LinkHeader h; h.sequence = 1;
	LinkPacket p = link_pack(h, id); hub.receive(mac, p.bytes, p.size, now); shot("found");
	hub.accept(now);
	LinkSensors v; v.count = 6;
	const int32_t milli[] = {1500, 23400, 48000, 1013000, 420, 12600};
	for (uint8_t i = 0; i < v.count; ++i) { v.reading[i] = LinkReading{LinkKind(i), milli[i]}; }
	p = link_pack(h, v); hub.receive(mac, p.bytes, p.size, now); shot("list");
	sensor_view().open = 0; shot("node");
	sensor_view() = SensorView{};
	// Drive home: the default look, then sensors with one warning, then the pages that compose it.
	auto home = [&](const char *name) { failures += !capture(UiPage::Drive, now, folder + "/dash-" + name + ".ppm"); };
	auto page = [&](const char *name) { failures += !capture(UiPage::Settings, now, folder + "/dash-" + name + ".ppm"); };
	home("default");
	v.count = 3; v.reading[0] = {LinkKind::Pressure, 4250000}; v.reading[1] = {LinkKind::Pressure, 3100000}; v.reading[2] = {LinkKind::Voltage, 11600};
	h.sequence = 2; p = link_pack(h, v); hub.receive(mac, p.bytes, p.size, now);
	const DashName given[] = {DashName::Oil, DashName::Fuel, DashName::Battery};
	for (uint8_t i = 0; i < 3; ++i) {
		DashSlot &s = drive_dash::layout().slot[i]; dash_page::item(dash_page::SENSORS, i, s); s.name = given[i]; dash_defaults(s);
	}
	drive_dash::layout().slot[2].low = 120; home("sensors");
	for (uint8_t i = 0; i < DASH_SLOTS; ++i) {	// Coolant first in each look.
		DashSlot &s = drive_dash::layout().slot[i];
		s = dash_slot(i == 1 ? DASH_RPM : (i == 2 ? DASH_SPEED : (i == 3 ? DASH_OBD + OBD_V_BATTERY : DASH_OBD + OBD_V_COOLANT))); s.style = DashStyle(i ? i - 1 : 1);
	}
	home("looks-shift"); drive_dash::layout().slot[0].style = DashStyle::Dial; home("looks-dial");
	drive_dash::layout().record = DashRecord::Home; home("record"); drive_dash::layout().record = DashRecord::Off;
	dash_page::begin(); page("places"); dash_page::show(dash_page::View::Presets); page("presets");
	dash_page::show(dash_page::View::Groups); page("groups");
	dash_page::state().group = dash_page::SENSORS; dash_page::show(dash_page::View::Items); page("items");
	dash_page::state().slot = 2; dash_page::show(dash_page::View::Detail); page("detail");
	dash_page::show(dash_page::View::Names); page("names");
	dash_page::show(dash_page::View::Styles); page("styles");
	dash_page::state().limit = 2; dash_page::show(dash_page::View::Limit); page("limit");
	dash_page::close(); drive_dash::layout() = dash_default();
	return failures;
}

/** @brief Live OBD page in every gauge style, then an incoming call. @param folder Output. @return Failures. */
int extras(const std::string &folder) {
	int failures = 0;
	const uint32_t now = 100000;
	VehicleData car;
	car.status = ObdStatus::Live; car.updated = now + 500;
	car.valid = OBD_RPM | OBD_SPEED | OBD_MIL;
	car.rpm = 4200; car.speed = 87;
	for (uint8_t v = OBD_V_COOLANT; v <= OBD_V_BATTERY; ++v) { car.valid |= obd_bit(v); }
	car.value[OBD_V_COOLANT] = 91; car.value[OBD_V_THROTTLE] = 38; car.value[OBD_V_FUEL] = 64; car.value[OBD_V_BATTERY] = 14.1f;
	std::snprintf(car.name, sizeof(car.name), "OBDII");
	obd_publish(car);
	for (uint8_t style = 0; style < OBD_GAUGES; ++style) {
		CompanionSettings value = settings_get(); value.obd_scan = true; value.obd_gauge = style; settings_update(value);
		if (!capture(UiPage::DriveObd, now, folder + "/driveobd-live" + std::to_string(style) + ".ppm")) { ++failures; }
	}
	failures += sensors(folder);
	ui_ringer("Anna", true);
	if (!capture(UiPage::Notification, now + 2000, folder + "/call.ppm")) { ++failures; }
	ui_ringer("Anna", false);
	return failures;
}
}

/** @brief Render each page once after a settle frame. @return 0 on success. */
int main(int argc, char **argv) {
	if (argc < 2) { std::fprintf(stderr, "usage: %s <output-folder> [en|it]\n", argv[0]); return 2; }
	const std::string folder = argv[1];
	settings_init();
	if (argc > 2 && std::string(argv[2]) == "it") {
		CompanionSettings value = settings_get(); value.language = 1; settings_update(value);
	}
	ui_font::bind(&gfx, gfx.pixels.data());
	backlight_init(0);
	ui_state_init();
	companion_init(); companion_language_init();
	eyes_init(&gfx);
	settings_apply();
	view_reset();
	seed();
	companion_connection(true);
	sound_init(0);
	battery_sample(0);
	// Start BUBBLES and let a few rise so its capture shows the colors in play.
	desk_bubbles().tap(0, 0, 0);
	for (uint32_t t = 0; t <= 2400; t += 30) { desk_bubbles().tick(t); }
	desk_bubbles().resume(60000);
	int failures = 0;
	for (uint8_t i = 1; i < uint8_t(UiPage::Count); ++i) {
		const UiPage page = UiPage(i);
		screens_invalidate();
		screens_draw(&gfx, watch, page, 60000 + i * 1000, gfx.pixels.data());
		screens_draw(&gfx, watch, page, 60500 + i * 1000, gfx.pixels.data());
		if (!write_ppm(folder + "/" + names[i] + ".ppm")) { ++failures; }
	}
	// The settings section picker opens from the section title.
	settings_menu_tap(LCD_WIDTH / 2, ui_s(70));
	screens_invalidate();
	screens_draw(&gfx, watch, UiPage::Settings, 90000, gfx.pixels.data());
	if (!write_ppm(folder + "/settings-sections.ppm")) { ++failures; }
	// Every settings row, a slider, the color picker and an explanation.
	auto settings_shot = [&](const std::string &name) {
		screens_invalidate();
		screens_draw(&gfx, watch, UiPage::Settings, 90500, gfx.pixels.data());
		if (!write_ppm(folder + "/settings-" + name + ".ppm")) { ++failures; }
	};
	settings_menu_tap(LCD_WIDTH / 2, LCD_HEIGHT - 20);	// Close the picker.
	for (uint8_t section = 0; section < 7; ++section) {
		for (uint8_t page = 0; page < 4; ++page) {
			settings_shot(std::to_string(section) + "-" + std::to_string(page));
			bool moved = false;
			for (uint8_t i = 0; i < 3; ++i) { moved = settings_menu_scroll(1) || moved; }
			if (!moved) { break; }
		}
		settings_menu_tap(ui_s(210), ui_s(60));
	}
	settings_shot("0-0");	// Hold and taps address the rows painted last.
	settings_menu_hold(ui_s(60), ui_s(110)); settings_shot("help"); settings_menu_tap(20, 20);
	settings_menu_tap(ui_s(60), ui_s(155)); value_editor::drag(true, ui_s(150), ui_s(155)); value_editor::drag(false, 0, 0); settings_shot("color");
	settings_menu_tap(20, LCD_HEIGHT - 20); settings_menu_scroll(1);
	settings_menu_tap(ui_s(60), ui_s(200)); settings_shot("menucolor"); settings_menu_tap(20, LCD_HEIGHT - 20);
	{
		const CompanionSettings plain = settings_get();
		settings_menu_scroll(1); settings_menu_scroll(1);
		settings_menu_tap(ui_s(60), ui_s(200)); value_editor::drag(true, ui_s(150), ui_s(155)); value_editor::drag(false, 0, 0); settings_shot("boxcolor");
		settings_menu_tap(20, LCD_HEIGHT - 20); settings_shot("boxrows"); settings_update(plain);
		value_editor::begin(Text::ObdSlot1); settings_shot("list"); value_editor::scroll(1); value_editor::scroll(1); settings_shot("list2"); value_editor::close();
		value_editor::begin(Text::EyesLabel); settings_shot("styles"); value_editor::begin(Text::IdleDim); settings_shot("dimlist"); value_editor::begin(Text::ObdGauge); settings_shot("gauges"); value_editor::close();
		quick_page::begin(); settings_shot("quickpage"); quick_page::tap(ui_s(60), ui_s(88)); settings_shot("quickput"); quick_page::state().open = false;
		using calibration_page::Step;
		const Step steps[] = {Step::Intro, Step::Settle, Step::Failed, Step::Done};
		const char *const step_names[] = {"cal-intro", "cal-settle", "cal-failed", "cal-done"};
		for (uint8_t i = 0; i < 4; ++i) { calibration_page::state() = {steps[i], 90000}; settings_shot(step_names[i]); }
		calibration_page::close();
	}
	settings_menu_tap(ui_s(210), ui_s(60)); settings_menu_tap(ui_s(60), ui_s(110)); settings_shot("slider");
	settings_menu_tap(20, LCD_HEIGHT - 20);
	failures += extras(folder);
	return failures ? 1 : 0;
}

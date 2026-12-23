/*
 * OTA-Bot-Mochi
 * Copyright (c) 2026 Camiu (https://github.com/camiu01)
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 * This program is distributed without any warranty. See the GNU General
 * Public License for more details. A copy is included in LICENSE.
 */
/**
 * @file OTA-bot-Mochi.ino
 * @brief Buffered companion UI with task-safe Chronos events and live eyes.
 */
#include <Arduino_GFX_Library.h>
#include <ChronosESP32.h>
#include "pin_config.h"
#include "src/eyes/eyes_api.h"
#include "src/eyes/eyes_faces.h"
#include "src/eyes/eye_life.h"
#include "src/eyes/imu_orientation.h"
#include "src/touch/touch.h"
#include "src/clock/clock_ui.h"
#include "src/ui/screens.h"
#include "src/ui/page_slide.h"
#include "src/ui/notification_glow.h"
#include "src/ui/music_transport.h"
#include "src/ui/auto_page.h"
#include "src/ui/view_state.h"
#include "src/ui/i18n.h"
#include "src/ui/weather_sync.h"
#include "src/sound/sound.h"
#include "src/ui/ui_theme.h"
#include "src/ui/ui_font.h"
#include "src/ui/startup.h"
#include "src/ui/boot_button.h"
#include "src/power/standby.h"
#include "src/power/cpu_speed.h"
#include "src/play/drive_meter.h"
#include "src/power/backlight.h"
#include "src/power/battery.h"
#include "src/power/battery_chronos.h"
#include "src/power/charging.h"
#include "src/power/power_button_shutdown.h"
#include "src/settings/settings.h"
#include "src/ui/quick_panel.h"
#include "src/settings/quick_page.h"
#include "src/settings/dash_page.h"
#include "src/vehicle/drive_log.h"
#include "src/settings/calibration_page.h"
#include "src/settings/settings_menu.h"
#include "src/settings/usb_commands.h"
#include "src/update/ota_screen.h"
#include "src/update/sd_update.h"
#include "src/update/sd_update_screen.h"
#include "src/update/ota_update.h"
#include "src/update/ota_boot.h"
#include "src/update/ntp_sync.h"
#include "src/network/network_service.h"
#include "src/bus/i2c_bus.h"
#include "src/ancs/ancs_service.h"
#include "src/vehicle/obd_ble.h"
#include "src/vehicle/obd_state.h"
#include "src/link/link_espnow.h"
#include "src/link/link_sensors.h"
#include "src/companion/companion_state.h"
#include "src/companion/companion_service.h"
#include "src/companion/companion_language.h"
#include "runtime_diagnostics.h"
#include "src/diagnostics/error_log.h"
#include "src/ui/local_alerts.h"
#include "src/ui/setup_wizard.h"
#include "src/ui/touch_ripple.h"
#include "src/ui/track_banner.h"
#include "src/ui/dirty_rows.h"

ChronosESP32 watch("OTA bot");
bool ios_mode_boot = false;
#if OTABOT_DISPLAY_ST7789
Arduino_DataBus *bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI);
Arduino_GFX *display = new Arduino_ST7789(bus, LCD_RST, 0, true,
	LCD_WIDTH, LCD_HEIGHT, OTABOT_PANEL_OFFSET_X, OTABOT_PANEL_OFFSET_Y, 0, 0);
#else
Arduino_DataBus *bus = new Arduino_ESP32QSPI(
	LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
// CO5300: the visible area starts at RAM column 16; the panel reset is held by
// the TCA9554 expander, which init_screen() releases before the first command.
Arduino_CO5300 *display = new Arduino_CO5300(bus, LCD_RST, 0,
	LCD_WIDTH, LCD_HEIGHT, OTABOT_PANEL_OFFSET_X, OTABOT_PANEL_OFFSET_Y, 0, 0);
#endif
Arduino_Canvas *gfx = new Arduino_Canvas(LCD_WIDTH, LCD_HEIGHT, display);
UiPage current_screen = UiPage::Eyes;
/**
 * @brief Allocate from PSRAM through the heap capabilities. Arduino's ps_malloc() returns null
 * unless the build defines BOARD_HAS_PSRAM, which the PlatformIO profile does not.
 * @param size Bytes. @return Block or nullptr (always nullptr without PSRAM).
 */
void *psram_alloc(size_t size) { return heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
PageSlide page_slide(psram_alloc);
notification_glow::Pulse notification_pulse;
AutoPagePolicy auto_page;
bool screen_ready = false;
bool boot_ready = false;
bool applied_flip = false;
StartupAnimation startup;
StartupAnimation shutdown_animation;
bool shutting_down = false;
BootPageButton boot_button;
bool starting = true;
uint32_t last_frame_ms = 0;
uint32_t activity_revision = 0;
constexpr uint32_t FRAME_INTERVAL_MS = 33;

/**
 * @brief Retain a notification without logging personal content.
 * @param notification Received phone alert.
 */
void notification_callback(Notification notification) {
	ui_notification(notification);
}

/** @brief Update the call overlay. @param caller Caller ID. @param active Call state. */
void ringer_callback(String caller, bool active) {
	ui_ringer(caller, active);
}

/** @brief Cache connection changes. @param connected Bluetooth state. */
void connection_callback(bool connected) {
	ui_connection(connected);
	companion_connection(connected);
}

/**
 * @brief Snapshot received data after Chronos updates its own state.
 * @param config Event type.
 * @param a Event parameter.
 * @param b Event parameter.
 */
void config_callback(Config config, uint32_t a, uint32_t b) {
	if (config == CF_TIME && a == 1) { clock_time_synced(); }
	companion_config(watch, config, a, b);
	ui_config(watch, config, a, b);
}

/** @brief Copy bounded hourly forecast packets missing from configuration events. @param data Packet bytes. @param length Packet size. */
void companion_data_callback(uint8_t *data, int length) {
	if (length > 0) { companion_data(data, size_t(length), watch.getDayofYear()); }
}

/** @brief Install callbacks after the UI lock is ready and start BLE. */
void init_chronos() {
	// Profile selects the nearest Chronos metadata preset.
	watch.setScreen(OTABOT_CHRONOS_SCREEN);
	watch.setConnectionCallback(connection_callback);
	watch.setNotificationCallback(notification_callback);
	watch.setConfigurationCallback(config_callback);
	watch.setDataCallback(companion_data_callback);
	watch.setRingerCallback(ringer_callback);
	watch.begin();
}

#if OTABOT_PANEL_EXPANDER
/** @brief Read one TCA9554 register. @param wire Shared bus. @param reg Register. @param value Output value. @return Success. */
bool expander_read(TwoWire &wire, uint8_t reg, uint8_t &value) {
	wire.beginTransmission(IO_EXPANDER_ADDR);
	wire.write(reg);
	if (wire.endTransmission(false) != 0) { return false; }
	if (wire.requestFrom((uint8_t)IO_EXPANDER_ADDR, (uint8_t)1) != 1) { return false; }
	value = wire.read();
	return true;
}

/** @brief Write one TCA9554 register. @param wire Shared bus. @param reg Register. @param value Value. @return Success. */
bool expander_write(TwoWire &wire, uint8_t reg, uint8_t value) {
	wire.beginTransmission(IO_EXPANDER_ADDR);
	wire.write(reg);
	wire.write(value);
	return wire.endTransmission() == 0;
}

/**
 * @brief Release the AMOLED panel reset held by the TCA9554 expander.
 *
 * @details The V2 board gates the panel reset on expander bits 0..2 at I2C
 *          0x20. Init commands sent while the panel is held in reset succeed
 *          silently and show nothing, so this must run before gfx->begin().
 *          Raw register writes keep the firmware free of an extra library.
 */
void release_panel_reset() {
	if (!i2c_bus_begin(IIC_SDA, IIC_SCL, 400000)) {
		Serial.println("Panel expander I2C initialization failed");
		return;
	}
	TwoWire &wire = i2c_bus();
	uint8_t config = 0, output = 0;
	if (!expander_read(wire, 0x03, config)) {
		Serial.println("Panel expander not responding");
		return;
	}
	if (!expander_write(wire, 0x03, uint8_t(config & ~IO_EXPANDER_RESET_PINS))) {
		Serial.println("Panel expander configuration failed");
		return;
	}
	(void)expander_read(wire, 0x01, output);
	(void)expander_write(wire, 0x01, uint8_t(output | IO_EXPANDER_RESET_PINS));
	delay(100);
	(void)expander_write(wire, 0x01, uint8_t(output & ~IO_EXPANDER_RESET_PINS));
	delay(300);
	(void)expander_write(wire, 0x01, uint8_t(output | IO_EXPANDER_RESET_PINS));
}

#endif

#if OTABOT_DISPLAY_CO5300
/** @brief Route the shared brightness policy into the AMOLED controller. @param percent Brightness percentage. */
void apply_display_brightness(uint8_t percent) {
	display->setBrightness(uint8_t(uint32_t(percent) * 255 / 100));
}
#endif

/** @brief Send to the panel only the band of canvas rows that changed since the last call. */
void present_frame() {
	static uint32_t shown[LCD_HEIGHT] = {};
	uint16_t *pixels = gfx->getFramebuffer();
	if (!pixels) { return; }
	dirty_rows::Band band = dirty_rows::take(pixels, shown, LCD_WIDTH, LCD_HEIGHT);
	if (dirty_rows::stale()) { band.top = 0; band.bottom = LCD_HEIGHT; dirty_rows::stale() = false; }
	if (band.empty()) { return; }
	display->draw16bitRGBBitmap(0, band.top, pixels + int32_t(band.top) * LCD_WIDTH, LCD_WIDTH, band.bottom - band.top);
#if OTABOT_RUNTIME_DIAGNOSTICS
	static uint32_t frames = 0, rows = 0;
	rows += uint32_t(band.bottom - band.top);
	if (++frames == 300) { Serial.printf("diag present_rows_avg=%lu of %d\n", (unsigned long)(rows / frames), LCD_HEIGHT); frames = rows = 0; }
#endif
}

/** @brief Initialize the buffered canvas; never draw after an allocation failure. */
void init_screen() {
#if OTABOT_PANEL_EXPANDER
	release_panel_reset();
#endif
#if OTABOT_DISPLAY_CO5300
	backlight_bind_display(apply_display_brightness);
#endif
	if (!gfx->begin()) {
		Serial.println("Display/framebuffer initialization failed");
		return;
	}
	screen_ready = true;
	applied_flip = settings_get().flipped;
	imu_orientation().applied = applied_flip;
	gfx->setRotation(applied_flip ? 2 : 0);
	ui_font::bind(gfx, gfx->getFramebuffer(), applied_flip);
	touch_set_flipped(applied_flip);
	gfx->fillScreen(UI_BG);
	present_frame();
	backlight_init(millis());
}

/**
 * @brief Switch pages and invalidate the canvas.
 * @param page Next page.
 * @param now Millisecond timestamp.
 */
void switch_screen(UiPage page, uint32_t now, int8_t direction = 0);
void switch_screen(UiPage page, uint32_t now, int8_t direction) {
	if (page != current_screen && !screens_calling()) {
		if (!direction) { direction = uint8_t(page) > uint8_t(current_screen) ? 1 : -1; }
		page_slide.request(gfx->getFramebuffer(), direction);
	} else { page_slide.reset(); }
	current_screen = page;
	if (value_editor::open()) { value_editor::close(); }
	quick_page::state().open = false; dash_page::close(); calibration_page::close();
	if (page != UiPage::Eyes) { quick_panel::state().open = false; }
	gfx->fillScreen(UI_BG);
	screens_invalidate();
	eyes_state().dirtyInit = false;
	last_frame_ms = now - FRAME_INTERVAL_MS;
}

/**
 * @brief Apply the saved 180-degree mounting orientation and repaint the whole canvas.
 * @param flip True when the device is mounted upside down.
 * @param now Millisecond timestamp.
 */
void apply_display_flip(bool flip, uint32_t now) {
	applied_flip = flip;
	imu_orientation().applied = flip;
	gfx->setRotation(flip ? 2 : 0);
	ui_font::bind(gfx, gfx->getFramebuffer(), flip);
	touch_set_flipped(flip);
	switch_screen(current_screen, now);
}

/**
 * @brief Toggle master sound from the status-bar strip; RAM-only until SAVE.
 * @param now Millisecond timestamp.
 */
void toggle_quick_sound(uint32_t now) {
	CompanionSettings value = settings_get();
	value.sound = !value.sound;
	if (!settings_update(value)) { return; }
	if (value.sound) { sound_request(SoundCue::Tap, now); }
}

uint32_t last_input = 0;	/**< Last touch, BOOT press or automatic page change, for the return to Eyes. */

/**
 * @brief Handle parked-use taps, a utility-page mute toggle, double taps, petting
 * strokes, a hold-to-settings shortcut, contextual vertical gestures, and page swipes.
 * @param now Millisecond timestamp.
 */
touch_ripple::Ripple ripple;	/**< Tap feedback ring, painted over the frame only while it shows. */
bool ripple_shown = false;
track_banner::Banner banner;	/**< New-track banner over the header. */
bool banner_shown = false;
bool wizard_dirty = true;	/**< The first-boot guide needs a redraw. */

/** @brief Hide the quick panel and repaint the eyes unshaded. */
void quick_close() {
	if (!quick_panel::state().open) { return; }
	quick_panel::state().open = false;
	if (value_editor::open()) { value_editor::close(); }
	gfx->fillScreen(UI_BG); eyes_state().dirtyInit = false;
}

/** @brief Route taps to the first-boot guide; a changed phone type restarts like the menu setting. @param tap Tap. @param x X. @param y Y. @param now Timestamp. */
void wizard_touch(bool tap, int16_t x, int16_t y, uint32_t now) {
	if (!tap) { return; }
	setup_wizard::Result result = setup_wizard::tap(x, y);
	if (result == setup_wizard::Result::None) { return; }
	wizard_dirty = true;
	if (result != setup_wizard::Result::Finished) { return; }
	if (settings_get().phone_ios != ios_mode_boot) { Serial.println("Phone type changed; restarting"); Serial.flush(); ESP.restart(); }
	screens_invalidate(); switch_screen(UiPage::Eyes, now);
}

/** @brief Give every gesture to the open slider or color picker. @param scroll Vertical swipe. @param tap Released tap. @param x Tap X. @param y Tap Y. */
void editor_touch(int8_t scroll, bool tap, int16_t x, int16_t y) {
	int16_t at_x = 0, at_y = 0;
	const bool pressed = touch_position(at_x, at_y);
	bool changed = value_editor::drag(pressed, at_x, at_y);
	if (scroll) { changed = value_editor::scroll(scroll) || changed; }
	if (tap) { changed = value_editor::tap(x, y) || changed; }
	if (!changed) { return; }
	if (current_screen == UiPage::Settings) { screens_invalidate(); return; }
	if (!value_editor::open()) {	// Back to the quick panel: repaint the eyes, then frost them again.
		gfx->fillScreen(UI_BG); eyes_state().dirtyInit = false; quick_panel::state().frosted = false;
	}
}

/** @brief Open, close and use the quick panel over Eyes. @return Gesture consumed. */
bool quick_touch(int8_t scroll, int8_t step, bool tap, bool hold, int16_t x, int16_t y, uint32_t now) {
	auto &quick = quick_panel::state();
	if (!quick.open) {
		// Only a drag that starts at the top edge opens it, so petting strokes keep working.
		if (scroll >= 0 || touch_start_y() >= ui_s(quick_panel::EDGE)) { return false; }
		quick.open = true; quick.frosted = false; return true;	// The canvas already holds the eyes to frost.
	}
	if (scroll > 0 || step) { quick_close(); return step == 0; }	// A horizontal swipe also changes page.
	if (hold) { return true; }	// Tiles are chosen in Settings.
	if (tap) {
		UiPage target = quick_panel::tap(x, y);
		if (target != UiPage::Eyes) { switch_screen(target, now); }
	}
	return scroll != 0 || tap;
}

void handle_touch(uint32_t now) {
	int8_t step = touch_poll(now);
	int16_t follow_x = 0, follow_y = 0;
	bool following = touch_position(follow_x, follow_y) && current_screen == UiPage::Eyes &&
		!starting && !shutting_down && !screens_calling();
	eyes_follow(follow_x, follow_y, following, now);
	bool hold = touch_take_hold();
	int16_t x, y;
	bool tap = touch_take_tap(x, y);
	if (tap && current_screen != UiPage::Eyes && !screens_calling()) { ripple.start(x, y, now); }
	if (tap && notification_glow::Supported) { notification_pulse.dismiss(ui_page_events().notifications); }
	bool dbl = touch_take_double();
	int16_t pet_x = 0, pet_y = 0;
	bool pet = touch_take_pet(pet_x, pet_y);
	int8_t scroll = touch_take_scroll();
	if (touch_pressed() || tap || hold || dbl || pet || scroll || step) { last_input = now; }
	UiPage boot_target = boot_button.poll(now, current_screen,
		starting || shutting_down || touch_pressed() || screens_calling());
	if (standby().blocks(now, touch_pressed() || boot_target != current_screen)) { return; }
	if (boot_target != current_screen) {
		last_input = now; backlight_activity(now); switch_screen(boot_target, now); return;
	}
	if (starting || shutting_down) { return; }
	if (setup_wizard::state().active) { wizard_touch(tap, x, y, now); return; }
	if (value_editor::open() && !screens_calling()) { editor_touch(scroll, tap, x, y); return; }
	if (tap && banner.alert && banner.active(now) && y < track_banner::Banner::rows() && !screens_calling()) {
		banner.live = false; switch_screen(UiPage::Notification, now); return;
	}
	if (tap && y < 50 && !screens_calling() && current_screen != UiPage::Eyes &&
		current_screen != UiPage::Settings) {
		toggle_quick_sound(now);
		return;
	}
	if (current_screen == UiPage::Eyes && !screens_calling() && quick_touch(scroll, step, tap, hold, x, y, now)) { return; }
	if (scroll && current_screen != UiPage::Eyes && !screens_calling()) {
		if (current_screen == UiPage::Settings) {
			if (settings_menu_scroll(scroll)) { screens_invalidate(); }
			return;
		}
		UiPage target = screens_scroll(current_screen, scroll);
		// Vertical layers (Clock -> Desk -> Games...) must not borrow the horizontal carousel slide.
		if (target != current_screen) { switch_screen(target, now); page_slide.reset(); }
		return;
	}
	if (hold && current_screen == UiPage::Eyes && !screens_calling()) {
		switch_screen(UiPage::Settings, now);
		return;
	}
	if (hold && current_screen == UiPage::Settings && !screens_calling()) {
		int16_t hold_x = 0, hold_y = 0;
		if (touch_position(hold_x, hold_y) && settings_menu_hold(hold_x, hold_y)) { screens_invalidate(); }
		return;
	}
	if (hold && current_screen != UiPage::Settings && !screens_calling() && screens_hold(current_screen, now)) {
		screens_invalidate();
		return;
	}
	if (pet && current_screen == UiPage::Eyes && !screens_calling()) { eyes_faces_pet(now, pet_x, pet_y); }
	if (tap && current_screen == UiPage::Settings && !screens_calling()) {
		MenuAction action = settings_menu_tap(x, y);
		if (action == MenuAction::Update) { ota_screen_begin(gfx, now); return; }
		else if (action == MenuAction::SdUpdate) { sd_update_screen_begin(gfx, now); return; }
		else if (action == MenuAction::FacesWeb) { ota_screen_begin(gfx, now, true); return; }
		else if (action == MenuAction::Exit) { switch_screen(UiPage::Eyes, now); }
		else if (action == MenuAction::Changed) { screens_invalidate(); }
	} else if (tap && !screens_calling()) {
		if (current_screen == UiPage::Eyes) {
			if (dbl) { eyes_faces_double(now, x, y); }
			else { eyes_faces_tap(now, x, y); }
		} else if (dbl && current_screen == UiPage::Music && y < ui_s(156)) {
			ui_music_request(MusicAction::Next);	// Double tap on the track info skips ahead.
		} else {
			UiPage target = screens_tap(current_screen, x, y, now);
			if (target != current_screen) { switch_screen(target, now); }
		}
	}
	if (step == 0) { return; }
	switch_screen(screens_swipe(current_screen, step), now, step);
}

/** @brief Log a dropped live OBD link once per drop. @param now Timestamp. */
void obd_lost_watch(uint32_t now) {
	static bool live = false;
	bool current = obd_snapshot().status == ObdStatus::Live;
	if (live && !current) { error_log::add(error_log::Code::ObdLost, now); }
	live = current;
}

/** @brief Turn each fired break-timer interval into one local alert with the usual notification cue. @param now Timestamp. */
void break_reminder(uint32_t now) {
	static uint16_t seen = 0;
	if (view_timer().reminders == seen) { return; }
	seen = view_timer().reminders;
	Notification item;
	standby().wake();
	item.app = "OTA BOT"; item.title = tr(Text::BreakTitle); item.message = tr(Text::BreakHint); item.time = "";
	ui_notification(item); backlight_activity(now);
	sound_request(SoundCue::Notification, now);
}

/** @brief Confirm a due break when OTA bot is lifted or shaken, and keep the eyes tired until then. @param now Timestamp. */
void break_ack(uint32_t now) {
	static uint16_t seen = eyes_imu_handled();
	if (eyes_imu_handled() != seen) {
		seen = eyes_imu_handled();
		if (view_timer().acknowledge(now)) { screens_invalidate(); }
	}
	eyes_faces_tired(view_timer().due);
	eyes_faces_car(screens_car_mode);
}

/** @brief Follow new Chronos events without changing screens from BLE callbacks, and return idle pages to Eyes. @param now Timestamp. */
void handle_auto_page(uint32_t now) {
	if (starting || shutting_down) { return; }
	auto_page.hold_ms = uint32_t(settings_get().alert_seconds) * 1000;
	auto_page.open_on_alert = false;	// Alerts show the top banner; a tap on it opens the page.
	UiPage target = auto_page.update(current_screen, ui_page_events(), touch_pressed(), now);
	if (target != current_screen) {
		page_slide.reset();
		last_input = now;
		backlight_activity(now);
		switch_screen(target, now);
	} else if (screens_auto_home(current_screen, now - last_input)) {
		last_input = now;
		switch_screen(UiPage::Eyes, now);
	}
}

/** @brief Follow standby: darken once, wake for calls and finished timers, repaint on return. @param now Timestamp. @return Nothing must be drawn. */
bool standby_poll(uint32_t now) {
	static bool dark = false, finished = false;
	const bool rang = view_timer().finished && !finished;
	finished = view_timer().finished;
	// Drawing stops in standby, so the call is read from the events, not from the last painted page.
	const bool ringing = ui_page_events().call_active && !settings_get().dashboard;
	if (rang || ringing || shutting_down || starting || setup_wizard::state().active) { standby().wake(); }
	if (standby().active == dark) { return dark; }
	dark = standby().active;
	if (dark) {
		quick_close();
		drive_meter().active = false; obd_want(false, 0); link_wanted = false;
		switch_screen(UiPage::Eyes, now); page_slide.reset();
		present_frame();	// Black pixels first: an AMOLED then draws almost nothing.
	} else {
#if OTABOT_DISPLAY_ST7789
		display->displayOn();	// Waits 120 ms for the controller; its memory is kept.
#endif
		last_input = now; backlight_activity(now);
		switch_screen(current_screen, now); page_slide.reset();
		eyes_life_wake(now);
	}
	backlight_standby(dark);
#if OTABOT_DISPLAY_ST7789
	if (dark) { display->displayOff(); }	// Backlight first, so the panel sleeps unseen.
#endif
	return dark;
}

/** @brief Initialize display, snapshot lock, BLE, eyes, and touch before opening the OTA health window. */
void setup() {
	bool power_ready = power_button_init();
	boot_button.begin(millis());
	Serial.begin(115200);
	if (!settings_init()) { Serial.println("Settings storage unavailable; using RAM defaults"); }
	error_log::begin();
	local_alerts::alarm_load();
	setup_wizard::begin();
	if (!power_ready) { Serial.println("PWR button configuration unavailable"); }
	init_screen();
	if (!ui_state_init() || !companion_init()) {
		Serial.println("UI state initialization failed; BLE not started");
		screen_ready = false;
		return;
	}
	ios_mode_boot = settings_get().phone_ios;
	companion_language_init();
	bool ble_ready = false;
	if (ios_mode_boot) { ble_ready = ancs_begin(); }
	else { init_chronos(); ble_ready = watch.isRunning(); }
	if (!drive_log_begin()) { Serial.println("Drive log unavailable"); }
	if (ble_ready && !obd_begin()) { Serial.println("OBD worker unavailable"); }
	ntp_sync_bind([](const tm &t) {
		watch.setTime(t.tm_sec, t.tm_min, t.tm_hour, t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
		clock_time_synced(); screens_invalidate();
	});
	if (!screen_ready) { return; }
	eyes_init(gfx);
	settings_apply();
	eyes_imu_init();
	Serial.println(eyes_imu_ready() ? "IMU ready" : "IMU unavailable; using idle eyes");
	if (!eyes_imu_ready()) { error_log::add(error_log::Code::ImuMissing, millis()); }
	touch_init();
	sound_init(millis());
	network_begin(millis());
	weather_bind_network([] { network_weather_now(millis()); });
	startup.begin(millis());
	last_frame_ms = millis() - FRAME_INTERVAL_MS;
	boot_ready = ble_ready;
	Serial.printf("UI ready, free heap: %lu bytes\n", static_cast<unsigned long>(ESP.getFreeHeap()));
}

/**
 * @brief Wake the backlight on received data and update its touch policy.
 * @param now Millisecond timestamp.
 */
void update_backlight(uint32_t now) {
	uint32_t revision = ui_revision();
	if (revision != activity_revision) {
		activity_revision = revision;
		if (!settings_get().dashboard || current_screen == UiPage::Notification ||
			current_screen == UiPage::Navigation) { backlight_activity(now); }
	}
	backlight_update(now, touch_pressed(), screens_keep_awake() || shutting_down);
}

/** @brief Present the alert ring without contaminating the canvas used for partial redraws. */
void flush_ui(uint16_t *pixels, const notification_glow::Frame &alert) {
	static uint16_t *backup = nullptr;
	if (alert.opacity && pixels) {
		if (!backup) { backup = static_cast<uint16_t *>(psram_alloc(notification_glow::BackupPixels * sizeof(uint16_t))); }
		if (backup) {
			notification_glow::draw(pixels, applied_flip, alert.elapsed, alert.opacity, backup);
			present_frame();
			notification_glow::restore(pixels, applied_flip, backup);
			return;
		}
	}
	present_frame();
}

/** @brief Match the CPU clock to the work, once per change. @param now Timestamp. */
void apply_cpu_speed(uint32_t now) {
	static uint32_t applied = 0;
	CpuLoad load;
	load.updating = ota_status().active || sd_update_status().active;
	load.standby = standby().active;
	load.dimmed = backlight_dimmed(now);
	load.saver = local_alerts::state().battery.saver;
	const uint32_t wanted = cpu_speed_mhz(load);
	if (wanted == applied) { return; }
	applied = wanted;	// A refused change is not retried on every pass.
	if (!setCpuFrequencyMhz(wanted)) { Serial.println("CPU clock change refused"); }
}

/** @brief A short PWR click enters or leaves standby; holding it still powers off. @param now Timestamp. */
void handle_power_click(uint32_t now) {
	if (!power_button_click()) { return; }
	if (standby().active) { standby().wake(); return; }
	if (starting || shutting_down || setup_wizard::state().active || screens_calling()) { return; }
	standby().enter(now);
}

/** @brief Service BLE, battery telemetry and touch, observe OTA boot health, and render complete changed frames. */
void loop() {
	apply_cpu_speed(millis());
	ota_boot_poll(millis(), boot_ready && screen_ready);
	link_poll(millis(), !sd_update_status().active && !ota_status().active);
	network_poll(millis(), !sd_update_status().active && (!ota_status().active || ota_status().faces));
	settings_clock(clock_ready(), uint8_t(watch.getHour(true)));
	if (sd_update_status().active) {
		page_slide.reset();
		sd_update_screen_poll(millis());
		if (!sd_update_status().active) {
			sound_init(millis());
			switch_screen(UiPage::Settings, millis());
		}
		delay(1);
		return;
	}
	if (ota_status().active) {
		page_slide.reset();
		// Automatic setup must not hide the existing trusted USB recovery terminal.
		if (ota_status().faces) { settings_usb_poll(); }
		ota_screen_poll(millis());
		if (!ota_status().active) {
			sound_init(millis());
			switch_screen(UiPage::Settings, millis());
		}
		delay(1);
		return;
	}
	handle_power_button(watch, display, screen_ready, millis());
	settings_usb_poll();
	if (!ios_mode_boot) {
		watch.loop();
		companion_poll(watch, millis(), clock_ready());
		music_android_poll(watch);
	}
	delay(1);
	if (!screen_ready) { return; }
	uint32_t now = millis();
	bool preview = power_button_preview(now);
	if (preview != shutting_down) {
		shutting_down = preview;
		if (preview) { shutdown_animation.begin_shutdown(now); }
		backlight_activity(now);
		switch_screen(current_screen, now);
	}
#if OTABOT_RUNTIME_DIAGNOSTICS
	runtime_diagnostics::poll(now);
#endif
	handle_power_click(now);
	handle_touch(now);
	if (ota_status().active || sd_update_status().active) { return; }
	eyes_imu_poll(now);
	bool flip = imu_orientation().target(settings_get().flipped);
	if (!touch_pressed() && flip != applied_flip) {
		apply_display_flip(flip, now);
	}
	handle_auto_page(now);
	if (quick_panel::state().open && uint32_t(now - last_input) >= quick_panel::IDLE_CLOSE_MS) { quick_close(); }
	if (!ios_mode_boot && weather_sync_due(now, watch.isConnected(), watch.isSubscribed())) { watch.syncRequest(); }
	battery_sample(now);
	error_log::poll(now);
	local_alerts::poll(now, clock_ready(), uint8_t(watch.getHour(true)), uint8_t(watch.getMinute()),
		int16_t(watch.getDayofYear()), touch_pressed());
	obd_lost_watch(now);
	if (charging_poll(now)) { sound_request(SoundCue::Charging, now); eyes_faces_hold(HAPPY, now + 2500); }
	eyes_life_battery(local_alerts::state().battery.saver);
	if (charging_disconnected()) { sound_request(SoundCue::Unplugged, now); }
	if (!ios_mode_boot) { battery_chronos_poll(watch); }
	view_timer().tick(now);
	break_reminder(now);
	break_ack(now);
	const bool asleep = standby_poll(now);
	const auto events = ui_page_events();
	sound_poll(now, events, current_screen == UiPage::Eyes && !screens_calling(),
		view_timer().resting, view_timer().finished);
	update_backlight(now);
	static bool was_dimmed = false;
	const bool dimmed = backlight_dimmed(now);
	if (was_dimmed && !dimmed) { eyes_life_wake(now); }
	was_dimmed = dimmed;
	if (asleep) { delay(20); return; }	// Touch, phone and timers are still polled 50 times a second.
	// The power saver slows frames to 20 fps; an idle-dimmed screen needs only 10 fps.
	const uint32_t interval = backlight_dimmed(now) ? 100u : (local_alerts::state().battery.saver ? 50u : FRAME_INTERVAL_MS);
	const uint32_t elapsed = uint32_t(now - last_frame_ms);
	if (elapsed < interval) {
		// Touch is read every 10 ms at most: let the CPU idle between polls, unless notes are being timed.
		if (interval - elapsed > 4 && !sound_busy()) { delay(4); }
		return;
	}
	last_frame_ms = now;
	if (shutting_down) {
		if (!shutdown_animation.draw(gfx, now, UI_TEXT)) { gfx->fillScreen(UI_BG); }
		present_frame();
		return;
	}
	if (starting) {
		if (startup.draw(gfx, now, UI_TEXT)) { present_frame(); return; }
		starting = false;
		eyes_faces_greet(now);
		sound_request(SoundCue::Startup, now);
		switch_screen(UiPage::Eyes, now);
	}
	if (setup_wizard::state().active) {
		if (wizard_dirty) { setup_wizard::draw(gfx); present_frame(); wizard_dirty = false; }
		return;
	}
#if OTABOT_RUNTIME_DIAGNOSTICS
	uint32_t draw_started = micros();
#endif
	auto *pixels = gfx->getFramebuffer();
	const auto alert = notification_pulse.update(events.notifications, now);
	bool changed = page_slide.paint(pixels, now, applied_flip);
	if (!changed) {
		changed = screens_draw(gfx, watch, current_screen, now, pixels, applied_flip);
		if (current_screen == UiPage::Eyes && !screens_calling()) {
			const bool quick = quick_panel::state().open;
			if (changed) { eyes_state().dirtyInit = false; }
			// While the panel is open the eyes freeze under a blur made once, so the frame cost stays low.
			if (!quick || !quick_panel::state().frosted) { eyes_update(now); }
			if (quick) { quick_panel::draw(gfx, pixels); }
			changed = true;
		}
		if (changed) { page_slide.after_draw(pixels, now, applied_flip); }
	}
#if OTABOT_RUNTIME_DIAGNOSTICS
	uint32_t draw_finished = micros();
#endif
	banner.update(events.tracks, current_screen != UiPage::Music && !screens_calling(), now);
	if (banner.notify(events.notifications, current_screen != UiPage::Notification && !screens_calling(), now)) { eyes_life_notify(now); }
	const bool present = changed || alert.refresh || ripple.active(now) || ripple_shown || banner.active(now) || banner_shown;
	if (present) {
		banner.paint(gfx, pixels, applied_flip, now);
		ripple.paint(pixels, applied_flip, now);
		flush_ui(pixels, alert);
		ripple_shown = ripple.saved; banner_shown = banner.saved;
		ripple.restore(pixels, applied_flip);
		banner.restore(pixels, applied_flip);
	}
#if OTABOT_RUNTIME_DIAGNOSTICS
	runtime_diagnostics::metrics.record(draw_started, draw_finished, present ? micros() : draw_finished);
#endif
}

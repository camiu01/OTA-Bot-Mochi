/**
 * @file local_alerts.cpp
 * @brief Turn local_alerts policy events into local notifications, sounds and the power saver.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "local_alerts.h"
#include "ui_state.h"
#include "i18n.h"
#include "../power/backlight.h"
#include "../power/battery.h"
#include "../power/charging.h"
#include "../sound/sound.h"

namespace local_alerts {
namespace {
/** @brief Brightness ceiling while the power saver is on. */
constexpr uint8_t SAVER_BRIGHTNESS = 20;

/** @brief Post one local alert like the break reminder does. @param title Title. @param hint Message. @param now Milliseconds. */
void post(Text title, Text hint, uint32_t now) {
	Notification item;
	item.app = "MOCHI"; item.title = tr(title); item.message = tr(hint); item.time = "";
	ui_notification(item); backlight_activity(now);
	sound_request(SoundCue::Notification, now);
}
}

void poll(uint32_t now, bool clock_ok, uint8_t hour, uint8_t minute, int16_t day, bool activity) {
	State &value = state();
	if (value.battery.update(battery_percent(), charging_active())) { post(Text::LowBatteryTitle, Text::LowBatteryHint, now); }
	backlight_cap(value.battery.saver ? SAVER_BRIGHTNESS : 100);
	if (value.release.update(release_check::state())) { post(Text::UpdateTitle, Text::UpdateHint, now); }
	if (value.alarm.save_due(now)) { alarm_set(value.alarm.minute); }
	if (value.alarm.update(clock_ok, hour, minute, day)) { post(Text::AlarmTitle, Text::AlarmHint, now); }
	if (value.sit.update(now, activity)) { post(Text::SitTitle, Text::SitHint, now); }
	value.stats.update(now, clock_ok ? day : -1, ui_page_events().notifications, activity);
}
}

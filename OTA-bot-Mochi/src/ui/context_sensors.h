/**
 * @file context_sensors.h
 * @brief SENSORS page: paired nodes, one node's readings, and pairing with confirmation on screen.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "screens.h"
#include "ui_theme.h"
#include "i18n.h"
#include "tile_icons.h"
#include "../link/link_sensors.h"
#include <Arduino_GFX_Library.h>
#include <stdio.h>

/** @brief Session-only view: the opened node and an armed FORGET. */
struct SensorView { int8_t open = -1; bool sure = false; };
inline SensorView &sensor_view() { static SensorView view; return view; }

/** @brief Format one reading with its unit. @param out Buffer. @param size Capacity. @param r Reading. */
inline void sensor_text(char *out, size_t size, const LinkReading &r) {
	const double v = r.milli / 1000.0;
	if (r.milli == LINK_NO_READING) { snprintf(out, size, "--"); return; }
	switch (r.kind) {
		case LinkKind::Temperature: snprintf(out, size, "%.1f C", v); break;
		case LinkKind::Humidity: snprintf(out, size, "%.0f %%", v); break;
		case LinkKind::Pressure: snprintf(out, size, "%.0f hPa", v); break;
		case LinkKind::Distance:
			if (v > -1 && v < 1) { snprintf(out, size, "%.0f cm", v * 100); } else { snprintf(out, size, "%.2f m", v); }
			break;
		case LinkKind::Voltage: snprintf(out, size, "%.2f V", v); break;
		default: snprintf(out, size, "%.2f", v);
	}
}
/** @brief Label of a reading. @param kind Kind. @return Text. */
inline Text sensor_label(LinkKind kind) {
	static constexpr Text labels[] = {Text::SensorValue, Text::SensorTemperature, Text::SensorHumidity,
		Text::SensorPressure, Text::SensorDistance, Text::SensorVoltage};
	return labels[uint8_t(kind) <= uint8_t(LinkKind::Voltage) ? uint8_t(kind) : 0];
}
/** @brief Map a list row to its peer; the robot is not listed. @param row Row. @return Index in peers(), or -1. */
inline int8_t sensor_at(uint8_t row) {
	const LinkPeers &peers = link_hub().peers();
	for (uint8_t i = 0; i < peers.count; ++i) {
		if (peers.peer[i].id.role == LinkRole::Sensor && !row--) { return int8_t(i); }
	}
	return -1;
}
/** @brief Node state in one word. @param i Peer. @param now Time. @return Text. */
inline Text sensor_state(uint8_t i, uint32_t now) {
	return link_hub().live(i, now) ? Text::SensorLive : Text::SensorSilent;
}
/** @brief The only button of this page. @param gfx Canvas. @param label Text. @param accent Primary action. */
inline void sensor_button(Arduino_GFX *gfx, Text label, bool accent) {
	ui_button(gfx, ui_s(6), ui_s(228), ui_s(228), ui_s(30), tr(label), accent);
}

/** @brief Draw the paired nodes with their first two readings. @param gfx Canvas. @param now Time. */
inline void sensor_list_draw(Arduino_GFX *gfx, uint32_t now) {
	const LinkHub &hub = link_hub();
	if (!hub.radio) { ui_center(gfx, tr(Text::SensorRadio), 128, 1, UI_WARM); return; }
	if (!hub.sensors()) {
		tile_icons::draw(gfx, UiPage::DriveSensors, ui_s(120), ui_s(98), ui_s(28), UI_MUTED);
		ui_center(gfx, tr(Text::SensorNone), 132, 1, UI_TEXT);
	}
	for (uint8_t row = 0; row < hub.sensors(); ++row) {
		const uint8_t i = uint8_t(sensor_at(row));
		const int16_t x = row % 2 ? 122 : 6, y = int16_t(56 + row / 2 * 57);
		const bool live = hub.live(i, now);
		ui_box(gfx, ui_s(x), ui_s(y), ui_s(112), ui_s(53), UI_CARD, true);
		ui_label(gfx, hub.peers().peer[i].id.name, ui_s(x + 12), ui_s(y + 3), ui_s(96), 1, live ? UI_ACCENT : UI_MUTED);
		if (!live) { ui_label(gfx, tr(Text::SensorSilent), ui_s(x + 12), ui_s(y + 19), ui_s(96), 1, UI_MUTED); }
		for (uint8_t k = 0; live && k < hub.node(i).data.count && k < 2; ++k) {
			char text[20]; sensor_text(text, sizeof(text), hub.node(i).data.reading[k]);
			ui_label(gfx, text, ui_s(x + 12), ui_s(y + 19 + k * 16), ui_s(96), 1, UI_TEXT);
		}
	}
	sensor_button(gfx, Text::SensorAdd, !hub.sensors());
}
/** @brief Draw every reading of one node. @param gfx Canvas. @param i Peer. @param now Time. */
inline void sensor_detail_draw(Arduino_GFX *gfx, uint8_t i, uint32_t now) {
	const LinkHub &hub = link_hub();
	const bool live = hub.live(i, now);
	ui_label(gfx, hub.peers().peer[i].id.name, ui_s(14), ui_s(56), ui_s(130), 1, UI_ACCENT);
	ui_label(gfx, tr(sensor_state(i, now)), ui_s(158), ui_s(56), ui_s(74), 1, UI_MUTED);
	for (uint8_t k = 0; k < hub.node(i).data.count; ++k) {
		const LinkReading &r = hub.node(i).data.reading[k];
		const int16_t x = k % 2 ? 122 : 6, y = int16_t(73 + k / 2 * 38);
		char text[20]; sensor_text(text, sizeof(text), r);
		ui_box(gfx, ui_s(x), ui_s(y), ui_s(112), ui_s(35), UI_CARD, true);
		ui_label(gfx, tr(sensor_label(r.kind)), ui_s(x + 12), ui_s(y + 3), ui_s(96), 1, UI_MUTED);
		ui_label(gfx, text, ui_s(x + 12), ui_s(y + 18), ui_s(96), 1, live ? UI_TEXT : UI_MUTED);
	}
	sensor_button(gfx, sensor_view().sure ? Text::SensorSure : Text::SensorForget, sensor_view().sure);
}
/** @brief Draw the pairing step. @param gfx Canvas. @param now Time. */
inline void sensor_pairing_draw(Arduino_GFX *gfx, uint32_t now) {
	const LinkHub &hub = link_hub();
	const LinkPairing step = hub.pairing();
	char text[24];
	ui_card(gfx, 62, 152);
	if (step == LinkPairing::Open) {
		ui_center(gfx, tr(Text::SensorSearch), 92, 1, UI_TEXT);
		ui_center(gfx, tr(Text::SensorBoot), 116, 1, UI_MUTED);
		snprintf(text, sizeof(text), "%u", hub.seconds(now));
		ui_center(gfx, text, 150, 3, UI_ACCENT);
	} else if (step == LinkPairing::Found || step == LinkPairing::Waiting) {
		const LinkPeer &p = hub.found();
		ui_center(gfx, p.id.name, 96, 2, UI_ACCENT);
		snprintf(text, sizeof(text), "%02X:%02X", p.mac[4], p.mac[5]);
		ui_center(gfx, text, 130, 1, UI_MUTED);
		ui_center(gfx, tr(step == LinkPairing::Found ? Text::SensorAsk : Text::SensorWait), 164, 1, UI_TEXT);
	} else {
		ui_center(gfx, tr(step == LinkPairing::Full ? Text::SensorFull : Text::SensorFailed), 132, 1, UI_WARM);
	}
	sensor_button(gfx, step == LinkPairing::Found ? Text::SensorPair : Text::SensorCancel, step == LinkPairing::Found);
}
/** @brief Draw the SENSORS page. @param gfx Canvas. @param now Time. */
inline void sensors_draw(Arduino_GFX *gfx, uint32_t now) {
	gfx->fillRect(0, ui_s(54), ui_s(240), ui_s(206), UI_BG);
	SensorView &view = sensor_view();
	if (view.open >= link_hub().peers().count) { view = SensorView{}; }
	if (link_hub().pairing() != LinkPairing::Closed) { sensor_pairing_draw(gfx, now); }
	else if (view.open >= 0) { sensor_detail_draw(gfx, uint8_t(view.open), now); }
	else { sensor_list_draw(gfx, now); }
}
/** @brief Handle a tap; FORGET needs a second tap. @param x Pixel X. @param y Pixel Y. @param now Time. @return Redraw needed. */
inline bool sensors_tap(int16_t x, int16_t y, uint32_t now) {
	LinkHub &hub = link_hub(); SensorView &view = sensor_view();
	if (y < ui_s(56) || x < ui_s(6) || x >= ui_s(234)) { return false; }
	const bool button = y >= ui_s(228) && y < ui_s(258);
	if (hub.pairing() != LinkPairing::Closed) {
		if (!button) { return false; }
		if (hub.pairing() == LinkPairing::Found) { hub.accept(now); } else { hub.close(now); }
	} else if (view.open >= 0) {
		if (!button) { view = SensorView{}; }
		else if (!view.sure) { view.sure = true; }
		else { hub.forget(uint8_t(view.open)); view = SensorView{}; }
	} else if (button) {
		if (!hub.radio) { return false; }
		hub.open(now);
	} else {
		const int16_t row = int16_t((y - ui_s(56)) / ui_s(57) * 2 + (x >= ui_s(120)));
		view.open = row < LINK_MAX_SENSORS ? sensor_at(uint8_t(row)) : int8_t(-1);
	}
	return true;
}

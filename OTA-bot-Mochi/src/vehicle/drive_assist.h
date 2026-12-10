/**
 * @file drive_assist.h
 * @brief Pure driving policies: engine-hot and low-battery warnings, a two-hour break
 * reminder, an estimated fuel rate, and the start of a live OBD link.
 * @details Fed with OBD snapshots only while a Drive page polls the dongle: time on other
 * pages is never counted as driving, and fifteen minutes away from Drive count as a break.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>
#include "obd_state.h"

/** @brief Values polled on every Drive page for the warnings and the fuel estimate (ObdValue bits). */
constexpr uint32_t DRIVE_ASSIST_VALUES = (uint32_t(1) << OBD_V_COOLANT) | (uint32_t(1) << OBD_V_BATTERY) | (uint32_t(1) << OBD_V_MAF);

/** @brief Driving reminders derived from the OBD snapshot. */
struct DriveAssist {
	static constexpr uint32_t BREAK_MS = 2UL * 60 * 60 * 1000;	/**< Continuous driving before a break reminder. */
	static constexpr uint32_t REST_MS = 15UL * 60 * 1000;	/**< Standstill that counts as a break. */
	static constexpr uint32_t GAP_MS = 5000;	/**< Longer update gaps mean Drive was hidden: not counted. */
	static constexpr float HOT_C = 105.0f;	/**< Coolant warning threshold. */
	static constexpr float LOW_V = 12.0f;	/**< Battery warning threshold with the engine off. */
	static constexpr float MOVING_KMH = 5.0f;

	/** @brief One evaluation. */
	struct Result {
		bool hot = false, low_battery = false, break_due = false, link_started = false, fuel_valid = false;
		float coolant = 0, battery = 0, fuel_l100 = 0;
	};

	uint32_t driving_ms = 0, last = 0, still_since = 0;
	bool has_last = false, was_live = false;

	/**
	 * @brief Update the reminders.
	 * @param d OBD snapshot. @param now Milliseconds.
	 * @return Warnings, break reminder, fuel estimate and a link-start edge.
	 */
	Result update(const VehicleData &d, uint32_t now) {
		Result r;
		const bool live = d.status == ObdStatus::Live;
		r.link_started = live && !was_live;
		was_live = live;
		uint32_t dt = has_last ? uint32_t(now - last) : 0;
		if (dt > GAP_MS) { dt = 0; }
		last = now; has_last = true;
		const bool speed = live && (d.valid & OBD_SPEED);
		if (speed && d.speed > MOVING_KMH) { driving_ms += dt; still_since = now; }
		else if (uint32_t(now - still_since) >= REST_MS) { driving_ms = 0; }
		r.break_due = driving_ms >= BREAK_MS;
		if (live && (d.valid & obd_bit(OBD_V_COOLANT))) { r.coolant = d.value[OBD_V_COOLANT]; r.hot = r.coolant >= HOT_C; }
		if (live && (d.valid & obd_bit(OBD_V_BATTERY))) {
			r.battery = d.value[OBD_V_BATTERY];
			const bool engine_off = !(d.valid & OBD_RPM) || d.rpm < 300;
			r.low_battery = r.battery > 1 && r.battery < LOW_V && engine_off;
		}
		// Petrol estimate: MAF g/s over a 14.7 air-fuel ratio and 745 g/L, per 100 km at the current speed.
		if (speed && (d.valid & obd_bit(OBD_V_MAF)) && d.speed > 10) {
			r.fuel_l100 = d.value[OBD_V_MAF] * 3600.0f / (14.7f * 745.0f) / d.speed * 100.0f;
			r.fuel_valid = true;
		}
		return r;
	}
};

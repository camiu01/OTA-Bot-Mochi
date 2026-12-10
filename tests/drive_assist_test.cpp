/**
 * @file drive_assist_test.cpp
 * @brief Engine-hot and car-battery warnings, the two-hour break reminder, fuel estimate and link edge.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/vehicle/drive_assist.h"
#include <assert.h>
#include <iostream>

/** @brief A live snapshot at a given speed. */
static VehicleData live(float speed) {
	VehicleData d;
	d.status = ObdStatus::Live;
	d.valid = OBD_SPEED | OBD_RPM;
	d.speed = speed; d.rpm = speed > 0 ? 2000 : 0;
	return d;
}

/** @brief Warnings need their value and the right engine state. */
static void warning_checks() {
	DriveAssist a;
	VehicleData d = live(50);
	assert(a.update(d, 0).link_started && !a.update(d, 100).link_started);
	d.valid |= obd_bit(OBD_V_COOLANT); d.value[OBD_V_COOLANT] = 104;
	assert(!a.update(d, 200).hot);
	d.value[OBD_V_COOLANT] = 108;
	assert(a.update(d, 300).hot);
	d.valid |= obd_bit(OBD_V_BATTERY); d.value[OBD_V_BATTERY] = 11.6f;
	assert(!a.update(d, 400).low_battery);	// Engine running: alternator readings are ignored.
	d.rpm = 0;
	assert(a.update(d, 500).low_battery);
	d.status = ObdStatus::Scanning;
	DriveAssist::Result off = a.update(d, 600);
	assert(!off.hot && !off.low_battery);
}

/** @brief Two hours of motion trigger the reminder; a long stop or hidden Drive does not count. */
static void break_checks() {
	DriveAssist a;
	uint32_t t = 0;
	for (; t < DriveAssist::BREAK_MS - 1000; t += 1000) { assert(!a.update(live(80), t).break_due); }
	t += 10000;	// A gap longer than GAP_MS: Drive was hidden, nothing counted.
	assert(!a.update(live(80), t).break_due);
	t += 1000;
	assert(!a.update(live(80), t).break_due);
	t += 1000;
	assert(a.update(live(80), t).break_due);
	for (uint32_t end = t + DriveAssist::REST_MS + 1000; t < end; t += 1000) { a.update(live(0), t); }
	assert(!a.update(live(80), t).break_due);
}

/** @brief MAF and speed give a plausible petrol rate. */
static void fuel_checks() {
	DriveAssist a;
	VehicleData d = live(100);
	assert(!a.update(d, 0).fuel_valid);
	d.valid |= obd_bit(OBD_V_MAF); d.value[OBD_V_MAF] = 20;
	DriveAssist::Result r = a.update(d, 100);
	assert(r.fuel_valid && r.fuel_l100 > 6.5f && r.fuel_l100 < 6.7f);
	d.speed = 5;
	assert(!a.update(d, 200).fuel_valid);
	assert((DRIVE_ASSIST_VALUES >> OBD_V_COOLANT) & 1);
}

int main() {
	warning_checks();
	break_checks();
	fuel_checks();
	std::cout << "drive assist tests passed\n";
	return 0;
}

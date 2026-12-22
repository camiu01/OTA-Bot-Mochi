/**
 * @file charging.cpp
 * @brief Read AXP2101 identity, current direction and battery voltage without changing charger configuration.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "charging.h"
#include "../../pin_config.h"
#if OTABOT_HAS_AXP2101
#include "../bus/i2c_bus.h"

namespace {
ChargingTracker tracker;
ChargingTracker power_tracker;
bool unplugged = false;
uint32_t sampled_at = 0;
bool sampled = false;

/** @brief Read one PMU status byte on the main task. @param reg Register. @param value Output. @return Complete response. */
bool read_status(uint8_t reg, uint8_t &value) {
	TwoWire &wire = i2c_bus();
	wire.beginTransmission(0x34); wire.write(reg);
	if (wire.endTransmission(false) != 0 || wire.requestFrom(uint8_t(0x34), uint8_t(1)) != 1) { return false; }
	value = uint8_t(wire.read());
	return true;
}
}
#endif

bool charging_poll(uint32_t now) {
#if OTABOT_HAS_AXP2101
	unplugged = false;
	if (sampled && uint32_t(now - sampled_at) < 500) { return false; }
	sampled = true; sampled_at = now;
	uint8_t identity = 0, status = 0, power = 0;
	if (!i2c_bus_begin(IIC_SDA, IIC_SCL, 400000) || !read_status(0x03, identity) ||
		identity != 0x4A || !read_status(0x01, status) || !read_status(0x00, power)) {
		power_tracker.update(ChargeState::Unknown);
		return tracker.update(ChargeState::Unknown);
	}
	// AXP2101 REG01[6:5] reports battery current direction; USB power alone is not charging.
	uint8_t direction = (status >> 5) & 3;
	// REG00[5] is VBUS-good, independent of current direction and charge completion.
	bool was_connected = power_tracker.state() == ChargeState::Charging;
	power_tracker.update(direction == 3 ? ChargeState::Unknown :
		(power & 0x20 ? ChargeState::Charging : ChargeState::Idle));
	unplugged = was_connected && power_tracker.state() == ChargeState::Idle;
	ChargeState state = direction == 1 ? ChargeState::Charging : ChargeState::Idle;
	return tracker.update(direction == 3 ? ChargeState::Unknown : state);
#else
	(void)now;
	return false;
#endif
}

bool charging_disconnected() {
#if OTABOT_HAS_AXP2101
	return unplugged;
#else
	return false;
#endif
}

bool charging_active() {
#if OTABOT_HAS_AXP2101
	return tracker.state() == ChargeState::Charging;
#else
	return false;
#endif
}

bool axp2101_battery_mv(uint16_t &mv) {
#if OTABOT_HAS_AXP2101
	uint8_t identity = 0, status = 0, high = 0, low = 0;
	if (!i2c_bus_begin(IIC_SDA, IIC_SCL, 400000) || !read_status(0x03, identity) ||
		identity != 0x4A || !read_status(0x00, status) || !(status & 0x08) ||
		!read_status(0x34, high) || !read_status(0x35, low)) { return false; }
	// AXP2101 REG34[4:0]/REG35 hold the battery ADC as a 13-bit millivolt value (datasheet 6.13.2.7).
	mv = uint16_t(((high & 0x1F) << 8) | low);
	return true;
#else
	(void)mv;
	return false;
#endif
}

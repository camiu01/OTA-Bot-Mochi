/**
 * @file ble_link.h
 * @brief Shared encryption guard for the ANCS and AMS clients on one iPhone link.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <NimBLEDevice.h>

/**
 * @brief Require an encrypted link, starting security only when it is not yet encrypted.
 * @details OTA bot is the peripheral, so every secureConnection() sends a new Security
 * Request. iOS can ignore one on an already encrypted link; NimBLE then blocks for its
 * 30 s SMP timeout and reports failure, which kept AMS from ever subscribing.
 * @param client Connected iPhone.
 * @return True when the link is encrypted.
 */
inline bool ble_link_secure(NimBLEClient *client) {
	if (!client || !client->isConnected()) { return false; }
	return client->getConnInfo().isEncrypted() || client->secureConnection();
}

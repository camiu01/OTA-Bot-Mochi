/**
 * @file talk_policy.h
 * @brief When an automatic face may speak: rarely, at random moments, and never right after an answer.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../settings/settings_model.h"

struct TalkPolicy {
	static constexpr uint32_t REPLY_QUIET_MS = 60000;
	uint32_t next = 0;
	uint8_t planned = TALK_LEVELS;	/**< Level the pending phrase was planned for. */

	/** @brief Pick the next moment inside the window of a level. @param now Timestamp. @param level Talk level. @param choice Random input. @param reply Just answered the user: stay quiet for a minute. */
	void plan(uint32_t now, uint8_t level, uint32_t choice, bool reply) {
		uint16_t least, most;
		settings_talk_window(level, least, most);
		uint32_t wait = uint32_t(least) * 1000 + choice % (uint32_t(most - least) * 1000 + 1);
		if (reply && wait < REPLY_QUIET_MS) { wait = REPLY_QUIET_MS; }
		next = now + wait; planned = level;
	}
	/** @brief Decide whether a new automatic face speaks, planning the following phrase when it does. @param now Timestamp. @param level Talk level. @param silent Car mode without permission. @param choice Random input. @return Speak now. */
	bool speak(uint32_t now, uint8_t level, bool silent, uint32_t choice) {
		if (level != planned) { plan(now, level, choice, false); }
		if (!level || silent || int32_t(now - next) < 0) { return false; }
		plan(now, level, choice, false);
		return true;
	}
};

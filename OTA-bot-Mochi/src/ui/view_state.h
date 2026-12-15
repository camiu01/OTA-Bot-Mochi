/**
 * @file view_state.h
 * @brief Session-only route presentation and bounded non-blocking desk timer.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>

/** @brief Countdowns (5, 15, adjustable Pomodoro, tea 3, pasta 10), an adjustable repeating break reminder, a custom countdown and a stopwatch. */
class DeskTimer {
	uint32_t last = 0;
	/** @brief Clamp a stepped length. @param value Current. @param minutes Steps of `step` minutes. @param step Step. @param low Min. @param high Max. @return Length (ms). */
	static uint32_t stepped(uint32_t value, int16_t minutes, uint32_t step, uint32_t low, uint32_t high) {
		int64_t next = int64_t(value) + int64_t(minutes) * int64_t(step);
		return uint32_t(next < int64_t(low) ? low : (next > int64_t(high) ? high : next));
	}
public:
	static constexpr uint8_t POMODORO = 2, BREAK = 5, CUSTOM = 6, STOPWATCH = 7, MODES = 8;
	static constexpr uint32_t LENGTH[MODES] = {300000, 900000, 1500000, 180000, 600000, 1800000, 0, 0};
	static constexpr uint32_t MINUTE = 60000, CUSTOM_MAX = 180 * MINUTE;
	static constexpr uint32_t FOCUS_MIN = 5 * MINUTE, FOCUS_MAX = 90 * MINUTE, EVERY_MIN = 10 * MINUTE, EVERY_MAX = 120 * MINUTE;
	uint32_t custom = 10 * MINUTE;	/**< Custom countdown length, 1..180 min, RAM-only. */
	uint32_t focus = 25 * MINUTE;	/**< Pomodoro focus length, 5..90 min in 5 min steps, RAM-only. */
	uint32_t every = 30 * MINUTE;	/**< Break reminder interval, 10..120 min in 5 min steps, RAM-only. */
	static constexpr uint32_t STOPWATCH_MAX = 359999000;	/**< 99:59:59, then the stopwatch stops. */
	uint8_t mode = POMODORO;
	uint32_t remaining = 1500000;	/**< Countdown left, or elapsed time in stopwatch mode (ms). */
	bool running = false, finished = false, resting = false;
	bool due = false;	/**< A break reminder fired and was not acknowledged yet. */
	uint16_t reminders = 0;	/**< Break reminders fired; the main loop turns each into one alert. */
	uint16_t sessions = 0;	/**< Completed Pomodoro focus phases this session. */
	/** @brief Reset without starting. @param now Timestamp. */
	void reset(uint32_t now) {
		remaining = length();
		last = now; running = finished = resting = due = false;
	}
	/** @brief Pomodoro rest: a fifth of the focus, whole minutes, at least one. @return Milliseconds. */
	uint32_t rest() const { uint32_t m = focus / MINUTE / 5; return (m ? m : 1) * MINUTE; }
	/** @brief Advance across rollover, pause, and one Pomodoro work/rest pair. @param now Timestamp. */
	void tick(uint32_t now) {
		uint32_t delta = now - last; last = now;
		if (!running) { return; }
		if (mode == STOPWATCH) {
			remaining = delta < STOPWATCH_MAX - remaining ? remaining + delta : STOPWATCH_MAX;
			if (remaining == STOPWATCH_MAX) { running = false; finished = true; }
			return;
		}
		if (delta < remaining) { remaining -= delta; return; }
		delta -= remaining;
		if (mode == BREAK) {	// Fire once and start the next interval; a long gap does not stack alerts.
			++reminders; due = true; remaining = every - delta % every; return;
		}
		if (mode == POMODORO && !resting) {
			++sessions; resting = true; remaining = rest();
			if (delta < remaining) { remaining -= delta; return; }
		}
		remaining = 0; running = false; finished = true;
	}
	/** @brief Start, pause, resume, or restart completed timer. @param now Timestamp. */
	void toggle(uint32_t now) {
		tick(now);
		if (finished) { reset(now); }
		running = !running; last = now;
	}
	/** @brief Confirm a pending break and restart the interval from now. @param now Timestamp. @return A break was pending. */
	bool acknowledge(uint32_t now) {
		tick(now);
		if (!due) { return false; }
		due = false; remaining = every; return true;
	}
	/** @brief Current mode's countdown length. @return Milliseconds, 0 for the stopwatch. */
	uint32_t length() const {
		return mode == CUSTOM ? custom : (mode == POMODORO ? focus : (mode == BREAK ? every : LENGTH[mode]));
	}
	/** @brief Whether paused side taps change this mode's length. @return Adjustable. */
	bool adjustable() const { return mode == CUSTOM || mode == POMODORO || mode == BREAK; }
	/** @brief Change a paused length: custom by 1 min (1..180), Pomodoro focus (5..90) and break interval (10..120) by 5 min. @param steps Signed steps. @param now Timestamp. @return Changed. */
	bool adjust(int16_t steps, uint32_t now) {
		if (!adjustable() || running) { return false; }
		if (mode == CUSTOM) { custom = stepped(custom, steps, MINUTE, MINUTE, CUSTOM_MAX); }
		if (mode == POMODORO) { focus = stepped(focus, steps, 5 * MINUTE, FOCUS_MIN, FOCUS_MAX); }
		if (mode == BREAK) { every = stepped(every, steps, 5 * MINUTE, EVERY_MIN, EVERY_MAX); }
		reset(now); return true;
	}
	/** @brief Select the next mode; reset paused. @param now Timestamp. */
	void cycle(uint32_t now) { mode = (mode + 1) % MODES; reset(now); }
};

/** @brief Resolve temporary override or default. @param preference Saved/RAM default. @return Large layout. */
bool view_route_large(bool preference);
/** @brief Set a session-only layout. @param mode -1 default, 0 details, 1 large. */
void view_route_temporary(int8_t mode);
/** @brief Restore boot-like session state; never touch NVS. */
void view_reset();
/** @brief Track presentation changes for immediate redraw. @return Revision. */
uint32_t view_revision();
/** @brief Access the single session timer. @return Timer. */
DeskTimer &view_timer();

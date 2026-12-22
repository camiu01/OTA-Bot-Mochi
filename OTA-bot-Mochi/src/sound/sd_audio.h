/**
 * @file sd_audio.h
 * @brief Worker-only, read-only SDMMC WAV playback with atomic last-attempt diagnostics.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../../pin_config.h"
#include "wav_reader.h"
#include "sound.h"
#include "../diagnostics/device_status.h"
#include "../bus/sd_owner.h"
#if OTABOT_HAS_SD_AUDIO
#include <SD_MMC.h>
#include <cstdio>
#include <esp_log.h>

/** @brief Confine card mounting, file handles, and PCM decoding to the audio worker. */
class SdAudio {
public:
	/** @brief Open a fixed cue or reaction-family path lazily, with generic face fallback; never format a card. @param cue SoundCue ordinal. @param face Expression name whose own WAV is tried first, or null. @return Valid file ready. */
	bool start(uint8_t cue, const char *face = nullptr) {
		stop();
		static const char *const paths[] = {"ambient", "mood", "tap", "face", "notification", "rest", "done", "call", "test", "startup", "charging", "unplugged"};
		static const char *const families[] = {"face-bright", "face-warm", "face-soft", "face-bounce", "face-flat"};
		static_assert(sizeof(paths) / sizeof(paths[0]) == uint8_t(SoundCue::Count), "Keep SD cue names aligned");
		static_assert(sizeof(families) / sizeof(families[0]) == uint8_t(FaceTone::Count), "Keep SD reaction families aligned");
		bool family = cue >= SOUND_SD_FACE_BASE && cue < SOUND_SD_FACE_BASE + uint8_t(FaceTone::Count) * SOUND_FACE_VARIANTS;
		bool power = cue >= SOUND_SD_POWER_BASE && cue < SOUND_SD_POWER_BASE + 2 * SOUND_POWER_VARIANTS;
		if (!family && !power && cue >= sizeof(paths) / sizeof(paths[0])) { return false; }
		if (!ensure_mounted()) { device_status::sd = device_status::SdState::Missing; return false; }
		if (face && open_expression(face, family ? (cue - SOUND_SD_FACE_BASE) % SOUND_FACE_VARIANTS : 0)) {
			device_status::sd = device_status::SdState::Ready; return true;
		}
		if (family) {
			uint8_t index = (cue - SOUND_SD_FACE_BASE) / SOUND_FACE_VARIANTS;
			uint8_t variant = (cue - SOUND_SD_FACE_BASE) % SOUND_FACE_VARIANTS;
			char name[32];
			snprintf(name, sizeof(name), "%s-%02u", families[index], unsigned(variant + 1));
			if (open_file(name) || open_file(families[index])) { device_status::sd = device_status::SdState::Ready; return true; }
		}
		if (power) {
			uint8_t index = (cue - SOUND_SD_POWER_BASE) / SOUND_POWER_VARIANTS;
			uint8_t variant = (cue - SOUND_SD_POWER_BASE) % SOUND_POWER_VARIANTS;
			cue = uint8_t(index ? SoundCue::Unplugged : SoundCue::Charging);
			char name[32];
			snprintf(name, sizeof(name), "%s-%02u", paths[cue], unsigned(variant + 1));
			if (open_file(name)) { device_status::sd = device_status::SdState::Ready; return true; }
		}
		if (open_file(paths[family ? uint8_t(SoundCue::Face) : cue])) { device_status::sd = device_status::SdState::Ready; return true; }
		// Keep the card mounted: a later cue retries only the file open, not a full remount.
		device_status::sd = device_status::SdState::Error;
		return false;
	}

	/** @brief Close the current clip on cancellation or completion. */
	void stop() { if (_file) { _file.close(); } _remaining = 0; }
	/** @brief Unmount after disabling SD sounds; called only by the audio worker. */
	void release() {
		stop();
		if (_mounted) { SD_MMC.end(); _mounted = false; sd_release(SdOwner::Audio); }
		_mount_failed = false; _mount_failed_at = 0;
	}
	/** @brief Read playback state without touching the filesystem. @return Data remains. */
	bool playing() const { return _remaining != 0; }

	/** @brief Fill a bounded stereo block with scaled PCM and short edge fades. @param out Stereo buffer. @param frames Frames, at most 80. @param percent Amplitude 0..30. @return Read succeeded. */
	bool render(int16_t *out, size_t frames, uint8_t percent) {
		if (!out || frames > 80 || percent > 30) { return false; }
		memset(out, 0, frames * 2 * sizeof(int16_t));
		if (!playing()) { return true; }
		uint8_t input[320];
		size_t frame_bytes = 2 * _info.channels;
		size_t count = _remaining / frame_bytes;
		if (count > frames) { count = frames; }
		if (_file.read(input, count * frame_bytes) != count * frame_bytes) {
			ESP_LOGW("sd-audio", "WAV read failed; stopping clip");
			device_status::sd = device_status::SdState::Error;
			release(); return false;
		}
		uint32_t position = (_info.bytes - _remaining) / frame_bytes;
		uint32_t total = _info.bytes / frame_bytes;
		for (size_t i = 0; i < count; ++i) {
			uint32_t edge = position + i < 80 ? position + i : 80;
			if (total - position - i - 1 < edge) { edge = total - position - i - 1; }
			for (uint8_t channel = 0; channel < 2; ++channel) {
				size_t at = i * frame_bytes + (channel < _info.channels ? channel : 0) * 2;
				int32_t sample = uint16_t(input[at]) | (uint16_t(input[at + 1]) << 8);
				if (sample >= 32768) { sample -= 65536; }
				out[2 * i + channel] = sample * int32_t(percent) * int32_t(edge) / 8000;
			}
		}
		_remaining -= count * frame_bytes;
		if (!_remaining) { _file.close(); }
		return true;
	}
private:
	/** @brief Mount the card once, backing off after a failure so a missing card cannot stall every cue. @return Card mounted and usable. */
	bool ensure_mounted() {
		if (_mounted) { return true; }
		if (_mount_failed && uint32_t(millis() - _mount_failed_at) < MOUNT_RETRY_MS) { return false; }
		if (!sd_acquire(SdOwner::Audio)) { return false; }
		if (!SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_DATA) || !SD_MMC.begin("/sdcard", true, false)) {
			ESP_LOGW("sd-audio", "Card unavailable; using built-in cue");
			_mount_failed = true; _mount_failed_at = millis();
			SD_MMC.end(); sd_release(SdOwner::Audio); return false;
		}
		_mount_failed = false;
		_mounted = true;
		return true;
	}
	/** @brief Pick one of an expression's clips: its own folder first, then the older flat names. @param face Static expression name. @param seed Random variant 0..19. @return Supported WAV ready. */
	bool open_expression(const char *face, uint8_t seed) { return open_expression(face, seed, true) || open_expression(face, seed, false); }
	/** @brief Try one layout, counting clips up to the first gap. @param face Static expression name. @param seed Random variant. @param folder `<face>/01.wav` instead of `<face>.wav`, `<face>-02.wav`. @return Supported WAV ready. */
	bool open_expression(const char *face, uint8_t seed, bool folder) {
		char name[48], path[72];
		uint8_t count = 0;
		for (; count < SOUND_FACE_VARIANTS; ++count) {
			expression_name(name, sizeof(name), face, count, folder);
			snprintf(path, sizeof(path), "/otabot/sounds/%s.wav", name);
			File probe = SD_MMC.open(path, "r");
			if (!probe) { break; }
			probe.close();
		}
		if (!count) { return false; }
		uint8_t pick = seed % count;
		if (count > 1 && face == _last_face && pick == _last_pick) { pick = (pick + 1) % count; }	// Never the same clip twice in a row.
		_last_face = face; _last_pick = pick;
		expression_name(name, sizeof(name), face, pick, folder);
		if (open_file(name)) { return true; }
		expression_name(name, sizeof(name), face, 0, folder);
		return pick && open_file(name);
	}
	/** @brief Format a clip basename. @param out Buffer. @param size Buffer size. @param face Expression name. @param index Clip index; 0 has no number in the flat layout. @param folder One folder per face. */
	static void expression_name(char *out, size_t size, const char *face, uint8_t index, bool folder) {
		if (folder) { snprintf(out, size, "faces/%s/%02u", face, unsigned(index + 1)); }
		else if (index) { snprintf(out, size, "faces/%s-%02u", face, unsigned(index + 1)); }
		else { snprintf(out, size, "faces/%s", face); }
	}
	/** @brief Validate a fixed basename without exposing arbitrary file paths. @param name Known cue name. @return Supported WAV ready. */
	bool open_file(const char *name) {
		stop();
		char path[72];
		snprintf(path, sizeof(path), "/otabot/sounds/%s.wav", name);
		_file = SD_MMC.open(path, FILE_READ);
		if (!_file || !wav_open(_file, _info)) { stop(); return false; }
		_remaining = _info.bytes;
		return true;
	}
	static constexpr uint32_t MOUNT_RETRY_MS = 10000;
	File _file;
	WavInfo _info;
	uint32_t _remaining = 0;
	uint32_t _mount_failed_at = 0;
	const char *_last_face = nullptr;
	uint8_t _last_pick = 0;
	bool _mounted = false, _mount_failed = false;
};

#else
/** @brief No-card backend leaves generated codec tones available. */
class SdAudio {
public:
	bool start(uint8_t, const char * = nullptr) { return false; }
	void release() {}
	bool playing() const { return false; }
	bool render(int16_t *, size_t, uint8_t) { return false; }
};
#endif

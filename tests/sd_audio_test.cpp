/**
 * @file sd_audio_test.cpp
 * @brief WAV validation, bounded decoding, SD fallback, and cancellation.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../OTA-bot-Mochi/src/vehicle/drive_log.h"
#include "../OTA-bot-Mochi/src/sound/sd_audio.h"
#include "../OTA-bot-Mochi/src/sound/face_sounds.h"
#include "../OTA-bot-Mochi/src/sound/power_sounds.h"
#include "wav_fixture.h"
#include <cassert>
#include <iostream>
#include <set>
#include <string>

/** @brief Check malformed and oversized RIFF data without allowing partial output. */
void wav_checks() {
	for (uint16_t channels : {1, 2}) {
		File file; file.data = std::make_shared<std::vector<uint8_t>>(wav_fixture(channels));
		WavInfo info;
		assert(wav_open(file, info) && info.channels == channels && info.offset == 44);
	}
	for (int invalid = 0; invalid < 8; ++invalid) {
		auto bytes = wav_fixture();
		if (invalid == 0) { bytes[0] = 'X'; }
		if (invalid == 1) { bytes[20] = 3; }
		if (invalid == 2) { bytes[22] = 3; }
		if (invalid == 3) { bytes[34] = 8; }
		if (invalid == 4) { wav_fixture_u32(bytes, 24, 44100); }
		if (invalid == 5) { wav_fixture_u32(bytes, 40, UINT32_MAX); }
		if (invalid == 6) { bytes.pop_back(); }
		if (invalid == 7) { bytes = wav_fixture(1, 48001); }
		File file; file.data = std::make_shared<std::vector<uint8_t>>(bytes);
		WavInfo info{77, 88, 99};
		assert(!wav_open(file, info) && info.offset == 77);
	}
}

/** @brief Check absent cards, actual PCM scale, completion, and read failure. */
void sd_checks() {
	SdAudio sd;
	assert(!sd.start(255) && SD_MMC.mounts == 0);
	assert(!sd.start(2) && !sd.playing());
	assert(device_status::sd == device_status::SdState::Missing);
	SD_MMC.present = true;
	SD_MMC.files["/otabot/sounds/tap.wav"] = wav_fixture(2, 160);
	// A failed mount backs off, so a missing card cannot stall every cue.
	assert(!sd.start(2) && SD_MMC.mounts == 1);
	test_now += 11000;
	assert(sd.start(2) && sd.playing());
	assert(device_status::sd == device_status::SdState::Ready);
	assert(SD_MMC.clk == 2 && SD_MMC.cmd == 1 && SD_MMC.data == 3);
	int16_t samples[160];
	assert(sd.render(samples, 80, 30));
	assert(samples[0] == 0 && samples[158] > 0 && samples[159] < 0);
	assert(sd.render(samples, 80, 30) && !sd.playing() && samples[158] == 0);
	// A missing file keeps the card mounted instead of forcing a remount.
	unsigned mounts = SD_MMC.mounts;
	assert(!sd.start(4) && SD_MMC.mounts == mounts);
	assert(device_status::sd == device_status::SdState::Error);
	assert(sd.start(2)); File::short_read = true;
	assert(!sd.render(samples, 80, 10) && !sd.playing()); File::short_read = false;
	assert(device_status::sd == device_status::SdState::Error);
	assert(sd.start(2)); sd.release(); assert(!sd.playing());
}

/** @brief Specific reaction files fall back to face.wav before the built-in chirp. */
void cue_file_checks() {
	SdAudio sd;
	SD_MMC.files["/otabot/sounds/face.wav"] = wav_fixture();
	assert(sd.start(face_sound_file(FaceTone::Warm, 0)));
	assert(SD_MMC.last_path == "/otabot/sounds/face.wav");
	SD_MMC.files["/otabot/sounds/face-warm.wav"] = wav_fixture();
	assert(sd.start(face_sound_file(FaceTone::Warm, 0)));
	assert(SD_MMC.last_path == "/otabot/sounds/face-warm.wav");
	SD_MMC.files["/otabot/sounds/face-warm.wav"] = {1, 2, 3};
	assert(sd.start(face_sound_file(FaceTone::Warm, 0)));
	assert(SD_MMC.last_path == "/otabot/sounds/face.wav");
	for (const char *name : {"startup", "charging"}) {
		std::string path = std::string("/otabot/sounds/") + name + ".wav";
		SD_MMC.files[path] = wav_fixture();
		assert(sd.start(uint8_t(name[0] == 's' ? SoundCue::Startup : SoundCue::Charging)));
		assert(SD_MMC.last_path == path);
	}
	sd.release();
}

/** @brief Every numbered family file wins; malformed variants retain both legacy fallbacks. */
void variant_file_checks() {
	SdAudio sd;
	const char *families[] = {"bright", "warm", "soft", "bounce", "flat"};
	for (uint8_t family = 0; family < uint8_t(FaceTone::Count); ++family) {
		std::string base = std::string("/otabot/sounds/face-") + families[family];
		for (uint8_t variant = 0; variant < SOUND_FACE_VARIANTS; ++variant) {
			std::string number = (variant < 9 ? "0" : "") + std::to_string(variant + 1);
			std::string path = base + "-" + number + ".wav";
			uint8_t id = face_sound_file(FaceTone(family), variant);
			SD_MMC.files[path] = wav_fixture();
			assert(sd.start(id) && SD_MMC.last_path == path);
			SD_MMC.files[path] = {1, 2, 3};
			SD_MMC.files[base + ".wav"] = wav_fixture();
			assert(sd.start(id) && SD_MMC.last_path == base + ".wav");
			SD_MMC.files.erase(base + ".wav");
			assert(sd.start(id) && SD_MMC.last_path == "/otabot/sounds/face.wav");
			SD_MMC.files.erase("/otabot/sounds/face.wav");
			assert(!sd.start(id) && !sd.playing());
			SD_MMC.files["/otabot/sounds/face.wav"] = wav_fixture();
		}
	}
	SD_MMC.files["/otabot/sounds/faces/wink.wav"] = wav_fixture();
	assert(sd.start(SOUND_SD_FACE_BASE, "wink") && SD_MMC.last_path == "/otabot/sounds/faces/wink.wav");
	static const char *const wink = "wink";
	SD_MMC.files["/otabot/sounds/faces/wink-02.wav"] = wav_fixture();
	SD_MMC.files["/otabot/sounds/faces/wink-03.wav"] = wav_fixture();
	SD_MMC.files["/otabot/sounds/faces/wink-05.wav"] = wav_fixture();	// After a gap: never used.
	std::set<std::string> heard;
	std::string previous;
	for (uint8_t i = 0; i < 40; ++i) {
		assert(sd.start(SOUND_SD_FACE_BASE + (i / 2) % SOUND_FACE_VARIANTS, wink));
		assert(SD_MMC.last_path != previous);
		previous = SD_MMC.last_path; heard.insert(previous);
	}
	assert(heard.size() == 3 && !heard.count("/otabot/sounds/faces/wink-05.wav"));
	SD_MMC.files["/otabot/sounds/faces/wink-02.wav"] = {1, 2, 3};	// A damaged clip falls back to the first.
	for (uint8_t i = 0; i < 6; ++i) {
		assert(sd.start(SOUND_SD_FACE_BASE + i, wink) && SD_MMC.last_path != "/otabot/sounds/faces/wink-02.wav");
	}
	// A folder per face wins over the flat names and numbers its clips from 01.
	SD_MMC.files["/otabot/sounds/faces/wink/01.wav"] = SD_MMC.files["/otabot/sounds/faces/wink/02.wav"] = wav_fixture();
	for (uint8_t i = 0; i < 4; ++i) {
		assert(sd.start(SOUND_SD_FACE_BASE + i, wink) && SD_MMC.last_path.find("/faces/wink/0") != std::string::npos);
	}
	assert(sd.start(SOUND_SD_FACE_BASE, "love") && SD_MMC.last_path != "/otabot/sounds/faces/love.wav");	// Family fallback.
	unsigned opens = SD_MMC.opens;
	assert(!sd.start(SOUND_SD_FACE_BASE - 1));
	assert(!sd.start(SOUND_SD_FACE_BASE + uint8_t(FaceTone::Count) * SOUND_FACE_VARIANTS));
	assert(!sd.start(255) && SD_MMC.opens == opens);
	sd.release();
}

/** @brief Both power banks select numbered WAVs, then legacy files, then generated fallback. */
void power_file_checks() {
	SdAudio sd;
	for (bool connected : {true, false}) {
		std::string base = std::string("/otabot/sounds/") + (connected ? "charging" : "unplugged");
		for (uint8_t variant = 0; variant < SOUND_POWER_VARIANTS; ++variant) {
			uint8_t id = power_sound_file(connected, variant);
			std::string number = (variant < 9 ? "0" : "") + std::to_string(variant + 1);
			std::string path = base + "-" + number + ".wav";
			SD_MMC.files[path] = wav_fixture();
			assert(sd.start(id) && SD_MMC.last_path == path);
			SD_MMC.files[path] = {1, 2, 3};
			SD_MMC.files[base + ".wav"] = wav_fixture();
			assert(sd.start(id) && SD_MMC.last_path == base + ".wav");
			SD_MMC.files.erase(base + ".wav");
			assert(!sd.start(id) && !sd.playing());
		}
	}
	assert(!sd.start(SOUND_SD_POWER_BASE - 1));
	assert(!sd.start(SOUND_SD_POWER_BASE + 2 * SOUND_POWER_VARIANTS));
	sd.release();
}
/** @brief The log shares the card with sound, appends batches and recovers from a full or missing card. */
static void log_checks() {
	static char memory[LOG_FILES * LOG_BUFFER], extra[LOG_BUFFER];
	char *spare = extra;
	const char *const path = "/otabot/logs/drive-a.csv";
	log_memory(memory); SD_MMC.present = true; SD_MMC.files.clear();
	assert(!drive_log_write(spare) && sd_owner.load() == SdOwner::None);
	int task = 0; log_writer = &task; test_audio_notifications = 0;
	assert(log_append(LOG_HOME, path, "one\r\n") && log_append(LOG_HOME, path, "two\r\n"));
	assert(!log_append(LOG_HOME, "/otabot/logs/drive-b.csv", "x"));	// Old lines go first.
	assert(test_audio_notifications == 2);	// Accepted lines wake the sleeping writer; refused ones do not.
	log_writer = nullptr; test_audio_notifications = 0;
	SdAudio sd; SD_MMC.files["/otabot/sounds/tap.wav"] = wav_fixture();
	assert(sd.start(uint8_t(SoundCue::Tap)));
	const unsigned mounts = SD_MMC.mounts, unmounts = SD_MMC.unmounts;
	assert(drive_log_write(spare) && log_state.load() == LogState::Writing && SD_MMC.mounts == mounts);
	assert(!sd_acquire(SdOwner::Update));
	const std::vector<uint8_t> &saved = SD_MMC.files[path];
	assert(std::string(saved.begin(), saved.end()) == "one\r\ntwo\r\n");
	sd.release(); assert(SD_MMC.unmounts == unmounts && sd_owner.load() == SdOwner::Log);
	assert(!drive_log_write(spare) && SD_MMC.unmounts == unmounts + 1 && sd_owner.load() == SdOwner::None);
	File::full = true; assert(log_append(LOG_SENSORS, path, "x")); drive_log_write(spare);
	assert(log_state.load() == LogState::Failed && sd_owner.load() == SdOwner::None); File::full = false;
	SD_MMC.present = false; assert(log_append(LOG_HOME, path, "y")); drive_log_write(spare);
	assert(log_state.load() == LogState::Failed && sd_owner.load() == SdOwner::None); SD_MMC.present = true;
	assert(sd_acquire(SdOwner::Update) && log_append(LOG_HOME, path, "z")); drive_log_write(spare);
	assert(log_state.load() == LogState::Failed && sd_owner.load() == SdOwner::Update); sd_release(SdOwner::Update);
	assert(log_append(LOG_HOME, path, "w")); drive_log_write(spare); assert(log_state.load() == LogState::Writing);
	const std::string big(LOG_BUFFER, 'a');
	assert(log_append(LOG_HOME, path, big.c_str()) && !log_append(LOG_HOME, path, "a")); drive_log_write(spare); drive_log_write(spare);
}
/** @brief Run WAV and SD decoder regressions. @return Success. */
int main() {
	wav_checks(); sd_checks(); cue_file_checks(); variant_file_checks(); power_file_checks(); log_checks();
	std::cout << "Read-only SD WAV boundaries, decoding and cancellation passed\n";
	return 0;
}

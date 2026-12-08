// AudioPlayer.cpp
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 4: audio).
// Reviewed by the team.

#include "AudioPlayer.h"

#include <cstdio>
#include <cstring>
#include <string>

#include <allegro5/allegro.h>
#include <allegro5/allegro_acodec.h>

#include "AllegroResources.h"

namespace tetris {

namespace {

// Effects that can overlap at once (fire-and-forget playback).
constexpr int ReservedSamples = 16;

constexpr float MusicGain = 0.6f;

// Copies generated PCM into an Allegro sample. Allegro frees the buffer
// when the sample is destroyed, so it must come from al_malloc.
SamplePtr makeSample(const PcmBuffer& pcm) {
    if (pcm.empty()) {
        return nullptr;
    }
    const std::size_t bytes = pcm.size() * sizeof(pcm[0]);
    void* buffer = al_malloc(bytes);
    if (buffer == nullptr) {
        return nullptr;
    }
    std::memcpy(buffer, pcm.data(), bytes);
    ALLEGRO_SAMPLE* sample =
        al_create_sample(buffer, static_cast<unsigned int>(pcm.size()), AudioSampleRate,
                         ALLEGRO_AUDIO_DEPTH_INT16, ALLEGRO_CHANNEL_CONF_1, true);
    if (sample == nullptr) {
        al_free(buffer);
    }
    return SamplePtr(sample);
}

// A replacement file for `name` in assets/sounds/, next to the executable or
// in the current folder, or nullptr if there is none.
SamplePtr loadSoundFile(const char* name) {
    const PathPtr exeDir(al_get_standard_path(ALLEGRO_RESOURCES_PATH));
    const std::string base = exeDir ? al_path_cstr(exeDir.get(), ALLEGRO_NATIVE_PATH_SEP) : "";
    for (const char* ext : {".ogg", ".wav"}) {
        const std::string relative = std::string("assets/sounds/") + name + ext;
        for (const std::string& path : {base + relative, relative}) {
            if (al_filename_exists(path.c_str())) {
                if (ALLEGRO_SAMPLE* sample = al_load_sample(path.c_str())) {
                    return SamplePtr(sample);
                }
                std::fprintf(stderr, "Warning: could not load %s\n", path.c_str());
            }
        }
    }
    return nullptr;
}

} // namespace

AudioPlayer::AudioPlayer() {
    if (!al_install_audio() || !al_init_acodec_addon() || !al_reserve_samples(ReservedSamples)) {
        std::fprintf(stderr, "Warning: no audio device found; playing without sound.\n");
        return;
    }

    for (std::size_t i = 0; i < SoundCount; ++i) {
        const auto id = static_cast<SoundId>(i);
        sounds_[i] = loadSoundFile(soundFileName(id));
        if (!sounds_[i]) {
            sounds_[i] = makeSample(synthesizeSound(id));
        }
    }

    musicSample_ = loadSoundFile("music");
    if (!musicSample_) {
        musicSample_ = makeSample(synthesizeMusic());
    }
    if (musicSample_) {
        music_.reset(al_create_sample_instance(musicSample_.get()));
    }
    if (music_) {
        al_set_sample_instance_playmode(music_.get(), ALLEGRO_PLAYMODE_LOOP);
        al_set_sample_instance_gain(music_.get(), MusicGain);
        if (!al_attach_sample_instance_to_mixer(music_.get(), al_get_default_mixer())) {
            music_.reset();
        }
    }

    enabled_ = true;
}

void AudioPlayer::play(SoundId id) {
    if (!enabled_) {
        return;
    }
    ALLEGRO_SAMPLE* sample = sounds_[static_cast<std::size_t>(id)].get();
    if (sample != nullptr) {
        // If all reserved slots are busy the sound is skipped, which is fine.
        al_play_sample(sample, 1.0f, 0.0f, 1.0f, ALLEGRO_PLAYMODE_ONCE, nullptr);
    }
}

void AudioPlayer::startMusic() {
    if (music_) {
        al_set_sample_instance_position(music_.get(), 0);
        al_set_sample_instance_playing(music_.get(), true);
    }
}

void AudioPlayer::pauseMusic() {
    // Setting "playing" to false keeps the position, so resume continues.
    if (music_) {
        al_set_sample_instance_playing(music_.get(), false);
    }
}

void AudioPlayer::resumeMusic() {
    if (music_) {
        al_set_sample_instance_playing(music_.get(), true);
    }
}

void AudioPlayer::stopMusic() {
    if (music_) {
        al_set_sample_instance_playing(music_.get(), false);
        al_set_sample_instance_position(music_.get(), 0);
    }
}

void AudioPlayer::toggleMute() {
    if (!enabled_) {
        return;
    }
    muted_ = !muted_;
    // The default mixer carries both the effects and the music.
    al_set_mixer_gain(al_get_default_mixer(), muted_ ? 0.0f : 1.0f);
}

} // namespace tetris

// AudioPlayer.h
// Plays sound effects and the looping background music with Allegro's
// audio addons. Each sound comes from assets/sounds/<name>.ogg or .wav if
// such a file exists, otherwise from SoundSynth.
//
// If the computer has no working sound device, the player turns itself off
// and every call does nothing, so the game still runs.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 4: audio).
// Reviewed by the team.

#ifndef TETRIS_AUDIO_PLAYER_H
#define TETRIS_AUDIO_PLAYER_H

#include <array>
#include <memory>

#include <allegro5/allegro_audio.h>

#include "SoundSynth.h"

namespace tetris {

// RAII owners for Allegro audio objects (same idea as AllegroResources.h).
struct SampleCloser {
    void operator()(ALLEGRO_SAMPLE* s) const { al_destroy_sample(s); }
};
struct SampleInstanceCloser {
    void operator()(ALLEGRO_SAMPLE_INSTANCE* i) const { al_destroy_sample_instance(i); }
};
using SamplePtr = std::unique_ptr<ALLEGRO_SAMPLE, SampleCloser>;
using SampleInstancePtr = std::unique_ptr<ALLEGRO_SAMPLE_INSTANCE, SampleInstanceCloser>;

class AudioPlayer {
public:
    // Requires al_init(). Never throws: without audio it just stays silent.
    AudioPlayer();

    AudioPlayer(const AudioPlayer&) = delete;
    AudioPlayer& operator=(const AudioPlayer&) = delete;

    bool enabled() const { return enabled_; }

    void play(SoundId id);

    void startMusic();   // from the beginning
    void pauseMusic();   // remembers the position
    void resumeMusic();  // carries on from where it paused
    void stopMusic();

    void toggleMute();
    bool muted() const { return muted_; }

private:
    bool enabled_ = false;
    bool muted_ = false;

    std::array<SamplePtr, SoundCount> sounds_;

    // The instance plays the sample, so it is declared after it and
    // therefore destroyed first.
    SamplePtr musicSample_;
    SampleInstancePtr music_;
};

} // namespace tetris

#endif // TETRIS_AUDIO_PLAYER_H

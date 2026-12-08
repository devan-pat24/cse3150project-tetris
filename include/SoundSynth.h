// SoundSynth.h
// Generates every sound effect and the background music in code, as 16-bit
// mono PCM samples. No sound files are needed, so there is nothing to
// download or license, and the music is an original tune.
//
// To use a recorded sound instead, put assets/sounds/<name>.ogg or .wav in
// the repo (names from soundFileName()); AudioPlayer prefers those files.
//
// Plain C++ with no Allegro, so it is unit tested.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 4: audio).
// Reviewed by the team.

#ifndef TETRIS_SOUND_SYNTH_H
#define TETRIS_SOUND_SYNTH_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace tetris {

inline constexpr int AudioSampleRate = 44100; // samples per second

enum class SoundId {
    Move,
    Rotate,
    Hold,
    Lock,
    LineClear,
    FourLines,
    LevelUp,
    Pause,
    GameOver,
    Count // keep last
};

inline constexpr std::size_t SoundCount = static_cast<std::size_t>(SoundId::Count);

using PcmBuffer = std::vector<std::int16_t>;

// Base name for an optional replacement file, e.g. "line_clear".
const char* soundFileName(SoundId id);

// A short sound effect.
PcmBuffer synthesizeSound(SoundId id);

// The background music: one seamless loop of an original 8-bar tune.
PcmBuffer synthesizeMusic();

} // namespace tetris

#endif // TETRIS_SOUND_SYNTH_H

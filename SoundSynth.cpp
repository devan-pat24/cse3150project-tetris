// SoundSynth.cpp
// A tiny "chiptune" synthesizer: square, triangle and noise waves with a
// simple volume envelope, the classic sound of old game consoles.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 4: audio).
// Reviewed by the team.

#include "SoundSynth.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace tetris {

namespace {

enum class Wave { Square, Triangle, Noise };

struct Tone {
    double startHz;  // pitch at the start...
    double endHz;    // ...sliding to this pitch by the end (same = steady)
    double seconds;
    Wave wave;
    double volume;   // 0..1
    bool fadeOut;    // true: fades over the whole note (effects);
                     // false: holds, then a short release (music)
};

// Converts a MIDI note number to a frequency: 69 is A4 = 440 Hz, and each
// step is one semitone.
double midiToHz(int note) {
    return 440.0 * std::pow(2.0, (note - 69) / 12.0);
}

std::size_t toSamples(double seconds) {
    return static_cast<std::size_t>(std::lround(seconds * AudioSampleRate));
}

// Volume multiplier at sample i of n. A short attack and release at the
// edges stop the speaker from clicking.
double envelope(std::size_t i, std::size_t n, bool fadeOut) {
    const double t = static_cast<double>(i) / static_cast<double>(n);
    const std::size_t edge = std::min<std::size_t>(toSamples(0.004), n / 2);
    double gain = 1.0;
    if (i < edge) {
        gain = static_cast<double>(i) / static_cast<double>(edge);
    }
    if (fadeOut) {
        gain *= (1.0 - t) * (1.0 - t);
    } else {
        const std::size_t release = std::min<std::size_t>(toSamples(0.03), n / 2);
        if (i + release > n) {
            gain *= static_cast<double>(n - i) / static_cast<double>(release);
        }
    }
    return gain;
}

// Adds a tone into `out` starting at sample `start`, growing `out` if needed.
void mixTone(std::vector<float>& out, std::size_t start, const Tone& tone) {
    const std::size_t n = toSamples(tone.seconds);
    if (out.size() < start + n) {
        out.resize(start + n, 0.0f);
    }

    double phase = 0.0;              // position within one wave cycle, 0..1
    std::uint32_t noise = 0x1234567; // fixed seed: the same sound every time
    for (std::size_t i = 0; i < n; ++i) {
        const double progress = static_cast<double>(i) / static_cast<double>(n);
        const double hz = tone.startHz + (tone.endHz - tone.startHz) * progress;
        phase += hz / AudioSampleRate;
        phase -= std::floor(phase);

        double value = 0.0;
        switch (tone.wave) {
            case Wave::Square:
                value = phase < 0.5 ? 1.0 : -1.0;
                break;
            case Wave::Triangle:
                value = 4.0 * std::abs(phase - 0.5) - 1.0;
                break;
            case Wave::Noise:
                noise = noise * 1664525u + 1013904223u; // linear congruential
                value = static_cast<double>(noise >> 16) / 32767.5 - 1.0;
                break;
        }
        out[start + i] += static_cast<float>(value * tone.volume *
                                             envelope(i, n, tone.fadeOut));
    }
}

// Plays the tones one after another.
std::vector<float> sequence(std::initializer_list<Tone> tones) {
    std::vector<float> out;
    for (const Tone& tone : tones) {
        mixTone(out, out.size(), tone);
    }
    return out;
}

// A quick run of notes, each `seconds` long.
std::vector<float> arpeggio(std::initializer_list<int> notes, double seconds, Wave wave,
                            double volume) {
    std::vector<float> out;
    for (const int note : notes) {
        const double hz = midiToHz(note);
        mixTone(out, out.size(), Tone{hz, hz, seconds, wave, volume, true});
    }
    return out;
}

PcmBuffer toPcm(const std::vector<float>& samples) {
    PcmBuffer pcm;
    pcm.reserve(samples.size());
    for (const float s : samples) {
        const float clamped = std::clamp(s, -1.0f, 1.0f);
        pcm.push_back(static_cast<std::int16_t>(std::lround(clamped * 32767.0f)));
    }
    return pcm;
}

} // namespace

const char* soundFileName(SoundId id) {
    switch (id) {
        case SoundId::Move:      return "move";
        case SoundId::Rotate:    return "rotate";
        case SoundId::Hold:      return "hold";
        case SoundId::Lock:      return "lock";
        case SoundId::LineClear: return "line_clear";
        case SoundId::FourLines: return "four_lines";
        case SoundId::LevelUp:   return "level_up";
        case SoundId::Pause:     return "pause";
        case SoundId::GameOver:  return "game_over";
        case SoundId::Count:     break;
    }
    return "unknown";
}

PcmBuffer synthesizeSound(SoundId id) {
    std::vector<float> out;
    switch (id) {
        case SoundId::Move: // a soft, short tick
            out = sequence({{880, 880, 0.025, Wave::Square, 0.10, true}});
            break;
        case SoundId::Rotate: // a quick upward chirp
            out = sequence({{600, 900, 0.040, Wave::Square, 0.12, true}});
            break;
        case SoundId::Hold: // two rising notes
            out = arpeggio({72, 79}, 0.05, Wave::Triangle, 0.30);
            break;
        case SoundId::Lock: { // a thud: low tone plus a burst of noise
            out = sequence({{140, 70, 0.08, Wave::Square, 0.25, true}});
            mixTone(out, 0, Tone{0, 0, 0.05, Wave::Noise, 0.15, true});
            break;
        }
        case SoundId::LineClear: // rising arpeggio
            out = arpeggio({72, 76, 79, 84}, 0.06, Wave::Square, 0.18);
            break;
        case SoundId::FourLines: // longer, higher arpeggio with a held top note
            out = arpeggio({72, 76, 79, 84, 88, 91}, 0.06, Wave::Square, 0.18);
            mixTone(out, out.size(), Tone{midiToHz(96), midiToHz(96), 0.25,
                                          Wave::Square, 0.18, true});
            break;
        case SoundId::LevelUp: // bright fanfare
            out = arpeggio({67, 72, 76, 79, 84}, 0.08, Wave::Triangle, 0.35);
            break;
        case SoundId::Pause: // two notes stepping down
            out = arpeggio({76, 69}, 0.07, Wave::Square, 0.12);
            break;
        case SoundId::GameOver: // slow falling notes, the last one long
            out = arpeggio({67, 64, 60}, 0.20, Wave::Triangle, 0.35);
            mixTone(out, out.size(), Tone{midiToHz(55), midiToHz(48), 0.60,
                                          Wave::Triangle, 0.35, true});
            break;
        case SoundId::Count:
            break;
    }
    return toPcm(out);
}

PcmBuffer synthesizeMusic() {
    // An original 8-bar tune in A minor at 140 beats per minute, written as
    // MIDI note numbers, one per eighth note (0 = rest). Chords per bar:
    // Am F C G | Am F G E.
    const int lead[8][8] = {
        {76, 0, 74, 72, 74, 76, 72, 69},
        {72, 0, 69, 65, 69, 72, 77, 76},
        {76, 0, 79, 76, 74, 72, 74, 76},
        {74, 0, 71, 67, 71, 74, 79, 0},
        {81, 0, 79, 76, 79, 81, 76, 72},
        {77, 0, 76, 72, 74, 77, 81, 79},
        {79, 0, 77, 74, 71, 74, 77, 79},
        {76, 0, 71, 68, 71, 76, 80, 0},
    };
    const int bassRoot[8] = {45, 41, 48, 43, 45, 41, 43, 40}; // A F C G A F G E

    // Whole samples per eighth note, so the loop length is exact and the
    // music repeats without a gap or a click.
    const std::size_t eighth = toSamples(60.0 / 140.0 / 2.0);
    const double eighthSeconds = static_cast<double>(eighth) / AudioSampleRate;
    std::vector<float> out(eighth * 8 * 8, 0.0f);

    for (int bar = 0; bar < 8; ++bar) {
        for (int step = 0; step < 8; ++step) {
            const std::size_t start = (static_cast<std::size_t>(bar) * 8 + step) * eighth;

            const int note = lead[bar][step];
            if (note != 0) {
                const double hz = midiToHz(note);
                mixTone(out, start, Tone{hz, hz, eighthSeconds * 0.85, Wave::Square, 0.10, false});
            }

            // Bass on every quarter note: root, octave, fifth, octave.
            if (step % 2 == 0) {
                const int offsets[4] = {0, 12, 7, 12};
                const double hz = midiToHz(bassRoot[bar] + offsets[step / 2]);
                mixTone(out, start, Tone{hz, hz, eighthSeconds * 1.8, Wave::Triangle, 0.22, false});
            }
        }
    }
    return toPcm(out);
}

} // namespace tetris

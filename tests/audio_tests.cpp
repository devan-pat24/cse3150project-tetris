// audio_tests.cpp
// Checks game-event detection and the sound synthesizer without a sound
// device. (Whether it sounds good is checked by ear.)
// Run with: ctest --test-dir build --output-on-failure
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 4: audio).
// Reviewed by the team.

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include "Game.h"
#include "GameEvents.h"
#include "SoundSynth.h"

using namespace tetris;

namespace {

int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
            ++failures;                                                   \
        }                                                                 \
    } while (0)

using Events = std::vector<GameEvent>;

// A mid-game snapshot to change one thing at a time.
GameSnapshot baseSnapshot() {
    GameSnapshot s;
    s.pieceType = PieceType::T;
    s.rotation = 0;
    s.x = 3;
    s.score = 100;
    s.level = 1;
    s.lines = 5;
    return s;
}

// Detector already holding `before`, then given `after`.
Events eventsBetween(const GameSnapshot& before, const GameSnapshot& after) {
    GameEventDetector detector;
    detector.reset(before);
    return detector.update(after);
}

// ---------------------------------------------------------------------------
// Event detection
// ---------------------------------------------------------------------------

void firstUpdateOnlyRecords() {
    GameEventDetector detector;
    CHECK(detector.update(baseSnapshot()).empty());
}

void nothingChangedMeansNoEvents() {
    CHECK(eventsBetween(baseSnapshot(), baseSnapshot()).empty());
}

void sidewaysMoveIsMoved() {
    GameSnapshot after = baseSnapshot();
    after.x += 1;
    CHECK(eventsBetween(baseSnapshot(), after) == Events{GameEvent::Moved});
}

void rotationWithAWallKickIsOnlyRotated() {
    GameSnapshot after = baseSnapshot();
    after.rotation = 1;
    after.x -= 1; // kicked away from a wall
    CHECK(eventsBetween(baseSnapshot(), after) == Events{GameEvent::Rotated});
}

void lockingIsLocked() {
    GameSnapshot after = baseSnapshot();
    after.grid[21][0] = PieceType::T; // new cells on the board
    after.pieceType = PieceType::S;   // next piece spawned...
    after.x = 3;
    after.rotation = 0;
    after.score += 20;                // ...after a hard drop
    CHECK(eventsBetween(baseSnapshot(), after) == Events{GameEvent::Locked});
}

void clearingLinesIsLineClear() {
    GameSnapshot after = baseSnapshot();
    after.lines += 2;
    after.score += 300;
    CHECK(eventsBetween(baseSnapshot(), after) == Events{GameEvent::LineClear});
}

void fourLinesIsFourLines() {
    GameSnapshot after = baseSnapshot();
    after.lines += 4;
    after.score += 800;
    CHECK(eventsBetween(baseSnapshot(), after) == Events{GameEvent::FourLines});
}

void levelUpComesAfterTheClear() {
    GameSnapshot after = baseSnapshot();
    after.lines += 1;
    after.level += 1;
    after.score += 100;
    const Events expected = {GameEvent::LineClear, GameEvent::LevelUp};
    CHECK(eventsBetween(baseSnapshot(), after) == expected);
}

void holdingIsOnlyHeld() {
    GameSnapshot after = baseSnapshot();
    after.held = PieceType::T;
    after.pieceType = PieceType::I; // a different piece comes in...
    after.x = 4;                    // ...at its own spawn position
    CHECK(eventsBetween(baseSnapshot(), after) == Events{GameEvent::Held});
}

void restartIsSilent() {
    GameSnapshot before = baseSnapshot();
    before.gameOver = true;
    before.grid[21][0] = PieceType::Z;
    GameSnapshot after; // a fresh game
    after.pieceType = PieceType::L;
    CHECK(eventsBetween(before, after).empty());
}

void detectorReadsARealGame() {
    Game game;
    game.setState(GameState::Playing);
    GameEventDetector detector;
    detector.reset(GameSnapshot::of(game));

    game.rotateCW();
    CHECK(detector.update(GameSnapshot::of(game)) == Events{GameEvent::Rotated});

    game.hardDrop();
    CHECK(detector.update(GameSnapshot::of(game)) == Events{GameEvent::Locked});

    game.hold();
    CHECK(detector.update(GameSnapshot::of(game)) == Events{GameEvent::Held});
}

// ---------------------------------------------------------------------------
// Synthesizer
// ---------------------------------------------------------------------------

int peak(const PcmBuffer& pcm) {
    int best = 0;
    for (const std::int16_t s : pcm) {
        best = std::max(best, std::abs(static_cast<int>(s)));
    }
    return best;
}

void everySoundIsShortAndAudible() {
    std::set<std::string> names;
    for (std::size_t i = 0; i < SoundCount; ++i) {
        const auto id = static_cast<SoundId>(i);
        const PcmBuffer pcm = synthesizeSound(id);
        CHECK(!pcm.empty());
        CHECK(pcm.size() < static_cast<std::size_t>(2 * AudioSampleRate)); // under 2 s
        CHECK(peak(pcm) > 1000);                                           // not silent
        names.insert(soundFileName(id));
    }
    CHECK(names.size() == SoundCount); // every sound has its own file name
}

void soundsAreTheSameEveryTime() {
    for (std::size_t i = 0; i < SoundCount; ++i) {
        const auto id = static_cast<SoundId>(i);
        CHECK(synthesizeSound(id) == synthesizeSound(id));
    }
}

void musicLoopsCleanly() {
    const PcmBuffer music = synthesizeMusic();
    const double seconds = static_cast<double>(music.size()) / AudioSampleRate;
    CHECK(seconds > 13.0 && seconds < 15.0); // 8 bars at 140 BPM is about 13.7 s
    CHECK(peak(music) > 1000);
    // Starts and ends at silence, so the loop point doesn't click.
    CHECK(std::abs(music.front()) < 200);
    CHECK(std::abs(music.back()) < 200);
}

} // namespace

int main(int /*argc*/, char** /*argv*/) {
    firstUpdateOnlyRecords();
    nothingChangedMeansNoEvents();
    sidewaysMoveIsMoved();
    rotationWithAWallKickIsOnlyRotated();
    lockingIsLocked();
    clearingLinesIsLineClear();
    fourLinesIsFourLines();
    levelUpComesAfterTheClear();
    holdingIsOnlyHeld();
    restartIsSilent();
    detectorReadsARealGame();
    everySoundIsShortAndAudible();
    soundsAreTheSameEveryTime();
    musicLoopsCleanly();

    if (failures == 0) {
        std::printf("All audio tests passed.\n");
        return 0;
    }
    std::printf("%d check(s) failed.\n", failures);
    return 1;
}

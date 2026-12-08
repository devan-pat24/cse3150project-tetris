// HighScores.h
// The best scores, kept sorted (best first) and saved to a text file with
// one score per line. Plain C++: no Allegro, so it is unit tested directly.
//
// Reading and writing use overloaded stream operators, so a table can be
// written to any std::ostream (a file, a string stream in tests, std::cout)
// and read back from any std::istream.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 3: high
// scores). Reviewed by the team.

#ifndef TETRIS_HIGH_SCORES_H
#define TETRIS_HIGH_SCORES_H

#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

namespace tetris {

class HighScoreTable {
public:
    // Matches what Person B's renderer shows on the game-over screen.
    static constexpr std::size_t MaxEntries = 5;

    // Adds a finished game's score. Returns true if it made the table.
    // Scores of 0 or less are never recorded.
    bool add(int score);

    // Best first, at most MaxEntries.
    const std::vector<int>& scores() const { return scores_; }

    // One score per line, best first.
    friend std::ostream& operator<<(std::ostream& out, const HighScoreTable& table);

    // Replaces the table with the scores read from `in`. Lines that are not
    // a single positive whole number are skipped, so a damaged file loses
    // only its bad lines instead of crashing the game.
    friend std::istream& operator>>(std::istream& in, HighScoreTable& table);

private:
    std::vector<int> scores_; // sorted, best first
};

// Loads `path` into `table`. A missing file is normal on first run: the
// table is left empty and the function returns false.
bool loadHighScores(const std::string& path, HighScoreTable& table);

// Writes `table` to `path`, replacing the file. Returns false on failure.
bool saveHighScores(const std::string& path, const HighScoreTable& table);

} // namespace tetris

#endif // TETRIS_HIGH_SCORES_H

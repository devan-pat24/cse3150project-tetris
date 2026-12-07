// HighScores.cpp
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 3: high
// scores). Reviewed by the team.

#include "HighScores.h"

#include <algorithm>
#include <fstream>
#include <functional>
#include <istream>
#include <ostream>
#include <sstream>

namespace tetris {

bool HighScoreTable::add(int score) {
    if (score <= 0) {
        return false;
    }

    // First position whose score is lower than this one. An equal score
    // goes after the older one, so earlier players keep their place.
    const auto pos = std::upper_bound(scores_.begin(), scores_.end(), score,
                                      std::greater<int>());
    if (static_cast<std::size_t>(pos - scores_.begin()) >= MaxEntries) {
        return false; // not good enough for the table
    }

    scores_.insert(pos, score);
    if (scores_.size() > MaxEntries) {
        scores_.pop_back();
    }
    return true;
}

std::ostream& operator<<(std::ostream& out, const HighScoreTable& table) {
    for (const int score : table.scores_) {
        out << score << '\n';
    }
    return out;
}

std::istream& operator>>(std::istream& in, HighScoreTable& table) {
    table.scores_.clear();

    std::string line;
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        int score = 0;
        char extra = 0;
        // Exactly one number on the line, and nothing after it.
        if (fields >> score && !(fields >> extra)) {
            table.add(score); // keeps the table sorted and trimmed
        }
    }
    return in;
}

bool loadHighScores(const std::string& path, HighScoreTable& table) {
    std::ifstream file(path);
    if (!file) {
        table = HighScoreTable{};
        return false;
    }
    file >> table;
    return true;
}

bool saveHighScores(const std::string& path, const HighScoreTable& table) {
    std::ofstream file(path, std::ios::trunc);
    if (!file) {
        return false;
    }
    file << table;
    file.flush();
    return static_cast<bool>(file);
}

} // namespace tetris

// high_score_tests.cpp
// Checks the high-score table, its stream operators and file saving.
// Run with: ctest --test-dir build --output-on-failure
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 3: high
// scores). Reviewed by the team.

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "HighScores.h"

using tetris::HighScoreTable;

namespace {

int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
            ++failures;                                                   \
        }                                                                 \
    } while (0)

using Scores = std::vector<int>;

// ctest runs tests inside the build folder, so this file lands there.
const char* const TempFile = "high_score_tests_tmp.txt";

void startsEmpty() {
    HighScoreTable table;
    CHECK(table.scores().empty());
}

void keepsBestFirst() {
    HighScoreTable table;
    CHECK(table.add(300));
    CHECK(table.add(900));
    CHECK(table.add(100));
    CHECK(table.add(500));
    CHECK(table.scores() == (Scores{900, 500, 300, 100}));
}

void keepsOnlyTheTopFive() {
    HighScoreTable table;
    for (int s : {100, 200, 300, 400, 500}) {
        table.add(s);
    }
    CHECK(!table.add(50));    // lower than all five
    CHECK(table.add(250));    // pushes 100 out
    CHECK(table.scores() == (Scores{500, 400, 300, 250, 200}));
    CHECK(table.scores().size() == HighScoreTable::MaxEntries);
}

void tiesKeepTheOlderScoreFirst() {
    HighScoreTable table;
    for (int s : {500, 400, 300, 200, 100}) {
        table.add(s);
    }
    CHECK(!table.add(100));   // ties the last place: the older 100 stays
    CHECK(table.add(300));
    CHECK(table.scores() == (Scores{500, 400, 300, 300, 200}));
}

void zeroAndNegativeAreIgnored() {
    HighScoreTable table;
    CHECK(!table.add(0));
    CHECK(!table.add(-40));
    CHECK(table.scores().empty());
}

void streamRoundTrip() {
    HighScoreTable written;
    for (int s : {1200, 50, 800}) {
        written.add(s);
    }
    std::stringstream buffer;
    buffer << written;
    CHECK(buffer.str() == "1200\n800\n50\n");

    HighScoreTable read;
    buffer >> read;
    CHECK(read.scores() == written.scores());
}

void readingSkipsBadLines() {
    std::istringstream in("700\n"
                          "hello\n"
                          "12abc\n"
                          "-5\n"
                          "\n"
                          "  300  \n"
                          "99999999999999999999\n"
                          "450");      // last line without a newline
    HighScoreTable table;
    in >> table;
    CHECK(table.scores() == (Scores{700, 450, 300}));
}

void readingReplacesOldContents() {
    HighScoreTable table;
    table.add(999);
    std::istringstream in("10\n");
    in >> table;
    CHECK(table.scores() == (Scores{10}));
}

void readingSortsAndTrimsAnEditedFile() {
    std::istringstream in("1\n2\n3\n4\n5\n6\n7\n");
    HighScoreTable table;
    in >> table;
    CHECK(table.scores() == (Scores{7, 6, 5, 4, 3}));
}

void fileRoundTrip() {
    std::remove(TempFile);

    HighScoreTable saved;
    saved.add(4200);
    saved.add(1300);
    CHECK(tetris::saveHighScores(TempFile, saved));

    HighScoreTable loaded;
    CHECK(tetris::loadHighScores(TempFile, loaded));
    CHECK(loaded.scores() == saved.scores());

    // Saving again replaces the file rather than appending to it.
    HighScoreTable smaller;
    smaller.add(10);
    CHECK(tetris::saveHighScores(TempFile, smaller));
    CHECK(tetris::loadHighScores(TempFile, loaded));
    CHECK(loaded.scores() == (Scores{10}));

    std::remove(TempFile);
}

void missingFileGivesAnEmptyTable() {
    std::remove(TempFile);
    HighScoreTable table;
    table.add(77);
    CHECK(!tetris::loadHighScores(TempFile, table));
    CHECK(table.scores().empty());
}

void unwritablePathReportsFailure() {
    HighScoreTable table;
    table.add(5);
    CHECK(!tetris::saveHighScores("no_such_folder/scores.txt", table));
}

} // namespace

int main(int /*argc*/, char** /*argv*/) {
    startsEmpty();
    keepsBestFirst();
    keepsOnlyTheTopFive();
    tiesKeepTheOlderScoreFirst();
    zeroAndNegativeAreIgnored();
    streamRoundTrip();
    readingSkipsBadLines();
    readingReplacesOldContents();
    readingSortsAndTrimsAnEditedFile();
    fileRoundTrip();
    missingFileGivesAnEmptyTable();
    unwritablePathReportsFailure();

    if (failures == 0) {
        std::printf("All high score tests passed.\n");
        return 0;
    }
    std::printf("%d check(s) failed.\n", failures);
    return 1;
}

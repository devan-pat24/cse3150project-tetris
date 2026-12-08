// main.cpp
// Entry point: create the App and run it.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 1: main loop
// and state machine). Reviewed by the team.

#include <cstdio>
#include <exception>

#include "App.h"

// main must take (argc, argv): on macOS Allegro renames main to an extern "C"
// _al_mangled_main(int, char**), and a parameterless main() would not match it.
int main(int /*argc*/, char** /*argv*/) {
    try {
        tetris::App app;
        app.run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Error: %s\n", e.what());
        return 1;
    }
    return 0;
}

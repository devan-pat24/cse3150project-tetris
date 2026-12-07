// GameCommand.h
// Command pattern (GoF, behavioral): each player action is an object with
// one execute() method. Input code never calls Game directly; it looks up
// the command bound to a key and runs it. That keeps keys and game actions
// decoupled, so keys can be remapped by changing KeyBindings alone.
//
//   Command          -> GameCommand
//   ConcreteCommands -> MoveLeftCommand, ..., HoldCommand
//   Receiver         -> Game (Person A)
//   Invoker          -> InputHandler
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 2: input).
// Reviewed by the team.

#ifndef TETRIS_GAME_COMMAND_H
#define TETRIS_GAME_COMMAND_H

#include "Game.h"

namespace tetris {

class GameCommand {
public:
    GameCommand() = default;
    virtual ~GameCommand() = default;

    // Used through base-class pointers; copying would slice.
    GameCommand(const GameCommand&) = delete;
    GameCommand& operator=(const GameCommand&) = delete;

    virtual void execute(Game& game) = 0;
};

class MoveLeftCommand final : public GameCommand {
public:
    void execute(Game& game) override { game.moveLeft(); }
};

class MoveRightCommand final : public GameCommand {
public:
    void execute(Game& game) override { game.moveRight(); }
};

class RotateCWCommand final : public GameCommand {
public:
    void execute(Game& game) override { game.rotateCW(); }
};

class RotateCCWCommand final : public GameCommand {
public:
    void execute(Game& game) override { game.rotateCCW(); }
};

class SoftDropCommand final : public GameCommand {
public:
    void execute(Game& game) override { game.softDrop(); }
};

class HardDropCommand final : public GameCommand {
public:
    void execute(Game& game) override { game.hardDrop(); }
};

class HoldCommand final : public GameCommand {
public:
    void execute(Game& game) override { game.hold(); }
};

} // namespace tetris

#endif // TETRIS_GAME_COMMAND_H

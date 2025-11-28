#pragma once

#include <vector>
#include "Render.h"

class GameState {
public:
    enum class Mode { Conway, Runners };
    enum SEED {
        Random,
        LargeSpaceship,
    };

private:
    std::vector<std::vector<bool>> board;
    bool circular;
    Render& render;
    Mode mode;
    GameState::SEED Seed;
	long generation;
    std::vector<float> timeDelta;

    int countLiveNeighbors(int row, int col) const;
    int countLiveNeighborsCircular(int row, int col) const;
    void initializeBoard(int rows, int cols, int aliveProb);
    void clearScreen();
    void produceLageSpaceship(std::vector<std::vector<bool>>* board, int pos_x, int pos_y);

public:
    GameState(int rows, int cols, int aliveProb, bool circular, Render& render, GameState::SEED seed);

    void printBoard();
    void renderBoard();
    void nextGeneration();
};
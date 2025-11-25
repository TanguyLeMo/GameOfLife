#pragma once

#include <vector>
#include "Render.h"

class GameState {
public:
    enum class Mode { Conway, Runners };

private:
    std::vector<std::vector<bool>> board;
    bool circular;
    Render& render;
    Mode mode;

    int countLiveNeighbors(int row, int col) const;
    int countLiveNeighborsCircular(int row, int col) const;
    void initializeBoard(int rows, int cols, int aliveProb);
    void clearScreen();

public:
    GameState(int rows, int cols, int aliveProb, bool circular, Render& render);

    void printBoard();
    void renderBoard();
    void nextGeneration();
};
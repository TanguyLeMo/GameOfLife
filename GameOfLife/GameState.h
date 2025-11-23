#pragma once

#include <vector>

class GameState {
private:
    std::vector<std::vector<bool>> board;
    bool circular;

    int countLiveNeighbors(int row, int col) const;
    int countLiveNeighborsCircular(int row, int col) const;
    void initializeBoard(int rows, int cols, int aliveProb);
    void clearScreen();

public:
    GameState(int rows, int cols, int aliveProb, bool circular);

    void printBoard();
    void nextGeneration();
};
#include "GameState.h"
#include <iostream>
#include <vector>
#include <cstdlib>

int GameState::countLiveNeighbors(int row, int col) const {
    int liveCount = 0;
    int rows = board.size();
    int cols = board[0].size();

    for (int r = row - 1; r <= row + 1; ++r) {
        for (int c = col - 1; c <= col + 1; ++c) {
            if (r >= 0 && r < rows && c >= 0 && c < cols && !(r == row && c == col)) {
                liveCount += board[r][c] ? 1 : 0;
            }
        }
    }
    return liveCount;
}

int GameState::countLiveNeighborsCircular(int row, int col) const {
    int liveCount = 0;
    int rows = board.size();
    int cols = board[0].size();

    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {

            // skip self
            if (dr == 0 && dc == 0) continue;

            int r = (row + dr + rows) % rows;
            int c = (col + dc + cols) % cols;

            liveCount += board[r][c] ? 1 : 0;
        }
    }

    return liveCount;
}

void GameState::clearScreen() {
    int rows = board.size();
    for (int i = 0; i < rows; ++i)
        std::cout << std::endl;
}

void GameState::initializeBoard(int rows, int cols, int aliveProb) {
    board.resize(rows, std::vector<bool>(cols, false));
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            board[r][c] = (rand() % 100) < aliveProb;
        }
    }
}

GameState::GameState(int rows, int cols, int aliveProb, bool circular, Render& render)
    : circular(circular), render(render)
{
    initializeBoard(rows, cols, aliveProb);
}

void GameState::printBoard() {
    clearScreen();
    for (const auto& row : board) {
        for (bool cell : row) {
            std::cout << ' ' << (cell ? 'O' : ' ') << ' ';
        }
        std::cout << std::endl;
    }
}

void GameState::renderBoard() {
    int rows = board.size();
    int cols = board[0].size();
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (board[r][c]) {
                render.setPixel(c, r);
            }
            else
            {
                render.clearPixel(c, r);
            }
        }
    }
}

void GameState::nextGeneration() {
    std::vector<std::vector<bool>> newBoard = board;
    int rows = board.size();
    int cols = board[0].size();

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            int liveNeighbors = circular ? countLiveNeighborsCircular(r, c) : countLiveNeighbors(r, c);

            if (board[r][c]) {
                newBoard[r][c] = (liveNeighbors == 2 || liveNeighbors == 3);
            }
            else {
                newBoard[r][c] = (liveNeighbors == 3);
            }
        }
    }
    board = newBoard;
}

#include "GameState.h"
#include <iostream>
#include <vector>
#include <cstdlib>
#include <omp.h>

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

void GameState::produceLageSpaceship(std::vector<std::vector<bool>>* nboard, int pos_h, int pos_w) {
	(*nboard)[pos_h][pos_w + 2] = 1;
	(*nboard)[pos_h][pos_w + 3] = 1;
	(*nboard)[pos_h - 1][pos_w] = 1;
	(*nboard)[pos_h - 3][pos_w] = 1;
	(*nboard)[pos_h - 4][pos_w + 1] = 1;
	(*nboard)[pos_h - 4][pos_w + 2] = 1;
	(*nboard)[pos_h - 4][pos_w + 3] = 1;
	(*nboard)[pos_h - 4][pos_w + 4] = 1;
	(*nboard)[pos_h - 4][pos_w + 5] = 1;
	(*nboard)[pos_h - 4][pos_w + 6] = 1;
    (*nboard)[pos_h - 3][pos_w + 6] = 1;
    (*nboard)[pos_h - 2][pos_w + 6] = 1;
    (*nboard)[pos_h - 1][pos_w + 5] = 1;
}

void GameState::initializeBoard(int rows, int cols, int aliveProb) {
    board.resize(rows, std::vector<bool>(cols, false));
    if (Seed == GameState::SEED::Random)
    {
        #pragma omp parallel for collapse(2)
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                board[r][c] = (rand() % 100) < aliveProb;
            }
        }
    }
    else if (Seed ==GameState::SEED::LargeSpaceship)
    {
        #pragma omp parallel for collapse(2)
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                board[r][c] = 0;
            }
        }
        for (int i = 10; i < rows; i = i + 10)
        {
			produceLageSpaceship(&board, i, 5);
        }
    }
}

GameState::GameState(int rows, int cols, int aliveProb, bool circular, Render& render, GameState::SEED Seed)
	: circular(circular), render(render), Seed(Seed), generation(0), timeDelta(std::vector<float>(100))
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
	generation++;
    std::vector<std::vector<bool>> newBoard = board;
    int rows = board.size();
    int cols = board[0].size();
  	time_t beginning = time(NULL);
  
    #pragma omp parallel for collapse(2)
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
	time_t end = time(NULL);
	timeDelta[generation % 100] = (end - beginning);
    float avg = 0;
	for (int t : timeDelta)
		avg += t;
	avg = avg / (generation<100 ? generation : timeDelta.size());
	std::cout << "Average timeDelta: " << avg << " seconds." << std::endl;
    if (Seed == GameState::SEED::LargeSpaceship && (generation % 30 == 0))
    {
        for (int i = 10; i < rows; i = i + 10)
        {
            produceLageSpaceship(&newBoard, i, 5);
        }
    }
    board = newBoard;
}

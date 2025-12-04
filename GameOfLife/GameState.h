#pragma once
#include "Render.h"
#include <vector>
#include <chrono>

#define TIME_DELTA_SIZE 100
#define TIME_DELTA_DURATION_TYPE std::chrono::milliseconds

class GameState
{
public:
    enum class Mode { conway, runners };
    enum SEED {
        random,
        large_spaceship,
    };

private:
    std::vector<std::vector<bool>> board;
    bool circular;
    Render &render;
    Mode mode;
    GameState::SEED Seed;
    long generation;
    std::vector<TIME_DELTA_DURATION_TYPE> time_delta;
    int pixel_size;
    int refresh_rate;

    int count_live_neighbors(int row, int col) const;
    int count_live_neighbors_circular(int row, int col) const;
    void initialize_board(std::uint32_t rows, std::uint32_t cols, std::uint32_t alive_prob) ;
    void clear_screen() const;
    void produce_lage_spaceship(std::vector<std::vector<bool>> &board, int pos_x, int pos_y);
    void render_board();
    void next_generation();

public:
    GameState(int rows, int cols, int pixel_size, int refresh_rate, int aliveProb, bool circular, Render& render, GameState::SEED seed);
    void register_at_renderer();
    void print_board() const;
};
#pragma once
#include "Render.h"
#include <vector>
#include <chrono>

#define TIME_DELTA_SIZE 100
#define TIME_DELTA_DURATION_TYPE std::chrono::milliseconds

class GameState
{
public:
    enum class Mode
    {
        conway,
        runners
    };
    enum SEED
    {
        random,
        large_spaceship,
    };

private:
    std::vector<std::vector<int32_t>> board;
    bool circular;
    Render &render;
    Mode mode;
    GameState::SEED Seed;
    long generation;
    std::vector<TIME_DELTA_DURATION_TYPE> time_delta;
    int pixel_size;
    int refresh_rate;

    // int count_live_neighbors(int row, int col) const;
    // int count_live_neighbors_circular(int row, int col) const;
    void initialize_board(std::int32_t rows, std::int32_t cols, std::int32_t alive_prob);
    void clear_screen() const;
    void produce_large_spaceship(std::vector<std::vector<int32_t>> &board, int pos_x, int pos_y);
    TIME_DELTA_DURATION_TYPE calculate_avg_time_delta() const;
    void PPM_writer(std::vector<std::vector<int32_t>> in, const std::string& name, int height, int width);

public:
    void render_board();
    void next_generation();
    GameState(int rows, int cols, int pixel_size, int refresh_rate, int aliveProb, bool circular, Render &render, GameState::SEED seed);
    void register_at_renderer();
    void print_board() const;
    void test_modus(std::string name);
    void save_frame(const std::string filename, int32_t height, int32_t width);
    static void calculate_snipped(int *out, int *board_snipped, int rows, int cols);
};
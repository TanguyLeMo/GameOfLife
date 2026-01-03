#pragma once
#include "Render.h"
#include <vector>
#include <chrono>

#include <fstream>

#define TIME_DELTA_SIZE 100
#define TIME_DELTA_DURATION_TYPE std::chrono::milliseconds

class GameState
{
public:
    enum SEED
    {
        random,
        large_spaceship,
    };

private:
    std::vector<std::vector<unsigned char>> board;
    uint32_t num_proc_h;
    uint32_t num_proc_w;
    bool circular;
    Render &render;
    long generation;
    std::vector<TIME_DELTA_DURATION_TYPE> time_delta;
    int pixel_sized;
    int refresh_rate;

    // int count_live_neighbors(int row, int col) const;
    // int count_live_neighbors_circular(int row, int col) const;
    void initialize_board(std::uint32_t rows, std::uint32_t cols, std::uint32_t alive_prob);
    void clear_screen() const;
    void produce_large_spaceship(std::vector<std::vector<unsigned char>> &board, uint32_t pos_x, uint32_t pos_y);
    TIME_DELTA_DURATION_TYPE calculate_avg_time_delta() const;
    void PPM_writer(std::vector<std::vector<unsigned char>> in, const std::string &name, uint32_t height, uint32_t width);

public:
    void render_board(int32_t pos_h, int32_t pos_w, std::int32_t show_h, std::int32_t show_w);
    void next_generation();

    GameState() = default;
    GameState(uint32_t rows, uint32_t cols, uint32_t num_proc_h, uint32_t num_proc_w, uint32_t pixel_size, uint32_t refresh_rate, uint32_t aliveProb, bool circular, Render &render);
    GameState(uint32_t num_proc_h, uint32_t num_proc_w, uint32_t pixel_size, uint32_t refresh_rate, bool circular, Render &render, std::fstream &in);

    GameState &operator=(const GameState &) = default;

    void register_at_renderer();
    void print_board() const;
    void test_modus(std::string name);
    void save_frame(const std::string filename, int32_t height, int32_t width);
    static void calculate_snipped(unsigned char *out, unsigned char *board_snipped, uint32_t rows, uint32_t cols);
};
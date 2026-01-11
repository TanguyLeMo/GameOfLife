#pragma once
#include "Render.h"
#include <vector>
#include <chrono>

#include <fstream>

#define TIME_DELTA_SIZE 100
#define TIME_DELTA_DURATION_TYPE std::chrono::milliseconds
// #define LARGE_SPACE_SHIP

class GameState
{
public:
  GameState() = default;
  GameState(uint32_t rows, uint32_t cols, uint32_t num_proc_h, uint32_t num_proc_w, uint32_t pixel_size, uint32_t refresh_rate, uint32_t aliveProb, bool circular, Render &render);
  GameState(uint32_t num_proc_h, uint32_t num_proc_w, uint32_t pixel_size, uint32_t refresh_rate, bool circular, Render &render, std::fstream &in);
  GameState &operator=(const GameState &) = default;

  void render_board(int32_t pos_h, int32_t pos_w, std::int32_t show_h, std::int32_t show_w);
  void next_generation();
  void register_at_renderer();
  void print_board() const;
  void test_modus(std::string name);
  void save_frame(std::string filename, int32_t height, int32_t width);

  static void calculate_snipped(std::vector<unsigned char> &out, const std::vector<unsigned char> &board_snipped, uint32_t rows, uint32_t cols);

private:
  std::vector<std::vector<unsigned char>> board;
  std::vector<std::vector<unsigned char>> other_board;
  std::vector<unsigned char> new_board_snipped;
  uint32_t rows;
  uint32_t cols;
  uint32_t num_proc_h;
  uint32_t num_proc_w;
  bool circular;
  Render &render;
  long generation;
  std::vector<TIME_DELTA_DURATION_TYPE> time_delta;
  int pixel_size;
  int refresh_rate;

  void process_next_generation();
  void mpi_next_generation();

  void create_board_snipped(int32_t start_row, int32_t end_row, int32_t start_col, int32_t end_col, std::vector<unsigned char>&board_snipped);

  void initialize_board(std::uint32_t alive_prob);
  void read_board_from_file(std::fstream &in);
  void clear_screen() const;
  void produce_large_spaceship(uint32_t pos_h, uint32_t pos_w);
  void produce_large_spaceship(uint32_t pos_w = 5);
  TIME_DELTA_DURATION_TYPE calculate_avg_time_delta() const;
  void PPM_writer(const std::string &name, uint32_t height, uint32_t width);
  unsigned char *gpu_board_snipped = nullptr;
  unsigned char *gpu_out = nullptr;
};
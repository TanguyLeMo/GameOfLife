#include "../Include/GameOfLife/GameState.h"
#include "../Include/GameOfLife/mpi_func.h"
#include "../Include/GameOfLife/cuda_utils.h"

#include <iostream>
#include <vector>
#include <cstdlib>
#include <chrono>
#include <random>
#include <algorithm>
#include <assert.h>
#include <omp.h>
#include <fstream>
#include <filesystem>
#include <format>
#include <mpi.h>

GameState::GameState(
    const uint32_t rows, const uint32_t cols, const uint32_t num_proc_h,
    const uint32_t num_proc_w, const uint32_t pixel_size, const uint32_t refresh_rate,
    const uint32_t aliveProb, const bool circular, Render &render)
    : rows(rows), cols(cols), num_proc_h(num_proc_h), num_proc_w(num_proc_w),
      chunk_height(0), chunk_width(0), snip_rows(0), snip_cols(0),
      gpu_handler(nullptr), render(render), circular(circular), generation(0),
      time_delta(std::vector<TIME_DELTA_DURATION_TYPE>()), pixel_size(pixel_size), refresh_rate(refresh_rate)
{
#ifdef DEBUG
  std::cout << "----------------------------------------" << std::endl;
  std::cout << "Initializing GameState with random board..." << std::endl;
  std::cout << "Board size: " << rows << " x " << cols << std::endl;
  std::cout << "Alive probability: " << aliveProb << "%" << std::endl;
  std::cout << "Number of processes (HxW): " << num_proc_h << " x " << num_proc_w << std::endl;
  std::cout << "Circular mode: " << (circular ? "ON" : "OFF") << std::endl;
  std::cout << "Pixel size: " << pixel_size << std::endl;
  std::cout << "Refresh rate: " << refresh_rate << " ms" << std::endl;
  std::cout << "----------------------------------------" << std::endl;
#endif
  chunk_height = rows / num_proc_h;
  chunk_width = cols / num_proc_w;
  snip_rows = chunk_height + 2;
  snip_cols = chunk_width + 2;

  board_snipped.resize(snip_rows * snip_cols);
  gpu_handler = std::make_unique<GpuHandler>(snip_rows, snip_cols);
  initialize_board(aliveProb);
}

GameState::GameState(
    const uint32_t num_proc_h, const uint32_t num_proc_w, const uint32_t pixel_size,
    const uint32_t refresh_rate, const bool circular, Render &render, std::fstream &in)
    : rows(0), cols(0), num_proc_h(num_proc_h), num_proc_w(num_proc_w), render(render),
      circular(circular), generation(0), time_delta(std::vector<TIME_DELTA_DURATION_TYPE>()),
      pixel_size(pixel_size), refresh_rate(refresh_rate)
{
#ifdef DEBUG
  std::cout << "----------------------------------------" << std::endl;
  std::cout << "Initializing GameState from PPM file..." << std::endl;
  std::cout << "Number of processes (HxW): " << num_proc_h << " x " << num_proc_w << std::endl;
  std::cout << "Circular mode: " << (circular ? "ON" : "OFF") << std::endl;
  std::cout << "Pixel size: " << pixel_size << std::endl;
  std::cout << "Refresh rate: " << refresh_rate << " ms" << std::endl;
  std::cout << "----------------------------------------" << std::endl;
#endif

  time_delta.reserve(TIME_DELTA_SIZE);
  read_board_from_file(in);

  if (cols == 0 || rows == 0)
  {
    std::cout << "cols and rows were 0. Abort" << std::endl;
    exit(1);
  }
  chunk_height = rows / num_proc_h;
  chunk_width = cols / num_proc_w;
  snip_rows = chunk_height + 2;
  snip_cols = chunk_width + 2;

  gpu_handler = std::make_unique<GpuHandler>(snip_rows, snip_cols);
  board_snipped.resize(snip_rows * snip_cols);
  new_board_snipped.resize(rows * cols);
}

void GameState::next_generation()
{
  const auto start = std::chrono::system_clock::now();
  const int master_rank = num_proc_h * num_proc_w - 1;
  const auto one_mpi_process = master_rank == 0;
  if (one_mpi_process)
  {
    process_next_generation();
  }
  else
  {
    mpi_next_generation();
  }
  const auto end = std::chrono::system_clock::now();
  const auto delta = std::chrono::duration_cast<TIME_DELTA_DURATION_TYPE>(end - start);
  if (time_delta.size() < TIME_DELTA_SIZE)
  {
    time_delta.push_back(delta);
  }
  else
  {
    const auto current_generation_index = generation % time_delta.size();
    time_delta[current_generation_index] = delta;
  }
  const auto avg = calculate_avg_time_delta();
  std::cout << "Average time: " << avg << std::endl;
#ifdef LARGE_SPACE_SHIP
  if (generation > 0 && generation % 30 == 0)
  {
    produce_large_spaceship();
  }
#endif
  generation++;
}

inline void GameState::process_next_generation()
{
  create_board_snipped(-1, rows + 1, -1, cols + 1);
  gpu_handler->calculate_snipped(this->new_board_snipped, board_snipped);
  // Use memcpy for each row
  for (uint32_t r = 0; r < rows; ++r)
  {
    memcpy(board[r].data(), &new_board_snipped[r * cols], cols * sizeof(unsigned char));
  }
}

inline void GameState::mpi_next_generation()
{
  std::vector<MPI_Request> send_requests;
  for (int32_t proc_h = 0; proc_h < num_proc_h; ++proc_h)
  {
    for (int32_t proc_w = 0; proc_w < num_proc_w; ++proc_w)
    {
      // Calculate snipped region including halo
      const int32_t start_row = proc_h * chunk_height - 1;
      const int32_t start_col = proc_w * chunk_width - 1;
      const int32_t end_row = start_row + snip_rows; // exclusive
      const int32_t end_col = start_col + snip_cols; // exclusive

      create_board_snipped(start_row, end_row, start_col, end_col);
      // calculating own current snipped
      if (proc_h * num_proc_w + proc_w == num_proc_h * num_proc_w - 1)
      {
        gpu_handler->calculate_snipped(this->new_board_snipped, board_snipped);
        // Use memcpy for each row instead of element-by-element
        const int32_t global_start_row = proc_h * chunk_height;
        const int32_t global_start_col = proc_w * chunk_width;
        for (int32_t r = 0; r < chunk_height; ++r)
        {
          const auto destination = &other_board[global_start_row + r][global_start_col];
          const auto source = &new_board_snipped[r * chunk_width];
          const auto size = chunk_width * sizeof(unsigned char);
          memcpy(destination, source, size);
        }
      }
      else
      {
        int dest_rank = proc_h * num_proc_w + proc_w;
        MPI_Request req_dim, req_data;
        if (generation == 0)
        {
          const uint32_t dim[2] = {snip_rows, snip_cols};
          const auto dim_send_context = std::format("MPI_Isend: send chunk dimensions {}x{} to rank {}", snip_rows, snip_cols, dest_rank);
          callMPI(MPI_Isend(dim, 2, MPI_UINT32_T, dest_rank, 0, MPI_COMM_WORLD, &req_dim), dim_send_context);
          send_requests.push_back(req_dim);
        }
        const auto chunk_send_context = std::format("MPI_Isend: send board slice to rank {} ({}x{})", dest_rank, snip_rows, snip_cols);
        callMPI(MPI_Isend(board_snipped.data(), snip_rows * snip_cols, MPI_UNSIGNED_CHAR, dest_rank, 0, MPI_COMM_WORLD, &req_data), chunk_send_context);
        send_requests.push_back(req_data);
      }
    }
  }

  if (!send_requests.empty())
  {
    callMPI(MPI_Waitall(send_requests.size(), send_requests.data(), MPI_STATUSES_IGNORE), "MPI_Waitall: master waiting for pending sends");
  }

  for (uint32_t proc_h = 0; proc_h < num_proc_h; ++proc_h)
  {
    for (uint32_t proc_w = 0; proc_w < num_proc_w; ++proc_w)
    {
      if (proc_h * num_proc_w + proc_w == num_proc_h * num_proc_w - 1)
        continue;
      int source_rank = proc_h * num_proc_w + proc_w;
      std::vector<unsigned char> current_board_snipped(chunk_height * chunk_width);
      const auto recv_context = std::format("MPI_Recv: master receiving processed slice from rank {}", source_rank);
      callMPI(MPI_Recv(current_board_snipped.data(), chunk_height * chunk_width, MPI_UNSIGNED_CHAR, source_rank, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE), recv_context);
      // Use memcpy for each row instead of element-by-element
      const int32_t global_start_row = proc_h * chunk_height;
      const int32_t global_start_col = proc_w * chunk_width;
      for (int32_t r = 0; r < chunk_height; ++r)
      {
        memcpy(&other_board[global_start_row + r][global_start_col],
               &current_board_snipped[r * chunk_width],
               chunk_width * sizeof(unsigned char));
      }
    }
  }
  barrier();
  std::swap(board, other_board);
}

inline void GameState::create_board_snipped(const int32_t start_row, const int32_t end_row, const int32_t start_col, const int32_t end_col)
{
  if (circular)
  {
    const int32_t rows_i = static_cast<int32_t>(rows);
    const int32_t cols_i = static_cast<int32_t>(cols);
#pragma omp parallel for schedule(static)
    for (int32_t r = start_row; r < end_row; ++r)
    // Kopiert einen snipped des Spielfelds in buffer
    {
      const uint32_t local_r = r - start_row;
      const uint32_t global_r = static_cast<uint32_t>(((r % rows_i) + rows_i) % rows_i);
      auto *snip_row = &board_snipped[local_r * snip_cols];
      const unsigned char *board_row = board[global_r].data();
      for (int32_t c = start_col; c < end_col; ++c)
      {
        const uint32_t global_c = static_cast<uint32_t>(((c % cols_i) + cols_i) % cols_i);
        snip_row[c - start_col] = board_row[global_c];
      }
    }
  }
  else
  {
#pragma omp parallel for schedule(static)
    // Kopiert einen Ausschnitt des Spielfelds in einen lokalen Puffer und füllt Bereiche außerhalb der globalen Grenzen mit Nullen auf.
    for (int32_t r = start_row; r < end_row; ++r)
    {
      const uint32_t local_r = r - start_row;
      unsigned char *snip_row = &board_snipped[local_r * snip_cols];

      if (r < 0 || r >= static_cast<int32_t>(rows))
      {
        memset(snip_row, 0, snip_cols);
      }
      else
      {
        // Check if we can copy the entire row at once
        if (start_col >= 0 && end_col <= static_cast<int32_t>(cols))
        {
          memcpy(snip_row, board[r].data() + start_col, snip_cols * sizeof(unsigned char));
        }
        else
        {
          // Handle boundary conditions column by column
          const unsigned char *board_row = board[r].data();
          for (int32_t c = start_col; c < end_col; ++c)
          {
            if (c < 0 || c >= static_cast<int32_t>(cols))
              snip_row[c - start_col] = 0;
            else
              snip_row[c - start_col] = board_row[c];
          }
        }
      }
    }
  }
}

void GameState::print_board() const
{
  clear_screen();
  for (uint32_t i = 0; i < rows; ++i)
  {
    for (uint32_t j = 0; j < cols; ++j)
    {
      std::cout << ' ' << (board[i][j] ? 'O' : ' ') << ' ';
    }
    std::cout << std::endl;
  }
}
// passing over function pointer to renderer which calls next_generation (and I guess render_board) in a loop
void GameState::register_at_renderer()
{
  this->render.myregister(
      (int)this->board.size(),
      (int)this->board[0].size(),
      this->pixel_size,
      this->refresh_rate,
      [this](std::int32_t pos_h, std::int32_t pos_w, std::int32_t show_h, std::int32_t show_w)
      { this->render_board(pos_h, pos_w, show_h, show_w); },
      [this]()
      { this->next_generation(); });
}

void GameState::render_board(const int32_t pos_h, const int32_t pos_w, const int32_t show_h, const int32_t show_w) const
{
#ifdef DEBUG
  std::cout << "Rendering board: " << std::endl;
#endif
  const int32_t rows_i = static_cast<int32_t>(rows);
  const int32_t cols_i = static_cast<int32_t>(cols);
  for (int r = 0; r < show_h; ++r)
  {
    for (int c = 0; c < show_w; ++c)
    {
      uint32_t h = static_cast<uint32_t>(((r + pos_h) % rows_i + rows_i) % rows_i);
      uint32_t w = static_cast<uint32_t>(((c + pos_w) % cols_i + cols_i) % cols_i);
      if (board[h][w])
      {
        render.set_pixel(c, r);
      }
    }
  }
}

inline void GameState::read_board_from_file(std::fstream &in)
{
  std::string header[3];
  char _[3];
  in >> header[0] >> header[1] >> header[2];
  in.getline(_, 3);
  std::cout << "PPM Header: " << header[0] << " " << header[1] << " " << header[2] << std::endl;
  int32_t col = std::stoi(header[1]);
  int32_t line = std::stoi(header[2]);
  rows = line;
  cols = col;
  board.resize(rows, std::vector<unsigned char>(cols));
  other_board.resize(rows, std::vector<unsigned char>(cols));
  try
  {
    for (uint32_t i = 0; i < rows; ++i)
    {
      for (uint32_t j = 0; j < cols; ++j)
      {
        char r, g, b;
        in.read(&r, 1).read(&g, 1).read(&b, 1);
        if (r == 255 && g == 255 && b == 255)
        {
          board[i][j] = 1;
        }
        else
        {
          board[i][j] = 0;
        }
      }
    }
  }
  catch (const std::exception &e)
  {
    std::cerr << "Error reading PPM file: " << e.what() << std::endl;
    exit(EXIT_FAILURE);
  }
}

void GameState::initialize_board(const uint32_t alive_prob)
{
  board.resize(rows, std::vector<unsigned char>(cols, 0));
  other_board.resize(rows, std::vector<unsigned char>(cols, 0));

  this->new_board_snipped.resize(rows * cols);
#ifdef LARGE_SPACE_SHIP
  produce_large_spaceship();
#else
  // Create one RNG per thread, not per cell!
  std::random_device rd;

#pragma omp parallel
  {
    // Thread-local RNG (created once per thread)
    const unsigned int tid = omp_get_thread_num();
    std::mt19937 gen(rd() ^ tid ^ std::chrono::steady_clock::now().time_since_epoch().count());
    std::uniform_int_distribution<std::uint32_t> dist(0, 99);

#pragma omp for schedule(static)
    for (std::int32_t r = 0; r < rows; ++r)
    {
      // Fast sequential write to contiguous memory
      for (std::int32_t c = 0; c < cols; ++c)
      {
        if (dist(gen) < alive_prob)
          board[r][c] = 1;
      }
    }
  }
  std::cout << "Initialized board: " << std::endl;
#endif
}

void GameState::produce_large_spaceship(const uint32_t pos_w)
{
#pragma omp parallel for schedule(static)
  for (int32_t pos_h = 10; pos_h < rows; pos_h += 10)
  {
    produce_large_spaceship(pos_h, pos_w);
  }
}

void GameState::produce_large_spaceship(const uint32_t pos_h, const uint32_t pos_w)
{
#ifdef DEBUG
  std::cout << "Producing large spaceship at position (" << pos_h << ", " << pos_w << ")" << std::endl;
#endif
  board[pos_h][pos_w + 2] = 1;
  board[pos_h][pos_w + 3] = 1;
  board[pos_h - 1][pos_w] = 1;
  board[pos_h - 3][pos_w] = 1;
  board[pos_h - 4][pos_w + 1] = 1;
  board[pos_h - 4][pos_w + 2] = 1;
  board[pos_h - 4][pos_w + 3] = 1;
  board[pos_h - 4][pos_w + 4] = 1;
  board[pos_h - 4][pos_w + 5] = 1;
  board[pos_h - 4][pos_w + 6] = 1;
  board[pos_h - 3][pos_w + 6] = 1;
  board[pos_h - 2][pos_w + 6] = 1;
  board[pos_h - 1][pos_w + 5] = 1;
}

void GameState::test_modus(std::string name)
{
  std::ofstream file;
  std::string dir = std::format("../../../testData/{}/", name);
  std::filesystem::create_directories(dir);
  std::string path = std::format("{}{}x{}.csv", dir, rows, cols);
  std::cout << "path: " << path << std::endl;
  file.open(path);
  file << "Generation, Aktuell, Mittelwert" << std::endl;
  uint32_t current_generation = 0;
  while (current_generation < 200)
  {
    std::cout << "Generation: " << current_generation << std::endl;
    next_generation();
    current_generation++;
    if (current_generation >= 100 && current_generation % 10 == 0)
    {
      const auto avg = calculate_avg_time_delta();
      file << current_generation << "," << time_delta[current_generation % time_delta.size()] << "," << avg << std::endl;
    }
  }
  file.close();
  path = std::format("{}{}x{}.ppm", dir, rows, cols);
  save_frame(path, rows, cols);
}

/// @param filename realtive paht and name of the file
/// @param height dimension height
/// @param width dimension width
void GameState::save_frame(const std::string &filename, const int32_t height, const int32_t width)
{
  const std::size_t w = static_cast<std::size_t>(width);
  const std::size_t h = static_cast<std::size_t>(height);
  std::vector<unsigned char> image(w * h * 3);

  PPM_writer(filename, height, width);
}

/// @param in the board to save
/// @param name realtive paht and name of the file
/// @param height dimension height
/// @param width dimension width
void GameState::PPM_writer(const std::string &name, const uint32_t height, const uint32_t width) const
{
  std::ofstream file(name, std::ios::out | std::ios::binary);
  if (!file)
    return;
  file << "P6\n"
       << width << " " << height << "\n255\n";

  std::uint8_t color[3];
  for (std::size_t i = 0; i < height; ++i)
  {
    for (std::size_t j = 0; j < width; ++j)
    {
      if (board[i][j])
      {
        color[0] = 255; // R
        color[1] = 255; // G
        color[2] = 255; // B
      }
      else
      {
        color[0] = 0; // R
        color[1] = 0; // G
        color[2] = 0; // B
      }
      file.write(reinterpret_cast<const char *>(color), 3);
    }
  }

  file.close();
}

void GameState::clear_screen() const
{
  const std::size_t screen_rows = board.size();
  for (size_t i = 0; i < screen_rows; ++i)
    std::cout << std::endl;
}

TIME_DELTA_DURATION_TYPE GameState::calculate_avg_time_delta() const
{
  if (time_delta.empty())
    return TIME_DELTA_DURATION_TYPE(0);

  long long sum = 0;
  for (const auto &delta : time_delta)
    sum += delta.count();

  return TIME_DELTA_DURATION_TYPE(sum / time_delta.size());
}

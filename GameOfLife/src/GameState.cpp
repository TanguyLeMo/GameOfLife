#include "../Include/GameOfLife/GameState.h"
#include "../Include/GameOfLife/mpi_func.h"
#include "../Include/GameOfLife/cuda_utils.h"

#include <iostream>
#include <vector>
#include <cstdlib>
#include <chrono>
#include <numeric>
#include <random>
#include <omp.h>
#include <fstream>
#include <filesystem>
#include <format>
#include <mpi.h>

void GameState::clear_screen() const
{
    const std::size_t rows = board.size();
    for (int i = 0; i < rows; ++i)
        std::cout << std::endl;
}

void GameState::produce_large_spaceship(std::vector<std::vector<unsigned char>> &n_board, const uint32_t pos_h, const uint32_t pos_w)
{
    n_board[pos_h][pos_w + 2] = 1;
    n_board[pos_h][pos_w + 3] = 1;
    n_board[pos_h - 1][pos_w] = 1;
    n_board[pos_h - 3][pos_w] = 1;
    n_board[pos_h - 4][pos_w + 1] = 1;
    n_board[pos_h - 4][pos_w + 2] = 1;
    n_board[pos_h - 4][pos_w + 3] = 1;
    n_board[pos_h - 4][pos_w + 4] = 1;
    n_board[pos_h - 4][pos_w + 5] = 1;
    n_board[pos_h - 4][pos_w + 6] = 1;
    n_board[pos_h - 3][pos_w + 6] = 1;
    n_board[pos_h - 2][pos_w + 6] = 1;
    n_board[pos_h - 1][pos_w + 5] = 1;
}

void GameState::initialize_board(const std::uint32_t rows, const std::uint32_t cols, const std::uint32_t alive_prob)
{
    board.resize(rows, std::vector<unsigned char>(cols, 0));
#ifndef LARGE_SPACE_SHIP
#pragma omp parallel for
    for (std::int32_t r = 0; r < rows; ++r)
    {
        for (std::int32_t c = 0; c < cols; ++c)
        {
            std::random_device rd;
            const unsigned int tid = omp_get_thread_num();
            const unsigned int seed = rd() ^ tid;
            std::mt19937 gen(seed);
            std::uniform_int_distribution<std::uint32_t> dist(0, 99);
            board[r][c] = (dist(gen) < alive_prob);
        }
    }
    std::cout << "Initialized board: " << std::endl;

#else

#pragma omp parallel for
    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            board[r][c] = 0;
        }
    }
    for (int i = 10; i < rows; i = i + 10)
    {
        produce_large_spaceship(board, i, 5);
    }
#endif
}

GameState::GameState(const uint32_t rows, const uint32_t cols, uint32_t num_proc_h, uint32_t num_proc_w, const uint32_t pixel_size, const uint32_t refresh_rate, const uint32_t aliveProb, const bool circular, Render &render)
    : circular(circular), render(render), generation(0), time_delta(std::vector<TIME_DELTA_DURATION_TYPE>()), pixel_size(pixel_size), refresh_rate(refresh_rate), num_proc_h(num_proc_h), num_proc_w(num_proc_w)
{
#ifdef VERBOSE_DEBUG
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
    time_delta.reserve(TIME_DELTA_SIZE);
    initialize_board(rows, cols, aliveProb);
}

void read_board_from_file(std::vector<std::vector<unsigned char>> &board, std::fstream &in)
{
    std::string header[3];
    char _[3];
    in >> header[0] >> header[1] >> header[2];
    in.getline(_, 3);
    std::cout << "PPM Header: " << header[0] << " " << header[1] << " " << header[2] << std::endl;
    int32_t col = std::stoi(header[1]);
    int32_t line = std::stoi(header[2]);
    board.resize(line);
    try
    {
#pragma omp parallel for
        for (int i = 0; i < line; ++i)
        {
            std::vector<unsigned char> row;
            row.reserve(col);
            for (std::size_t j = 0; j < col; ++j)
            {
                unsigned char r, g, b;
                in.read(reinterpret_cast<char *>(&r), 1);
                in.read(reinterpret_cast<char *>(&g), 1);
                in.read(reinterpret_cast<char *>(&b), 1);
                if (r == 255 && g == 255 && b == 255)
                    row.push_back(1);
                else
                    row.push_back(0);
            }
            board[i] = row;
        }
    }
    catch (const std::exception &e)
    {
        std::cout << "Error reading PPM file: " << e.what() << std::endl;
    }
    std::cout << "Finished reading PPM file." << std::endl;
}

GameState::GameState(uint32_t num_proc_h, uint32_t num_proc_w, const uint32_t pixel_size, const uint32_t refresh_rate, const bool circular, Render &render, std::fstream &in)
    : circular(circular), render(render), generation(0), time_delta(std::vector<TIME_DELTA_DURATION_TYPE>()), pixel_size(pixel_size), refresh_rate(refresh_rate), num_proc_h(num_proc_h), num_proc_w(num_proc_w)
{
    std::cout << "Initializing GameState from PPM file..." << std::endl;
    time_delta.reserve(TIME_DELTA_SIZE);
    read_board_from_file(board, in);
}

void GameState::register_at_renderer()
{
    this->render.myregister(
        this->board.size(),
        this->board[0].size(),
        this->pixel_size,
        this->refresh_rate,
        [this](std::int32_t pos_h, std::int32_t pos_w, std::int32_t show_h, std::int32_t show_w)
        { this->render_board(pos_h, pos_w, show_h, show_w); },
        [this]()
        { this->next_generation(); });
}

void GameState::print_board() const
{
    clear_screen();
    for (const auto &row : board)
    {
        for (const bool &cell : row)
        {
            std::cout << ' ' << (cell ? 'O' : ' ') << ' ';
        }
        std::cout << std::endl;
    }
}

void GameState::render_board(int32_t pos_h, int32_t pos_w, int32_t show_h, int32_t show_w)
{
    const std::uint32_t rows = board.size();
    const std::uint32_t cols = board[0].size();
    for (int r = 0; r < show_h; ++r)
    {
        for (int c = 0; c < show_w; ++c)
        {
            uint32_t h = ((r + pos_h) % rows + rows) % rows;
            uint32_t w = ((c + pos_w) % cols + cols) % cols;
            if (board[h][w])
            {
                render.set_pixel(c, r);
            }
        }
    }
    // std::cout << "Rendering board: " << std::endl;
    // for (int r = 0; r < rows; ++r)
    // {
    //     for (int c = 0; c < cols; ++c)
    //     {
    //         std::cout << " " << board[r][c] << " ";
    //     }
    //     std::cout << std::endl;
    // }
}

void GameState::next_generation()
{
    generation++;
    const int32_t rows = board.size();
    const int32_t cols = board[0].size();
    int32_t rank;
    callMPI(MPI_Comm_rank(MPI_COMM_WORLD, &rank));
#ifdef VERBOSE_DEBUG
    std::cout << "(" << rank << ") Board size: " << rows << " x " << cols << std::endl;
#endif
    std::vector<std::vector<unsigned char>> newBoard = board;
    const auto start = std::chrono::system_clock::now();
    int32_t chunk_height = rows / num_proc_h;
    int32_t chunk_width = cols / num_proc_w;
#ifdef VERBOSE_DEBUG
    std::cout << "chunk_height: " << chunk_height << ", chunk_width: " << chunk_width << std::endl;
#endif
    const int32_t snip_rows_default = chunk_height + 2;
    const int32_t snip_cols_default = chunk_width + 2;
    uint32_t dim[2] = {static_cast<uint32_t>(snip_rows_default), static_cast<uint32_t>(snip_cols_default)};
    for (int32_t proc_h = 0; proc_h < num_proc_h; proc_h++)
    {
        for (int32_t proc_w = 0; proc_w < num_proc_w; proc_w++)
        {
            int32_t start_row = proc_h * chunk_height - 1;
            int32_t start_col = proc_w * chunk_width - 1;
            const int32_t snip_rows = snip_rows_default;
            const int32_t snip_cols = snip_cols_default;
            int32_t end_row = start_row + snip_rows; // exclusive
            int32_t end_col = start_col + snip_cols; // exclusive
            unsigned char *board_snipped = (unsigned char *)malloc(snip_rows * snip_cols * sizeof(unsigned char));
#ifdef VERBOSE_DEBUG
            std::cout << "(" << rank << ") Snipping board for process " << proc_h * num_proc_w + proc_w << " from (start_row: " << start_row << ", start_col: " << start_col << ") to (end_row: " << end_row << ", end_col: " << end_col << ")..." << std::endl;
#endif
#pragma omp parallel for collapse(2)
            for (int32_t r = start_row; r < end_row; ++r)
            {
                for (int32_t c = start_col; c < end_col; ++c)
                {
#ifdef VERBOSE_DEBUG
                    std::cout << "(" << rank << ") coppying board[" << r << "][" << c << "] to snipped..." << std::endl;
#endif
                    const int32_t snipped_idx_row = r - start_row;
                    const int32_t snipped_idx_col = c - start_col;

                    const int32_t board_idx_row = (r % rows + rows) % rows;
                    const int32_t board_idx_col = (c % cols + cols) % cols;
                    if (circular)
                        board_snipped[snipped_idx_row * snip_cols + snipped_idx_col] = board[board_idx_row][board_idx_col];
                    else
                    {
                        if (r < 0 || r >= rows || c < 0 || c >= cols)
                            board_snipped[snipped_idx_row * snip_cols + snipped_idx_col] = 0;
                        else
                            board_snipped[snipped_idx_row * snip_cols + snipped_idx_col] = board[board_idx_row][board_idx_col];
                    }
#ifdef VERBOSE_DEBUG
                    std::cout << "(" << rank << ") board(" << board_idx_row << ")(" << board_idx_col << ") = " << board[board_idx_row][board_idx_col] << std::endl;
                    std::cout << "(" << rank << ") snipped(" << snipped_idx_row << ")(" << snipped_idx_col << ")" << std::endl;
                    std::cout << "(" << rank << ") snipped[" << snipped_idx_row << "][" << snipped_idx_col << "] = " << board_snipped[snipped_idx_row * (chunk_width + 2) + snipped_idx_col] << std::endl;
#endif
                }
            }
            if (proc_h * num_proc_w + proc_w == 0)
            {
                const int32_t inner_rows = snip_rows - 2;
                const int32_t inner_cols = snip_cols - 2;
                unsigned char *new_board_snipped = (unsigned char *)malloc(inner_rows * inner_cols * sizeof(unsigned char));
                calculate_snipped(new_board_snipped, board_snipped, snip_rows, snip_cols);
                const int32_t start_inner_row = start_row + 1;
                const int32_t start_inner_col = start_col + 1;
                for (int32_t r = 0; r < inner_rows; ++r)
                {
                    for (int32_t c = 0; c < inner_cols; ++c)
                    {
                        newBoard[start_inner_row + r][start_inner_col + c] = new_board_snipped[r * inner_cols + c];
                    }
                }
                free(new_board_snipped);
            }
            else
            {
#ifdef VERBOSE_DEBUG
                std::cout << "(" << rank << ") Sending dim data to worker process " << proc_h * num_proc_w + proc_w << "..." << std::endl;
#endif
                MPI_Request request;
                callMPI(MPI_Isend(dim, 2, MPI_UINT32_T, proc_h * num_proc_w + proc_w, 0, MPI_COMM_WORLD, &request));
                callMPI(MPI_Waitall(1, &request, MPI_STATUS_IGNORE));
#ifdef VERBOSE_DEBUG
                std::cout << "(" << rank << ") Sending board snipped data to worker process " << proc_h * num_proc_w + proc_w << "..." << std::endl;
#endif
                callMPI(MPI_Isend(board_snipped, snip_rows * snip_cols, MPI_UNSIGNED_CHAR, proc_h * num_proc_w + proc_w, 0, MPI_COMM_WORLD, &request));
                callMPI(MPI_Waitall(1, &request, MPI_STATUS_IGNORE));
            }
            free(board_snipped);
        }
    }
    for (int32_t proc_h = 0; proc_h < num_proc_h; proc_h++)
    {
        for (int32_t proc_w = proc_h == 0 ? 1 : 0; proc_w < num_proc_w; proc_w++)
        {
            int32_t start_row = proc_h * chunk_height;
            int32_t end_row = start_row + chunk_height;
            int32_t start_col = proc_w * chunk_width;
            int32_t end_col = start_col + chunk_width;
            uint32_t dim[2];
            callMPI(MPI_Recv(dim, 2, MPI_UINT32_T, proc_h * num_proc_w + proc_w, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
#ifdef VERBOSE_DEBUG
            std::cout << "(" << rank << ") init receive board (hxw): " << (end_row - start_row) << " x " << (end_col - start_col) << std::endl;
            std::cout << "(" << rank << ") Receiving dim data from worker process " << proc_h * num_proc_w + proc_w << "..." << std::endl;
            std::cout << "(" << rank << ") Received dim: " << dim[0] << " x " << dim[1] << std::endl;
            std::cout << "(" << rank << ") Receiving new board snipped data from worker process " << proc_h * num_proc_w + proc_w << "..." << std::endl;
#endif
            const int32_t inner_rows = chunk_height;
            const int32_t inner_cols = chunk_width;
            unsigned char *new_board_snipped = (unsigned char *)malloc(inner_rows * inner_cols * sizeof(unsigned char));
            callMPI(MPI_Recv(new_board_snipped, inner_rows * inner_cols, MPI_UNSIGNED_CHAR, proc_h * num_proc_w + proc_w, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
#pragma omp parallel for
            for (int32_t r = 0; r < inner_rows; ++r)
            {
                for (int32_t c = 0; c < inner_cols; ++c)
                {
                    newBoard[start_row + r][start_col + c] = new_board_snipped[r * inner_cols + c];
                }
            }
#ifdef VERBOSE_DEBUG
            std::cout << "(" << rank << ") " << "Updated newBoard with data from worker process " << proc_h * num_proc_w + proc_w << std::endl;
#endif
            free(new_board_snipped);
        }
    }
    const auto end = std::chrono::system_clock::now();
    const auto duration = std::chrono::duration_cast<TIME_DELTA_DURATION_TYPE>(end - start);
    if (time_delta.size() < TIME_DELTA_SIZE)
    {
        time_delta.push_back(duration);
    }
    else
    {
        const auto current_generation_index = generation % time_delta.size();
        time_delta[current_generation_index] = duration;
    }
    const auto avg = calculate_avg_time_delta();
    std::cout << "Average time: " << avg << std::endl;
#ifdef LARGE_SPACE_SHIP
    if (generation % 30 == 0)
    {
        for (int i = 10; i < rows; i = i + 10)
        {
            produce_large_spaceship(newBoard, i, 5);
        }
    }
#endif
    board = newBoard;
    barrier();
}

TIME_DELTA_DURATION_TYPE GameState::calculate_avg_time_delta() const
{
    if (time_delta.empty())
        return TIME_DELTA_DURATION_TYPE::zero();
    const auto total =
        std::accumulate(
            time_delta.begin(),
            time_delta.end(),
            TIME_DELTA_DURATION_TYPE::zero(),
            [](auto a, auto b)
            { return a + b; });
    const auto avg = total / time_delta.size();
    return avg;
    return avg;
    return avg;
}

void GameState::test_modus(std::string name)
{
    std::ofstream file;
    std::string dir = std::format("../../../testData/{}/", name);
    std::filesystem::create_directories(dir);
    std::string path = std::format("{}{}x{}.csv", dir, this->board.size(), this->board[0].size());
    std::cout << "path: " << path << std::endl;
    file.open(path);
    file << "Generation, Aktuell, Mittelwert" << std::endl;
    uint32_t generation = 0;
    while (generation < 200)
    {
        std::cout << "Generation: " << generation << std::endl;
        this->next_generation();
        generation++;
        if (generation >= 100 && generation % 10 == 0)
        {
            const auto avg = calculate_avg_time_delta();
            file << generation << "," << time_delta[generation % time_delta.size()] << "," << avg << std::endl;
        }
    }
    file.close();
    path = std::format("{}{}x{}.ppm", dir, this->board.size(), this->board[0].size());
    this->save_frame(path, this->board.size(), this->board[0].size());
}

/// @param in the board to save
/// @param name realtive paht and name of the file
/// @param height dimension height
/// @param width dimension width
void GameState::PPM_writer(std::vector<std::vector<unsigned char>> in, const std::string &name, uint32_t height, uint32_t width)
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
            if (in[i][j])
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

/// @param filename realtive paht and name of the file
/// @param height dimension height
/// @param width dimension width
void GameState::save_frame(const std::string filename, int32_t height, int32_t width)
{
    const std::size_t w = static_cast<std::size_t>(width);
    const std::size_t h = static_cast<std::size_t>(height);
    std::vector<unsigned char> image(w * h * 3);

    // glPixelStorei(GL_PACK_ALIGNMENT, 1);
    // glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, image.data());

    PPM_writer(board, filename, height, width);
}

static uint32_t count_live_neighbors_worker(unsigned char *board, const uint32_t row, const uint32_t col, const uint32_t cols)
{
#ifdef VERBOSE_DEBUG
    int rank;
    callMPI(MPI_Comm_rank(MPI_COMM_WORLD, &rank));
    std::cout << "(" << rank << ") Counting live neighbors for cell (" << row << ", " << col << "):" << std::endl;
#endif
    unsigned char live_count = 0;
    for (int r = row - 1; r <= row + 1; ++r)
    {
        for (int c = col - 1; c <= col + 1; ++c)
        {
            if (r == row && c == col)
                continue;
#ifdef VERBOSE_DEBUG
            std::cout << "(" << rank << ") board[" << r << "][" << c << "] = " << board[r * cols + c] << std::endl;
#endif
            live_count += board[r * cols + c] ? 1 : 0;
        }
    }
#ifdef VERBOSE_DEBUG
    std::cout << "(" << rank << ") Total live neighbors for cell (" << row << ", " << col << "): " << live_count << std::endl;
#endif
    return live_count;
}

void GameState::calculate_snipped(unsigned char *out, unsigned char *board_snipped, uint32_t rows, uint32_t cols)
{
    int rank;
    callMPI(MPI_Comm_rank(MPI_COMM_WORLD, &rank));
    const uint32_t inner_cols = cols - 2;
#pragma omp parallel for
    for (int r = 1; r < rows - 1; ++r)
    {
        for (int c = 1; c < cols - 1; ++c)
        {
            const uint32_t live_neighbors = count_live_neighbors_worker(board_snipped, r, c, cols);
            if (board_snipped[r * cols + c])
            {
                out[(r - 1) * inner_cols + (c - 1)] = (live_neighbors == 2 || live_neighbors == 3);
            }
            else
            {
                out[(r - 1) * inner_cols + (c - 1)] = (live_neighbors == 3);
            }
        }
    }
}
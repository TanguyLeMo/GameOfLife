#include "../Include/GameOfLife/GameState.h"
#include "../Include/GameOfLife/mpi_func.h"
#include "../Include/GameOfLife/debug.h"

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
#include <cuda_runtime.h>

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
    // Pre-allocate outer vector
    board.resize(rows);

#ifndef LARGE_SPACE_SHIP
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
            // Allocate row once
            board[r].resize(cols);

            // Fast sequential write to contiguous memory
            for (std::int32_t c = 0; c < cols; ++c)
            {
                board[r][c] = (dist(gen) < alive_prob);
            }
        }
    }
    std::cout << "Initialized board: " << std::endl;

#else
    // Fast zero initialization
#pragma omp parallel for schedule(static)
    for (int r = 0; r < rows; ++r)
    {
        board[r].resize(cols, 0); // Resize with zero fill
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
    int num_procs;
    callMPI(MPI_Comm_size(MPI_COMM_WORLD, &num_procs));
    int master_rank = num_procs - 1;
#ifdef DEBUG
    std::cout << "(" << rank << ") Board size: " << rows << " x " << cols << std::endl;
#endif
    std::vector<std::vector<unsigned char>> newBoard = board;
    const auto start = std::chrono::system_clock::now();
    int32_t chunk_height = rows / num_proc_h;
    int32_t chunk_width = cols / num_proc_w;
#ifdef DEBUG
    std::cout << "chunk_height: " << chunk_height << ", chunk_width: " << chunk_width << std::endl;
#endif
    const int32_t snip_rows_default = chunk_height + 2;
    const int32_t snip_cols_default = chunk_width + 2;
    uint32_t dim[2] = {static_cast<uint32_t>(snip_rows_default), static_cast<uint32_t>(snip_cols_default)};

    static std::vector<unsigned char> board_snipped_buffer;
    const size_t max_snip_size = snip_rows_default * snip_cols_default;
    board_snipped_buffer.resize(max_snip_size);

    std::vector<MPI_Request> send_requests;
    if (num_proc_h == 1 && num_proc_w == 1)
    {
        // When single process, treat entire board as one chunk
        const int32_t snip_rows = snip_rows_default;
        const int32_t snip_cols = snip_cols_default;
        unsigned char *board_snipped = board_snipped_buffer.data();

        // Copy board data with halo into board_snipped
        int32_t start_row = -1;
        int32_t start_col = -1;
        int32_t end_row = start_row + snip_rows;
        int32_t end_col = start_col + snip_cols;

        if (circular)
        {
#pragma omp parallel for schedule(static)
            for (int32_t r = start_row; r < end_row; ++r)
            {
                const int32_t snipped_idx_row = r - start_row;
                const int32_t board_idx_row = (r % rows + rows) % rows;
                unsigned char *snip_row = &board_snipped[snipped_idx_row * snip_cols];

                for (int32_t c = start_col; c < end_col; ++c)
                {
                    const int32_t board_idx_col = (c % cols + cols) % cols;
                    snip_row[c - start_col] = board[board_idx_row][board_idx_col];
                }
            }
        }
        else
        {
#pragma omp parallel for schedule(static)
            for (int32_t r = start_row; r < end_row; ++r)
            {
                const int32_t snipped_idx_row = r - start_row;
                unsigned char *snip_row = &board_snipped[snipped_idx_row * snip_cols];

                if (r < 0 || r >= rows)
                {
                    memset(snip_row, 0, snip_cols);
                }
                else
                {
                    if (start_col >= 0 && end_col <= cols)
                    {
                        memcpy(snip_row, &board[r][start_col], snip_cols * sizeof(unsigned char));
                    }
                    else
                    {
                        for (int32_t c = start_col; c < end_col; ++c)
                        {
                            if (c < 0 || c >= cols)
                                snip_row[c - start_col] = 0;
                            else
                                snip_row[c - start_col] = board[r][c];
                        }
                    }
                }
            }
        }

        // Calculate next generation
        const int32_t inner_rows = rows;
        const int32_t inner_cols = cols;
        unsigned char *new_board_snipped = (unsigned char *)malloc(inner_rows * inner_cols * sizeof(unsigned char));
        calculate_snipped(new_board_snipped, board_snipped, snip_rows, snip_cols);

        // Copy result back to newBoard
        for (int32_t r = 0; r < inner_rows; ++r)
        {
            memcpy(&newBoard[r][0], &new_board_snipped[r * inner_cols], inner_cols * sizeof(unsigned char));
        }
        free(new_board_snipped);
    }
    else
    { // Iterate over each process's chunk
        for (int32_t proc_h = 0; proc_h < num_proc_h; proc_h++)
        {
            for (int32_t proc_w = 0; proc_w < num_proc_w; proc_w++)
            {
                // Calculate snipped region including halo
                int32_t start_row = proc_h * chunk_height - 1;
                int32_t start_col = proc_w * chunk_width - 1;
                const int32_t snip_rows = snip_rows_default;
                const int32_t snip_cols = snip_cols_default;
                int32_t end_row = start_row + snip_rows; // exclusive
                int32_t end_col = start_col + snip_cols; // exclusive
                // Prepare snipped board data
                unsigned char *board_snipped = board_snipped_buffer.data();
#ifdef DEBUG
                std::cout << "(" << rank << ") Snipping board for process " << proc_h * num_proc_w + proc_w << " from (start_row: " << start_row << ", start_col: " << start_col << ") to (end_row: " << end_row << ", end_col: " << end_col << ")..." << std::endl;
#endif
                if (circular)
                {
#pragma omp parallel for schedule(static)
                    for (int32_t r = start_row; r < end_row; ++r)
                    {
                        const int32_t snipped_idx_row = r - start_row;
                        const int32_t board_idx_row = (r % rows + rows) % rows;
                        // Get pointer to the start of the snipped row
                        unsigned char *snip_row = &board_snipped[snipped_idx_row * snip_cols];

                        for (int32_t c = start_col; c < end_col; ++c)
                        {
                            const int32_t board_idx_col = (c % cols + cols) % cols;
                            // Copy cell from board to snipped
                            snip_row[c - start_col] = board[board_idx_row][board_idx_col];
                        }
                    }
                }
                else
                {
#pragma omp parallel for schedule(static)
                    for (int32_t r = start_row; r < end_row; ++r)
                    {
                        const int32_t snipped_idx_row = r - start_row;
                        unsigned char *snip_row = &board_snipped[snipped_idx_row * snip_cols];

                        if (r < 0 || r >= rows)
                        {
                            // Row is out of bounds, fill with zeros
                            memset(snip_row, 0, snip_cols);
                        }
                        else
                        {
                            if (start_col >= 0 && end_col <= cols)
                            {
                                // copy entire row segment at once
                                memcpy(snip_row, &board[r][start_col], snip_cols * sizeof(unsigned char));
                            }
                            else
                            {
                                for (int32_t c = start_col; c < end_col; ++c)
                                {
                                    if (c < 0 || c >= cols)
                                        snip_row[c - start_col] = 0;
                                    else
                                        snip_row[c - start_col] = board[r][c];
                                }
                            }
                        }
                    }
                }
                if (proc_h * num_proc_w + proc_w == master_rank)
                {
                    const int32_t inner_rows = snip_rows - 2;
                    const int32_t inner_cols = snip_cols - 2;
                    unsigned char *new_board_snipped = (unsigned char *)malloc(inner_rows * inner_cols * sizeof(unsigned char));
                    calculate_snipped(new_board_snipped, board_snipped, snip_rows, snip_cols);
                    const int32_t start_inner_row = start_row + 1;
                    const int32_t start_inner_col = start_col + 1;
                    // Use memcpy for each row instead of element-by-element
                    for (int32_t r = 0; r < inner_rows; ++r)
                    {
                        memcpy(&newBoard[start_inner_row + r][start_inner_col],
                               &new_board_snipped[r * inner_cols],
                               inner_cols * sizeof(unsigned char));
                    }
                    free(new_board_snipped);
                }
                else
                {
#ifdef DEBUG
                    std::cout << "(" << rank << ") Sending data to worker process " << proc_h * num_proc_w + proc_w << "..." << std::endl;
#endif
                    MPI_Request req_dim, req_data;
                    callMPI(MPI_Isend(dim, 2, MPI_UINT32_T, proc_h * num_proc_w + proc_w, 0, MPI_COMM_WORLD, &req_dim));
                    callMPI(MPI_Isend(board_snipped, snip_rows * snip_cols, MPI_UNSIGNED_CHAR, proc_h * num_proc_w + proc_w, 0, MPI_COMM_WORLD, &req_data));
                    send_requests.push_back(req_dim);
                    send_requests.push_back(req_data);
                }
            }
        }

        // Wait for all non-blocking sends to complete
        if (!send_requests.empty())
        {
            callMPI(MPI_Waitall(send_requests.size(), send_requests.data(), MPI_STATUSES_IGNORE));
        }

        for (int32_t proc_h = 0; proc_h < num_proc_h; proc_h++)
        {
            for (int32_t proc_w = 0; proc_w < num_proc_w; proc_w++)
            {
                if (proc_h * num_proc_w + proc_w == master_rank)
                    continue; // Skip master process
                int32_t start_row = proc_h * chunk_height;
                int32_t end_row = start_row + chunk_height;
                int32_t start_col = proc_w * chunk_width;
                int32_t end_col = start_col + chunk_width;
                const int32_t inner_rows = chunk_height;
                const int32_t inner_cols = chunk_width;
                unsigned char *new_board_snipped = (unsigned char *)malloc(inner_rows * inner_cols * sizeof(unsigned char));
                callMPI(MPI_Recv(new_board_snipped, inner_rows * inner_cols, MPI_UNSIGNED_CHAR, proc_h * num_proc_w + proc_w, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
                // Use memcpy for each row - much faster than element-by-element
                for (int32_t r = 0; r < inner_rows; ++r)
                {
                    memcpy(&newBoard[start_row + r][start_col],
                           &new_board_snipped[r * inner_cols],
                           inner_cols * sizeof(unsigned char));
                }
#ifdef DEBUG
                std::cout << "(" << rank << ") " << "Updated newBoard with data from worker process " << proc_h * num_proc_w + proc_w << std::endl;
#endif
                free(new_board_snipped);
            }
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
    board = std::move(newBoard);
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
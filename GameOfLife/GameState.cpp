#include "GameState.h"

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

int GameState::count_live_neighbors(const int row, const int col) const
{
    int liveCount = 0;
    const std::size_t rows = board.size();
    const std::size_t cols = board[0].size();

    for (int r = row - 1; r <= row + 1; ++r)
    {
        for (int c = col - 1; c <= col + 1; ++c)
        {
            if (r >= 0 && r < rows && c >= 0 && c < cols && !(r == row && c == col))
            {
                liveCount += board[r][c] ? 1 : 0;
            }
        }
    }
    return liveCount;
}

int GameState::count_live_neighbors_circular(const int row, const int col) const
{
    int liveCount = 0;
    const std::size_t rows = board.size();
    const std::size_t cols = board[0].size();

    for (int dr = -1; dr <= 1; ++dr)
    {
        for (int dc = -1; dc <= 1; ++dc)
        {

            // skip self
            if (dr == 0 && dc == 0)
                continue;

            const std::size_t r = (row + dr + rows) % rows;
            const std::size_t c = (col + dc + cols) % cols;

            liveCount += board[r][c] ? 1 : 0;
        }
    }
    return liveCount;
}

void GameState::clear_screen() const
{
    const std::size_t rows = board.size();
    for (int i = 0; i < rows; ++i)
        std::cout << std::endl;
}

void GameState::produce_lage_spaceship(std::vector<std::vector<bool>> &n_board, const int pos_h, const int pos_w)
{
    n_board[pos_h][pos_w + 2] = true;
    n_board[pos_h][pos_w + 3] = true;
    n_board[pos_h - 1][pos_w] = true;
    n_board[pos_h - 3][pos_w] = true;
    n_board[pos_h - 4][pos_w + 1] = true;
    n_board[pos_h - 4][pos_w + 2] = true;
    n_board[pos_h - 4][pos_w + 3] = true;
    n_board[pos_h - 4][pos_w + 4] = true;
    n_board[pos_h - 4][pos_w + 5] = true;
    n_board[pos_h - 4][pos_w + 6] = true;
    n_board[pos_h - 3][pos_w + 6] = true;
    n_board[pos_h - 2][pos_w + 6] = true;
    n_board[pos_h - 1][pos_w + 5] = true;
}

void GameState::initialize_board(const std::int32_t rows, const std::int32_t cols, const std::int32_t alive_prob)
{
    board.resize(rows, std::vector<bool>(cols, false));
    if (Seed == GameState::SEED::random)
    {
#pragma omp parallel for collapse(2)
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
    }
    else if (Seed == GameState::SEED::large_spaceship)
    {
#pragma omp parallel for collapse(2)
        for (int r = 0; r < rows; ++r)
        {
            for (int c = 0; c < cols; ++c)
            {
                board[r][c] = false;
            }
        }
        for (int i = 10; i < rows; i = i + 10)
        {
            produce_lage_spaceship(board, i, 5);
        }
    }
}

GameState::GameState(const int rows, const int cols, const int pixel_size, const int refresh_rate, const int aliveProb, const bool circular, Render &render, const SEED seed)
    : circular(circular), render(render), Seed(seed), generation(0), time_delta(std::vector<TIME_DELTA_DURATION_TYPE>()), pixel_size(pixel_size), refresh_rate(refresh_rate)
{
    time_delta.reserve(TIME_DELTA_SIZE);
    initialize_board(rows, cols, aliveProb);
}

void GameState::register_at_renderer()
{
    this->render.myregister(
        this->board.size(),
        this->board[0].size(),
        this->pixel_size,
        this->refresh_rate,
        [this]()
        { this->render_board(); },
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

void GameState::render_board()
{
    const std::uint32_t rows = board.size();
    const std::uint32_t cols = board[0].size();
    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            if (board[r][c])
            {
                render.set_pixel(c, r);
            }
            else
            {
                render.clear_pixel(c, r);
            }
        }
    }
}

void GameState::next_generation()
{
    generation++;
    std::vector<std::vector<bool>> newBoard = board;
    const auto rows = board.size();
    const auto cols = board[0].size();
    const auto start = std::chrono::system_clock::now();
#pragma omp parallel for collapse(2)
    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            const int liveNeighbors = circular ? count_live_neighbors_circular(r, c) : count_live_neighbors(r, c);
            if (board[r][c])
            {
                newBoard[r][c] = (liveNeighbors == 2 || liveNeighbors == 3);
            }
            else
            {
                newBoard[r][c] = (liveNeighbors == 3);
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
    if (Seed == GameState::SEED::large_spaceship && (generation % 30 == 0))
    {
        for (int i = 10; i < rows; i = i + 10)
        {
            produce_lage_spaceship(newBoard, i, 5);
        }
    }
    board = newBoard;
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
    while (generation <= 50)
    {
        std::cout << "Generation: " << generation << std::endl;
        this->next_generation();
        generation++;
        if (generation >= 10 && generation % 10 == 0)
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
void GameState::PPM_writer(std::vector<std::vector<bool>> in, const std::string &name, int height, int width)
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

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, image.data());

    PPM_writer(board, filename, height, width);
}
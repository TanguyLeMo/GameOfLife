#include "../Include/GameOfLife/GpuHandler.h"
#include "../Include/GameOfLife/mpi_func.h"
#include "../Include/GameOfLife/cuda_utils.h"
#include <chrono>
#include <iostream>

#include "Include/GameOfLife/GameState.h"

__global__ void kernel(const unsigned char *board_snipped, uint32_t cols, unsigned char *out, const uint32_t inner_cols, const uint32_t inner_rows)
{
  // Calculate row and column in the inner region (excluding boundaries)
  uint32_t inner_r = blockIdx.y * blockDim.y + threadIdx.y;
  uint32_t inner_c = blockIdx.x * blockDim.x + threadIdx.x;

  // Check bounds
  if (inner_r >= inner_rows || inner_c >= inner_cols)
    return;

  // Map to actual position in board_snipped (including 1-cell border)
  uint32_t r = inner_r + 1;
  uint32_t c = inner_c + 1;

  unsigned char live_count = 0;
#pragma unroll
  for (int nr = r - 1; nr <= r + 1; ++nr)
  {
#pragma unroll
    for (int nc = c - 1; nc <= c + 1; ++nc)
    {
      if (nr == r && nc == c)
        continue;
      live_count += board_snipped[nr * cols + nc];
    }
  }

  if (board_snipped[r * cols + c])
  {
    out[inner_r * inner_cols + inner_c] = (live_count == 2 || live_count == 3);
  }
  else
  {
    out[inner_r * inner_cols + inner_c] = (live_count == 3);
  }
}

GpuHandler::GpuHandler(const std::uint32_t rows, const std::uint32_t cols) : gpu_board_snipped(nullptr), gpu_out(nullptr)
{
  const auto board_size = rows * cols;
  const uint32_t inner_rows = rows - 2;
  const uint32_t inner_cols = cols - 2;
  const auto out_size = inner_rows * inner_cols * sizeof(unsigned char);
  //std::cout << "value of gpu_board_snipped before malloc  " <<  static_cast<const void*> (gpu_board_snipped) << " \n";
  callCUDA(cudaMalloc(&gpu_board_snipped, board_size ), "malloc gpu_board_snippet failed");
  std::cout << "value of gpu_board_snipped after malloc  " <<  static_cast<const void*> (gpu_board_snipped) << " \n";
  callCUDA(cudaMalloc(&gpu_out, out_size ), "malloc gpu out failed");
  if (!gpu_board_snipped)
    std::cout << "gpu_board_snipped failed\n";
}

GpuHandler::~GpuHandler()
{
  callCUDA(cudaFree(gpu_board_snipped), "free gpu_board_snipped failed");
  callCUDA(cudaFree(gpu_out), "free gpu_out failed");
}

void GpuHandler::calculate_snipped(std::vector<unsigned char> &out, const std::vector<unsigned char> &board_snipped, const uint32_t rows, const uint32_t cols){

  const auto start = std::chrono::system_clock::now();
  const uint32_t inner_rows = rows - 2;
  const uint32_t inner_cols = cols - 2;

  size_t board_size = rows * cols * sizeof(unsigned char);
  size_t out_size = inner_rows * inner_cols * sizeof(unsigned char);

  //callCUDA(cudaMalloc(&gpu_board_snipped, board_size), "malloc 1 failed");
  //callCUDA(cudaMalloc(&gpu_out, out_size), "malloc 2 failed");

  // Daten von CPU zu GPU kopieren
  std::cout << "cuda memcpysd" << std::endl;
  std::cout << "board_snipped capacity: " << board_snipped.capacity() << std::endl;
  std::cout << "board_snipped size: " << board_snipped.size() << std::endl;
  std::cout << "board_size: " << board_size << std::endl;
  callCUDA(cudaMemcpy(gpu_board_snipped, board_snipped.data(), board_size, cudaMemcpyHostToDevice), "memcpy to GPU failed");

  std::cout << "doing memcpy finished" << std::endl;
  // Kernel konfigurieren: 16x16 threads per block
  dim3 threadsPerBlock(16, 16);
  dim3 numBlocks((inner_cols + threadsPerBlock.x - 1) / threadsPerBlock.x,
                 (inner_rows + threadsPerBlock.y - 1) / threadsPerBlock.y);

  kernel<<<numBlocks, threadsPerBlock>>>(gpu_board_snipped, cols, gpu_out, inner_cols, inner_rows);

  // Auf Kernel-Beendigung warten und Fehler prüfen
  callCUDA(cudaDeviceSynchronize(), "kernel execution failed");

  // Ergebnisse von GPU zu CPU kopieren
  callCUDA(cudaMemcpy(out.data(), gpu_out, out_size, cudaMemcpyDeviceToHost), "memcpy from GPU failed");

  // GPU Speicher freigeben
//  cudaFree(gpu_board_snipped);
//  cudaFree(gpu_out);
  const auto end = std::chrono::system_clock::now();
  const auto duration = std::chrono::duration_cast<TIME_DELTA_DURATION_TYPE>(end - start);
  std::cout << "GPU Calculation Time: " << duration << " \n";
}
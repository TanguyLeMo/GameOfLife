#include "../Include/GameOfLife/GpuHandler.h"
#include "../Include/GameOfLife/mpi_func.h"
#include "../Include/GameOfLife/cuda_utils.h"
#include <chrono>
#include <iostream>

#include "Include/GameOfLife/GameState.h"

__global__ void kernel(const unsigned char *board_snipped, uint32_t const cols, unsigned char *out, const uint32_t inner_cols, const uint32_t inner_rows)
{
  // Calculate row and column in the inner region (excluding boundaries)
  const uint32_t inner_r = blockIdx.y * blockDim.y + threadIdx.y;
  const uint32_t inner_c = blockIdx.x * blockDim.x + threadIdx.x;

  // Check bounds
  if (inner_r >= inner_rows || inner_c >= inner_cols)
    return;

  // Map to actual position in board_snipped (including 1-cell border)
  const uint32_t r = inner_r + 1;
  const uint32_t c = inner_c + 1;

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

GpuHandler::~GpuHandler()
{
  callCUDA(cudaFree(gpu_board_snipped), "free gpu_board_snipped failed");
  callCUDA(cudaFree(gpu_out), "free gpu_out failed");
}

GpuHandler::GpuHandler(const std::uint32_t total_snipped_rows, const std::uint32_t total_snipped_cols)
:
snipped_rows(total_snipped_rows - 2),     snipped_cols(total_snipped_cols - 2),                total_snipped_rows(total_snipped_rows),
total_snipped_cols(total_snipped_cols),   board_size(total_snipped_rows * total_snipped_cols), out_size(snipped_rows * snipped_cols * sizeof(unsigned char)),
gpu_board_snipped(nullptr),               gpu_out(nullptr)
{
  callCUDA(cudaMalloc(&gpu_board_snipped, board_size ), "malloc gpu_board_snippet failed");
  callCUDA(cudaMalloc(&gpu_out, out_size ), "malloc gpu out failed");
  if (!gpu_board_snipped)
    std::cout << "gpu_board_snipped failed\n";
}

void GpuHandler::calculate_snipped(std::vector<unsigned char> &out, const std::vector<unsigned char> &board_snipped) const
{
  const auto start = std::chrono::system_clock::now();
  // Daten von CPU zu GPU kopieren
  callCUDA(cudaMemcpy(gpu_board_snipped, board_snipped.data(), board_size, cudaMemcpyHostToDevice), "memcpy to GPU failed");

  // Kernel konfigurieren: 16x16 threads per block
  dim3 threadsPerBlock(16, 16);
  dim3 numBlocks((snipped_cols + threadsPerBlock.x - 1) / threadsPerBlock.x,
                 (snipped_cols + threadsPerBlock.y - 1) / threadsPerBlock.y);
  kernel<<<numBlocks, threadsPerBlock>>>(gpu_board_snipped, total_snipped_cols, gpu_out,snipped_cols , snipped_rows);

  // Auf Kernel-Beendigung warten und Fehler prüfen
  callCUDA(cudaDeviceSynchronize(), "kernel execution failed");

  // Ergebnisse von GPU zu CPU kopieren
  callCUDA(cudaMemcpy(out.data(), gpu_out, out_size, cudaMemcpyDeviceToHost), "memcpy from GPU failed");
  const auto end = std::chrono::system_clock::now();
  const auto duration = std::chrono::duration_cast<TIME_DELTA_DURATION_TYPE>(end - start);
  std::cout << "GPU Calculation Time: " << duration << " \n";
}

#pragma once
<<<<<<< Updated upstream:GameOfLife/Include/GameOfLife/cuda_utils.h
#ifdef USE_CUDA
#include <cuda_runtime.h>
#include <iostream>
#include <string>

static void require_cuda_gpu_or_exit()
{
  int count = 0;
  cudaError_t err = cudaGetDeviceCount(&count);

  if (err != cudaSuccess)
  {
    std::cerr
        << "CUDA is enabled in this build, but no usable CUDA runtime device is available.\n"
        << "cudaGetDeviceCount failed: " << cudaGetErrorString(err) << "\n"
        << "Common fixes:\n"
        << "  1) Install a compatible NVIDIA driver\n"
        << "  2) Ensure you are running on a machine with an NVIDIA GPU\n"
        << "  3) If using WSL or a container, enable GPU passthrough\n";
    std::exit(EXIT_FAILURE);
  }

  if (count <= 0)
  {
    std::cerr
        << "CUDA is enabled in this build, but no NVIDIA GPU was found (device count = 0).\n";
    std::exit(EXIT_FAILURE);
  }

  int dev = 0;
  cudaDeviceProp prop{};
  err = cudaGetDeviceProperties(&prop, dev);
  if (err != cudaSuccess)
  {
    std::cerr
        << "CUDA is enabled, but failed to query device properties: "
        << cudaGetErrorString(err) << "\n";
    std::exit(EXIT_FAILURE);
  }

  std::cout << "CUDA device: " << prop.name
            << " (cc " << prop.major << "." << prop.minor << ")\n";
}

static inline void callCUDA(cudaError_t err, const char *msg)
{
  if (err != cudaSuccess)
    throw std::runtime_error(std::string(msg) + ": " + cudaGetErrorString(err));
}
#endif
=======
// #define DEBUG
>>>>>>> Stashed changes:GameOfLife/Include/GameOfLife/debug.h

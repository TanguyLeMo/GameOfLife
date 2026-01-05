#include "../GameOfLife/GameState.h"
#include "../GameOfLife/Render.h"
#include "../GameOfLife/mpi_func.h"
#include "../GameOfLife/cuda_utils.h"

#include <iostream>
#include <fstream>
#include <sys/stat.h>
#include <GL/glut.h>
#include <mpi.h>

int main(int argc, char **argv)
{
#ifdef USE_CUDA
      require_cuda_gpu_or_exit();
#endif
      callMPI(MPI_Init(&argc, &argv));
      int rank;
      callMPI(MPI_Comm_rank(MPI_COMM_WORLD, &rank));
      int num_procs;
      callMPI(MPI_Comm_size(MPI_COMM_WORLD, &num_procs));
      int master_rank = num_procs - 1;
      if (rank == master_rank)
      {
            std::uint32_t num_proc_w = 1;
            std::uint32_t num_proc_h = 1;
            for (std::uint32_t test_num_proc_h = 1; test_num_proc_h <= num_procs / 2; test_num_proc_h++)
            {
#ifdef VERBOSE_DEBUG
                  std::cout << "Trying test_num_proc_h = " << test_num_proc_h << std::endl;
#endif
                  if (num_procs % test_num_proc_h == 0)
                  {
                        num_proc_h = test_num_proc_h;
                        num_proc_w = num_procs / num_proc_h;
#ifdef VERBOSE_DEBUG
                        std::cout << "Found factor: " << num_proc_h << std::endl;
                        std::cout << "Corresponding num_proc_w = " << num_proc_w << std::endl;
#endif
                        if (num_proc_w <= num_proc_h)
                        {
#ifdef VERBOSE_DEBUG
                              std::cout << "Using num_proc_h = " << num_proc_h << ", num_proc_w = " << num_proc_w << std::endl;
#endif
                              break;
                        }
                  }
            }
#ifdef VERBOSE_DEBUG
            std::cout << "Determined num_proc_h = " << num_proc_h << ", num_proc_w = " << num_proc_w << std::endl;
#endif
            if (num_proc_h * num_proc_w != num_procs)
            {
                  std::cerr << "Number of processes must be factorizable into two integer factors." << std::endl;
                  MPI_Abort(MPI_COMM_WORLD, 1);
                  MPI_Finalize();
                  exit(1);
            }
#ifdef VERBOSE_DEBUG
            std::cout << "Using " << num_proc_h << " processes in height and " << num_proc_w << " processes in width." << std::endl;
            std::cout << "Master process is running." << std::endl;
#endif
            // Define simulation parameters
            // number of rows
            constexpr std::uint32_t height = 512;
            // number of columns
            constexpr std::uint32_t width = 1028;
            // size of each cell in pixels
            constexpr std::uint32_t pixel_size = 2;
            // refresh rate in milliseconds
            constexpr std::uint32_t refresh_rate = 500;
            // probability of a cell being alive at start (0-100)
            constexpr std::uint32_t alive_prob = 30;
            // scaling factor for window size
            std::uint32_t multiply = 1;

            Render render(&argc, argv);
            struct stat buffer;
            GameState *game;
            if (argc > 1 && (stat(argv[1], &buffer) == 0))
            {
                  std::fstream in(argv[1], std::ios::in);
                  in.exceptions(std::fstream::failbit | std::fstream::badbit);
                  game = new GameState(num_proc_h, num_proc_w, pixel_size, refresh_rate, true, render, in);
            }
            else
                  game = new GameState(height * multiply, width * multiply, num_proc_h, num_proc_w, pixel_size, refresh_rate, alive_prob, true, render);
            game->register_at_renderer();
            render.start();
            // while (true)
            // {
            //       game->next_generation();
            // }
            // while (multiply < 96)
            // {
            //       game = new GameState(height * multiply, width * multiply, num_proc_h, num_proc_w, pixel_size, refresh_rate, alive_prob, true, render);
            //       game->test_modus("testCUDA");
            //       multiply++;
            // }
      }
      else
      {
            while (true)
            {
                  unsigned char *board_snipped;
                  unsigned char *new_board_snipped;
                  int *dim = new int[2];
#ifdef VERBOSE_DEBUG
                  std::cout << "(" << rank << ") Worker process with rank " << rank << " is running." << std::endl;
                  std::cout << "(" << rank << ") Waiting for dim data from master process..." << std::endl;
#endif
                  callMPI(MPI_Recv(dim, 2, MPI_UINT32_T, master_rank, 0, MPI_COMM_WORLD, MPI_STATUSES_IGNORE));
                  board_snipped = (unsigned char *)malloc(dim[0] * dim[1] * sizeof(unsigned char));
                  new_board_snipped = (unsigned char *)malloc((dim[0] - 2) * (dim[1] - 2) * sizeof(unsigned char));
#ifdef VERBOSE_DEBUG
                  std::cout << "(" << rank << ") Received dim: " << dim[0] << " x " << dim[1] << std::endl;
                  std::cout << "(" << rank << ") Receiving board snipped data from master process..." << std::endl;
#endif
                  callMPI(MPI_Recv(board_snipped, dim[0] * dim[1], MPI_UNSIGNED_CHAR, master_rank, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE));
#ifdef VERBOSE_DEBUG
                  std::cout << "(" << rank << ") received: " << std::endl;
                  for (int i = 0; i < dim[0]; ++i)
                  {
                        std::cout << "(" << rank << ") ";
                        for (int j = 0; j < dim[1]; ++j)
                        {
                              std::cout << board_snipped[i * dim[1] + j] << " ";
                        }
                        std::cout << std::endl;
                  }
#endif

                  GameState::calculate_snipped(new_board_snipped, board_snipped, dim[0], dim[1]);
                  dim[0] -= 2;
                  dim[1] -= 2;
#ifdef VERBOSE_DEBUG
                  std::cout << "(" << rank << ") sent dim: " << dim[0] << " x " << dim[1] << std::endl;
#endif
                  MPI_Request request;
#ifdef VERBOSE_DEBUG
                  std::cout << "(" << rank << ") Sending new board snipped data to master process..." << std::endl;
#endif
                  callMPI(MPI_Isend(new_board_snipped, (dim[0]) * (dim[1]), MPI_UNSIGNED_CHAR, master_rank, 0, MPI_COMM_WORLD, &request));
                  callMPI(MPI_Waitall(1, &request, MPI_STATUS_IGNORE));
                  free(dim);
                  free(board_snipped);
                  free(new_board_snipped);
                  barrier();
#ifdef VERBOSE_DEBUG
                  std::cout << "(" << rank << ") Barrier Process: " << rank << std::endl;
#endif
            }
      }

      MPI_Finalize();
      return 0;
}
#include "../GameOfLife/GameState.h"
#include "../GameOfLife/Render.h"
#include "../GameOfLife/mpi_func.h"
#include "../GameOfLife/cuda_utils.h"

#include <iostream>
#include <fstream>
#include <sys/stat.h>
#include <mpi.h>
#include <array>
#include <atomic>


std::atomic<bool> shutdown_requested{ false };


[[noreturn]] int main(int argc, char **argv)
{
      callMPI(MPI_Init(&argc, &argv), "MPI_Init: initialize MPI runtime");
      require_cuda_gpu_or_exit();
      int rank;
      callMPI(MPI_Comm_rank(MPI_COMM_WORLD, &rank), "MPI_Comm_rank: determine process rank");
      int num_procs;
      callMPI(MPI_Comm_size(MPI_COMM_WORLD, &num_procs), "MPI_Comm_size: determine world size");
      int master_rank = num_procs - 1;
      if (rank == master_rank)
      {
            // Define simulation parameters
            // number of rows
            constexpr std::uint32_t height = 1080;
            // number of columns
            constexpr std::uint32_t width = 1920;
            // size of each cell in pixels
            constexpr std::uint32_t pixel_size = 1;
            // refresh rate in milliseconds
            constexpr std::uint32_t refresh_rate = 500;
            // probability of a cell being alive at start (0-100)
            constexpr std::uint32_t alive_prob = 30;
            // scaling factor for window size
            std::uint32_t multiply = 1;

            std::uint32_t num_proc_w = 1;
            std::uint32_t num_proc_h = 1;
            for (std::uint32_t test_num_proc_h = 1; test_num_proc_h <= num_procs / 2; test_num_proc_h++)
            {
#ifdef DEBUG
                  std::cout << "Trying test_num_proc_h = " << test_num_proc_h << std::endl;
#endif
                  if (num_procs % test_num_proc_h == 0)
                  {
                        num_proc_h = test_num_proc_h;
                        num_proc_w = num_procs / num_proc_h;
#ifdef DEBUG
                        std::cout << "Found factor: " << num_proc_h << std::endl;
                        std::cout << "Corresponding num_proc_w = " << num_proc_w << std::endl;
#endif
                        if (num_proc_w <= num_proc_h)
                        {
#ifdef DEBUG
                              std::cout << "Using num_proc_h = " << num_proc_h << ", num_proc_w = " << num_proc_w << std::endl;
#endif
                              break;
                        }
                  }
            }
#ifdef DEBUG
            std::cout << "Determined num_proc_h = " << num_proc_h << ", num_proc_w = " << num_proc_w << std::endl;
#endif
            if (num_proc_h * num_proc_w != num_procs)
            {
                  std::cerr << "Number of processes must be factorizable into two integer factors." << std::endl;
                  MPI_Abort(MPI_COMM_WORLD, 1);
                  callMPI(MPI_Finalize(), "MPI_Finalize: shutdown after invalid configuration");
                  exit(1);
            }
#ifdef DEBUG
            std::cout << "Using " << num_proc_h << " processes in height and " << num_proc_w << " processes in width." << std::endl;
            std::cout << "Master process is running." << std::endl;
#endif

            Render render(&argc, argv);
            struct stat buffer;
            std::unique_ptr<GameState> game;
            if (argc > 1 && (stat(argv[1], &buffer) == 0))
            {
                  std::fstream in(argv[1], std::ios::in);
                  in.exceptions(std::fstream::failbit | std::fstream::badbit);
                  game = std::make_unique<GameState>(GameState(num_proc_h, num_proc_w, pixel_size, refresh_rate, true, render, in));
            }
            else
                  game = std::make_unique<GameState>(height * multiply, width * multiply, num_proc_h, num_proc_w, pixel_size, refresh_rate, alive_prob, true, render);
#ifdef NO_BENCHMARK
            game->register_at_renderer();
            render.start();
#else
            for (auto index = 0; index < 200; index++)
            {
                  game->next_generation();
            }
#endif
      }
      else
      {
            std::vector<unsigned char> board_snipped_vector;
            std::vector<unsigned char> new_board_snipped_vector;


            std::array<std::uint32_t, 2> dim_with_border = {};
            callMPI(MPI_Recv(dim_with_border.data(), 2, MPI_UINT32_T, master_rank, 0, MPI_COMM_WORLD, MPI_STATUSES_IGNORE), "MPI_Recv: worker receiving chunk dimensions from master");
            auto gpu_handler = GpuHandler(dim_with_border[0] , dim_with_border[1]);

            board_snipped_vector.resize(dim_with_border[0] * dim_with_border[1]);
            new_board_snipped_vector.resize((dim_with_border[0] - 2) * (dim_with_border[1] - 2) );
            const auto inner_board_height = dim_with_border[0] - 2;
            const auto inner_board_length = dim_with_border[1] - 2;
            while (true)
            {
#ifdef DEBUG
                  std::cout << "(" << rank << ") Worker process with rank " << rank << " is running." << std::endl;
                  std::cout << "(" << rank << ") Waiting for dim data from master process..." << std::endl;
#endif
#ifdef DEBUG
                  std::cout << "(" << rank << ") Received dim: " << dim_with_border[0] << " x " << dim_with_border[1] << std::endl;
                  std::cout << "(" << rank << ") Receiving board snipped data from master process..." << std::endl;
#endif
                  callMPI(MPI_Recv(board_snipped_vector.data(), dim_with_border[0] * dim_with_border[1], MPI_UNSIGNED_CHAR, master_rank, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE), "MPI_Recv: worker receiving board slice from master");
                  gpu_handler.calculate_snipped(new_board_snipped_vector, board_snipped_vector);
#ifdef DEBUG
                  std::cout << "(" << rank << ") new_board_snipped_vector size: " << new_board_snipped_vector.size() << std::endl;
                  std::cout << "(" << rank << ") sent dim: " << dim_with_border[0] << " x " << dim_with_border[1] << std::endl;
                  std::cout << "(" << rank << ") Sending new board snipped data to master process..." << std::endl;
#endif
                  MPI_Request request;
                  callMPI(MPI_Isend(new_board_snipped_vector.data(), inner_board_height * inner_board_length, MPI_UNSIGNED_CHAR, master_rank, 0, MPI_COMM_WORLD, &request), "MPI_Isend: worker sending processed slice to master");
                  callMPI(MPI_Waitall(1, &request, MPI_STATUS_IGNORE), "MPI_Waitall: worker waiting for send completion");
                  barrier();
#ifdef DEBUG
                  std::cout << "(" << rank << ") Barrier Process: " << rank << std::endl;
#endif
            }
      }
      callMPI(MPI_Finalize(), "MPI_Finalize: shutdown MPI runtime");
}

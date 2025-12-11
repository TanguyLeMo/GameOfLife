#include "GameState.h"
#include "Render.h"

#include <iostream>
#include <GL/glut.h>
#include <mpi.h>

int main(int argc, char **argv)
{
	MPI_Init(&argc, &argv);
	std::cout << argc << std::endl;
	std::cout << argv << std::endl;
	int rank;
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
	if (rank == 0)
	{
		std::cout << "Master process is running." << std::endl;
		constexpr std::int32_t height = 1080;
		constexpr std::int32_t width = 1920;
		constexpr std::int32_t pixel_size = 1;
		constexpr std::int32_t refresh_rate = 5;
		constexpr std::int32_t alive_prob = 30;
		std::uint32_t multiply = 2;

		Render render(&argc, argv);
		GameState game(height * multiply, width * multiply, pixel_size, refresh_rate, alive_prob, false, render, GameState::SEED::random);
		game.register_at_renderer();
		render.start();
	}
	else
	{
		int **board_snipped;
		int **new_board_snipped;
		int *dim = new int[2];

		MPI_Recv(dim, 2, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
		board_snipped = new int *[dim[0] * dim[1]];
		new_board_snipped = new int *[dim[0] * dim[1]];
		MPI_Recv(board_snipped, dim[0] * dim[1], MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
		GameState::calculate_snipped(new_board_snipped, board_snipped, dim[0], dim[1]);
		// Worker processes can perform other tasks here
		std::cout << "Worker process with rank " << rank << " is running." << std::endl;
	}

	MPI_Finalize();
	return 0;
}
#pragma once
#include <mpi.h>
#include <iostream>
#include <string_view>

// Wrapper to add consistent, contextual MPI error handling.
static void callMPI(int ret, std::string_view context)
{
	if (ret != MPI_SUCCESS)
	{
		char error_string[BUFSIZ];
		int length_of_error_string = 0;
		MPI_Error_string(ret, error_string, &length_of_error_string);
		std::cerr << "[MPI] " << context << " failed: "
		          << std::string_view(error_string, static_cast<std::size_t>(length_of_error_string))
		          << std::endl;
		MPI_Abort(MPI_COMM_WORLD, ret);
		MPI_Finalize();
		exit(1);
	}
}

static void barrier()
{
	callMPI(MPI_Barrier(MPI_COMM_WORLD), "MPI_Barrier (global synchronization)");
}

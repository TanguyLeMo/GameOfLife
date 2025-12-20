#pragma once
#include <mpi.h>
#include <iostream>

static void barrier()
{
	MPI_Barrier(MPI_COMM_WORLD);
}

static void callMPI(int ret)
{
	if (ret != MPI_SUCCESS)
	{
		char error_string[BUFSIZ];
		int length_of_error_string;
		MPI_Error_string(ret, error_string, &length_of_error_string);
		std::cerr << "MPI error: " << error_string << std::endl;
		MPI_Abort(MPI_COMM_WORLD, ret);
		MPI_Finalize();
		exit(1);
	}
}
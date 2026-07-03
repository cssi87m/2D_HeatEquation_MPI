#ifndef HEAT2D_DECOMPOSITION_HPP
#define HEAT2D_DECOMPOSITION_HPP

#include <mpi.h>

struct Decomposition {
    MPI_Comm cart_comm = MPI_COMM_NULL;
    int rank = 0;
    int size = 1;
    int dims[2] = {1, 1};
    int coords[2] = {0, 0};
    int north = MPI_PROC_NULL;
    int south = MPI_PROC_NULL;
    int west = MPI_PROC_NULL;
    int east = MPI_PROC_NULL;
    int local_nx = 0;
    int local_ny = 0;
    int start_i = 0;
    int start_j = 0;
};

int partition_size(int total, int parts, int coord);
int partition_start(int total, int parts, int coord);
Decomposition create_decomposition(int nx, int ny, MPI_Comm world);

#endif

#include "decomposition.hpp"

#include <stdexcept>

int partition_size(int total, int parts, int coord) {
    const int base = total / parts;
    const int remainder = total % parts;
    return base + (coord < remainder ? 1 : 0);
}

int partition_start(int total, int parts, int coord) {
    const int base = total / parts;
    const int remainder = total % parts;
    return coord * base + (coord < remainder ? coord : remainder);
}

Decomposition create_decomposition(int nx, int ny, MPI_Comm world) {
    Decomposition decomp;
    MPI_Comm_size(world, &decomp.size);

    decomp.dims[0] = 0;
    decomp.dims[1] = 0;
    MPI_Dims_create(decomp.size, 2, decomp.dims);

    if (decomp.dims[0] > nx || decomp.dims[1] > ny) {
        throw std::runtime_error(
            "Too many MPI process rows/columns for this grid. Use fewer processes or a larger grid.");
    }

    const int periods[2] = {0, 0};
    MPI_Cart_create(world, 2, decomp.dims, periods, 0, &decomp.cart_comm);
    MPI_Comm_rank(decomp.cart_comm, &decomp.rank);
    MPI_Cart_coords(decomp.cart_comm, decomp.rank, 2, decomp.coords);
    MPI_Cart_shift(decomp.cart_comm, 0, 1, &decomp.north, &decomp.south);
    MPI_Cart_shift(decomp.cart_comm, 1, 1, &decomp.west, &decomp.east);

    decomp.local_nx = partition_size(nx, decomp.dims[0], decomp.coords[0]);
    decomp.local_ny = partition_size(ny, decomp.dims[1], decomp.coords[1]);
    decomp.start_i = partition_start(nx, decomp.dims[0], decomp.coords[0]);
    decomp.start_j = partition_start(ny, decomp.dims[1], decomp.coords[1]);

    return decomp;
}

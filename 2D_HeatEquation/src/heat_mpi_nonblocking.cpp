#include "config.hpp"
#include "csv_writer.hpp"
#include "decomposition.hpp"
#include "heat_common.hpp"

#include <algorithm>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int TAG_NORTH = 20;
constexpr int TAG_SOUTH = 21;
constexpr int TAG_WEST = 22;
constexpr int TAG_EAST = 23;
constexpr int TAG_META = 120;
constexpr int TAG_DATA = 121;

MPI_Datatype create_column_type(const Decomposition& decomp) {
    MPI_Datatype column_type;
    MPI_Type_vector(decomp.local_nx, 1, decomp.local_ny + 2,
                    MPI_DOUBLE, &column_type);
    MPI_Type_commit(&column_type);
    return column_type;
}

int post_halo_exchange(Grid2D& grid, const Decomposition& decomp,
                       MPI_Datatype column_type, MPI_Request requests[8]) {
    int count = 0;

    MPI_Irecv(&grid(0, 1), decomp.local_ny, MPI_DOUBLE,
              decomp.north, TAG_SOUTH, decomp.cart_comm, &requests[count++]);
    MPI_Irecv(&grid(decomp.local_nx + 1, 1), decomp.local_ny, MPI_DOUBLE,
              decomp.south, TAG_NORTH, decomp.cart_comm, &requests[count++]);
    MPI_Irecv(&grid(1, 0), 1, column_type,
              decomp.west, TAG_EAST, decomp.cart_comm, &requests[count++]);
    MPI_Irecv(&grid(1, decomp.local_ny + 1), 1, column_type,
              decomp.east, TAG_WEST, decomp.cart_comm, &requests[count++]);

    MPI_Isend(&grid(1, 1), decomp.local_ny, MPI_DOUBLE,
              decomp.north, TAG_NORTH, decomp.cart_comm, &requests[count++]);
    MPI_Isend(&grid(decomp.local_nx, 1), decomp.local_ny, MPI_DOUBLE,
              decomp.south, TAG_SOUTH, decomp.cart_comm, &requests[count++]);
    MPI_Isend(&grid(1, 1), 1, column_type,
              decomp.west, TAG_WEST, decomp.cart_comm, &requests[count++]);
    MPI_Isend(&grid(1, decomp.local_ny), 1, column_type,
              decomp.east, TAG_EAST, decomp.cart_comm, &requests[count++]);

    return count;
}

std::vector<double> gather_global_grid(const Grid2D& local_grid,
                                       const Decomposition& decomp,
                                       int nx, int ny) {
    std::vector<double> global;
    const std::vector<double> local = pack_local_real_cells(
        local_grid, decomp.local_nx, decomp.local_ny);

    if (decomp.rank == 0) {
        global.assign(static_cast<std::size_t>(nx) * static_cast<std::size_t>(ny), 0.0);
        unpack_block_to_global(local, decomp.start_i, decomp.start_j,
                               decomp.local_nx, decomp.local_ny, ny, global);

        for (int source = 1; source < decomp.size; ++source) {
            int meta[4] = {0, 0, 0, 0};
            MPI_Recv(meta, 4, MPI_INT, source, TAG_META, decomp.cart_comm,
                     MPI_STATUS_IGNORE);
            std::vector<double> block(static_cast<std::size_t>(meta[2]) *
                                      static_cast<std::size_t>(meta[3]));
            MPI_Recv(block.data(), static_cast<int>(block.size()), MPI_DOUBLE,
                     source, TAG_DATA, decomp.cart_comm, MPI_STATUS_IGNORE);
            unpack_block_to_global(block, meta[0], meta[1], meta[2], meta[3], ny, global);
        }
    } else {
        const int meta[4] = {
            decomp.start_i, decomp.start_j, decomp.local_nx, decomp.local_ny
        };
        MPI_Send(meta, 4, MPI_INT, 0, TAG_META, decomp.cart_comm);
        MPI_Send(local.data(), static_cast<int>(local.size()), MPI_DOUBLE,
                 0, TAG_DATA, decomp.cart_comm);
    }

    return global;
}

std::vector<RankMetricRow> gather_rank_metrics(const std::string& run_id,
                                               const std::string& variant,
                                               const Decomposition& decomp,
                                               double local_total,
                                               double compute_time,
                                               double comm_time,
                                               double global_total) {
    int int_values[5] = {
        decomp.rank, decomp.coords[0], decomp.coords[1],
        decomp.local_nx, decomp.local_ny
    };
    double double_values[3] = {local_total, compute_time, comm_time};

    std::vector<int> all_ints;
    std::vector<double> all_doubles;
    if (decomp.rank == 0) {
        all_ints.resize(static_cast<std::size_t>(decomp.size) * 5);
        all_doubles.resize(static_cast<std::size_t>(decomp.size) * 3);
    }

    MPI_Gather(int_values, 5, MPI_INT, all_ints.data(), 5, MPI_INT,
               0, decomp.cart_comm);
    MPI_Gather(double_values, 3, MPI_DOUBLE, all_doubles.data(), 3, MPI_DOUBLE,
               0, decomp.cart_comm);

    std::vector<RankMetricRow> rows;
    if (decomp.rank == 0) {
        rows.reserve(static_cast<std::size_t>(decomp.size));
        for (int p = 0; p < decomp.size; ++p) {
            RankMetricRow row;
            row.run_id = run_id;
            row.variant = variant;
            row.rank = all_ints[static_cast<std::size_t>(p) * 5 + 0];
            row.coord_row = all_ints[static_cast<std::size_t>(p) * 5 + 1];
            row.coord_col = all_ints[static_cast<std::size_t>(p) * 5 + 2];
            row.local_nx = all_ints[static_cast<std::size_t>(p) * 5 + 3];
            row.local_ny = all_ints[static_cast<std::size_t>(p) * 5 + 4];
            row.total_time_s = all_doubles[static_cast<std::size_t>(p) * 3 + 0];
            row.compute_time_s = all_doubles[static_cast<std::size_t>(p) * 3 + 1];
            row.comm_wait_time_s = all_doubles[static_cast<std::size_t>(p) * 3 + 2];
            row.sync_wait_time_s = std::max(0.0, row.total_time_s -
                                                  row.compute_time_s -
                                                  row.comm_wait_time_s);
            row.idle_time_s = std::max(0.0, global_total -
                                             row.compute_time_s -
                                             row.comm_wait_time_s);
            rows.push_back(row);
        }
    }
    return rows;
}

void run_measured_once(const Config& config, const Decomposition& decomp,
                       int repeat_id) {
    const std::string variant = "mpi_nonblocking";
    const std::string run_id = make_run_id(variant) + "_p" +
                               std::to_string(decomp.size) + "_r" +
                               std::to_string(repeat_id);

    const double init_start = MPI_Wtime();
    Grid2D current;
    Grid2D next;
    initialize_local_grid(current, decomp.local_nx, decomp.local_ny,
                          decomp.start_i, decomp.start_j, config.nx, config.ny);
    initialize_local_grid(next, decomp.local_nx, decomp.local_ny,
                          decomp.start_i, decomp.start_j, config.nx, config.ny);
    MPI_Datatype column_type = create_column_type(decomp);
    const double initialization_time = MPI_Wtime() - init_start;

    double compute_time = 0.0;
    double comm_time = 0.0;

    MPI_Barrier(decomp.cart_comm);
    const double total_start = MPI_Wtime();

    for (int step = 0; step < config.steps; ++step) {
        MPI_Request requests[8];

        const double post_start = MPI_Wtime();
        const int request_count = post_halo_exchange(current, decomp, column_type, requests);
        comm_time += MPI_Wtime() - post_start;

        const double interior_start = MPI_Wtime();
        update_local_interior(current, next, decomp.local_nx, decomp.local_ny,
                              decomp.start_i, decomp.start_j,
                              config.nx, config.ny, config.r);
        compute_time += MPI_Wtime() - interior_start;

        const double wait_start = MPI_Wtime();
        MPI_Waitall(request_count, requests, MPI_STATUSES_IGNORE);
        comm_time += MPI_Wtime() - wait_start;

        const double boundary_start = MPI_Wtime();
        update_local_boundary(current, next, decomp.local_nx, decomp.local_ny,
                              decomp.start_i, decomp.start_j,
                              config.nx, config.ny, config.r);
        compute_time += MPI_Wtime() - boundary_start;

        std::swap(current, next);
    }

    MPI_Barrier(decomp.cart_comm);
    const double local_total = MPI_Wtime() - total_start;
    MPI_Type_free(&column_type);

    if (repeat_id < 0) {
        return;
    }

    double global_total = 0.0;
    double global_compute = 0.0;
    double global_comm = 0.0;
    double global_init = 0.0;
    MPI_Reduce(&local_total, &global_total, 1, MPI_DOUBLE, MPI_MAX, 0, decomp.cart_comm);
    MPI_Reduce(&compute_time, &global_compute, 1, MPI_DOUBLE, MPI_MAX, 0, decomp.cart_comm);
    MPI_Reduce(&comm_time, &global_comm, 1, MPI_DOUBLE, MPI_MAX, 0, decomp.cart_comm);
    MPI_Reduce(&initialization_time, &global_init, 1, MPI_DOUBLE, MPI_MAX, 0,
               decomp.cart_comm);

    const GridStats local_stats = compute_local_stats(
        current, decomp.local_nx, decomp.local_ny, decomp.start_i, decomp.start_j,
        config.nx, config.ny);
    double checksum = 0.0;
    double min_value = 0.0;
    double max_value = 0.0;
    double boundary_violation = 0.0;
    int finite_int = local_stats.finite ? 1 : 0;
    int all_finite = 0;
    MPI_Reduce(&local_stats.checksum, &checksum, 1, MPI_DOUBLE, MPI_SUM, 0,
               decomp.cart_comm);
    MPI_Reduce(&local_stats.min_value, &min_value, 1, MPI_DOUBLE, MPI_MIN, 0,
               decomp.cart_comm);
    MPI_Reduce(&local_stats.max_value, &max_value, 1, MPI_DOUBLE, MPI_MAX, 0,
               decomp.cart_comm);
    MPI_Reduce(&local_stats.boundary_violation, &boundary_violation, 1, MPI_DOUBLE,
               MPI_MAX, 0, decomp.cart_comm);
    MPI_Reduce(&finite_int, &all_finite, 1, MPI_INT, MPI_MIN, 0, decomp.cart_comm);

    const double gather_start = MPI_Wtime();
    std::vector<double> global_grid;
    if (config.verify || config.save_final) {
        global_grid = gather_global_grid(current, decomp, config.nx, config.ny);
    }
    const double gather_time = MPI_Wtime() - gather_start;
    double global_gather = 0.0;
    MPI_Reduce(&gather_time, &global_gather, 1, MPI_DOUBLE, MPI_MAX, 0,
               decomp.cart_comm);

    ErrorStats error;
    if (decomp.rank == 0 && config.verify) {
        const Grid2D reference = run_sequential_reference(config.nx, config.ny,
                                                          config.steps, config.r);
        error = compute_error(global_grid, grid_to_vector(reference));
    }

    const std::vector<RankMetricRow> rank_rows = gather_rank_metrics(
        run_id, variant, decomp, local_total, compute_time, comm_time, global_total);

    if (decomp.rank == 0) {
        const bool valid = all_finite &&
                           boundary_violation <= config.tolerance &&
                           (!config.verify || error.max_error <= config.tolerance);
        SummaryRow row;
        row.run_id = run_id;
        row.timestamp = timestamp_string();
        row.hostname = hostname_string();
        row.variant = variant;
        row.nx = config.nx;
        row.ny = config.ny;
        row.steps = config.steps;
        row.processes = decomp.size;
        row.process_rows = decomp.dims[0];
        row.process_cols = decomp.dims[1];
        row.repeat = repeat_id;
        row.total_time_s = global_total;
        row.compute_time_s = global_compute;
        row.comm_wait_time_s = global_comm;
        row.initialization_time_s = global_init;
        row.gather_time_s = global_gather;
        row.checksum = checksum;
        row.max_error = error.max_error;
        row.l2_error = error.l2_error;
        row.boundary_violation = boundary_violation;
        row.min_value = min_value;
        row.max_value = max_value;
        row.valid = valid;
        append_summary_csv(config.output_path, row);
        append_rank_metrics_csv(config.per_rank_output_path, rank_rows);

        if (config.save_final) {
            const std::string path = config.final_output_path.empty()
                ? "results/snapshots/" + run_id + ".csv"
                : config.final_output_path;
            write_final_snapshot(path, global_grid, config.nx, config.ny);
        }

        std::cout << variant
                  << " nx=" << config.nx
                  << " ny=" << config.ny
                  << " steps=" << config.steps
                  << " processes=" << decomp.size
                  << " dims=" << decomp.dims[0] << "x" << decomp.dims[1]
                  << " time_s=" << global_total
                  << " compute_s=" << global_compute
                  << " comm_s=" << global_comm
                  << " checksum=" << checksum
                  << " max_error=" << error.max_error
                  << " valid=" << (valid ? "PASS" : "FAIL")
                  << '\n';
    }
}

} // namespace

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    try {
        const Config config = parse_config(argc, argv);
        Decomposition decomp = create_decomposition(config.nx, config.ny, MPI_COMM_WORLD);

        for (int i = 0; i < config.warmup; ++i) {
            run_measured_once(config, decomp, -i - 1);
        }
        for (int rep = 0; rep < config.repeat; ++rep) {
            run_measured_once(config, decomp, config.repeat_id + rep);
        }

        MPI_Comm_free(&decomp.cart_comm);
        MPI_Finalize();
        return 0;
    } catch (const std::exception& ex) {
        int rank = 0;
        MPI_Comm_rank(MPI_COMM_WORLD, &rank);
        if (rank == 0) {
            std::cerr << "Error: " << ex.what() << '\n';
            print_usage(argv[0]);
        }
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }
}

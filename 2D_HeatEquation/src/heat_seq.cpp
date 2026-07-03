#include "config.hpp"
#include "csv_writer.hpp"
#include "heat_common.hpp"

#include <chrono>
#include <exception>
#include <iostream>
#include <string>
#include <utility>

namespace {

struct SeqRunResult {
    std::vector<double> values;
    GridStats stats;
    double elapsed_s = 0.0;
};

SeqRunResult run_once(const Config& config) {
    Grid2D current;
    Grid2D next(config.nx, config.ny);
    initialize_global_grid(current, config.nx, config.ny);
    apply_global_boundaries(next, config.nx, config.ny);

    const auto start = std::chrono::steady_clock::now();
    for (int step = 0; step < config.steps; ++step) {
        update_global_grid(current, next, config.nx, config.ny, config.r);
        std::swap(current, next);
    }
    const auto end = std::chrono::steady_clock::now();

    SeqRunResult result;
    result.elapsed_s = std::chrono::duration<double>(end - start).count();
    result.values = grid_to_vector(current);
    result.stats = compute_global_stats(result.values, config.nx, config.ny);
    return result;
}

} // namespace

int main(int argc, char** argv) {
    try {
        const Config config = parse_config(argc, argv);

        for (int i = 0; i < config.warmup; ++i) {
            (void)run_once(config);
        }

        for (int rep = 0; rep < config.repeat; ++rep) {
            const int repeat_id = config.repeat_id + rep;
            SeqRunResult result = run_once(config);

            ErrorStats error;
            if (config.verify) {
                const Grid2D reference = run_sequential_reference(config.nx, config.ny,
                                                                  config.steps, config.r);
                error = compute_error(result.values, grid_to_vector(reference));
            }

            const bool valid = result.stats.finite &&
                               result.stats.boundary_violation <= config.tolerance &&
                               (!config.verify || error.max_error <= config.tolerance);

            const std::string run_id = make_run_id("seq") + "_r" + std::to_string(repeat_id);

            SummaryRow row;
            row.run_id = run_id;
            row.timestamp = timestamp_string();
            row.hostname = hostname_string();
            row.variant = "seq";
            row.nx = config.nx;
            row.ny = config.ny;
            row.steps = config.steps;
            row.repeat = repeat_id;
            row.total_time_s = result.elapsed_s;
            row.compute_time_s = result.elapsed_s;
            row.checksum = result.stats.checksum;
            row.max_error = error.max_error;
            row.l2_error = error.l2_error;
            row.boundary_violation = result.stats.boundary_violation;
            row.min_value = result.stats.min_value;
            row.max_value = result.stats.max_value;
            row.valid = valid;
            append_summary_csv(config.output_path, row);

            if (config.save_final) {
                const std::string path = config.final_output_path.empty()
                    ? "results/snapshots/" + run_id + ".csv"
                    : config.final_output_path;
                write_final_snapshot(path, result.values, config.nx, config.ny);
            }

            std::cout << "seq nx=" << config.nx
                      << " ny=" << config.ny
                      << " steps=" << config.steps
                      << " time_s=" << result.elapsed_s
                      << " checksum=" << result.stats.checksum
                      << " max_error=" << error.max_error
                      << " valid=" << (valid ? "PASS" : "FAIL")
                      << '\n';
        }

        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        print_usage(argv[0]);
        return 1;
    }
}

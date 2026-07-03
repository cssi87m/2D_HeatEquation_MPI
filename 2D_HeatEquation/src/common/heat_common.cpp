#include "heat_common.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <unistd.h>

double physical_boundary_value(int global_i, int global_j, int nx, int ny) {
    if (global_i == 0) {
        return 100.0;
    }
    if (global_i == nx - 1 || global_j == 0 || global_j == ny - 1) {
        return 0.0;
    }
    return 0.0;
}

bool is_physical_boundary(int global_i, int global_j, int nx, int ny) {
    return global_i == 0 || global_i == nx - 1 ||
           global_j == 0 || global_j == ny - 1;
}

void initialize_global_grid(Grid2D& grid, int nx, int ny) {
    grid.resize(nx, ny);
    apply_global_boundaries(grid, nx, ny);
}

void apply_global_boundaries(Grid2D& grid, int nx, int ny) {
    for (int i = 0; i < nx; ++i) {
        for (int j = 0; j < ny; ++j) {
            if (is_physical_boundary(i, j, nx, ny)) {
                grid(i, j) = physical_boundary_value(i, j, nx, ny);
            }
        }
    }
}

void update_global_grid(const Grid2D& current, Grid2D& next, int nx, int ny, double r) {
    for (int i = 0; i < nx; ++i) {
        for (int j = 0; j < ny; ++j) {
            if (is_physical_boundary(i, j, nx, ny)) {
                next(i, j) = physical_boundary_value(i, j, nx, ny);
            } else {
                next(i, j) = current(i, j) + r * (
                    current(i - 1, j) + current(i + 1, j) +
                    current(i, j - 1) + current(i, j + 1) -
                    4.0 * current(i, j));
            }
        }
    }
}

Grid2D run_sequential_reference(int nx, int ny, int steps, double r) {
    Grid2D current;
    Grid2D next(nx, ny);
    initialize_global_grid(current, nx, ny);
    apply_global_boundaries(next, nx, ny);

    for (int step = 0; step < steps; ++step) {
        update_global_grid(current, next, nx, ny, r);
        std::swap(current, next);
    }

    return current;
}

namespace {

void update_local_cell(const Grid2D& current, Grid2D& next,
                       int li, int lj,
                       int start_i, int start_j,
                       int global_nx, int global_ny,
                       double r) {
    const int gi = start_i + li - 1;
    const int gj = start_j + lj - 1;
    if (is_physical_boundary(gi, gj, global_nx, global_ny)) {
        next(li, lj) = physical_boundary_value(gi, gj, global_nx, global_ny);
    } else {
        next(li, lj) = current(li, lj) + r * (
            current(li - 1, lj) + current(li + 1, lj) +
            current(li, lj - 1) + current(li, lj + 1) -
            4.0 * current(li, lj));
    }
}

} // namespace

void update_local_all(const Grid2D& current, Grid2D& next,
                      int local_nx, int local_ny,
                      int start_i, int start_j,
                      int global_nx, int global_ny,
                      double r) {
    for (int li = 1; li <= local_nx; ++li) {
        for (int lj = 1; lj <= local_ny; ++lj) {
            update_local_cell(current, next, li, lj, start_i, start_j,
                              global_nx, global_ny, r);
        }
    }
}

void update_local_interior(const Grid2D& current, Grid2D& next,
                           int local_nx, int local_ny,
                           int start_i, int start_j,
                           int global_nx, int global_ny,
                           double r) {
    for (int li = 2; li <= local_nx - 1; ++li) {
        for (int lj = 2; lj <= local_ny - 1; ++lj) {
            update_local_cell(current, next, li, lj, start_i, start_j,
                              global_nx, global_ny, r);
        }
    }
}

void update_local_boundary(const Grid2D& current, Grid2D& next,
                           int local_nx, int local_ny,
                           int start_i, int start_j,
                           int global_nx, int global_ny,
                           double r) {
    for (int lj = 1; lj <= local_ny; ++lj) {
        update_local_cell(current, next, 1, lj, start_i, start_j,
                          global_nx, global_ny, r);
        if (local_nx > 1) {
            update_local_cell(current, next, local_nx, lj, start_i, start_j,
                              global_nx, global_ny, r);
        }
    }

    for (int li = 2; li <= local_nx - 1; ++li) {
        update_local_cell(current, next, li, 1, start_i, start_j,
                          global_nx, global_ny, r);
        if (local_ny > 1) {
            update_local_cell(current, next, li, local_ny, start_i, start_j,
                              global_nx, global_ny, r);
        }
    }
}

void initialize_local_grid(Grid2D& grid, int local_nx, int local_ny,
                           int start_i, int start_j,
                           int global_nx, int global_ny) {
    grid.resize(local_nx + 2, local_ny + 2);
    for (int li = 1; li <= local_nx; ++li) {
        for (int lj = 1; lj <= local_ny; ++lj) {
            const int gi = start_i + li - 1;
            const int gj = start_j + lj - 1;
            if (is_physical_boundary(gi, gj, global_nx, global_ny)) {
                grid(li, lj) = physical_boundary_value(gi, gj, global_nx, global_ny);
            }
        }
    }
}

std::vector<double> pack_local_real_cells(const Grid2D& grid, int local_nx, int local_ny) {
    std::vector<double> packed(static_cast<std::size_t>(local_nx) *
                               static_cast<std::size_t>(local_ny));
    std::size_t k = 0;
    for (int i = 1; i <= local_nx; ++i) {
        for (int j = 1; j <= local_ny; ++j) {
            packed[k++] = grid(i, j);
        }
    }
    return packed;
}

void unpack_block_to_global(const std::vector<double>& block,
                            int start_i, int start_j,
                            int local_nx, int local_ny,
                            int global_ny,
                            std::vector<double>& global) {
    std::size_t k = 0;
    for (int i = 0; i < local_nx; ++i) {
        for (int j = 0; j < local_ny; ++j) {
            global[static_cast<std::size_t>(start_i + i) *
                   static_cast<std::size_t>(global_ny) +
                   static_cast<std::size_t>(start_j + j)] = block[k++];
        }
    }
}

GridStats compute_global_stats(const std::vector<double>& values, int nx, int ny) {
    GridStats stats;
    stats.min_value = std::numeric_limits<double>::infinity();
    stats.max_value = -std::numeric_limits<double>::infinity();

    for (int i = 0; i < nx; ++i) {
        for (int j = 0; j < ny; ++j) {
            const double value = values[static_cast<std::size_t>(i) *
                                        static_cast<std::size_t>(ny) +
                                        static_cast<std::size_t>(j)];
            stats.checksum += value;
            stats.min_value = std::min(stats.min_value, value);
            stats.max_value = std::max(stats.max_value, value);
            stats.finite = stats.finite && std::isfinite(value);
            if (is_physical_boundary(i, j, nx, ny)) {
                stats.boundary_violation = std::max(
                    stats.boundary_violation,
                    std::abs(value - physical_boundary_value(i, j, nx, ny)));
            }
        }
    }
    return stats;
}

GridStats compute_local_stats(const Grid2D& grid, int local_nx, int local_ny,
                              int start_i, int start_j,
                              int global_nx, int global_ny) {
    GridStats stats;
    stats.min_value = std::numeric_limits<double>::infinity();
    stats.max_value = -std::numeric_limits<double>::infinity();

    for (int li = 1; li <= local_nx; ++li) {
        for (int lj = 1; lj <= local_ny; ++lj) {
            const int gi = start_i + li - 1;
            const int gj = start_j + lj - 1;
            const double value = grid(li, lj);
            stats.checksum += value;
            stats.min_value = std::min(stats.min_value, value);
            stats.max_value = std::max(stats.max_value, value);
            stats.finite = stats.finite && std::isfinite(value);
            if (is_physical_boundary(gi, gj, global_nx, global_ny)) {
                stats.boundary_violation = std::max(
                    stats.boundary_violation,
                    std::abs(value - physical_boundary_value(gi, gj, global_nx, global_ny)));
            }
        }
    }
    return stats;
}

ErrorStats compute_error(const std::vector<double>& actual,
                         const std::vector<double>& expected) {
    if (actual.size() != expected.size()) {
        throw std::invalid_argument("Cannot compare vectors with different sizes.");
    }

    ErrorStats error;
    double sum_sq = 0.0;
    for (std::size_t i = 0; i < actual.size(); ++i) {
        const double diff = actual[i] - expected[i];
        error.max_error = std::max(error.max_error, std::abs(diff));
        sum_sq += diff * diff;
    }
    error.l2_error = std::sqrt(sum_sq / static_cast<double>(actual.size()));
    return error;
}

std::vector<double> grid_to_vector(const Grid2D& grid) {
    std::vector<double> values(static_cast<std::size_t>(grid.rows()) *
                               static_cast<std::size_t>(grid.cols()));
    std::size_t k = 0;
    for (int i = 0; i < grid.rows(); ++i) {
        for (int j = 0; j < grid.cols(); ++j) {
            values[k++] = grid(i, j);
        }
    }
    return values;
}

void write_final_snapshot(const std::string& path, const std::vector<double>& values,
                          int nx, int ny) {
    if (path.empty()) {
        return;
    }

    std::ofstream out(path);
    if (!out) {
        throw std::runtime_error("Unable to open final snapshot file: " + path);
    }

    out << std::setprecision(17);
    for (int i = 0; i < nx; ++i) {
        for (int j = 0; j < ny; ++j) {
            if (j > 0) {
                out << ',';
            }
            out << values[static_cast<std::size_t>(i) *
                          static_cast<std::size_t>(ny) +
                          static_cast<std::size_t>(j)];
        }
        out << '\n';
    }
}

std::string timestamp_string() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    localtime_r(&t, &tm);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%d_%H%M%S");
    return oss.str();
}

std::string hostname_string() {
    char buffer[256] = {0};
    if (gethostname(buffer, sizeof(buffer) - 1) != 0) {
        return "unknown";
    }
    return buffer;
}

std::string make_run_id(const std::string& variant) {
    return variant + "_" + timestamp_string();
}

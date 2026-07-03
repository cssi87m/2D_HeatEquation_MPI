#ifndef HEAT2D_COMMON_HPP
#define HEAT2D_COMMON_HPP

#include "config.hpp"
#include "grid.hpp"

#include <string>
#include <vector>

struct GridStats {
    double checksum = 0.0;
    double min_value = 0.0;
    double max_value = 0.0;
    double boundary_violation = 0.0;
    bool finite = true;
};

struct ErrorStats {
    double max_error = 0.0;
    double l2_error = 0.0;
};

double physical_boundary_value(int global_i, int global_j, int nx, int ny);
bool is_physical_boundary(int global_i, int global_j, int nx, int ny);

void initialize_global_grid(Grid2D& grid, int nx, int ny);
void apply_global_boundaries(Grid2D& grid, int nx, int ny);
void update_global_grid(const Grid2D& current, Grid2D& next, int nx, int ny, double r);

Grid2D run_sequential_reference(int nx, int ny, int steps, double r);

void update_local_all(const Grid2D& current, Grid2D& next,
                      int local_nx, int local_ny,
                      int start_i, int start_j,
                      int global_nx, int global_ny,
                      double r);

void update_local_interior(const Grid2D& current, Grid2D& next,
                           int local_nx, int local_ny,
                           int start_i, int start_j,
                           int global_nx, int global_ny,
                           double r);

void update_local_boundary(const Grid2D& current, Grid2D& next,
                           int local_nx, int local_ny,
                           int start_i, int start_j,
                           int global_nx, int global_ny,
                           double r);

void initialize_local_grid(Grid2D& grid, int local_nx, int local_ny,
                           int start_i, int start_j,
                           int global_nx, int global_ny);

std::vector<double> pack_local_real_cells(const Grid2D& grid, int local_nx, int local_ny);
void unpack_block_to_global(const std::vector<double>& block,
                            int start_i, int start_j,
                            int local_nx, int local_ny,
                            int global_ny,
                            std::vector<double>& global);

GridStats compute_global_stats(const std::vector<double>& values, int nx, int ny);
GridStats compute_local_stats(const Grid2D& grid, int local_nx, int local_ny,
                              int start_i, int start_j,
                              int global_nx, int global_ny);
ErrorStats compute_error(const std::vector<double>& actual,
                         const std::vector<double>& expected);

std::vector<double> grid_to_vector(const Grid2D& grid);
void write_final_snapshot(const std::string& path, const std::vector<double>& values,
                          int nx, int ny);
std::string timestamp_string();
std::string hostname_string();
std::string make_run_id(const std::string& variant);

#endif

#ifndef HEAT2D_CSV_WRITER_HPP
#define HEAT2D_CSV_WRITER_HPP

#include "heat_common.hpp"

#include <string>
#include <vector>

struct SummaryRow {
    std::string run_id;
    std::string timestamp;
    std::string hostname;
    std::string variant;
    int nx = 0;
    int ny = 0;
    int steps = 0;
    int processes = 1;
    int process_rows = 1;
    int process_cols = 1;
    int repeat = 1;
    double total_time_s = 0.0;
    double compute_time_s = 0.0;
    double comm_wait_time_s = 0.0;
    double initialization_time_s = 0.0;
    double gather_time_s = 0.0;
    double checksum = 0.0;
    double max_error = 0.0;
    double l2_error = 0.0;
    double boundary_violation = 0.0;
    double min_value = 0.0;
    double max_value = 0.0;
    bool valid = true;
};

struct RankMetricRow {
    std::string run_id;
    std::string variant;
    int rank = 0;
    int coord_row = 0;
    int coord_col = 0;
    int local_nx = 0;
    int local_ny = 0;
    double total_time_s = 0.0;
    double compute_time_s = 0.0;
    double comm_wait_time_s = 0.0;
    double sync_wait_time_s = 0.0;
    double idle_time_s = 0.0;
};

void append_summary_csv(const std::string& path, const SummaryRow& row);
void append_rank_metrics_csv(const std::string& path,
                             const std::vector<RankMetricRow>& rows);

#endif

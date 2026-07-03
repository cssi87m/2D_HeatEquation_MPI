#include "csv_writer.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <sys/stat.h>

namespace {

bool file_exists_and_nonempty(const std::string& path) {
    struct stat st {};
    return stat(path.c_str(), &st) == 0 && st.st_size > 0;
}

void require_path(const std::string& path) {
    if (path.empty()) {
        throw std::invalid_argument("CSV output path is empty.");
    }
}

} // namespace

void append_summary_csv(const std::string& path, const SummaryRow& row) {
    if (path.empty()) {
        return;
    }

    const bool write_header = !file_exists_and_nonempty(path);
    std::ofstream out(path, std::ios::app);
    if (!out) {
        throw std::runtime_error("Unable to open summary CSV: " + path);
    }

    if (write_header) {
        out << "run_id,timestamp,hostname,variant,nx,ny,steps,processes,"
            << "process_rows,process_cols,repeat,total_time_s,compute_time_s,"
            << "comm_wait_time_s,initialization_time_s,gather_time_s,checksum,"
            << "max_error,l2_error,boundary_violation,min_value,max_value,valid\n";
    }

    out << std::setprecision(17)
        << row.run_id << ','
        << row.timestamp << ','
        << row.hostname << ','
        << row.variant << ','
        << row.nx << ','
        << row.ny << ','
        << row.steps << ','
        << row.processes << ','
        << row.process_rows << ','
        << row.process_cols << ','
        << row.repeat << ','
        << row.total_time_s << ','
        << row.compute_time_s << ','
        << row.comm_wait_time_s << ','
        << row.initialization_time_s << ','
        << row.gather_time_s << ','
        << row.checksum << ','
        << row.max_error << ','
        << row.l2_error << ','
        << row.boundary_violation << ','
        << row.min_value << ','
        << row.max_value << ','
        << (row.valid ? 1 : 0) << '\n';
}

void append_rank_metrics_csv(const std::string& path,
                             const std::vector<RankMetricRow>& rows) {
    if (path.empty() || rows.empty()) {
        return;
    }
    require_path(path);

    const bool write_header = !file_exists_and_nonempty(path);
    std::ofstream out(path, std::ios::app);
    if (!out) {
        throw std::runtime_error("Unable to open per-rank CSV: " + path);
    }

    if (write_header) {
        out << "run_id,variant,rank,coord_row,coord_col,local_nx,local_ny,"
            << "total_time_s,compute_time_s,comm_wait_time_s,sync_wait_time_s,idle_time_s\n";
    }

    out << std::setprecision(17);
    for (const auto& row : rows) {
        out << row.run_id << ','
            << row.variant << ','
            << row.rank << ','
            << row.coord_row << ','
            << row.coord_col << ','
            << row.local_nx << ','
            << row.local_ny << ','
            << row.total_time_s << ','
            << row.compute_time_s << ','
            << row.comm_wait_time_s << ','
            << row.sync_wait_time_s << ','
            << row.idle_time_s << '\n';
    }
}

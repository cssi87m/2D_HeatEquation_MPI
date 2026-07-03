#ifndef HEAT2D_CONFIG_HPP
#define HEAT2D_CONFIG_HPP

#include <string>

struct Config {
    int nx = 512;
    int ny = 512;
    int steps = 1000;
    int warmup = 0;
    int repeat = 1;
    int repeat_id = 1;
    double alpha = 1.0;
    double r = 0.2;
    double tolerance = 1e-10;
    bool verify = false;
    bool save_final = false;
    std::string output_path;
    std::string per_rank_output_path;
    std::string final_output_path;
};

Config parse_config(int argc, char** argv);
void validate_config(const Config& config);
void print_usage(const char* program);

#endif

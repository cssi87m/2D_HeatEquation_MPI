#include "config.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

bool parse_bool_value(const std::string& value) {
    if (value == "1" || value == "true" || value == "TRUE" || value == "yes") {
        return true;
    }
    if (value == "0" || value == "false" || value == "FALSE" || value == "no") {
        return false;
    }
    throw std::invalid_argument("Expected boolean value, got '" + value + "'");
}

std::string require_value(int argc, char** argv, int& i) {
    if (i + 1 >= argc) {
        throw std::invalid_argument(std::string("Missing value for ") + argv[i]);
    }
    ++i;
    return argv[i];
}

} // namespace

void print_usage(const char* program) {
    std::cerr
        << "Usage: " << program << " [options]\n"
        << "  --nx <int>                 Grid rows, default 512\n"
        << "  --ny <int>                 Grid columns, default 512\n"
        << "  --steps <int>              Time steps, default 1000\n"
        << "  --r <float>                Explicit stencil coefficient, default 0.2\n"
        << "  --alpha <float>            Recorded diffusion coefficient, default 1.0\n"
        << "  --warmup <int>             Warmup runs, default 0\n"
        << "  --repeat <int>             Measured repetitions, default 1\n"
        << "  --repeat-id <int>          Starting repetition id for CSV output\n"
        << "  --verify <0|1>             Compare against sequential reference\n"
        << "  --tolerance <float>        Max-error acceptance threshold, default 1e-10\n"
        << "  --save-final <0|1>         Save final field as CSV\n"
        << "  --final-output <path>      Final field CSV path\n"
        << "  --output <path>            Summary CSV path\n"
        << "  --per-rank-output <path>   MPI per-rank CSV path\n"
        << "  --help                     Show this message\n";
}

Config parse_config(int argc, char** argv) {
    Config config;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            std::exit(0);
        } else if (arg == "--nx") {
            config.nx = std::stoi(require_value(argc, argv, i));
        } else if (arg == "--ny") {
            config.ny = std::stoi(require_value(argc, argv, i));
        } else if (arg == "--steps") {
            config.steps = std::stoi(require_value(argc, argv, i));
        } else if (arg == "--r") {
            config.r = std::stod(require_value(argc, argv, i));
        } else if (arg == "--alpha") {
            config.alpha = std::stod(require_value(argc, argv, i));
        } else if (arg == "--warmup") {
            config.warmup = std::stoi(require_value(argc, argv, i));
        } else if (arg == "--repeat") {
            config.repeat = std::stoi(require_value(argc, argv, i));
        } else if (arg == "--repeat-id") {
            config.repeat_id = std::stoi(require_value(argc, argv, i));
        } else if (arg == "--verify") {
            config.verify = parse_bool_value(require_value(argc, argv, i));
        } else if (arg == "--tolerance") {
            config.tolerance = std::stod(require_value(argc, argv, i));
        } else if (arg == "--save-final") {
            config.save_final = parse_bool_value(require_value(argc, argv, i));
        } else if (arg == "--output") {
            config.output_path = require_value(argc, argv, i);
        } else if (arg == "--per-rank-output") {
            config.per_rank_output_path = require_value(argc, argv, i);
        } else if (arg == "--final-output") {
            config.final_output_path = require_value(argc, argv, i);
        } else {
            throw std::invalid_argument("Unknown option: " + arg);
        }
    }

    validate_config(config);
    return config;
}

void validate_config(const Config& config) {
    if (config.nx < 2 || config.ny < 2) {
        throw std::invalid_argument("Grid dimensions must be at least 2 x 2.");
    }
    if (config.steps < 0) {
        throw std::invalid_argument("steps must be non-negative.");
    }
    if (config.warmup < 0 || config.repeat < 1) {
        throw std::invalid_argument("warmup must be non-negative and repeat must be positive.");
    }
    if (config.r < 0.0 || config.r > 0.25) {
        throw std::invalid_argument("For stability, r must be in [0, 0.25].");
    }
}

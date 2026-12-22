#include "urban/report.hpp"
#include "urban/urban_simulator.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef URBAN_VERSION
#define URBAN_VERSION "unknown"
#endif

namespace {

struct Options {
    std::string input_path{"data/city_parcels.csv"};
    std::string factors_path{"data/land_use_factors.csv"};
    std::string output_path;
    std::string format{"text"};
    bool help{false};
    bool version{false};
};

void print_usage(std::ostream& output) {
    output << "URBAN Urban Development Scenario Simulation System\n\n"
           << "Usage: urban-sim [options]\n\n"
           << "Options:\n"
           << "  -i, --input PATH       Input parcel CSV (default: data/city_parcels.csv)\n"
           << "  -m, --factors PATH     Land-use model factor CSV (default: data/land_use_factors.csv)\n"
           << "  -o, --output PATH      Write the report to PATH instead of stdout\n"
           << "  -f, --format FORMAT    Report format: text, json or csv (default: text)\n"
           << "  -V, --version          Show application version\n"
           << "  -h, --help             Show this help message\n";
}

Options parse_options(int argc, char* argv[]) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        const auto next_value = [&]() -> std::string {
            if (index + 1 >= argc) {
                throw std::invalid_argument("missing value for " + argument);
            }
            ++index;
            return argv[index];
        };

        if (argument == "-h" || argument == "--help") {
            options.help = true;
        } else if (argument == "-V" || argument == "--version") {
            options.version = true;
        } else if (argument == "-i" || argument == "--input") {
            options.input_path = next_value();
        } else if (argument == "-m" || argument == "--factors") {
            options.factors_path = next_value();
        } else if (argument == "-o" || argument == "--output") {
            options.output_path = next_value();
        } else if (argument == "-f" || argument == "--format") {
            options.format = next_value();
        } else {
            throw std::invalid_argument("unknown option: " + argument);
        }
    }
    return options;
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        const Options options = parse_options(argc, argv);
        if (options.help) {
            print_usage(std::cout);
            return 0;
        }
        if (options.version) {
            std::cout << "urban-sim " << URBAN_VERSION << '\n';
            return 0;
        }

        std::ifstream input(options.input_path);
        if (!input) {
            throw std::runtime_error("cannot open input file: " + options.input_path);
        }
        std::ifstream factors_input(options.factors_path);
        if (!factors_input) {
            throw std::runtime_error("cannot open model factor file: " + options.factors_path);
        }

        const std::vector<urban::Parcel> parcels = urban::load_parcels(input);
        const urban::ModelConfig config = urban::load_model_config(factors_input);
        const urban::SimulationResult result = urban::simulate(parcels, config);
        const std::string report = urban::render_report(result, options.format);

        if (options.output_path.empty()) {
            std::cout << report;
        } else {
            std::ofstream output(options.output_path, std::ios::out | std::ios::trunc);
            if (!output) {
                throw std::runtime_error("cannot open output file: " + options.output_path);
            }
            output << report;
            output.flush();
            if (!output) {
                throw std::runtime_error("failed while writing output file: " + options.output_path);
            }
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "urban-sim: error: " << error.what() << '\n';
        return 1;
    }
}

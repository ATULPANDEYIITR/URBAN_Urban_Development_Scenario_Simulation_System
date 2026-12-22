#pragma once

#include <string>

#include "urban/urban_simulator.hpp"

namespace urban {

// Supported formats: text, json, csv.
std::string render_report(const SimulationResult& result, const std::string& format);

}  // namespace urban

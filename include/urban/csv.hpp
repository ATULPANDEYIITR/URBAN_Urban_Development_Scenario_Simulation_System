#pragma once

#include <istream>
#include <string>
#include <vector>

namespace urban {

using CsvRow = std::vector<std::string>;

// Parses RFC 4180-style CSV, including quoted commas, escaped quotes and newlines.
std::vector<CsvRow> parse_csv(std::istream& input);

}  // namespace urban

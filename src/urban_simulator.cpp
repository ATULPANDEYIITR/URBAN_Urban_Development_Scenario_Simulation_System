#include "urban/urban_simulator.hpp"

#include "urban/csv.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace urban {
namespace {

struct LandUseFactors {
    double population_per_hectare;
    double jobs_per_hectare;
    double green_fraction;
    double impervious_fraction;
    double infrastructure_cost_per_hectare_inr;
};

constexpr double kAccessibilityBase = 0.80;
constexpr double kAccessibilityRange = 0.20;
constexpr double kWaterPerPersonLitresPerDay = 135.0;
constexpr double kWaterPerJobLitresPerDay = 35.0;
constexpr double kEnergyPerPersonKwhPerDay = 2.4;
constexpr double kEnergyPerJobKwhPerDay = 7.0;

std::string trim(const std::string& value) {
    const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char character) {
        return std::isspace(character) != 0;
    });
    const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char character) {
        return std::isspace(character) != 0;
    }).base();

    if (first >= last) {
        return {};
    }
    return std::string(first, last);
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

double checked_product(double left, double right, const std::string& metric, const std::string& parcel_id) {
    const double result = left * right;
    if (!std::isfinite(result)) {
        throw std::overflow_error("numeric overflow while calculating " + metric + " for parcel " + parcel_id);
    }
    return result;
}

void checked_accumulate(double& total, double amount, const std::string& metric, const std::string& parcel_id) {
    const double result = total + amount;
    if (!std::isfinite(amount) || !std::isfinite(result)) {
        throw std::overflow_error("numeric overflow while accumulating " + metric + " for parcel " + parcel_id);
    }
    total = result;
}

LandUseFactors factors_for(LandUse land_use) {
    // These are illustrative planning assumptions, not statutory planning standards.
    switch (land_use) {
        case LandUse::Residential:
            return {220.0, 8.0, 0.18, 0.62, 12000000.0};
        case LandUse::Commercial:
            return {5.0, 140.0, 0.10, 0.78, 20000000.0};
        case LandUse::Industrial:
            return {2.0, 55.0, 0.12, 0.70, 25000000.0};
        case LandUse::GreenSpace:
            return {0.0, 0.0, 0.88, 0.04, 2500000.0};
        case LandUse::Infrastructure:
            return {1.0, 8.0, 0.20, 0.55, 18000000.0};
        case LandUse::MixedUse:
            return {140.0, 80.0, 0.22, 0.58, 22000000.0};
    }
    throw std::logic_error("unsupported land-use enum value");
}

double parse_number(const std::string& value, const std::string& field_name, std::size_t row_number) {
    const std::string cleaned = trim(value);
    if (cleaned.empty()) {
        throw std::runtime_error("CSV row " + std::to_string(row_number) + ": " + field_name + " is required");
    }

    std::size_t parsed_characters = 0;
    double number = 0.0;
    try {
        number = std::stod(cleaned, &parsed_characters);
    } catch (const std::exception&) {
        throw std::runtime_error("CSV row " + std::to_string(row_number) + ": " + field_name + " must be numeric");
    }

    if (parsed_characters != cleaned.size() || !std::isfinite(number)) {
        throw std::runtime_error("CSV row " + std::to_string(row_number) + ": " + field_name + " must be a finite number");
    }
    return number;
}

void validate_parcels(const std::vector<Parcel>& parcels) {
    if (parcels.empty()) {
        throw std::invalid_argument("at least one parcel is required");
    }

    std::unordered_set<std::string> identifiers;
    identifiers.reserve(parcels.size());

    for (const Parcel& parcel : parcels) {
        if (trim(parcel.id).empty()) {
            throw std::invalid_argument("parcel identifiers cannot be empty");
        }
        if (!identifiers.insert(parcel.id).second) {
            throw std::invalid_argument("duplicate parcel identifier: " + parcel.id);
        }
        if (!std::isfinite(parcel.area_hectares) || parcel.area_hectares <= 0.0) {
            throw std::invalid_argument("parcel " + parcel.id + " must have a positive finite area");
        }
        if (!std::isfinite(parcel.developable_fraction) || parcel.developable_fraction < 0.0 || parcel.developable_fraction > 1.0) {
            throw std::invalid_argument("parcel " + parcel.id + " developable_fraction must be between 0 and 1");
        }
        if (!std::isfinite(parcel.accessibility) || parcel.accessibility < 0.0 || parcel.accessibility > 1.0) {
            throw std::invalid_argument("parcel " + parcel.id + " accessibility must be between 0 and 1");
        }
    }
}

ScenarioMetrics calculate_metrics(const std::vector<Parcel>& parcels, bool proposed) {
    ScenarioMetrics metrics;
    double accessibility_weighted_sum = 0.0;

    for (const Parcel& parcel : parcels) {
        const double usable_area = checked_product(
            parcel.area_hectares, parcel.developable_fraction, "developable area", parcel.id);
        const LandUse use = proposed ? parcel.proposed_use : parcel.current_use;
        const LandUseFactors factors = factors_for(use);
        const double accessibility_multiplier = kAccessibilityBase + (kAccessibilityRange * parcel.accessibility);

        checked_accumulate(metrics.total_area_hectares, parcel.area_hectares, "total area", parcel.id);
        checked_accumulate(metrics.developable_area_hectares, usable_area, "developable area", parcel.id);
        checked_accumulate(
            metrics.population_capacity,
            checked_product(checked_product(usable_area, factors.population_per_hectare, "population capacity", parcel.id),
                            accessibility_multiplier, "population capacity", parcel.id),
            "population capacity", parcel.id);
        checked_accumulate(
            metrics.jobs_capacity,
            checked_product(checked_product(usable_area, factors.jobs_per_hectare, "jobs capacity", parcel.id),
                            accessibility_multiplier, "jobs capacity", parcel.id),
            "jobs capacity", parcel.id);
        checked_accumulate(
            metrics.green_space_hectares,
            checked_product(usable_area, factors.green_fraction, "green-space area", parcel.id),
            "green-space area", parcel.id);
        checked_accumulate(
            metrics.impervious_area_hectares,
            checked_product(usable_area, factors.impervious_fraction, "impervious area", parcel.id),
            "impervious area", parcel.id);
        checked_accumulate(
            metrics.infrastructure_cost_inr,
            checked_product(usable_area, factors.infrastructure_cost_per_hectare_inr, "infrastructure cost", parcel.id),
            "infrastructure cost", parcel.id);
        checked_accumulate(
            accessibility_weighted_sum,
            checked_product(usable_area, parcel.accessibility, "accessibility weight", parcel.id),
            "accessibility weight", parcel.id);
    }

    // A positive subnormal or very small developable area is still a valid denominator.
    if (metrics.developable_area_hectares > 0.0) {
        metrics.average_accessibility = accessibility_weighted_sum / metrics.developable_area_hectares;
        if (!std::isfinite(metrics.average_accessibility)) {
            throw std::overflow_error("numeric overflow while calculating average accessibility");
        }
    }

    checked_accumulate(
        metrics.water_demand_litres_per_day,
        checked_product(metrics.population_capacity, kWaterPerPersonLitresPerDay,
                        "water demand", "scenario"),
        "water demand", "scenario");
    checked_accumulate(
        metrics.water_demand_litres_per_day,
        checked_product(metrics.jobs_capacity, kWaterPerJobLitresPerDay,
                        "water demand", "scenario"),
        "water demand", "scenario");
    checked_accumulate(
        metrics.energy_demand_kwh_per_day,
        checked_product(metrics.population_capacity, kEnergyPerPersonKwhPerDay,
                        "energy demand", "scenario"),
        "energy demand", "scenario");
    checked_accumulate(
        metrics.energy_demand_kwh_per_day,
        checked_product(metrics.jobs_capacity, kEnergyPerJobKwhPerDay,
                        "energy demand", "scenario"),
        "energy demand", "scenario");

    return metrics;
}

}  // namespace

LandUse parse_land_use(const std::string& value) {
    const std::string normalized = lowercase(trim(value));
    if (normalized == "residential") return LandUse::Residential;
    if (normalized == "commercial") return LandUse::Commercial;
    if (normalized == "industrial") return LandUse::Industrial;
    if (normalized == "green_space" || normalized == "greenspace" || normalized == "open_space") return LandUse::GreenSpace;
    if (normalized == "infrastructure") return LandUse::Infrastructure;
    if (normalized == "mixed_use" || normalized == "mixed-use") return LandUse::MixedUse;

    throw std::invalid_argument("unsupported land use '" + value + "' (expected residential, commercial, industrial, green_space, infrastructure or mixed_use)");
}

std::string to_string(LandUse land_use) {
    switch (land_use) {
        case LandUse::Residential: return "residential";
        case LandUse::Commercial: return "commercial";
        case LandUse::Industrial: return "industrial";
        case LandUse::GreenSpace: return "green_space";
        case LandUse::Infrastructure: return "infrastructure";
        case LandUse::MixedUse: return "mixed_use";
    }
    throw std::logic_error("unsupported land-use enum value");
}

std::vector<Parcel> load_parcels(std::istream& input) {
    const std::vector<CsvRow> rows = parse_csv(input);
    if (rows.empty()) {
        throw std::runtime_error("CSV input is empty");
    }

    std::unordered_map<std::string, std::size_t> columns;
    for (std::size_t index = 0; index < rows.front().size(); ++index) {
        const std::string column = lowercase(trim(rows.front()[index]));
        if (column.empty()) {
            throw std::runtime_error("CSV header contains an empty column name");
        }
        if (!columns.emplace(column, index).second) {
            throw std::runtime_error("CSV header contains duplicate column: " + column);
        }
    }

    const std::vector<std::string> required_columns = {
        "parcel_id", "area_hectares", "current_use", "proposed_use", "developable_fraction", "accessibility"
    };
    for (const std::string& required : required_columns) {
        if (columns.find(required) == columns.end()) {
            throw std::runtime_error("CSV is missing required column: " + required);
        }
    }

    std::vector<Parcel> parcels;
    parcels.reserve(rows.size() - 1);

    for (std::size_t row_index = 1; row_index < rows.size(); ++row_index) {
        const CsvRow& row = rows[row_index];
        const bool blank_row = std::all_of(row.begin(), row.end(), [](const std::string& value) {
            return trim(value).empty();
        });
        if (blank_row) {
            continue;
        }
        if (row.size() != rows.front().size()) {
            throw std::runtime_error("CSV row " + std::to_string(row_index + 1) + " has " +
                                     std::to_string(row.size()) + " fields; expected " +
                                     std::to_string(rows.front().size()));
        }

        const auto value = [&row, &columns](const std::string& name) -> const std::string& {
            return row.at(columns.at(name));
        };

        Parcel parcel;
        parcel.id = trim(value("parcel_id"));
        parcel.area_hectares = parse_number(value("area_hectares"), "area_hectares", row_index + 1);
        parcel.current_use = parse_land_use(value("current_use"));
        parcel.proposed_use = parse_land_use(value("proposed_use"));
        parcel.developable_fraction = parse_number(value("developable_fraction"), "developable_fraction", row_index + 1);
        parcel.accessibility = parse_number(value("accessibility"), "accessibility", row_index + 1);
        parcels.push_back(std::move(parcel));
    }

    validate_parcels(parcels);
    return parcels;
}

SimulationResult simulate(const std::vector<Parcel>& parcels) {
    validate_parcels(parcels);

    SimulationResult result;
    result.parcel_count = parcels.size();
    result.baseline = calculate_metrics(parcels, false);
    result.proposed = calculate_metrics(parcels, true);
    result.notices.emplace_back(
        "Capacity, demand and cost values are indicative model estimates based on documented assumptions; they are not statutory assessments or engineering designs.");
    result.notices.emplace_back(
        "No utility-network, budget, zoning, environmental-clearance or transport-capacity constraints are supplied in the input data.");
    return result;
}

}  // namespace urban

#include "urban/urban_simulator.hpp"

#include "urban/csv.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace urban {
namespace {

constexpr double kAccessibilityBase = 0.80;
constexpr double kAccessibilityRange = 0.20;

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

std::size_t land_use_index(LandUse land_use) {
    const auto index = static_cast<std::size_t>(land_use);
    if (index >= 6) {
        throw std::invalid_argument("invalid land-use enum value");
    }
    return index;
}

const LandUseFactors& factors_for(const ModelConfig& config, LandUse land_use) {
    return config.land_use_factors.at(land_use_index(land_use));
}

void validate_factor(const LandUseFactors& factors, const std::string& name) {
    const double values[] = {
        factors.population_per_hectare,
        factors.jobs_per_hectare,
        factors.green_fraction,
        factors.impervious_fraction,
        factors.infrastructure_cost_per_hectare_inr,
        factors.water_litres_per_person_day,
        factors.water_litres_per_job_day,
        factors.energy_kwh_per_person_day,
        factors.energy_kwh_per_job_day
    };

    for (double value : values) {
        if (!std::isfinite(value) || value < 0.0) {
            throw std::invalid_argument("model factors for " + name + " must be finite and non-negative");
        }
    }
    if (factors.green_fraction > 1.0 || factors.impervious_fraction > 1.0 ||
        factors.green_fraction + factors.impervious_fraction > 1.0) {
        throw std::invalid_argument(
            "green_fraction and impervious_fraction for " + name +
            " must each be between 0 and 1 and sum to no more than 1");
    }
}

void validate_model_config(const ModelConfig& config) {
    const char* names[] = {
        "residential", "commercial", "industrial", "green_space", "infrastructure", "mixed_use"
    };
    for (std::size_t index = 0; index < config.land_use_factors.size(); ++index) {
        validate_factor(config.land_use_factors[index], names[index]);
    }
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
        (void)land_use_index(parcel.current_use);
        (void)land_use_index(parcel.proposed_use);
    }
}

ScenarioMetrics calculate_metrics(const std::vector<Parcel>& parcels, bool proposed, const ModelConfig& config) {
    ScenarioMetrics metrics;
    double accessibility_weighted_sum = 0.0;

    for (const Parcel& parcel : parcels) {
        const double usable_area = checked_product(
            parcel.area_hectares, parcel.developable_fraction, "developable area", parcel.id);
        const LandUse use = proposed ? parcel.proposed_use : parcel.current_use;
        const LandUseFactors& factors = factors_for(config, use);
        const double accessibility_multiplier = kAccessibilityBase + (kAccessibilityRange * parcel.accessibility);
        const double population = checked_product(
            checked_product(usable_area, factors.population_per_hectare, "population capacity", parcel.id),
            accessibility_multiplier, "population capacity", parcel.id);
        const double jobs = checked_product(
            checked_product(usable_area, factors.jobs_per_hectare, "jobs capacity", parcel.id),
            accessibility_multiplier, "jobs capacity", parcel.id);

        checked_accumulate(metrics.total_area_hectares, parcel.area_hectares, "total area", parcel.id);
        checked_accumulate(metrics.developable_area_hectares, usable_area, "developable area", parcel.id);
        checked_accumulate(metrics.population_capacity, population, "population capacity", parcel.id);
        checked_accumulate(metrics.jobs_capacity, jobs, "jobs capacity", parcel.id);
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
        checked_accumulate(
            metrics.water_demand_litres_per_day,
            checked_product(population, factors.water_litres_per_person_day, "water demand", parcel.id),
            "water demand", parcel.id);
        checked_accumulate(
            metrics.water_demand_litres_per_day,
            checked_product(jobs, factors.water_litres_per_job_day, "water demand", parcel.id),
            "water demand", parcel.id);
        checked_accumulate(
            metrics.energy_demand_kwh_per_day,
            checked_product(population, factors.energy_kwh_per_person_day, "energy demand", parcel.id),
            "energy demand", parcel.id);
        checked_accumulate(
            metrics.energy_demand_kwh_per_day,
            checked_product(jobs, factors.energy_kwh_per_job_day, "energy demand", parcel.id),
            "energy demand", parcel.id);
    }

    // A positive subnormal or very small developable area is still a valid denominator.
    if (metrics.developable_area_hectares > 0.0) {
        metrics.average_accessibility = accessibility_weighted_sum / metrics.developable_area_hectares;
        if (!std::isfinite(metrics.average_accessibility)) {
            throw std::overflow_error("numeric overflow while calculating average accessibility");
        }
    }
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

ModelConfig default_model_config() {
    ModelConfig config;
    config.land_use_factors = {{
        {220.0, 8.0, 0.18, 0.62, 12000000.0, 135.0, 35.0, 2.4, 7.0},
        {5.0, 140.0, 0.10, 0.78, 20000000.0, 135.0, 35.0, 2.4, 7.0},
        {2.0, 55.0, 0.12, 0.70, 25000000.0, 135.0, 35.0, 2.4, 7.0},
        {0.0, 0.0, 0.88, 0.04, 2500000.0, 135.0, 35.0, 2.4, 7.0},
        {1.0, 8.0, 0.20, 0.55, 18000000.0, 135.0, 35.0, 2.4, 7.0},
        {140.0, 80.0, 0.22, 0.58, 22000000.0, 135.0, 35.0, 2.4, 7.0}
    }};
    return config;
}

ModelConfig load_model_config(std::istream& input) {
    const std::vector<CsvRow> rows = parse_csv(input);
    if (rows.empty()) {
        throw std::runtime_error("model factor CSV is empty");
    }

    std::unordered_map<std::string, std::size_t> columns;
    for (std::size_t index = 0; index < rows.front().size(); ++index) {
        const std::string column = lowercase(trim(rows.front()[index]));
        if (column.empty()) {
            throw std::runtime_error("model factor CSV header contains an empty column name");
        }
        if (!columns.emplace(column, index).second) {
            throw std::runtime_error("model factor CSV header contains duplicate column: " + column);
        }
    }

    const std::vector<std::string> required_columns = {
        "land_use",
        "population_per_hectare",
        "jobs_per_hectare",
        "green_fraction",
        "impervious_fraction",
        "infrastructure_cost_per_hectare_inr",
        "water_litres_per_person_day",
        "water_litres_per_job_day",
        "energy_kwh_per_person_day",
        "energy_kwh_per_job_day"
    };
    for (const std::string& required : required_columns) {
        if (columns.find(required) == columns.end()) {
            throw std::runtime_error("model factor CSV is missing required column: " + required);
        }
    }

    ModelConfig config;
    std::array<bool, 6> seen{};
    std::size_t record_count = 0;

    for (std::size_t row_index = 1; row_index < rows.size(); ++row_index) {
        const CsvRow& row = rows[row_index];
        const bool blank_row = std::all_of(row.begin(), row.end(), [](const std::string& value) {
            return trim(value).empty();
        });
        if (blank_row) {
            continue;
        }
        if (row.size() != rows.front().size()) {
            throw std::runtime_error("model factor CSV row " + std::to_string(row_index + 1) +
                                     " has " + std::to_string(row.size()) + " fields; expected " +
                                     std::to_string(rows.front().size()));
        }

        const auto value = [&row, &columns](const std::string& name) -> const std::string& {
            return row.at(columns.at(name));
        };
        const LandUse land_use = parse_land_use(value("land_use"));
        const std::size_t index = land_use_index(land_use);
        if (seen[index]) {
            throw std::runtime_error("model factor CSV contains duplicate land use: " + to_string(land_use));
        }

        LandUseFactors factors;
        factors.population_per_hectare = parse_number(value("population_per_hectare"), "population_per_hectare", row_index + 1);
        factors.jobs_per_hectare = parse_number(value("jobs_per_hectare"), "jobs_per_hectare", row_index + 1);
        factors.green_fraction = parse_number(value("green_fraction"), "green_fraction", row_index + 1);
        factors.impervious_fraction = parse_number(value("impervious_fraction"), "impervious_fraction", row_index + 1);
        factors.infrastructure_cost_per_hectare_inr =
            parse_number(value("infrastructure_cost_per_hectare_inr"), "infrastructure_cost_per_hectare_inr", row_index + 1);
        factors.water_litres_per_person_day =
            parse_number(value("water_litres_per_person_day"), "water_litres_per_person_day", row_index + 1);
        factors.water_litres_per_job_day =
            parse_number(value("water_litres_per_job_day"), "water_litres_per_job_day", row_index + 1);
        factors.energy_kwh_per_person_day =
            parse_number(value("energy_kwh_per_person_day"), "energy_kwh_per_person_day", row_index + 1);
        factors.energy_kwh_per_job_day =
            parse_number(value("energy_kwh_per_job_day"), "energy_kwh_per_job_day", row_index + 1);

        validate_factor(factors, to_string(land_use));
        config.land_use_factors[index] = factors;
        seen[index] = true;
        ++record_count;
    }

    if (record_count != config.land_use_factors.size()) {
        throw std::runtime_error("model factor CSV must contain exactly one row for each of the six supported land uses");
    }
    return config;
}

SimulationResult simulate(const std::vector<Parcel>& parcels) {
    return simulate(parcels, default_model_config());
}

SimulationResult simulate(const std::vector<Parcel>& parcels, const ModelConfig& config) {
    validate_parcels(parcels);
    validate_model_config(config);

    SimulationResult result;
    result.parcel_count = parcels.size();
    result.baseline = calculate_metrics(parcels, false, config);
    result.proposed = calculate_metrics(parcels, true, config);
    result.notices.emplace_back(
        "Capacity, demand and cost values are indicative model estimates based on the selected factor table; they are not statutory assessments or engineering designs.");
    result.notices.emplace_back(
        "No utility-network, budget, zoning, environmental-clearance or transport-capacity constraints are supplied in the input data.");
    return result;
}

}  // namespace urban

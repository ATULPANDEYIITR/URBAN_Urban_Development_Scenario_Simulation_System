#pragma once

#include <array>
#include <cstddef>
#include <istream>
#include <string>
#include <vector>

namespace urban {

enum class LandUse {
    Residential,
    Commercial,
    Industrial,
    GreenSpace,
    Infrastructure,
    MixedUse
};

struct Parcel {
    std::string id;
    double area_hectares{};
    LandUse current_use{LandUse::Residential};
    LandUse proposed_use{LandUse::Residential};
    double developable_fraction{1.0};
    double accessibility{0.5};
};

struct LandUseFactors {
    double population_per_hectare{};
    double jobs_per_hectare{};
    double green_fraction{};
    double impervious_fraction{};
    double infrastructure_cost_per_hectare_inr{};
    double water_litres_per_person_day{};
    double water_litres_per_job_day{};
    double energy_kwh_per_person_day{};
    double energy_kwh_per_job_day{};
};

struct ModelConfig {
    // Entries follow the LandUse enum order.
    std::array<LandUseFactors, 6> land_use_factors{};
};

struct ScenarioMetrics {
    double total_area_hectares{};
    double developable_area_hectares{};
    double population_capacity{};
    double jobs_capacity{};
    double green_space_hectares{};
    double impervious_area_hectares{};
    double water_demand_litres_per_day{};
    double energy_demand_kwh_per_day{};
    double infrastructure_cost_inr{};
    double average_accessibility{};
};

struct SimulationResult {
    ScenarioMetrics baseline;
    ScenarioMetrics proposed;
    std::vector<std::string> notices;
    std::size_t parcel_count{};
};

LandUse parse_land_use(const std::string& value);
std::string to_string(LandUse land_use);
std::vector<Parcel> load_parcels(std::istream& input);

// Loads a complete six-category factor table. All coefficients must be finite,
// non-negative values; land-cover fractions must each be in [0, 1] and sum to <= 1.
ModelConfig default_model_config();
ModelConfig load_model_config(std::istream& input);

SimulationResult simulate(const std::vector<Parcel>& parcels);
SimulationResult simulate(const std::vector<Parcel>& parcels, const ModelConfig& config);

}  // namespace urban

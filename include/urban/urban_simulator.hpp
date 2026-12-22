#pragma once

#include <cstddef>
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
SimulationResult simulate(const std::vector<Parcel>& parcels);

}  // namespace urban

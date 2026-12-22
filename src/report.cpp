#include "urban/report.hpp"

#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace urban {
namespace {

std::string json_escape(const std::string& value) {
    std::ostringstream output;
    for (const unsigned char character : value) {
        switch (character) {
            case '"': output << "\\\""; break;
            case '\\': output << "\\\\"; break;
            case '\b': output << "\\b"; break;
            case '\f': output << "\\f"; break;
            case '\n': output << "\\n"; break;
            case '\r': output << "\\r"; break;
            case '\t': output << "\\t"; break;
            default:
                if (character < 0x20) {
                    output << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                           << static_cast<int>(character) << std::dec;
                } else {
                    output << static_cast<char>(character);
                }
        }
    }
    return output.str();
}

void write_metrics_json(std::ostringstream& output, const ScenarioMetrics& metrics) {
    output << "{\n"
           << "    \"total_area_hectares\": " << metrics.total_area_hectares << ",\n"
           << "    \"developable_area_hectares\": " << metrics.developable_area_hectares << ",\n"
           << "    \"population_capacity\": " << metrics.population_capacity << ",\n"
           << "    \"jobs_capacity\": " << metrics.jobs_capacity << ",\n"
           << "    \"green_space_hectares\": " << metrics.green_space_hectares << ",\n"
           << "    \"impervious_area_hectares\": " << metrics.impervious_area_hectares << ",\n"
           << "    \"water_demand_litres_per_day\": " << metrics.water_demand_litres_per_day << ",\n"
           << "    \"energy_demand_kwh_per_day\": " << metrics.energy_demand_kwh_per_day << ",\n"
           << "    \"infrastructure_cost_inr\": " << metrics.infrastructure_cost_inr << ",\n"
           << "    \"average_accessibility\": " << metrics.average_accessibility << "\n"
           << "  }";
}

ScenarioMetrics calculate_change(const ScenarioMetrics& baseline, const ScenarioMetrics& proposed) {
    ScenarioMetrics change;
    change.population_capacity = proposed.population_capacity - baseline.population_capacity;
    change.jobs_capacity = proposed.jobs_capacity - baseline.jobs_capacity;
    change.green_space_hectares = proposed.green_space_hectares - baseline.green_space_hectares;
    change.impervious_area_hectares = proposed.impervious_area_hectares - baseline.impervious_area_hectares;
    change.water_demand_litres_per_day = proposed.water_demand_litres_per_day - baseline.water_demand_litres_per_day;
    change.energy_demand_kwh_per_day = proposed.energy_demand_kwh_per_day - baseline.energy_demand_kwh_per_day;
    change.infrastructure_cost_inr = proposed.infrastructure_cost_inr - baseline.infrastructure_cost_inr;
    change.average_accessibility = proposed.average_accessibility - baseline.average_accessibility;
    return change;
}

void write_metrics_csv(std::ostringstream& output, const std::string& scenario, const ScenarioMetrics& metrics) {
    output << scenario << ','
           << metrics.total_area_hectares << ','
           << metrics.developable_area_hectares << ','
           << metrics.population_capacity << ','
           << metrics.jobs_capacity << ','
           << metrics.green_space_hectares << ','
           << metrics.impervious_area_hectares << ','
           << metrics.water_demand_litres_per_day << ','
           << metrics.energy_demand_kwh_per_day << ','
           << metrics.infrastructure_cost_inr << ','
           << metrics.average_accessibility << '\n';
}

std::string signed_value(double value, const std::string& suffix) {
    std::ostringstream output;
    output << std::showpos << std::fixed << std::setprecision(2) << value << suffix;
    return output.str();
}

}  // namespace

std::string render_report(const SimulationResult& result, const std::string& format) {
    std::ostringstream output;
    output << std::fixed << std::setprecision(2);
    const ScenarioMetrics change = calculate_change(result.baseline, result.proposed);

    if (format == "json") {
        output << "{\n"
               << "  \"model_version\": \"1.1.0\",\n"
               << "  \"parcel_count\": " << result.parcel_count << ",\n"
               << "  \"units\": {\"area\": \"hectares\", \"water\": \"litres/day\", \"energy\": \"kWh/day\", \"cost\": \"INR\"},\n"
               << "  \"baseline\": ";
        write_metrics_json(output, result.baseline);
        output << ",\n  \"proposed\": ";
        write_metrics_json(output, result.proposed);
        output << ",\n  \"change\": ";
        write_metrics_json(output, change);
        output << ",\n  \"notices\": [";
        for (std::size_t index = 0; index < result.notices.size(); ++index) {
            if (index != 0) output << ", ";
            output << '"' << json_escape(result.notices[index]) << '"';
        }
        output << "]\n}\n";
        return output.str();
    }

    if (format == "csv") {
        output << "scenario,total_area_hectares,developable_area_hectares,population_capacity,jobs_capacity,green_space_hectares,impervious_area_hectares,water_demand_litres_per_day,energy_demand_kwh_per_day,infrastructure_cost_inr,average_accessibility\n";
        write_metrics_csv(output, "baseline", result.baseline);
        write_metrics_csv(output, "proposed", result.proposed);
        write_metrics_csv(output, "change", change);
        return output.str();
    }

    if (format != "text") {
        throw std::invalid_argument("unsupported report format: " + format);
    }

    const auto write_scenario = [&output](const std::string& name, const ScenarioMetrics& metrics) {
        output << name << '\n'
               << "  Population capacity:       " << metrics.population_capacity << " people\n"
               << "  Jobs capacity:             " << metrics.jobs_capacity << " jobs\n"
               << "  Green space:               " << metrics.green_space_hectares << " ha\n"
               << "  Impervious area:           " << metrics.impervious_area_hectares << " ha\n"
               << "  Water demand:              " << metrics.water_demand_litres_per_day / 1000.0 << " m3/day\n"
               << "  Energy demand:             " << metrics.energy_demand_kwh_per_day / 1000.0 << " MWh/day\n"
               << "  Infrastructure allowance:  INR " << metrics.infrastructure_cost_inr / 10000000.0 << " crore\n"
               << "  Average accessibility:     " << metrics.average_accessibility * 100.0 << "%\n";
    };

    output << "URBAN | Urban Development Scenario Simulation\n"
           << "Parcels: " << result.parcel_count << " | Total area: " << result.baseline.total_area_hectares << " ha\n\n";
    write_scenario("BASELINE (current land use)", result.baseline);
    output << '\n';
    write_scenario("PROPOSED (scenario land use)", result.proposed);
    output << "\nCHANGE (proposed minus baseline)\n"
           << "  Population capacity:       " << signed_value(change.population_capacity, " people") << '\n'
           << "  Jobs capacity:             " << signed_value(change.jobs_capacity, " jobs") << '\n'
           << "  Green space:               " << signed_value(change.green_space_hectares, " ha") << '\n'
           << "  Impervious area:           " << signed_value(change.impervious_area_hectares, " ha") << '\n'
           << "  Water demand:              " << signed_value(change.water_demand_litres_per_day / 1000.0, " m3/day") << '\n'
           << "  Energy demand:             " << signed_value(change.energy_demand_kwh_per_day / 1000.0, " MWh/day") << '\n'
           << "  Infrastructure allowance:  INR " << signed_value(change.infrastructure_cost_inr / 10000000.0, " crore") << '\n'
           << "  Average accessibility:     " << signed_value(change.average_accessibility * 100.0, " percentage points") << '\n'
           << "\nNOTICES\n";
    for (const std::string& notice : result.notices) {
        output << "  - " << notice << '\n';
    }

    return output.str();
}

}  // namespace urban

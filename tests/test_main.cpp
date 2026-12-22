#include "urban/csv.hpp"
#include "urban/report.hpp"
#include "urban/urban_simulator.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int failures = 0;

void expect(bool condition, const std::string& description) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << description << '\n';
    }
}

void expect_close(double actual, double expected, const std::string& description) {
    expect(std::fabs(actual - expected) < 1e-7, description);
}

template <typename Function>
void expect_throws(Function function, const std::string& description) {
    try {
        function();
        expect(false, description);
    } catch (const std::exception&) {
        expect(true, description);
    }
}

void test_csv_parser() {
    std::istringstream input("id,name,note\r\n1,\"Central, East\",\"said \"\"hello\"\"\"\r\n2,plain,\"two\nlines\"\r\n");
    const auto rows = urban::parse_csv(input);
    expect(rows.size() == 3, "CSV parser reads three records");
    expect(rows[1][1] == "Central, East", "CSV parser preserves commas inside quotes");
    expect(rows[1][2] == "said \"hello\"", "CSV parser decodes escaped quotes");
    expect(rows[2][2] == "two\nlines", "CSV parser preserves newlines inside quotes");

    std::istringstream malformed("a,b\n1,\"unfinished\n");
    expect_throws([&]() { (void)urban::parse_csv(malformed); }, "CSV parser rejects unterminated quotes");

    std::istringstream invalid_quote("a,b\n1,ab\"cd\n");
    expect_throws([&]() { (void)urban::parse_csv(invalid_quote); }, "CSV parser rejects quotes inside unquoted fields");
}

void test_land_use_parser() {
    expect(urban::parse_land_use("Residential") == urban::LandUse::Residential, "land use parser is case-insensitive");
    expect(urban::parse_land_use("green_space") == urban::LandUse::GreenSpace, "land use parser accepts green_space");
    expect(urban::parse_land_use("mixed-use") == urban::LandUse::MixedUse, "land use parser accepts mixed-use alias");
    expect_throws([]() { (void)urban::parse_land_use("airport"); }, "land use parser rejects unsupported values");
}

void test_parcel_loading_and_validation() {
    std::istringstream input(
        "parcel_id,area_hectares,current_use,proposed_use,developable_fraction,accessibility\n"
        "A-1,2.5,residential,mixed_use,0.8,0.9\n"
        "A-2,1.0,green_space,green_space,1.0,0.5\n");
    const auto parcels = urban::load_parcels(input);
    expect(parcels.size() == 2, "loader reads parcel rows");
    expect_close(parcels[0].area_hectares, 2.5, "loader parses area");
    expect(parcels[0].proposed_use == urban::LandUse::MixedUse, "loader parses proposed use");

    std::istringstream missing_header(
        "parcel_id,area_hectares,current_use,proposed_use,accessibility\n"
        "A-1,1,residential,residential,0.5\n");
    expect_throws([&]() { (void)urban::load_parcels(missing_header); }, "loader rejects missing columns");

    std::istringstream invalid_fraction(
        "parcel_id,area_hectares,current_use,proposed_use,developable_fraction,accessibility\n"
        "A-1,1,residential,residential,1.2,0.5\n");
    expect_throws([&]() { (void)urban::load_parcels(invalid_fraction); }, "loader rejects developable fractions above one");

    std::istringstream duplicate_ids(
        "parcel_id,area_hectares,current_use,proposed_use,developable_fraction,accessibility\n"
        "A-1,1,residential,residential,1,0.5\n"
        "A-1,1,commercial,commercial,1,0.5\n");
    expect_throws([&]() { (void)urban::load_parcels(duplicate_ids); }, "loader rejects duplicate identifiers");
}

void test_simulation_metrics() {
    const std::vector<urban::Parcel> parcels = {
        {"R-1", 1.0, urban::LandUse::Residential, urban::LandUse::GreenSpace, 1.0, 0.5}
    };
    const auto result = urban::simulate(parcels);
    expect(result.parcel_count == 1, "simulation records parcel count");
    expect_close(result.baseline.population_capacity, 198.0, "residential capacity applies documented accessibility factor");
    expect_close(result.baseline.jobs_capacity, 7.2, "residential job capacity is calculated");
    expect_close(result.proposed.population_capacity, 0.0, "green-space scenario has zero population capacity");
    expect_close(result.proposed.green_space_hectares, 0.88, "green-space scenario applies green fraction");
    expect(result.proposed.infrastructure_cost_inr < result.baseline.infrastructure_cost_inr,
           "green-space planning allowance is lower than residential allowance");
    expect(result.notices.size() >= 2, "simulation includes model limitations");

    const auto json = urban::render_report(result, "json");
    expect(json.find("\"baseline\"") != std::string::npos, "JSON report contains baseline");
    expect(json.find("\"proposed\"") != std::string::npos, "JSON report contains proposed scenario");
    expect(json.find("\"notices\"") != std::string::npos, "JSON report contains notices");

    const auto csv = urban::render_report(result, "csv");
    expect(csv.find("baseline,") != std::string::npos, "CSV report contains baseline row");
    expect(csv.find("proposed,") != std::string::npos, "CSV report contains proposed row");
}

void test_input_edge_cases() {
    expect_throws([]() { (void)urban::simulate({}); }, "simulation rejects an empty parcel list");

    const std::vector<urban::Parcel> duplicate = {
        {"X", 1.0, urban::LandUse::Residential, urban::LandUse::Residential, 1.0, 0.5},
        {"X", 1.0, urban::LandUse::Commercial, urban::LandUse::Commercial, 1.0, 0.5}
    };
    expect_throws([&]() { (void)urban::simulate(duplicate); }, "simulation rejects duplicate parcel identifiers");

    const std::vector<urban::Parcel> invalid_area = {
        {"Z", 0.0, urban::LandUse::Residential, urban::LandUse::Residential, 1.0, 0.5}
    };
    expect_throws([&]() { (void)urban::simulate(invalid_area); }, "simulation rejects zero-area parcels");

    const std::vector<urban::Parcel> invalid_accessibility = {
        {"Q", 1.0, urban::LandUse::Residential, urban::LandUse::Residential, 1.0, 1.1}
    };
    expect_throws([&]() { (void)urban::simulate(invalid_accessibility); }, "simulation rejects out-of-range accessibility");

    expect_throws([]() {
        urban::SimulationResult empty;
        (void)urban::render_report(empty, "xml");
    }, "report rejects unsupported output formats");
}

void test_accessibility_sensitivity() {
    const auto low = urban::simulate({{"LOW", 1.0, urban::LandUse::Residential, urban::LandUse::Residential, 1.0, 0.0}});
    const auto high = urban::simulate({{"HIGH", 1.0, urban::LandUse::Residential, urban::LandUse::Residential, 1.0, 1.0}});
    expect(high.proposed.population_capacity > low.proposed.population_capacity,
           "higher accessibility increases modeled capacity");
    expect_close(high.proposed.population_capacity / low.proposed.population_capacity, 1.25,
                 "accessibility factor remains within documented 0.80 to 1.00 range");
}

void test_extreme_values_and_tiny_area() {
    const std::vector<urban::Parcel> overflowing_capacity = {
        {"HUGE", std::numeric_limits<double>::max(), urban::LandUse::Residential,
         urban::LandUse::Residential, 1.0, 0.5}
    };
    expect_throws([&]() { (void)urban::simulate(overflowing_capacity); },
                  "simulation rejects derived capacity overflow");

    const std::vector<urban::Parcel> overflowing_total = {
        {"A", 1.0e308, urban::LandUse::GreenSpace, urban::LandUse::GreenSpace, 0.0, 0.5},
        {"B", 1.0e308, urban::LandUse::GreenSpace, urban::LandUse::GreenSpace, 0.0, 0.5}
    };
    expect_throws([&]() { (void)urban::simulate(overflowing_total); },
                  "simulation rejects accumulated area overflow");

    const std::vector<urban::Parcel> tiny_area = {
        {"TINY", std::numeric_limits<double>::min(), urban::LandUse::GreenSpace,
         urban::LandUse::GreenSpace, 1.0, 1.0}
    };
    const auto tiny_result = urban::simulate(tiny_area);
    expect_close(tiny_result.proposed.average_accessibility, 1.0,
                 "small positive developable areas retain their accessibility score");
}

}  // namespace

int main() {
    test_csv_parser();
    test_land_use_parser();
    test_parcel_loading_and_validation();
    test_simulation_metrics();
    test_input_edge_cases();
    test_accessibility_sensitivity();
    test_extreme_values_and_tiny_area();

    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "All urban simulation tests passed.\n";
    return 0;
}

# URBAN | Urban Development Scenario Simulation System

URBAN is a C++17 command-line tool for comparing current and proposed urban land-use scenarios at parcel level. It produces transparent, indicative estimates for population capacity, jobs capacity, green space, impervious area, water demand, energy demand and infrastructure cost allowances.

The repository is dependency-free. The included city parcel dataset is synthetic and is only a demonstration. All model coefficients can be calibrated through a CSV file without recompiling the application.

## Features

- Compare baseline (`current_use`) and proposed (`proposed_use`) scenarios using the same parcel inventory.
- Model six land-use classes: residential, commercial, industrial, green space, infrastructure and mixed use.
- Load configurable population density, job density, land-cover fractions, infrastructure allowances, water intensities and energy intensities for each land-use class.
- Apply parcel developable-area and relative-accessibility factors.
- Estimate population and job capacity, green and impervious area, daily water and energy demand, and indicative infrastructure allowances.
- Validate parcel and model CSV schemas, numeric ranges, duplicate identifiers, missing land-use categories and malformed quoting.
- Detect arithmetic overflow instead of emitting invalid numeric output.
- Export reports as readable text, JSON or CSV, including a distinct proposed-minus-baseline change record.
- Report the compiled application version through `--version`.
- Run automated unit tests with CTest.

## Requirements

- CMake 3.20 or newer.
- A C++17 compiler (GCC, Clang or MSVC).
- Python is not required. No package manager, network service, database or API credential is required.

## Build

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

On Windows, the same CMake commands work with Visual Studio generators. The executable is generally placed at `build/Release/urban-sim.exe` for multi-configuration generators and `build/urban-sim.exe` or `build/urban-sim` for single-configuration generators.

## Run

Run the included example dataset with the default calibration table:

```bash
./build/urban-sim
```

Choose input data, a custom factor file and an output format:

```bash
./build/urban-sim --input data/city_parcels.csv --factors data/land_use_factors.csv --format json
./build/urban-sim --input data/city_parcels.csv --factors data/land_use_factors.csv --format csv --output build/scenario-report.csv
./build/urban-sim --version
```

Windows example:

```powershell
.\build\Release\urban-sim.exe --input data\city_parcels.csv --factors data\land_use_factors.csv --format json --output build\scenario-report.json
.\build\Release\urban-sim.exe --version
```

Options:

| Option | Description |
|---|---|
| `-i`, `--input PATH` | Input parcel CSV. Defaults to `data/city_parcels.csv`. |
| `-m`, `--factors PATH` | Land-use model factor CSV. Defaults to `data/land_use_factors.csv`. |
| `-o`, `--output PATH` | Write output to a file. Defaults to standard output. |
| `-f`, `--format FORMAT` | `text`, `json` or `csv`. Defaults to `text`. |
| `-V`, `--version` | Display the compiled application version. |
| `-h`, `--help` | Display command help. |

The process returns exit code `0` on success and `1` on input, validation or output errors.

## Parcel input format

The parcel CSV must contain these six column names (column order is flexible):

```csv
parcel_id,area_hectares,current_use,proposed_use,developable_fraction,accessibility
P-001,8.0,residential,mixed_use,0.90,0.78
P-002,4.5,commercial,green_space,0.85,0.92
```

`parcel_id` must be unique. `area_hectares` must be a finite positive number. `developable_fraction` and `accessibility` must be finite values from `0` to `1`. CSV supports quoted fields, commas, escaped quotes and embedded newlines.

## Model factor configuration

The default calibration file is [data/land_use_factors.csv](data/land_use_factors.csv). Copy it and edit the values for a local planning context, then pass the copy through `--factors`. No source-code edit or rebuild is needed.

The factor file must contain one row for each of the six supported land uses and these columns:

| Column | Meaning | Unit / validation |
|---|---|---|
| `land_use` | Land-use category | One of the six supported categories; exactly once |
| `population_per_hectare` | Indicative resident capacity density | Residents/ha; finite and non-negative |
| `jobs_per_hectare` | Indicative employment density | Jobs/ha; finite and non-negative |
| `green_fraction` | Share of developable area counted as green space | 0 to 1 |
| `impervious_fraction` | Share of developable area counted as impervious | 0 to 1; green + impervious must not exceed 1 |
| `infrastructure_cost_per_hectare_inr` | Indicative infrastructure allowance | INR/ha; finite and non-negative |
| `water_litres_per_person_day` | Daily water intensity per resident | L/person/day; finite and non-negative |
| `water_litres_per_job_day` | Daily water intensity per job | L/job/day; finite and non-negative |
| `energy_kwh_per_person_day` | Daily energy intensity per resident | kWh/person/day; finite and non-negative |
| `energy_kwh_per_job_day` | Daily energy intensity per job | kWh/job/day; finite and non-negative |

Each category can have different resource intensities. The default file retains the v1.0 assumptions of 135 litres/person/day, 35 litres/job/day, 2.4 kWh/person/day and 7.0 kWh/job/day across all categories. These are illustrative starting values, not municipal standards.

Example:

```csv
land_use,population_per_hectare,jobs_per_hectare,green_fraction,impervious_fraction,infrastructure_cost_per_hectare_inr,water_litres_per_person_day,water_litres_per_job_day,energy_kwh_per_person_day,energy_kwh_per_job_day
residential,220,8,0.18,0.62,12000000,135,35,2.4,7
commercial,5,140,0.10,0.78,20000000,135,35,2.4,7
industrial,2,55,0.12,0.70,25000000,135,35,2.4,7
green_space,0,0,0.88,0.04,2500000,135,35,2.4,7
infrastructure,1,8,0.20,0.55,18000000,135,35,2.4,7
mixed_use,140,80,0.22,0.58,22000000,135,35,2.4,7
```

The loader rejects a missing or duplicate category, missing columns, invalid numbers, negative coefficients and land-cover fractions whose sum exceeds one.

## Model and interpretation

For each parcel, usable area is `area_hectares × developable_fraction`. Population and job capacity use the corresponding land-use density and the accessibility multiplier `0.80 + 0.20 × accessibility`. Water and energy demand use the resource intensities configured for that parcel's land-use class.

Infrastructure allowance is usable area multiplied by the configured allowance per hectare. It is a broad scenario-comparison value, not a tender estimate, capital budget or lifecycle cost.

All coefficients are illustrative assumptions, not statutory standards or site-specific engineering values. The model does not have parcel geometry, zoning data, utility-network capacities, transport-network data, environmental constraints, demographic forecasts or project phasing. It cannot determine regulatory compliance, infrastructure adequacy or investment feasibility. Review [docs/MODEL.md](docs/MODEL.md) before using results in planning decisions.

## Reports

Text, JSON and CSV reports include baseline and proposed metrics. The CSV output contains three rows: `baseline`, `proposed` and `change`. The JSON `change` object contains proposed-minus-baseline values, including impervious area and average accessibility.

## Tests

```bash
ctest --test-dir build --build-config Release --output-on-failure
```

The tests cover CSV quoting and malformed input, land-use parsing, parcel validation, factor loading and validation, custom intensity calculations, capacity calculations, accessibility sensitivity, extreme numeric values and report generation.

## Architecture

```text
main.cpp                       CLI argument parsing and application entry point
include/urban/csv.hpp          CSV parser interface
include/urban/urban_simulator.hpp
                               Domain types, factor configuration and simulation interface
include/urban/report.hpp       Text, JSON and CSV report interface
src/csv.cpp                   CSV parsing and escaping rules
src/urban_simulator.cpp       Validation, factor loading and scenario calculations
src/report.cpp                Report serialization
tests/test_main.cpp           Dependency-free test suite
data/city_parcels.csv         Synthetic demonstration dataset
data/land_use_factors.csv     Default six-category model factor table
docs/MODEL.md                 Formulas, assumptions and limitations
```

## Configuration

There are no environment variables, credentials or external service settings. `.env.example` records that no environment configuration is currently needed. Runtime configuration is supplied through the parcel CSV, factor CSV and command-line options.

## Deployment and installation

URBAN is a local command-line application. CMake installs the executable and the default `data/` files:

```bash
cmake --install build --prefix ./install
cd install
./bin/urban-sim
```

On Windows, run `install\bin\urban-sim.exe` from the install prefix directory. No hosted deployment is configured because the application has no server interface, database or cloud dependency. The repository CI workflow builds and tests on Linux, Windows and macOS. The release workflow validates Linux and Windows before creating annotated Git tags and a GitHub Release.

## Troubleshooting

- **CMake version error:** install CMake 3.20 or newer and rerun the configure command.
- **Compiler error:** confirm that the selected compiler supports C++17 and is available on `PATH`.
- **Cannot open input file:** run the executable from the repository root or install prefix, or pass an absolute path with `--input`.
- **Cannot open factor file:** confirm that `data/land_use_factors.csv` exists or pass a valid path with `--factors`.
- **Missing CSV column:** check that all required headers are present; column order does not matter.
- **Invalid land use:** use one of the six supported values listed above.
- **Invalid factor table:** provide exactly one row for each supported land use; all coefficients must be finite and non-negative, and the two land-cover fractions must sum to no more than one.
- **Invalid parcel number:** ensure area is positive and finite, and developable fraction/accessibility are between 0 and 1.
- **Numeric overflow:** reduce unrealistic parcel areas or factors; the application stops rather than emitting infinite values.
- **Output write error:** choose an existing writable directory for `--output`.

## Project status

**Version 1.1.0 is the configurable-model release.** It adds externally calibrated land-use and per-class utility factors while retaining the dependency-free C++17 command-line workflow. It is a transparent planning-screening prototype. Calibration against approved municipal data, spatial analysis, network-capacity integration and validation against a real municipal dataset remain outside this release.

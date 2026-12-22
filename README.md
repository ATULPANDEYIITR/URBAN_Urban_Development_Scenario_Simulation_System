# URBAN | Urban Development Scenario Simulation System

URBAN is a C++17 command-line tool for comparing current and proposed urban land-use scenarios at parcel level. It produces transparent, indicative estimates for population capacity, jobs capacity, green space, impervious area, water demand, energy demand and infrastructure cost allowances.

The repository is intentionally dependency-free. The included city dataset is synthetic and exists only to demonstrate the workflow.

## Features

- Compare a baseline (`current_use`) and a proposed (`proposed_use`) land-use scenario using the same parcel inventory.
- Model six land-use classes: residential, commercial, industrial, green space, infrastructure and mixed use.
- Apply developable-area and relative-accessibility factors.
- Estimate population and job capacity, green and impervious area, daily water and energy demand, and indicative infrastructure allowances.
- Validate required CSV columns, numeric ranges, duplicate identifiers, malformed quoting and unsupported land-use classes.
- Detect arithmetic overflow instead of emitting invalid numeric output.
- Export reports as readable text, JSON or CSV.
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

Run the included example dataset from the repository root:

```bash
./build/urban-sim
```

Specify the input CSV and report format:

```bash
./build/urban-sim --input data/city_parcels.csv --format json
./build/urban-sim --input data/city_parcels.csv --format csv --output build/scenario-report.csv
./build/urban-sim --version
```

Windows example:

```powershell
.\build\Release\urban-sim.exe --input data\city_parcels.csv --format json --output build\scenario-report.json
.\build\Release\urban-sim.exe --version
```

Options:

| Option | Description |
|---|---|
| `-i`, `--input PATH` | Input parcel CSV. Defaults to `data/city_parcels.csv`. |
| `-o`, `--output PATH` | Write output to a file. Defaults to standard output. |
| `-f`, `--format FORMAT` | `text`, `json` or `csv`. Defaults to `text`. |
| `-V`, `--version` | Display the compiled application version. |
| `-h`, `--help` | Display command help. |

The process returns exit code `0` on success and `1` on input, validation or output errors.

## Input data format

The input file must contain these six column names (column order is flexible):

```csv
parcel_id,area_hectares,current_use,proposed_use,developable_fraction,accessibility
P-001,8.0,residential,mixed_use,0.90,0.78
P-002,4.5,commercial,green_space,0.85,0.92
```

`parcel_id` must be unique. `area_hectares` must be a finite positive number. `developable_fraction` and `accessibility` must be finite values from `0` to `1`. CSV supports quoted fields, commas, escaped quotes and embedded newlines.

## Model and interpretation

All model factors are illustrative assumptions, not statutory standards or site-specific engineering values. Accessibility is a relative 0-to-1 score; its multiplier ranges from 0.80 to 1.00. Water and energy demand are linear screening estimates. Infrastructure costs are broad allowances in Indian rupees.

The model rejects inputs whose derived metrics exceed the finite numeric range supported by the implementation. Very small positive developable areas are retained when calculating accessibility.

The model does not have parcel geometry, zoning data, utility-network capacities, transport-network data, environmental constraints, demographic forecasts or project phasing. It cannot determine regulatory compliance, infrastructure adequacy or investment feasibility. Review [docs/MODEL.md](docs/MODEL.md) before using results in planning decisions.

## Tests

```bash
ctest --test-dir build --build-config Release --output-on-failure
```

The test executable covers CSV quoting and malformed input, land-use parsing, input validation, capacity calculations, accessibility sensitivity, extreme numeric values and report generation.

## Architecture

```text
main.cpp                       CLI argument parsing and application entry point
include/urban/csv.hpp          CSV parser interface
include/urban/urban_simulator.hpp
                               Domain types and simulation interface
include/urban/report.hpp       Text, JSON and CSV report interface
src/csv.cpp                   CSV parsing and escaping rules
src/urban_simulator.cpp       Validation and scenario calculations
src/report.cpp                Report serialization
tests/test_main.cpp           Dependency-free test suite
data/city_parcels.csv         Synthetic demonstration dataset
docs/MODEL.md                 Formulas, assumptions and limitations
```

## Configuration

There are no environment variables, credentials or external service settings. `.env.example` records that no environment configuration is currently needed. Model coefficients are documented in `docs/MODEL.md` and in `src/urban_simulator.cpp`.

## Deployment and installation

URBAN is a local command-line application. CMake defines an install target:

```bash
cmake --install build --prefix ./install
```

Package the installed executable with the input data and model documentation for distribution. No hosted deployment is configured because the application has no server interface, database or cloud dependency. The repository CI workflow builds and tests on Linux, Windows and macOS. Successful release validation on Linux and Windows creates annotated Git tags and a GitHub Release.

## Troubleshooting

- **CMake version error:** install CMake 3.20 or newer and rerun the configure command.
- **Compiler error:** confirm that the selected compiler supports C++17 and is available on `PATH`.
- **Cannot open input file:** run the executable from the repository root or pass an absolute path with `--input`.
- **Missing CSV column:** check that all six required headers are present; column order does not matter.
- **Invalid land use:** use one of the six supported values listed above.
- **Invalid numeric value:** ensure area is positive and finite, and the two fractions/scores are between 0 and 1.
- **Numeric overflow:** reduce unrealistic parcel areas or use more appropriate input units; the application stops rather than emitting infinite values.
- **Output write error:** choose an existing writable directory for `--output`.

## Project status

**Version 1.0.0 is released.** Download the [URBAN v1.0.0 source release](https://github.com/ATULPANDEYIITR/URBAN_Urban_Development_Scenario_Simulation_System/releases/tag/v1.0.0). The release provides a tested baseline-versus-proposed land-use simulator and CLI. It is a transparent planning-screening prototype. Local calibration, spatial analysis, network-capacity integration and validation against an approved municipal dataset remain outside this release.

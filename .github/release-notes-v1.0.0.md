# URBAN v1.0.0

URBAN is a dependency-free C++17 command-line application for comparing current and proposed parcel-level urban land-use scenarios.

## Included capabilities

- Six land-use classes: residential, commercial, industrial, green space, infrastructure and mixed use.
- Population and job capacity estimates.
- Green-space and impervious-area indicators.
- Daily water and energy demand estimates.
- Indicative infrastructure cost allowances in Indian rupees.
- Input validation, duplicate parcel detection and CSV quoted-field handling.
- Text, JSON and CSV reports.
- Explicit arithmetic-overflow errors instead of invalid numeric output.
- Version reporting through `urban-sim --version`.
- CTest unit tests and Linux, Windows and macOS CI configuration.

## Build from source

Requirements: CMake 3.20+ and a C++17 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure
./build/urban-sim --input data/city_parcels.csv --format json
```

See [README.md](https://github.com/ATULPANDEYIITR/URBAN_Urban_Development_Scenario_Simulation_System/blob/main/README.md) for Windows instructions, input schema and troubleshooting.

## Important limitations

The included data is synthetic. Model coefficients are illustrative and require calibration against approved municipal data, planning standards and engineering estimates. This release does not model parcel geometry, zoning, road networks, utility-network capacity, environmental clearances, project phasing or statutory compliance. Results are for scenario screening, not direct approval or engineering design.

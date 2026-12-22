# URBAN v1.1.0

URBAN v1.1.0 adds configurable urban planning model assumptions while preserving the dependency-free C++17 command-line workflow.

## What's new

- External six-category land-use factor CSV.
- Per-category population and employment densities.
- Per-category green-space and impervious-area fractions.
- Per-category infrastructure cost allowances in INR.
- Per-category daily water and energy intensities.
- `--factors PATH` option for custom calibration tables.
- Validation for complete categories, duplicate rows, invalid numbers, negative values and land-cover fractions exceeding the developable area.
- CSV reports now include a third `change` row.
- JSON and text reports now include impervious-area and accessibility changes.
- CMake installs the default parcel and factor data files.

## Build and run

Requirements: CMake 3.20+ and a C++17 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure
./build/urban-sim --input data/city_parcels.csv --factors data/land_use_factors.csv --format json
```

Copy `data/land_use_factors.csv`, calibrate the numbers for the intended planning context, and pass the copied file with `--factors`. The factor schema and validations are described in [README.md](https://github.com/ATULPANDEYIITR/URBAN_Urban_Development_Scenario_Simulation_System/blob/main/README.md).

## Important limitations

The included parcel dataset and default coefficients are illustrative. They are not approved local planning standards, utility tariffs, engineering norms or cost estimates. The model does not represent geometry, zoning, network topology, environmental restrictions, project phasing or statutory compliance. Validate and calibrate all assumptions against approved municipal data before using results for policy or engineering decisions.

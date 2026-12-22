# Changelog

All notable changes to URBAN are documented here.

## [1.1.0] - 2026-12-22

### Added
- External six-category land-use factor CSV configuration.
- Per-land-use population, job, green-space, impervious-area and infrastructure-cost factors.
- Per-land-use water and energy intensity factors.
- `--factors` / `-m` command-line option.
- Factor-table validation for required categories, duplicate rows, finite and non-negative coefficients, and land-cover fraction totals.
- CMake installation of default parcel and factor datasets.
- Proposed-minus-baseline change rows in CSV reports.

### Changed
- Updated JSON reports to include impervious-area and accessibility deltas.
- Updated text reports to show impervious-area and average-accessibility changes.
- Bumped application version to 1.1.0.

## [1.0.0] - 2026-12-22

### Added
- C++17 urban land-use scenario engine for current and proposed parcel uses.
- Population, job, land-cover, water, energy and infrastructure-allowance indicators.
- CSV input validation and text, JSON and CSV report formats.
- Synthetic sample city dataset and documented model assumptions.
- Unit tests and cross-platform GitHub Actions CI workflow.
- Runtime version display through `urban-sim --version`.
- Arithmetic-overflow protection for calculated scenario metrics.

### Changed
- Replaced the initialization-only C++ program with the working command-line application.
- Expanded CMake configuration with a reusable core library, CTest and install target.
- Preserved average accessibility for all positive developable-area values, including very small values.
- Updated the CI checkout action and selected a supported Intel macOS runner.

### Removed
- Removed the unused initialization-only Python entry point to keep a single supported application path.

# Changelog

All notable changes to URBAN are documented here.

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

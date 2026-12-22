# URBAN implementation plan

## Definition of done

- [x] Preserve the original repository state in a backup branch and annotated tag.
- [x] Document the project purpose, model assumptions and operational limitations.
- [x] Implement a reproducible C++17 parcel-level baseline/proposed scenario engine.
- [x] Validate CSV structure, land-use values, unique IDs and numeric bounds.
- [x] Reject numeric overflow and test very small positive developable areas.
- [x] Provide text, JSON and CSV reports with explicit units.
- [x] Add command-line help and version reporting.
- [x] Add unit tests for parsing, validation, calculations and serialization.
- [x] Configure CI on Linux, Windows and macOS.
- [x] Document clean setup, execution, tests, configuration and local installation.
- [x] Keep dependencies and credentials out of the application.
- [x] Verify clean GitHub Actions checkouts, builds, tests and sample runs on Linux, Windows and macOS.
- [x] Create annotated backup and release tags and publish the GitHub Release.

## Prioritized milestones

1. **P0 - Safety and baseline:** inspect repository state, confirm write access and preserve the starting point.
2. **P1 - Core engine:** implement parcel input, validation, baseline/proposed metrics and deterministic calculations.
3. **P2 - Usability:** add CLI options, output formats, example data and complete setup documentation.
4. **P3 - Quality gates:** add unit tests, cross-platform CI and clean build/install instructions.
5. **P4 - Release:** pass release validation on Linux and Windows, create annotated backup and release tags, and publish release notes.

## Decisions

- Keep the project centered on C++17 because the original repository is configured as a C++ project.
- Remove the unused initialization-only Python entry point rather than maintain two competing application entry points.
- Use only the C++ standard library and CMake to keep builds reproducible and avoid new service or dependency costs.
- Treat all density, demand and cost coefficients as illustrative defaults. They are documented and explicitly not represented as statutory or engineering values.
- Keep the product as a CLI; no web service or hosted deployment is justified by the original repository or its available configuration.
- A local shell clone from the execution environment could not be used because GitHub DNS resolution was unavailable. Equivalent clean checkouts, builds, tests and sample runs were completed on all three GitHub-hosted CI platforms.

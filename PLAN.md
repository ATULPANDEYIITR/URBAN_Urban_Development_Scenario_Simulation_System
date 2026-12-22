# URBAN implementation plan

## Definition of done

- [x] Preserve the original repository state in a backup ref before implementation.
- [x] Document the project purpose, model assumptions and operational limitations.
- [x] Implement a reproducible C++17 parcel-level baseline/proposed scenario engine.
- [x] Validate CSV structure, land-use values, unique IDs and numeric bounds.
- [x] Provide text, JSON and CSV reports with explicit units.
- [x] Add unit tests for parsing, validation, calculations and serialization.
- [x] Configure cross-platform CI for build and tests.
- [x] Document clean setup, execution, tests, configuration and local installation.
- [x] Keep dependencies and credentials out of the application.
- [ ] Verify the result through a fresh network clone and remote CI run.
- [ ] Create the requested annotated backup tag and a release tag.

## Prioritized milestones

1. **P0 - Safety and baseline:** inspect repository state, confirm write access, preserve the starting point and record current limitations.
2. **P1 - Core engine:** implement parcel input, validation, baseline/proposed metrics and deterministic calculations.
3. **P2 - Usability:** add CLI options, output formats, example data and complete setup documentation.
4. **P3 - Quality gates:** add unit tests, cross-platform CI and clean build/install instructions.
5. **P4 - Final verification:** clean clone, full build/test/run, successful CI, backup/release tags.

## Decisions

- Keep the project centered on C++17 because the original repository is configured as a C++ project.
- Remove the unused initialization-only Python entry point rather than maintain two competing application entry points.
- Use only the C++ standard library and CMake to keep builds reproducible and avoid new service or dependency costs.
- Treat all density, demand and cost coefficients as illustrative defaults. They are documented and explicitly not represented as statutory or engineering values.
- Keep the product as a CLI; no web service or hosted deployment is justified by the original repository or its available configuration.

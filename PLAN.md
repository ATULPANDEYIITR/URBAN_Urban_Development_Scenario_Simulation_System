# URBAN implementation plan

## Definition of done

- [x] Preserve the original repository state on the `backup-before-agent` branch.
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
- [x] Automate annotated backup/release tags and GitHub Release creation after successful release validation.
- [x] Verify fresh GitHub Actions checkouts, builds and tests on Linux and Windows.
- [ ] Confirm completion of the macOS CI job.
- [ ] Verify the annotated tags and GitHub Release have been created successfully.
- [ ] Complete a separate local network clone if GitHub DNS is available in the execution environment.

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

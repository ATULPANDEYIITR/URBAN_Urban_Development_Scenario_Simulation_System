# URBAN implementation plan

## Definition of done

- [x] Preserve the original repository state in a backup branch and annotated tag.
- [x] Implement the C++17 baseline/proposed parcel-level scenario engine.
- [x] Validate parcel CSV structure, land-use values, unique IDs and numeric bounds.
- [x] Load all six land-use model factor records from an external CSV file.
- [x] Validate model factors and reject invalid land-cover fractions and non-finite values.
- [x] Support custom population, jobs, green, impervious, cost, water and energy factors by land-use class.
- [x] Provide text, JSON and CSV reports with baseline, proposed and change results.
- [x] Reject numeric overflow and test very small positive developable areas.
- [x] Add command-line help, version reporting and custom factor-file selection.
- [x] Add unit tests for parsing, validation, calculations and serialization.
- [x] Configure CI on Linux, Windows and macOS.
- [x] Install the default parcel and model-factor CSV files with the executable.
- [x] Document clean setup, execution, tests, factor calibration and local installation.
- [ ] Run the v1.1.0 three-platform CI and release validations.
- [ ] Publish the annotated v1.1.0 tag and GitHub Release.

## Decisions

- Keep the project centered on C++17 and the standard library.
- Use CSV rather than a new JSON dependency for local factor calibration.
- Require exactly one factor row for every supported land-use category.
- Require non-negative finite densities, costs and resource intensities.
- Require green and impervious fractions to sum to no more than one.
- Preserve the existing synthetic demonstration dataset and v1.0 coefficients as the defaults.
- Keep the product as a local CLI; no hosted web service or paid dependency is justified by the repository.

# Model definition and assumptions

## Purpose

URBAN compares a parcel dataset's current land use with a proposed land-use scenario. It calculates indicative capacity, land-cover, utility-demand and infrastructure-allowance indicators. It is a screening and scenario-comparison tool, not a zoning engine, engineering model, statutory compliance check or financial appraisal.

## Parcel input fields

Each row represents one parcel:

| Field | Meaning | Validation |
|---|---|---|
| `parcel_id` | Stable parcel identifier | Required and unique |
| `area_hectares` | Gross parcel area | Finite and greater than zero |
| `current_use` | Baseline land-use class | Supported category |
| `proposed_use` | Scenario land-use class | Supported category |
| `developable_fraction` | Share of parcel area used in capacity and allowance calculations | 0 to 1 |
| `accessibility` | Relative accessibility score | 0 to 1 |

Supported land-use classes are `residential`, `commercial`, `industrial`, `green_space`, `infrastructure` and `mixed_use`.

## Configurable land-use factors

The default model factor file is `data/land_use_factors.csv`. A custom factor file can be selected with `--factors PATH`. It must define each supported land-use class exactly once and include all ten fields below.

| Field | Unit | Meaning |
|---|---|---|
| `population_per_hectare` | residents/ha | Indicative population capacity density |
| `jobs_per_hectare` | jobs/ha | Indicative employment density |
| `green_fraction` | fraction | Share of developable area counted as green space |
| `impervious_fraction` | fraction | Share of developable area counted as impervious |
| `infrastructure_cost_per_hectare_inr` | INR/ha | Indicative infrastructure allowance |
| `water_litres_per_person_day` | L/person/day | Daily water intensity per resident |
| `water_litres_per_job_day` | L/job/day | Daily water intensity per job |
| `energy_kwh_per_person_day` | kWh/person/day | Daily energy intensity per resident |
| `energy_kwh_per_job_day` | kWh/job/day | Daily energy intensity per job |

All coefficients must be finite and non-negative. Green and impervious fractions must each lie from zero to one and their sum must not exceed one. This prevents the two mutually exclusive land-cover classes from claiming more than the developable parcel area. Other surface types are not modeled explicitly.

The default factor table carries forward the v1.0 values:

| Land use | Residents/ha | Jobs/ha | Green | Impervious | Allowance/ha (INR) |
|---|---:|---:|---:|---:|---:|
| Residential | 220 | 8 | 0.18 | 0.62 | 12,000,000 |
| Commercial | 5 | 140 | 0.10 | 0.78 | 20,000,000 |
| Industrial | 2 | 55 | 0.12 | 0.70 | 25,000,000 |
| Green space | 0 | 0 | 0.88 | 0.04 | 2,500,000 |
| Infrastructure | 1 | 8 | 0.20 | 0.55 | 18,000,000 |
| Mixed use | 140 | 80 | 0.22 | 0.58 | 22,000,000 |

Default water intensities are 135 litres per person per day and 35 litres per job per day for all classes. Default energy intensities are 2.4 kWh per person per day and 7.0 kWh per job per day for all classes. The factor format allows every class to use its own calibrated rates. These values are illustrative, not statutory or municipal service standards.

## Calculation method

For each parcel:

1. Usable area = `area_hectares × developable_fraction`.
2. Accessibility multiplier = `0.80 + 0.20 × accessibility`.
3. Population capacity = `usable area × population_per_hectare × accessibility multiplier`.
4. Job capacity = `usable area × jobs_per_hectare × accessibility multiplier`.
5. Green space = `usable area × green_fraction`.
6. Impervious area = `usable area × impervious_fraction`.
7. Infrastructure allowance = `usable area × infrastructure_cost_per_hectare_inr`.
8. Water demand = `population capacity × water_litres_per_person_day + job capacity × water_litres_per_job_day`.
9. Energy demand = `population capacity × energy_kwh_per_person_day + job capacity × energy_kwh_per_job_day`.

Scenario totals are the sum of parcel-level results. Average accessibility is weighted by usable area. The change record is proposed minus baseline; positive values mean an increase in the reported metric and negative values mean a decrease.

The engine checks each multiplication and accumulation used to derive metrics. If finite inputs create a non-finite result, simulation stops with a numeric-overflow error rather than serializing invalid values. Accessibility is calculated for every strictly positive developable-area denominator, including very small positive values.

## Known limitations

- The model does not represent parcel geometry, adjacency, road networks, travel times or spatial constraints.
- It does not validate zoning, ownership, environmental restrictions, building codes or development permissions.
- Accessibility is a relative input score, not a measured travel-time or transit-access calculation.
- Demand estimates are linear and do not represent peak loads, diversity factors, leakage, industrial process demand or seasonal variation.
- The model does not receive water, sewer, energy, transport or public-service network capacities; it therefore cannot identify network overloads.
- The infrastructure allowance is not a bill of quantities and excludes land acquisition, financing, operations and lifecycle costs.
- No forecast uncertainty, demographic change, phasing or implementation schedule is modeled.
- Model coefficients require local calibration and validation before policy or engineering use.

# Model definition and assumptions

## Purpose

URBAN compares a parcel dataset's current land use with a proposed land-use scenario. It calculates indicative capacity, land-cover, utility-demand and infrastructure-allowance indicators. It is a screening and scenario-comparison tool, not a zoning engine, engineering model, statutory compliance check or financial appraisal.

## Input fields

Each CSV row represents one parcel:

| Field | Meaning | Validation |
|---|---|---|
| `parcel_id` | Stable parcel identifier | Required and unique |
| `area_hectares` | Gross parcel area | Finite and greater than zero |
| `current_use` | Baseline land-use class | Supported category |
| `proposed_use` | Scenario land-use class | Supported category |
| `developable_fraction` | Share of parcel area used in capacity and allowance calculations | 0 to 1 |
| `accessibility` | Relative accessibility score | 0 to 1 |

Supported land-use classes are `residential`, `commercial`, `industrial`, `green_space`, `infrastructure` and `mixed_use`.

## Calculation method

For each parcel, usable area is `area_hectares × developable_fraction`. Population and job capacity use the land-use density assumptions below and an accessibility multiplier of `0.80 + 0.20 × accessibility`. Green-space and impervious-area indicators use the usable area and the land-cover fractions below.

Daily water demand is estimated as `135 litres × population capacity + 35 litres × job capacity`. Daily energy demand is estimated as `2.4 kWh × population capacity + 7.0 kWh × job capacity`.

Infrastructure allowance is `usable area × indicative cost per hectare`. It represents a broad scenario-comparison allowance only. It is not a tender estimate, capital budget or lifecycle cost.

| Land use | Residents/ha | Jobs/ha | Green fraction | Impervious fraction | Allowance/ha (INR) |
|---|---:|---:|---:|---:|---:|
| Residential | 220 | 8 | 0.18 | 0.62 | 12,000,000 |
| Commercial | 5 | 140 | 0.10 | 0.78 | 20,000,000 |
| Industrial | 2 | 55 | 0.12 | 0.70 | 25,000,000 |
| Green space | 0 | 0 | 0.88 | 0.04 | 2,500,000 |
| Infrastructure | 1 | 8 | 0.20 | 0.55 | 18,000,000 |
| Mixed use | 140 | 80 | 0.22 | 0.58 | 22,000,000 |

All factors are illustrative defaults embedded in version 1.0.0. They should be replaced or calibrated with locally approved planning standards, census data, utility benchmarks, land values and engineering estimates before operational or policy use.

The engine checks each multiplication and accumulation used to derive metrics. If a finite input creates a non-finite result, the simulation stops with a numeric-overflow error rather than serializing an invalid number. Accessibility is calculated for every strictly positive developable-area denominator, not only denominators larger than machine epsilon.

## Known limitations

- The model does not represent parcel geometry, adjacency, road networks, travel times or spatial constraints.
- It does not validate zoning, ownership, environmental restrictions, building codes or development permissions.
- Accessibility is a relative input score, not a measured travel-time or transit-access calculation.
- Demand estimates are linear and do not represent peak loads, diversity factors, leakage, industrial process demand or seasonal variation.
- The model does not receive water, sewer, energy, transport or public-service network capacities; it therefore cannot identify network overloads.
- The infrastructure allowance is not a bill of quantities and excludes land acquisition, financing, operations and lifecycle costs.
- No forecast uncertainty, demographic change, phasing or implementation schedule is modeled.

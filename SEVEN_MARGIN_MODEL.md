# Seven-margin decision model (Progress Presentation 1, slides 10-12)

Educational simulation only. Synthetic runway coordinates and simple straight-line route; not aviation guidance.

For every runway, the C++ engine computes a 1-second trajectory, checks whether the runway is open and the input/trajectory are valid, then computes seven **dimensionless** margins:

1. `M_D = (D_available - D_route) / D_available`. `D_available = max(0, initial_altitude - runway_elevation - required_clearance) * ground_speed / descent_speed`. If `D_available=0`, `M_D=-1`.
2. `M_H = (arrival_altitude - required_altitude) / required_altitude`; `required_altitude = runway_elevation + required_clearance`. For a zero required altitude, use denominator 1 m.
3. `M_R = (runway_length - required_runway_length) / required_runway_length`. Required runway length = landing speed squared / (2*braking) + 150 m.
4. `M_O = (minimum actual clearance - required_clearance) / required_clearance` for each sampled obstacle/terrain region. The smallest applicable value is used. If no hazard region intersects the route, set `M_O=1` (documented neutral finite score). If required clearance is zero, denominator is 1 m.
5. `M_W = (max_crosswind - crosswind) / max_crosswind`.
6. `M_T = (max_tailwind - tailwind) / max_tailwind`. Headwind gives a positive margin greater than 1. When a wind limit is zero, score is +1 for zero actual component and -1 for a violation.
7. `M_A = (90 degrees - abs_wrapped(route_bearing - runway_heading)) / 90 degrees`. **Simplified proxy** for approach alignment, not a turn or final-approach simulation. The 90-degree tolerance is a classroom modeling assumption.

`S = min(M_D, M_H, M_R, M_O, M_W, M_T, M_A)`.

The runway is `NOT FEASIBLE` if closed, trajectory cannot be computed, or any margin is negative. Otherwise `MARGINAL` if `0 <= S < 0.15`; otherwise `FEASIBLE` if `S >= 0.15`. The selected runway maximizes `S` among both FEASIBLE and MARGINAL candidates (as in the slide's `F_i=1` condition).

## Model limitations

- Route is a straight segment toward runway threshold, with constant airspeed, glide ratio and wind.
- Heading is inferred from the route bearing; the code does not simulate banking or turn radius. `M_A` is only a geometric screening rule.
- Hazard clearance is checked at sampled 1-second positions; narrow obstacles between samples may be missed.
- The landing stopping model is idealized and ignores touchdown/flare, runway slope, friction variability and operational reserves.
- A 'MARGINAL' result is still eligible for ranking; it does not imply actual landing safety.
- Shared CSV outputs in the local Node.js bridge are not designed for concurrent users.

## Verification

Run `ctest --test-dir build --output-on-failure` and `./build/aeroglide_tests` after building. Tests cover baseline formulas, seven margins, marginal classification, alignment failure, bottleneck ranking and combined hazards.

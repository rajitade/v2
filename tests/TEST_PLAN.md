# Verification plan

1. Baseline: confirm feasible runway(s) and manually calculate 60*12/sqrt(145) = 59.79 m/s horizontal airspeed.
2. Headwind: with 40 m/s wind FROM east, ground speed toward Alpha should be about 19.79 m/s.
3. Low altitude: check arrival altitude and 50 m required clearance.
4. Closed runway: Delta must always be rejected.
5. Runway length: required = 28^2/(2*3)+150 = 280.67 m.
6. Invalid input: set glide ratio to zero and confirm nonzero exit with an error.
7. Time dependence: check trajectory.csv for decreasing altitude at successive timestamps.
8. Simultaneous hazards: inspect multiple_hazards results and explain the first failure reported.

CTest runs all five scenarios as smoke tests (they only check that the program exits normally) plus the unit tests in test_runner.cpp. Steps 1-8 above are the hand calculations that establish numerical correctness.

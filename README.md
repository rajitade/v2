# AeroGlide — Interactive Mac/Web Edition

AeroGlide is a **simplified educational C++ engine-out landing simulator**. It is not aviation guidance or certified flight software. All map positions and airport data are synthetic.

## Run in VS Code on macOS

1. Open this folder in VS Code.
2. Build: `cmake -S . -B build && cmake --build build`
3. Start the web GUI: `node server.js`
4. Visit `http://localhost:8765`.
5. Stop the server with Ctrl+C.

Requires a C++17 compiler, CMake, and Node.js. The server uses only built-in Node modules, so **no npm install** is required.

## GUI features

- **10 synchronized sliders and number inputs** for aircraft position, altitude, airspeed, glide ratio, landing speed, braking, wind speed, wind direction, and clearance.
- Scenario presets (every CSV in `scenarios/` appears automatically); run simulation; runway feasibility table; key numbers for the recommended runway.
- Animated aircraft icon on a synthetic top-down map; complete route and travelled route; runway headings, obstacles, and terrain zones.
- Play/pause, restart, speed selection, timeline scrubbing, time/altitude/position telemetry, and altitude-vs-time plot.
- All physics and feasibility calculations are executed in C++; JavaScript only visualizes returned CSV results.

## Test

`ctest --test-dir build --output-on-failure` runs 6 tests: the numerical unit tests (`tests/test_runner.cpp`: formulas, every margin, file reading, CSV output) and all five scenarios. `./build/aeroglide_tests` prints each check.

## Add your own scenario

Copy any file in `scenarios/`, change the values, and reload the page. The 11 columns are: name, x_m, y_m, altitude_m, airspeed_mps, glide_ratio, landing_speed_mps, braking_mps2, wind_speed_mps, wind_from_deg, clearance_m.

## Limitations

The model assumes a straight-line route directly toward each runway; it does **not** model turns, actual runway alignment, final approach, flare, or touchdown dynamics. Wind is treated as steady. The animation is an interpolation of C++-computed trajectory samples, not a new physics engine. If no runway is feasible, the interface displays no recommended path. Use only for educational demonstrations.

## Project structure

`include/` headers, `src/` C++ implementation (`main.cpp` plus 9 classes), `data/` runways, obstacles and terrain CSVs, `scenarios/` one scenario per CSV, `gui/` HTML/CSS/JS, `tests/` unit tests and verification plan, `results/` output CSVs (created automatically, not stored in git), `server.js` local bridge.

## AI disclosure

This project includes AI-assisted code generation and editing. Review and verify the implementation with your team and disclose assistance according to course policy.

## Update: Seven-margin model

This edition implements the seven normalized margins and bottleneck score described in Progress Presentation 1, slides 10-12. See [SEVEN_MARGIN_MODEL.md](SEVEN_MARGIN_MODEL.md) for the precise equations, zero-denominator conventions, classification thresholds, and approach-alignment limitation. The GUI results table displays all seven margins and bottleneck score.

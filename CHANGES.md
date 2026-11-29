# Changes in this version

Fixed
- MARGINAL runways shifted every CSV column (comma in the reason text). Reason text fixed and the writer now quotes fields; the server parses quoted fields.
- Fresh clone failed on first run: `results/` did not exist. The writer now creates it.
- GUI drew runways 90 degrees off. Runway 09 is now horizontal.
- "Arrival margin" card actually showed the bottleneck score. Renamed.
- Unreachable runway (headwind stronger than glide speed) showed zero margins. Now reports -1.
- CRLF (Windows) CSV files failed to load. Now accepted.
- Test summary said 20 checks while 21 ran. It now counts them.

Removed
- Unused files: data/aircraft.csv, airports.csv, weather.csv, include/Scenario.h, tests/test_*.cpp stubs, tests/test_cases.csv.
- Duplicate input rules in server.js and script.js (C++ is the only validator).
- Duplicate best-runway logic in the GUI (C++ now flags the recommended runway).
- The hard-coded scenario list in server.js and index.html.

Added
- `recommended` column in simulation_results.csv (22 -> 23 columns).
- Specific error messages (for example "glide ratio must be greater than 0").
- Preset list built from the scenarios/ folder; generated input goes to results/web_input.csv.
- "Recommended runway: key numbers" panel in the GUI.
- 10 new unit tests (31 total): file reading, CRLF, CSV output, comma-free reasons, unreachable runway.
- CMake library target shared by the program and tests; all five scenarios registered in CTest.
- One simulation at a time in the server, 413/429 responses, PORT environment variable, Windows executable name.

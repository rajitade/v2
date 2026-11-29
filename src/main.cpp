#include "SimulationController.h"
#include <iostream>
#include <string>

using namespace std;

int main(int argc, char* argv[]) {
    try {
        string root = ".";
        string scenario = "scenarios/normal_glide.csv";

        if (argc > 1) {
            root = argv[1];
        }
        if (argc > 2) {
            scenario = argv[2];
        }
        if (scenario[0] != '/') {
            scenario = root + "/" + scenario;
        }

        SimulationController application;
        int best = -1;
        vector<Result> results = application.run(root, scenario, best);

        cout << "AeroGlide results\n";
        for (const Result& result : results) {
            cout << result.airport << ' ' << result.id
                 << " | " << result.status
                 << " | " << result.reason
                 << " | altitude margin " << result.altitudeMargin
                 << " m\n";
        }

        if (best >= 0) {
            cout << "BEST: " << results[best].airport
                 << ' ' << results[best].id << '\n';
        } else {
            cout << "No feasible runway\n";
        }
        return 0;
    } catch (const exception& error) {
        cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
}

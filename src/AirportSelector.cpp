#include "AirportSelector.h"
using namespace std;

int AirportSelector::bestIndex(const vector<Result>& results) const {
    int best = -1;
    for (int i = 0; i < (int)results.size(); i++) {
        if (results[i].status != "NOT FEASIBLE" &&
            (best == -1 ||
             results[i].bottleneckScore > results[best].bottleneckScore)) {
            best = i;
        }
    }
    return best;
}

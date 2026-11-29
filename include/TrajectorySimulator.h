#pragma once
#include "GlideCalculator.h"
using namespace std;

class TrajectorySimulator {
    GlideCalculator glide;
    public: vector<FlightPoint> simulate(const Scenario& s,const Runway& r,double& speed) const;
};

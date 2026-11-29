#pragma once
#include "TrajectorySimulator.h"
using namespace std;

class LandingEvaluator {
    TrajectorySimulator trajectory;
    GlideCalculator glide;
    EnvironmentModel environment;
    public: Result evaluate(const Scenario& s,const Runway& r,const vector<Obstacle>& obstacles,const vector<Terrain>& terrain) const;
};

#pragma once
#include "SimulationTypes.h"
using namespace std;

class EnvironmentModel {
    public: double windAlong(const Environment& e,double dx,double dy) const;
    double runwayCrosswind(const Environment& e,double heading) const;
    double runwayTailwind(const Environment& e,double heading) const;
};

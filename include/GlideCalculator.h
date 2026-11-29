#pragma once
#include "AircraftModel.h"
#include "EnvironmentModel.h"
using namespace std;

class GlideCalculator {
    AircraftModel aircraft;
    EnvironmentModel environment;
    public: double groundSpeed(const Scenario& s,double dx,double dy) const;
    double descentSpeed(const Scenario& s) const;
    double requiredRunway(const Scenario& s) const;
};

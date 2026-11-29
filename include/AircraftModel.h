#pragma once
#include "SimulationTypes.h"
using namespace std;

class AircraftModel {
    public: double horizontalSpeed(const Aircraft& a) const;
    double descentSpeed(const Aircraft& a) const;
    double stoppingDistance(const Aircraft& a) const;
};

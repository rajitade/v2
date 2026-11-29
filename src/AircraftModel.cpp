#include "AircraftModel.h"
#include <cmath>
using namespace std;

double AircraftModel::horizontalSpeed(const Aircraft& a) const {
    return a.airspeed*a.glideRatio/sqrt(a.glideRatio*a.glideRatio+1);
}
double AircraftModel::descentSpeed(const Aircraft& a) const {
    return a.airspeed/sqrt(a.glideRatio*a.glideRatio+1);
}
double AircraftModel::stoppingDistance(const Aircraft& a) const {
    return a.landingSpeed*a.landingSpeed/(2*a.braking);
}

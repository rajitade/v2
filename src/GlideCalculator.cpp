#include "GlideCalculator.h"
using namespace std;

double GlideCalculator::groundSpeed(const Scenario& s,double dx,double dy) const {
    return aircraft.horizontalSpeed(s.aircraft)+environment.windAlong(s.weather,dx,dy);
}
double GlideCalculator::descentSpeed(const Scenario& s) const {
    return aircraft.descentSpeed(s.aircraft);
}
double GlideCalculator::requiredRunway(const Scenario& s) const {
    return aircraft.stoppingDistance(s.aircraft)+150;
}
// 150 m educational buffer

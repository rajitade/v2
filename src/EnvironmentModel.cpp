#include "EnvironmentModel.h"
#include <cmath>
using namespace std;

namespace {
    const double PI=3.141592653589793;
}
double EnvironmentModel::windAlong(const Environment& e,double dx,double dy) const {
    double a=(e.windFrom+180)*PI/180; // Wind FROM -> velocity TOWARD
    return e.windSpeed*(sin(a)*dx+cos(a)*dy);
}
double EnvironmentModel::runwayCrosswind(const Environment& e,double heading) const {
    return abs(e.windSpeed*sin((e.windFrom-heading)*PI/180));
}
double EnvironmentModel::runwayTailwind(const Environment& e,double heading) const {
    return -e.windSpeed*cos((e.windFrom-heading)*PI/180);
}

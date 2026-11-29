#include "TrajectorySimulator.h"
#include <cmath>
#include <stdexcept>

using namespace std;

vector<FlightPoint> TrajectorySimulator::simulate(
    const Scenario& scenario,
    const Runway& runway,
    double& groundSpeed) const {

    double dx = runway.x - scenario.aircraft.x;
    double dy = runway.y - scenario.aircraft.y;
    double distance = sqrt(dx * dx + dy * dy);

    if (distance < 1) {
        throw runtime_error("Runway cannot be at aircraft position");
    }

    // Unit vector pointing toward the runway.
    dx = dx / distance;
    dy = dy / distance;

    groundSpeed = glide.groundSpeed(scenario, dx, dy);
    if (groundSpeed <= 0.1) {
        return {};  // The aircraft cannot progress toward this runway.
    }

    double descentRate = glide.descentSpeed(scenario);
    double totalTime = distance / groundSpeed;
    if (totalTime > 7200) {
        return {};  // Reject unreasonably long simulations.
    }

    vector<FlightPoint> points;

    // Calculate a new aircraft position once every second.
    for (double time = 0; time < totalTime; time += 1.0) {
        FlightPoint point;
        point.time = time;
        point.x = scenario.aircraft.x + dx * groundSpeed * time;
        point.y = scenario.aircraft.y + dy * groundSpeed * time;
        point.altitude = scenario.aircraft.altitude - descentRate * time;
        points.push_back(point);
    }

    // Include the exact runway arrival point as the last sample.
    FlightPoint arrival;
    arrival.time = totalTime;
    arrival.x = runway.x;
    arrival.y = runway.y;
    arrival.altitude = scenario.aircraft.altitude - descentRate * totalTime;
    points.push_back(arrival);

    return points;
}

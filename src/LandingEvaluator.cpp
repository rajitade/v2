#include "LandingEvaluator.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

using namespace std;

// Educational rule: route bearing must be within 90 degrees
// of runway heading. This is NOT a real final-approach model.
const double MAX_APPROACH_ERROR = 90.0;
const double PI = 3.141592653589793;

// Denominators are protected against zero. A zero wind limit
// allows zero wind only; a positive wind violates that limit.
double normalizedLimit(double limit, double actual) {
    if (limit == 0) {
        return actual <= 0 ? 1.0 : -1.0;
    }
    return (limit - actual) / limit;
}

double headingDifference(double a, double b) {
    double difference = fmod(fabs(a - b), 360.0);
    return min(difference, 360.0 - difference);
}

Result LandingEvaluator::evaluate(
    const Scenario& s,
    const Runway& r,
    const vector<Obstacle>& obstacles,
    const vector<Terrain>& terrain
) const {
    Result out;
    out.airport = r.airport;
    out.id = r.id;
    out.status = "FEASIBLE";
    out.reason = "All seven margins passed";

    // Preserve the first failure for the result table.
    // Other margins are still computed for diagnosis.
    auto fail = [&](const string& message) {
        if (out.status != "NOT FEASIBLE") {
            out.status = "NOT FEASIBLE";
            out.reason = message;
        }
    };

    double dx = r.x - s.aircraft.x;
    double dy = r.y - s.aircraft.y;
    out.distance = sqrt(dx * dx + dy * dy);
    if (out.distance < 1.0) {
        fail("Runway at aircraft position");
        return out;
    }

    // Heading: north=0, east=90 (same convention as wind).
    double bearing = atan2(dx, dy) * 180.0 / PI;
    if (bearing < 0) {
        bearing += 360;
    }
    out.approachError = headingDifference(bearing, r.heading);
    out.alignmentScore = (MAX_APPROACH_ERROR - out.approachError)
                       / MAX_APPROACH_ERROR;

    out.path = trajectory.simulate(s, r, out.groundSpeed);
    out.crosswind = environment.runwayCrosswind(s.weather, r.heading);
    out.tailwind = environment.runwayTailwind(s.weather, r.heading);
    out.runwayMargin = r.length - glide.requiredRunway(s);

    // M_R, M_W, M_T: normalized length and wind limits.
    double requiredLength = glide.requiredRunway(s);
    out.runwayScore = out.runwayMargin / requiredLength;
    out.crosswindScore = normalizedLimit(r.maxCrosswind, out.crosswind);
    out.tailwindScore = normalizedLimit(r.maxTailwind, out.tailwind);

    if (!r.open) {
        fail("Runway closed");
    }
    if (out.path.empty()) {
        fail("No forward ground speed / trajectory unavailable");
        // The runway cannot be reached, so report that instead of zeros.
        out.distanceScore = -1.0;
        out.bottleneckScore = -1.0;
        return out;
    }

    out.flightTime = out.path.back().time;
    out.arrivalAltitude = out.path.back().altitude;
    double requiredAltitude = r.elevation + s.weather.clearance;
    out.altitudeMargin = out.arrivalAltitude - requiredAltitude;

    // M_H: normalized arrival-altitude margin.
    // For a zero required altitude, use 1 m as denominator.
    out.altitudeScore = out.altitudeMargin / max(1.0, requiredAltitude);

    // M_D: maximum straight-line ground distance before the
    // aircraft descends to required runway clearance altitude.
    double descent = glide.descentSpeed(s);
    out.availableDistance = max(0.0, s.aircraft.altitude - requiredAltitude)
                          * out.groundSpeed / descent;
    out.distanceScore = out.availableDistance > 0
        ? (out.availableDistance - out.distance) / out.availableDistance
        : -1.0;

    // M_O: minimum clearance over every sampled hazard region.
    // When the route intersects no hazard, the margin is set to
    // +1 (a neutral finite value), not infinity.
    out.obstacleScore = 1.0;
    bool intersectsHazard = false;
    for (const FlightPoint& point : out.path) {
        for (const Obstacle& o : obstacles) {
            double x = point.x - o.x;
            double y = point.y - o.y;
            if (x * x + y * y <= o.radius * o.radius) {
                double clearance = point.altitude - o.top;
                double margin = (clearance - s.weather.clearance)
                              / max(1.0, s.weather.clearance);
                out.obstacleScore = intersectsHazard
                    ? min(out.obstacleScore, margin) : margin;
                intersectsHazard = true;
            }
        }
        for (const Terrain& t : terrain) {
            double x = point.x - t.x;
            double y = point.y - t.y;
            if (x * x + y * y <= t.radius * t.radius) {
                double clearance = point.altitude - t.elevation;
                double margin = (clearance - s.weather.clearance)
                              / max(1.0, s.weather.clearance);
                out.obstacleScore = intersectsHazard
                    ? min(out.obstacleScore, margin) : margin;
                intersectsHazard = true;
            }
        }
    }

    // S_i = minimum of the seven dimensionless margins.
    double margins[7] = {
        out.distanceScore,
        out.altitudeScore,
        out.runwayScore,
        out.obstacleScore,
        out.crosswindScore,
        out.tailwindScore,
        out.alignmentScore
    };
    out.bottleneckScore = margins[0];
    for (int i = 1; i < 7; i++) {
        out.bottleneckScore = min(out.bottleneckScore, margins[i]);
    }

    // B_i prerequisites plus every numerical margin >= 0.
    if (out.distanceScore < 0) fail("Glide-distance margin failed");
    if (out.altitudeScore < 0) fail("Arrival-altitude margin failed");
    if (out.runwayScore < 0) fail("Runway-length margin failed");
    if (out.obstacleScore < 0) fail("Obstacle/terrain clearance failed");
    if (out.crosswindScore < 0) fail("Crosswind limit exceeded");
    if (out.tailwindScore < 0) fail("Tailwind limit exceeded");
    if (out.alignmentScore < 0) fail("Approach alignment failed");

    if (out.status != "NOT FEASIBLE") {
        if (out.bottleneckScore < 0.15) {
            out.status = "MARGINAL";
            out.reason = "Passed with minimum margin below 0.15";
        } else {
            out.status = "FEASIBLE";
        }
    }
    return out;
}

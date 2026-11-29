#pragma once
#include <string>
#include <vector>

using namespace std;


// A point on the horizontal map (meters).
struct Point {
    double x = 0;
    double y = 0;
};

struct Aircraft {
    double x = 0;
    double y = 0;
    double altitude = 1500;
    double airspeed = 60;
    double glideRatio = 12;
    double landingSpeed = 28;
    double braking = 3;
};

struct Environment {
    double windSpeed = 0;
    double windFrom = 0;
    double clearance = 50;
};

struct Runway {
    string airport;
    string id;
    double x = 0;
    double y = 0;
    double elevation = 0;
    double length = 1000;
    double heading = 90;
    double maxCrosswind = 15;
    double maxTailwind = 5;
    bool open = true;
};

struct Obstacle {
    double x = 0;
    double y = 0;
    double radius = 0;
    double top = 0;
};

struct Terrain {
    double x = 0;
    double y = 0;
    double radius = 0;
    double elevation = 0;
};

struct Scenario {
    Aircraft aircraft;
    Environment weather;
    string name = "custom";
};

struct FlightPoint {
    double time = 0;
    double x = 0;
    double y = 0;
    double altitude = 0;
};

struct Result {
    string airport;
    string id;
    string status;
    string reason;
    bool recommended = false;   // set by the controller for the chosen runway
    double distance = 0;
    double flightTime = 0;
    double arrivalAltitude = 0;
    double altitudeMargin = 0;
    double runwayMargin = 0;
    double crosswind = 0;
    double tailwind = 0;
    double groundSpeed = 0;
    // Seven normalized safety margins (dimensionless).
    double distanceScore = 0;
    double altitudeScore = 0;
    double runwayScore = 0;
    double obstacleScore = 0;
    double crosswindScore = 0;
    double tailwindScore = 0;
    double alignmentScore = 0;
    double bottleneckScore = 0;
    double approachError = 0;
    double availableDistance = 0;
    vector<FlightPoint> path;
};

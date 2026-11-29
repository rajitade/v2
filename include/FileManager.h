#pragma once
#include "SimulationTypes.h"
using namespace std;

class FileManager {
    public: vector<Runway> loadRunways(const string& file) const;
    vector<Obstacle> loadObstacles(const string& file) const;
    vector<Terrain> loadTerrain(const string& file) const;
    Scenario loadScenario(const string& file) const;
};

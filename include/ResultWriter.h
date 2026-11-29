#pragma once
#include "SimulationTypes.h"
using namespace std;

class ResultWriter {
    public: void writeResults(const string& file,const vector<Result>& results) const;
    void writeTrajectory(const string& file,const Result& result) const;
};

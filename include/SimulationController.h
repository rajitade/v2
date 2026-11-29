#pragma once
#include "FileManager.h"
#include "LandingEvaluator.h"
#include "AirportSelector.h"
#include "ResultWriter.h"
using namespace std;

class SimulationController {
    FileManager files;
    LandingEvaluator evaluator;
    AirportSelector selector;
    ResultWriter writer;
    public: vector<Result> run(const string& root,const string& scenarioFile,int& best) const;
};

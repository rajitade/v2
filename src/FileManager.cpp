#include "FileManager.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cmath>
using namespace std;

namespace {
    ifstream openFile(const string& name) {
        ifstream f(name);
        if (!f) throw runtime_error("Cannot open file: "+name);
        return f;
    }
    vector<string> split(const string& line) {
        vector<string> values;
        string clean = line;
        if (!clean.empty() && clean.back() == '\r') clean.pop_back();  // CRLF files
        stringstream stream(clean);
        string item;
        while(getline(stream,item,',')) values.push_back(item);
        return values;
    }
    double number(const string& s) {
        size_t used=0;
        double n=stod(s,&used);
        if(used!=s.size() || !isfinite(n)) throw runtime_error("Invalid number: "+s);
        return n;
    }
    void countFields(const vector<string>& v,int n,const string& file) {
        if((int)v.size()!=n) throw runtime_error("Incorrect CSV column count in "+file);
    }
}
vector<Runway> FileManager::loadRunways(const string& file) const {
    auto f=openFile(file);
    string line;
    getline(f,line);
    vector<Runway> list;
    while(getline(f,line)) {
        if(line.empty())continue;
        auto v=split(line);
        countFields(v,10,file);
        Runway r;
        r.airport=v[0];
        r.id=v[1];
        r.x=number(v[2]);
        r.y=number(v[3]);
        r.elevation=number(v[4]);
        r.length=number(v[5]);
        r.heading=number(v[6]);
        r.maxCrosswind=number(v[7]);
        r.maxTailwind=number(v[8]);
        r.open=(v[9]=="1");
        if(r.length<=0 || r.maxCrosswind<0 || r.maxTailwind<0 || (v[9]!="0" && v[9]!="1"))throw runtime_error("Invalid runway record");
        list.push_back(r);
    }
    return list;
}
vector<Obstacle> FileManager::loadObstacles(const string& file) const {
    auto f=openFile(file);
    string line;
    getline(f,line);
    vector<Obstacle> list;
    while(getline(f,line)) {
        if(line.empty())continue;
        auto v=split(line);
        countFields(v,4,file);
        Obstacle o;
        o.x=number(v[0]);
        o.y=number(v[1]);
        o.radius=number(v[2]);
        o.top=number(v[3]);
        if(o.radius<0)throw runtime_error("Negative obstacle radius");
        list.push_back(o);
    }
    return list;
}
vector<Terrain> FileManager::loadTerrain(const string& file) const {
    auto f=openFile(file);
    string line;
    getline(f,line);
    vector<Terrain> list;
    while(getline(f,line)) {
        if(line.empty())continue;
        auto v=split(line);
        countFields(v,4,file);
        Terrain t;
        t.x=number(v[0]);
        t.y=number(v[1]);
        t.radius=number(v[2]);
        t.elevation=number(v[3]);
        if(t.radius<0)throw runtime_error("Negative terrain radius");
        list.push_back(t);
    }
    return list;
}
Scenario FileManager::loadScenario(const string& file) const {
    auto f=openFile(file);
    string line;
    getline(f,line);
    if (!getline(f,line))throw runtime_error("Empty scenario file");
    auto v=split(line);
    countFields(v,11,file);
    Scenario s;
    s.name=v[0];
    s.aircraft.x=number(v[1]);
    s.aircraft.y=number(v[2]);
    s.aircraft.altitude=number(v[3]);
    s.aircraft.airspeed=number(v[4]);
    s.aircraft.glideRatio=number(v[5]);
    s.aircraft.landingSpeed=number(v[6]);
    s.aircraft.braking=number(v[7]);
    s.weather.windSpeed=number(v[8]);
    s.weather.windFrom=number(v[9]);
    s.weather.clearance=number(v[10]);
    if(s.aircraft.altitude<0) throw runtime_error("Invalid scenario parameters: altitude must be 0 or more");
    if(s.aircraft.airspeed<=0) throw runtime_error("Invalid scenario parameters: airspeed must be greater than 0");
    if(s.aircraft.glideRatio<=0) throw runtime_error("Invalid scenario parameters: glide ratio must be greater than 0");
    if(s.aircraft.landingSpeed<=0) throw runtime_error("Invalid scenario parameters: landing speed must be greater than 0");
    if(s.aircraft.braking<=0) throw runtime_error("Invalid scenario parameters: braking must be greater than 0");
    if(s.weather.windSpeed<0) throw runtime_error("Invalid scenario parameters: wind speed must be 0 or more");
    if(s.weather.clearance<0) throw runtime_error("Invalid scenario parameters: clearance must be 0 or more");
    return s;
}

#include "AircraftModel.h"
#include "EnvironmentModel.h"
#include "LandingEvaluator.h"
#include "AirportSelector.h"
#include <cmath>
#include <iostream>
#include "FileManager.h"
#include "ResultWriter.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
using namespace std;

int passed = 0;
void check(bool condition,const char* name) {
    if(!condition) throw runtime_error(name);
    passed++;
    cout<<"PASS: "<<name<<'\n';
}

// Writes a small text file for the file-reading tests.
void writeText(const filesystem::path& file, const string& text) {
    ofstream out(file, ios::binary);
    out << text;
}

// True if loading the scenario fails with a message containing `part`.
bool scenarioRejected(const filesystem::path& file, const string& part) {
    try {
        FileManager().loadScenario(file.string());
    } catch (const exception& e) {
        return string(e.what()).find(part) != string::npos;
    }
    return false;
}

size_t commas(const string& line) {
    size_t n = 0;
    for (char c : line) if (c == ',') n++;
    return n;
}
int main() {
    try {
        Aircraft a;
        a.airspeed=60;
        a.glideRatio=12;
        a.landingSpeed=28;
        a.braking=3;
        AircraftModel model;
        check(abs(model.horizontalSpeed(a)-60*12/sqrt(145.0))<0.00001,"horizontal airspeed formula");
        check(abs(model.stoppingDistance(a)-784.0/6)<0.00001,"stopping distance formula");
        EnvironmentModel wind;
        Environment e;
        e.windSpeed=40;
        e.windFrom=90;
        check(abs(wind.windAlong(e,1,0)+40)<0.00001,"eastbound headwind");
        Scenario s;
        s.aircraft=a;
        s.aircraft.altitude=1200;
        Runway r;
        r.airport="Test";
        r.id="09";
        r.x=6000;
        r.y=0;
        r.length=900;
        LandingEvaluator eval;
        Result baseline=eval.evaluate(s,r, {
        }
        , {
        }
        );
        check(baseline.status=="FEASIBLE","baseline feasible");
        check(baseline.path.size()>10 && baseline.path[1].altitude<baseline.path[0].altitude,"time-dependent descent");
        r.open=false;
        check(eval.evaluate(s,r, {
        }
        , {
        }
        ).status=="NOT FEASIBLE","closed runway rejected");
        r.open=true;
        s.aircraft.altitude=100;
        check(eval.evaluate(s,r, {
        }
        , {
        }
        ).status=="NOT FEASIBLE","low altitude rejected");
        s.aircraft.altitude=1200;
        r.length=100;
        check(eval.evaluate(s,r, {
        }
        , {
        }
        ).status=="NOT FEASIBLE","short runway rejected");
        r.length=900;
        Obstacle obstacle;
        obstacle.x=3000;
        obstacle.y=0;
        obstacle.radius=300;
        obstacle.top=1150;
        check(eval.evaluate(s,r, {
            obstacle
        }
        , {
        }
        ).status=="NOT FEASIBLE","obstacle rejected");
        // Seven-margin regression: baseline values and bottleneck.
        s.aircraft.altitude = 1200;
        r.length = 900;
        r.open = true;
        Result seven = eval.evaluate(s, r, {}, {});
        check(seven.distanceScore > 0, "normalized distance margin");
        check(seven.altitudeScore > 0, "normalized altitude margin");
        check(seven.runwayScore > 0, "normalized runway margin");
        check(seven.obstacleScore == 1, "no hazard neutral margin");
        check(seven.crosswindScore >= 0, "normalized crosswind margin");
        check(seven.tailwindScore >= 0, "normalized tailwind margin");
        check(seven.alignmentScore >= 0, "normalized alignment margin");
        check(seven.bottleneckScore <= seven.distanceScore,
              "bottleneck is minimum margin");

        // A runway with small positive runway margin is marginal.
        r.length = model.stoppingDistance(a) + 150 + 5;
        Result marginal = eval.evaluate(s, r, {}, {});
        check(marginal.status == "MARGINAL", "marginal classification");
        r.length = 900;

        // Approach direction opposite runway heading is rejected.
        r.heading = 270;
        check(eval.evaluate(s, r, {}, {}).status == "NOT FEASIBLE",
              "approach alignment rejection");
        r.heading = 90;

        // Selection must maximize bottleneck, not altitude margin.
        Result choiceA = seven;
        Result choiceB = seven;
        choiceA.bottleneckScore = 0.2;
        choiceA.altitudeMargin = 900;
        choiceB.bottleneckScore = 0.4;
        choiceB.altitudeMargin = 100;
        AirportSelector selector;
        check(selector.bestIndex({choiceA, choiceB}) == 1,
              "bottleneck ranking");

        // A simultaneous wind and obstacle hazard must be rejected.
        s.weather.windSpeed = 25;
        s.weather.windFrom = 0;
        Obstacle hazard;
        hazard.x = 3000;
        hazard.y = 0;
        hazard.radius = 400;
        hazard.top = 1400;
        check(eval.evaluate(s, r, {hazard}, {}).status == "NOT FEASIBLE",
              "combined wind and obstacle hazard");

        // The reason text must never contain a comma (it would shift CSV columns).
        check(marginal.reason.find(',') == string::npos, "marginal reason has no comma");

        // A headwind stronger than the glide speed: runway unreachable.
        Scenario gale = s;
        gale.aircraft.altitude = 1200;
        gale.weather.windSpeed = 70;
        gale.weather.windFrom = 90;
        Runway east; east.x = 6000; east.length = 900;
        Result stuck = eval.evaluate(gale, east, {}, {});
        check(stuck.status == "NOT FEASIBLE" && stuck.bottleneckScore < 0,
              "unreachable runway reports negative margins");

        // File reading: bad values and Windows (CRLF) line endings.
        filesystem::path tmp = filesystem::temp_directory_path() / "aeroglide_tests";
        filesystem::create_directories(tmp);
        const string head = "name,x,y,alt,v,g,land,brake,wind,from,clear\n";
        writeText(tmp / "bad_glide.csv", head + "t,0,0,1200,60,0,28,3,0,0,50\n");
        check(scenarioRejected(tmp / "bad_glide.csv", "glide ratio"), "zero glide ratio rejected");
        writeText(tmp / "bad_number.csv", head + "t,0,0,12abc,60,12,28,3,0,0,50\n");
        check(scenarioRejected(tmp / "bad_number.csv", "Invalid number"), "non-numeric value rejected");
        writeText(tmp / "short.csv", head + "t,0,0,1200\n");
        check(scenarioRejected(tmp / "short.csv", "column count"), "wrong column count rejected");
        writeText(tmp / "crlf.csv", "name,x,y,alt,v,g,land,brake,wind,from,clear\r\ncrlf,0,0,1200,60,12,28,3,0,0,50\r\n");
        Scenario crlf = FileManager().loadScenario((tmp / "crlf.csv").string());
        check(crlf.aircraft.altitude == 1200 && crlf.weather.clearance == 50, "CRLF line endings accepted");
        writeText(tmp / "runways.csv", "airport,id,x,y,e,len,hdg,xw,tw,open\nA,09,1,2,0,900,90,15,5,2\n");
        bool badRunway = false;
        try { FileManager().loadRunways((tmp / "runways.csv").string()); }
        catch (const exception&) { badRunway = true; }
        check(badRunway, "invalid open flag rejected");

        // Result file: every row has the same number of columns as the header,
        // and exactly the recommended runway is flagged.
        Result r1 = eval.evaluate(s, east, {}, {});   // feasible
        r1.airport = "Odd, \"name\"";                  // forces quoting
        Result r2 = r1; r2.airport = "B";
        r1.recommended = true;
        filesystem::path out = tmp / "nested" / "simulation_results.csv";
        ResultWriter().writeResults(out.string(), {r1, r2});   // creates nested folder
        ifstream in(out);
        string header, row1, row2;
        getline(in, header); getline(in, row1); getline(in, row2);
        check(header.find("recommended") != string::npos && row1.back() == '1' && row2.back() == '0',
              "recommended flag written");
        check(commas(row2) == commas(header), "result rows match header columns");
        check(row1.rfind("\"Odd, \"\"name\"\"\"", 0) == 0, "special characters are quoted");
        filesystem::remove_all(tmp);

        cout << "All " << passed << " checks passed.\n";
        return 0;
    }
    catch(const exception& e) {
        cerr<<"FAILED: "<<e.what()<<'\n';
        return 1;
    }
}

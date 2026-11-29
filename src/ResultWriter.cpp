#include "ResultWriter.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>

using namespace std;

namespace {
    // A field containing a comma or quote is wrapped in quotes so the
    // column count never changes.
    string field(const string& text) {
        if (text.find_first_of(",\"\n") == string::npos) {
            return text;
        }
        string quoted = "\"";
        for (char c : text) {
            if (c == '"') quoted += '"';
            quoted += c;
        }
        return quoted + "\"";
    }

    ofstream openOutput(const string& file) {
        // Create results/ on first run (it is not stored in git).
        filesystem::path parent = filesystem::path(file).parent_path();
        if (!parent.empty()) {
            filesystem::create_directories(parent);
        }
        ofstream output(file);
        if (!output) {
            throw runtime_error("Cannot write " + file);
        }
        return output;
    }
}

void ResultWriter::writeResults(const string& file,
                                const vector<Result>& results) const {
    ofstream output = openOutput(file);

    output << "airport,runway,status,reason,distance_m,time_s,"
           << "arrival_altitude_m,altitude_margin_m,runway_margin_m,"
           << "crosswind_mps,tailwind_mps,ground_speed_mps,available_distance_m,"
           << "margin_distance,margin_altitude,margin_runway,margin_obstacle,"
           << "margin_crosswind,margin_tailwind,margin_alignment,"
           << "approach_error_deg,bottleneck_score,recommended\n";

    for (const Result& result : results) {
        output << field(result.airport) << ','
               << field(result.id) << ','
               << field(result.status) << ','
               << field(result.reason) << ','
               << result.distance << ','
               << result.flightTime << ','
               << result.arrivalAltitude << ','
               << result.altitudeMargin << ','
               << result.runwayMargin << ','
               << result.crosswind << ','
               << result.tailwind << ','
               << result.groundSpeed << ','
               << result.availableDistance << ','
               << result.distanceScore << ','
               << result.altitudeScore << ','
               << result.runwayScore << ','
               << result.obstacleScore << ','
               << result.crosswindScore << ','
               << result.tailwindScore << ','
               << result.alignmentScore << ','
               << result.approachError << ','
               << result.bottleneckScore << ','
               << (result.recommended ? 1 : 0) << '\n';
    }
}

void ResultWriter::writeTrajectory(const string& file,
                                   const Result& result) const {
    ofstream output = openOutput(file);

    output << "time_s,x_m,y_m,altitude_m\n";
    for (const FlightPoint& point : result.path) {
        output << point.time << ','
               << point.x << ','
               << point.y << ','
               << point.altitude << '\n';
    }
}

#include "model.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void verify(bool ok, const char* description) {
    if (!ok) {
        throw std::runtime_error(description);
    }
    std::cout << "PASS " << description << '\n';
}

bool near(double a, double b, double tolerance = 1e-10) {
    return std::abs(a - b) <= tolerance;
}

void testTraces() {
    bh::Params p;
    p.mass = 0.0;
    const auto straight = bh::trace(p, 5.0);
    bool line = straight.outcome == bh::Outcome::escaped;
    for (const auto& point : straight.points) {
        line = line && near(point.y, 5.0) && near(point.z, 0.0);
    }
    verify(line, "M=0, b=5 straight escape");

    p.mass = 1.0;
    verify(bh::trace(p, 0.0).outcome == bh::Outcome::captured, "M=1, b=0 capture");
    verify(bh::trace(p, 5.0, 1).outcome == bh::Outcome::unresolved, "one-step limit");

    const auto plus = bh::trace(p, 10.0);
    const auto minus = bh::trace(p, -10.0);
    verify(plus.outcome == bh::Outcome::escaped && minus.outcome == bh::Outcome::escaped,
        "b=+/-10 escape");
    verify(near(plus.direction.x, minus.direction.x) && near(plus.direction.y, -minus.direction.y),
        "b=+/-10 mirror directions");
    verify(near(bh::length(plus.direction), 1.0, 1e-12), "unit direction");

    p.brightness = 4.0;
    const auto brighter = bh::trace(p, 10.0);
    verify(brighter.points.size() == plus.points.size() && brighter.outcome == plus.outcome
        && near(bh::exitAngle(brighter), bh::exitAngle(plus)), "brightness does not change trajectory");

    double angles[3]{};
    const double steps[]{0.16, 0.08, 0.04};
    for (int i = 0; i < 3; ++i) {
        p.step = steps[i];
        const auto ray = bh::trace(p, 10.0);
        angles[i] = bh::exitAngle(ray);
        std::cout.precision(12);
        std::cout << "  m=1 b=10 step=" << p.step << " angle_rad=" << angles[i]
            << " points=" << ray.points.size() << " result=" << bh::outcomeName(ray.outcome) << '\n';
    }
    verify(std::abs(angles[1] - angles[2]) < std::abs(angles[0] - angles[2]),
        "0.08 approaches 0.04 more closely than 0.16");

    verify(bh::crossesCaptureBoundary({-3, 0, 0}, {3, 0, 0}, 2.0), "segment crossing");
    verify(!bh::crossesCaptureBoundary({-3, 3, 0}, {3, 3, 0}, 2.0), "segment miss");
    verify(!bh::crossesCaptureBoundary({3, 0, 0}, {3, 0, 0}, 2.0), "zero-length segment");
    verify(!bh::crossesCaptureBoundary({-3, 0, 0}, {3, 0, 0}, 0.0), "zero capture radius");
}

void testFiles() {
    const std::string good = "model-test-good.txt";
    const std::string bad = "model-test-bad.txt";
    const std::string csv = "model-test-trajectory.csv";
    const bh::Params original{1.5, -7.0, 7.0, 15.0, 2.4, 0.4, 0.16};
    bh::Params actual;
    verify(bh::saveParams(good, original) && bh::loadParams(good, actual) && actual == original,
        "BH1 round trip, all seven fields");
    for (const char* text : {"BH1 2 3 6 15 2 0.5", "BH0 2 3 6 15 2 0.5 0.08",
        "BH1 2 3 6 15 2 0.5 0.08 extra", "BH1 nan 3 6 15 2 0.5 0.08"}) {
        {
            std::ofstream out(bad);
            out << text << '\n';
        }
        verify(!bh::loadParams(bad, actual) && actual == original, "invalid file keeps old parameters");
    }
    bh::Params zero;
    zero.mass = 0.0;
    verify(bh::exportTrace(csv, bh::trace(zero, 5.0)), "CSV export");
    std::ifstream coordinates(csv);
    std::string header;
    std::string first;
    std::getline(coordinates, header);
    std::getline(coordinates, first);
    verify(header == "x,y,z" && first == "-30,5,0", "CSV columns and first point");
    coordinates.close();
    std::remove(good.c_str());
    std::remove(bad.c_str());
    std::remove(csv.c_str());
}

} // namespace

int main() {
    try {
        testTraces();
        testFiles();
        verify(bh::toChannel(0.0) == 0 && bh::toChannel(1.0) == 207
            && bh::toChannel(10.0) == 254, "display tone mapping");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}

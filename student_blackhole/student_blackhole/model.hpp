#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace bh {

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct Params {
    double mass = 1.0;
    double impact = 5.0;
    double inner = 6.0;
    double outer = 14.0;
    double brightness = 1.8;
    double tilt = 0.22;
    double step = 0.08;
};

enum class Outcome { captured, escaped, unresolved };

struct Trace {
    std::vector<Vec3> points;
    Vec3 direction;
    Outcome outcome = Outcome::unresolved;
};

struct Light {
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
};

bool operator==(const Params& a, const Params& b);
Vec3 operator+(Vec3 a, Vec3 b);
Vec3 operator-(Vec3 a, Vec3 b);
Vec3 operator*(Vec3 v, double k);
double length(Vec3 v);
double captureRadius(const Params& p);
void constrain(Params& p);
bool crossesCaptureBoundary(Vec3 from, Vec3 to, double radius);
Trace trace(const Params& p, double impact, int maxSteps = 12000);
double exitAngle(const Trace& ray);
const char* outcomeName(Outcome outcome);
Light pixelLight(double u, double v, const Params& p, bool bending);
unsigned char toChannel(double linear);
bool saveParams(const std::string& path, const Params& p);
bool loadParams(const std::string& path, Params& p);
bool exportTrace(const std::string& path, const Trace& ray);

} // namespace bh

#include "model.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <tuple>

namespace bh {

namespace {

struct Ray {
    Vec3 position;
    Vec3 direction;
};

double dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unit(Vec3 v) {
    const double size = length(v);
    return size > 1e-12 ? v * (1.0 / size) : Vec3{1.0, 0.0, 0.0};
}

Vec3 bend(Vec3 p, Vec3 n, double mass) {
    const double radius = length(p);
    if (mass == 0.0 || radius < 1e-9) {
        return {};
    }
    return (p - n * dot(p, n)) * (-2.0 * mass / (radius * radius * radius));
}

// 用半步位置和方向估计整步偏折。
void advance(Ray& ray, double mass, double step) {
    const Vec3 middle = ray.position + ray.direction * (step * 0.5);
    const Vec3 heading = unit(ray.direction + bend(ray.position, ray.direction, mass) * (step * 0.5));
    ray.direction = unit(ray.direction + bend(middle, heading, mass) * step);
    ray.position = ray.position + heading * step;
}

bool movingOutward(const Ray& ray) {
    return length(ray.position) > 65.0 && dot(ray.position, ray.direction) > 0.0;
}

Light diskLight(Vec3 hit, double radius, const Params& p) {
    const double phase = std::atan2(hit.z, hit.x);
    const double bands = 0.72 + 0.28 * std::sin(5.0 * radius + 3.0 * phase);
    const double glow = std::pow(p.inner / radius, 1.7);
    const double asymmetry = 0.7 + 0.3 * hit.x / radius;
    const double value = p.brightness * bands * glow * asymmetry;
    return {value, value * (0.34 + 0.55 * glow), value * (0.1 + 0.2 * glow)};
}

Light sky(Vec3 direction) {
    const double offset = (direction.y + 0.18 * direction.x) * 12.0;
    const double band = std::exp(-offset * offset);
    const double wave = 0.5 + 0.5 * std::sin(27.0 * direction.x + 13.0 * direction.z);
    const double seed = std::sin(std::floor(600.0 * direction.x) * 127.1
        + std::floor(600.0 * direction.y) * 311.7 + 0.01 * direction.z) * 43758.5453;
    const double star = seed - std::floor(seed) > 0.9985 ? 0.6 : 0.0;
    return {0.008 + 0.028 * band * wave + star, 0.012 + 0.023 * band + star,
        0.027 + 0.055 * band + star};
}

bool finite(const Params& p) {
    const std::array<double, 7> fields{p.mass, p.impact, p.inner, p.outer,
        p.brightness, p.tilt, p.step};
    return std::all_of(fields.begin(), fields.end(), [](double value) {
        return std::isfinite(value);
    });
}

} // namespace

bool operator==(const Params& a, const Params& b) {
    return std::tie(a.mass, a.impact, a.inner, a.outer, a.brightness, a.tilt, a.step)
        == std::tie(b.mass, b.impact, b.inner, b.outer, b.brightness, b.tilt, b.step);
}

Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator*(Vec3 v, double k) { return {v.x * k, v.y * k, v.z * k}; }

double length(Vec3 v) { return std::sqrt(dot(v, v)); }
double captureRadius(const Params& p) { return 2.0 * p.mass; }

void constrain(Params& p) {
    if (!finite(p)) {
        p = Params{};
    }
    p.mass = std::clamp(p.mass, 0.0, 2.5);
    p.impact = std::clamp(p.impact, -15.0, 15.0);
    p.inner = std::clamp(p.inner, captureRadius(p) + 0.5, 18.0);
    p.outer = std::clamp(p.outer, p.inner + 0.5, 24.0);
    p.brightness = std::clamp(p.brightness, 0.1, 5.0);
    p.tilt = std::clamp(p.tilt, 0.06, 1.2);
    p.step = std::clamp(p.step, 0.01, 0.3);
}

bool crossesCaptureBoundary(Vec3 from, Vec3 to, double radius) {
    if (radius <= 0.0) {
        return false;
    }
    const Vec3 segment = to - from;
    const double sizeSquared = dot(segment, segment);
    const double t = sizeSquared > 1e-20
        ? std::clamp(-dot(from, segment) / sizeSquared, 0.0, 1.0) : 0.0;
    const Vec3 closest = from + segment * t;
    return dot(closest, closest) <= radius * radius;
}

Trace trace(const Params& p, double impact, int maxSteps) {
    Ray ray{{-30.0, impact, 0.0}, {1.0, 0.0, 0.0}};
    Trace result;
    result.points.push_back(ray.position);

    for (int step = 0; step < maxSteps; ++step) {
        const Vec3 previous = ray.position;
        advance(ray, p.mass, p.step);
        result.points.push_back(ray.position);

        if (crossesCaptureBoundary(previous, ray.position, captureRadius(p))) {
            result.outcome = Outcome::captured;
            break;
        }
        if (movingOutward(ray)) {
            result.outcome = Outcome::escaped;
            break;
        }
    }
    result.direction = ray.direction;
    return result;
}

double exitAngle(const Trace& ray) {
    return std::atan2(ray.direction.y, ray.direction.x);
}

const char* outcomeName(Outcome outcome) {
    switch (outcome) {
    case Outcome::captured: return "Captured";
    case Outcome::escaped: return "Escaped";
    case Outcome::unresolved: return "Step limit";
    }
    return "Unknown";
}

Light pixelLight(double u, double v, const Params& p, bool bending) {
    const double sinTilt = std::sin(p.tilt);
    const double cosTilt = std::cos(p.tilt);
    const Vec3 eye{0.0, 40.0 * sinTilt, 40.0 * cosTilt};
    const Vec3 forward = unit(eye * -1.0);
    const Vec3 up{0.0, cosTilt, -sinTilt};
    Ray ray{eye, unit(forward + Vec3{u, 0.0, 0.0} + up * v)};
    const double bendMass = bending ? p.mass : 0.0;
    const double boundary = captureRadius(p);

    for (int step = 0; step < 1400; ++step) {
        const Vec3 previous = ray.position;
        const double distance = std::clamp(length(previous) * 0.018, 0.045, 0.65);
        advance(ray, bendMass, distance);

        // 薄盘交点按该小段轨迹线性插值。
        if ((previous.y > 0.0 && ray.position.y <= 0.0)
            || (previous.y < 0.0 && ray.position.y >= 0.0)) {
            const double t = previous.y / (previous.y - ray.position.y);
            const Vec3 hit = previous + (ray.position - previous) * t;
            const double radius = std::hypot(hit.x, hit.z);
            if (radius >= p.inner && radius <= p.outer) {
                return diskLight(hit, radius, p);
            }
        }
        if (crossesCaptureBoundary(previous, ray.position, boundary)) {
            return {};
        }
        if (movingOutward(ray)) {
            return sky(ray.direction);
        }
    }
    return {};
}

unsigned char toChannel(double linear) {
    const double mapped = 1.0 - std::exp(-std::max(0.0, linear));
    return static_cast<unsigned char>(255.0 * std::pow(mapped, 1.0 / 2.2));
}

bool saveParams(const std::string& path, const Params& p) {
    std::ofstream out(path);
    out.imbue(std::locale::classic());
    out << std::setprecision(std::numeric_limits<double>::max_digits10)
        << "BH1 " << p.mass << ' ' << p.impact << ' ' << p.inner << ' ' << p.outer
        << ' ' << p.brightness << ' ' << p.tilt << ' ' << p.step << '\n';
    out.close();
    return static_cast<bool>(out);
}

bool loadParams(const std::string& path, Params& p) {
    std::ifstream in(path);
    in.imbue(std::locale::classic());

    // 全部字段通过校验后，才更新现场参数。
    Params loaded;
    std::string version;
    std::string trailing;
    if (!(in >> version >> loaded.mass >> loaded.impact >> loaded.inner >> loaded.outer
        >> loaded.brightness >> loaded.tilt >> loaded.step)
        || version != "BH1" || (in >> trailing) || in.bad() || !finite(loaded)) {
        return false;
    }
    constrain(loaded);
    p = loaded;
    return true;
}

bool exportTrace(const std::string& path, const Trace& ray) {
    std::ofstream out(path);
    out.imbue(std::locale::classic());
    out << "x,y,z\n" << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (const Vec3& point : ray.points) {
        out << point.x << ',' << point.y << ',' << point.z << '\n';
    }
    out.close();
    return static_cast<bool>(out);
}

} // namespace bh

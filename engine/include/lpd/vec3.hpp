#pragma once

#include <cmath>

namespace lpd {

// A 3D vector: a position in metres or a velocity in metres per second.
// World axes: x = right, y = away from the camera, z = up.
struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    constexpr Vec3& operator+=(const Vec3& other) {
        x += other.x;
        y += other.y;
        z += other.z;
        return *this;
    }
    constexpr Vec3& operator-=(const Vec3& other) {
        x -= other.x;
        y -= other.y;
        z -= other.z;
        return *this;
    }
    constexpr Vec3& operator*=(double factor) {
        x *= factor;
        y *= factor;
        z *= factor;
        return *this;
    }

    bool operator==(const Vec3&) const = default;
};

constexpr Vec3 operator+(Vec3 a, const Vec3& b) { return a += b; }
constexpr Vec3 operator-(Vec3 a, const Vec3& b) { return a -= b; }
constexpr Vec3 operator*(Vec3 v, double factor) { return v *= factor; }
constexpr Vec3 operator*(double factor, Vec3 v) { return v *= factor; }
constexpr Vec3 operator/(Vec3 v, double divisor) { return v *= 1.0 / divisor; }

constexpr double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline double length(const Vec3& v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }

// Same direction as v, but never longer than max_length.
inline Vec3 clamp_length(const Vec3& v, double max_length) {
    const double len = length(v);
    return len > max_length ? v * (max_length / len) : v;
}

}  // namespace lpd

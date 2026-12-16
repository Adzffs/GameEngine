#pragma once

#include <cmath>
#include <optional>

namespace preview
{
constexpr float pi = 3.14159265f;
constexpr float degree = pi / 180;

struct Vec
{
    float x{}, y{}, z{};
    Vec operator+(Vec v) const { return {x + v.x, y + v.y, z + v.z}; }
    Vec operator-(Vec v) const { return {x - v.x, y - v.y, z - v.z}; }
    Vec operator*(float s) const { return {x * s, y * s, z * s}; }
    float dot(Vec v) const { return x * v.x + y * v.y + z * v.z; }
    Vec cross(Vec v) const { return {y*v.z - z*v.y, z*v.x - x*v.z, x*v.y - y*v.x}; }
    float length() const { return std::sqrt(dot(*this)); }
    Vec unit() const { return *this * (1.f / (length() + 1e-9f)); }
};

inline Vec center(int x, int y) { return {x + .5f, 0, y + .5f}; }

struct Ray
{
    Vec origin, direction;
    Vec at(float t) const { return origin + direction * t; }
};

// Same basis as Scene.hlsl. Pointers are normalized using logical window
// dimensions, projection uses the drawable's pixel aspect ratio.
struct View
{
    Vec eye, right, up, forward;
    float halfWidth, halfHeight;
    static constexpr float nearZ = .08f, farZ = 100;
    Ray ray(float u, float v) const;
    std::optional<Vec> project(Vec world) const;
    std::optional<Vec> ground(float u, float v, int width, int height) const;
};

struct Camera
{
    Vec focus{};
    float yaw = 0, pitch = 32 * degree, distance = 10;
    bool following = true;
    void orbit(float horizontal, float vertical);
    void zoom(float steps);
    void pan(float dx, float dz, float dt, int width, int height);
    void follow(Vec point, float dt);
    View view(float aspect) const;
};
}

#include "Camera.h"
#include <algorithm>

namespace preview
{
Ray View::ray(float u, float v) const
{
    return {eye, forward + right * ((2*u-1)*halfWidth) + up * ((1-2*v)*halfHeight)};
}

std::optional<Vec> View::project(Vec world) const
{
    const Vec delta = world - eye;
    const float depth = forward.dot(delta);
    if (depth < nearZ || depth > farZ) return {};
    return Vec{.5f + .5f * right.dot(delta) / (halfWidth * depth),
               .5f - .5f * up.dot(delta) / (halfHeight * depth), depth};
}

std::optional<Vec> View::ground(float u, float v, int width, int height) const
{
    if (u < 0 || u >= 1 || v < 0 || v >= 1) return {};
    const Ray line = ray(u, v);
    if (line.direction.y >= -1e-6f) return {};
    const float t = -eye.y / line.direction.y;
    const Vec point = line.at(t);
    if (t < nearZ || t > farZ || point.x < 0 || point.z < 0 ||
        point.x >= width || point.z >= height) return {};
    return point;
}

void Camera::orbit(float horizontal, float vertical)
{
    yaw = std::remainder(yaw + horizontal, 2 * pi);
    pitch = std::clamp(pitch + vertical, 16 * degree, 77 * degree);
}

void Camera::zoom(float steps)
{
    distance = std::clamp(distance * std::exp(-.13f * steps), 3.4f, 30.f);
}

void Camera::pan(float dx, float dz, float dt, int width, int height)
{
    if (!dx && !dz) return;
    following = false;
    const Vec right{std::cos(yaw), 0, std::sin(yaw)};
    const Vec front{right.z, 0, -right.x};
    focus = focus + (right * dx + front * dz).unit() * (dt * distance * .92f);
    focus.x = std::clamp(focus.x, .5f, width - .5f);
    focus.z = std::clamp(focus.z, .5f, height - .5f);
}

void Camera::follow(Vec point, float dt)
{
    if (following) focus = focus + (point - focus) * (1 - std::exp(-10 * dt));
}

View Camera::view(float aspect) const
{
    const Vec right{std::cos(yaw), 0, std::sin(yaw)};
    const Vec forward{right.z * std::cos(pitch), -std::sin(pitch), -right.x * std::cos(pitch)};
    const Vec up = right.cross(forward);
    constexpr float tangent = .445229f; // 48 degree vertical field of view
    return {focus + Vec{0, .83f + std::min(.72f, distance*.052f), 0} - forward * distance, right, up, forward,
            tangent * aspect, tangent};
}
}

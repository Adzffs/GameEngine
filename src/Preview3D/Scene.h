#pragma once

#include "Camera.h"
#include "Content/Export/StarterWorldSnapshot.h"
#include "Pathfinding/Pathfinder.h"
#include "World/Map.h"
#include <string>
#include <vector>

namespace preview
{
using StarterWorldExport::Snapshot;
using StarterWorldExport::Placement;

struct Vertex
{
    Vec pos, normal, tint;
    float material;
};
using Mesh = std::vector<Vertex>;

inline Vec rgb(unsigned c)
{
    return Vec{float(c >> 16), float((c >> 8) & 255), float(c & 255)} * (1.f/255);
}

enum class Kind { Ground, Building, Door, Resource, Station, Actor, Creature };

struct Target
{
    Kind kind;
    int x, y;
    std::string id;
};

struct Batch
{
    unsigned first, count;
    Vec low, high;
    Target target;
    bool cutaway;
    bool visible = true;
};

struct Scene
{
    Mesh mesh;
    std::vector<Batch> batches;
    const Snapshot &district;
    explicit Scene(const Snapshot &snapshot);
    void updateVisibility(const Camera &camera, Vec traveller);
    std::optional<Target> pick(const View &view, float u, float v) const;
};

// A disposable preview cursor. Uses the real pathfinder and runtime map,
// never opens a profile or sends a game command.
struct Traveller
{
    Vec position{};
    float yaw = pi, stride = 0;
    std::vector<PathStep> path;
    bool moveTo(Map &map, const Target &target);
    void advance(float dt);
};

void environment(Mesh &mesh, const Snapshot &map);
void house(Mesh &mesh, const Building &building, bool upper);
void prop(Mesh &mesh, const Placement &item, bool crown);
void character(Mesh &mesh, Vec p, float angle, float step, unsigned shirt, int style);
void marker(Mesh &mesh, Vec p, unsigned color);
}

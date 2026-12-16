#include "Scene.h"
#include <algorithm>

namespace preview
{
namespace
{
// Slab test doubles as the broad phase for precise triangle picking.
bool intersects(const Batch &b, const Ray &line, float end)
{
    float start = View::nearZ;
    auto axis = [&](float origin, float direction, float lo, float hi)
    {
        if (std::abs(direction) < 1e-6f) return origin >= lo && origin <= hi;
        float a = (lo-origin)/direction, c = (hi-origin)/direction;
        start = std::max(start, std::min(a,c));
        end = std::min(end, std::max(a,c));
        return start <= end;
    };
    return axis(line.origin.x, line.direction.x, b.low.x, b.high.x) &&
           axis(line.origin.y, line.direction.y, b.low.y, b.high.y) &&
           axis(line.origin.z, line.direction.z, b.low.z, b.high.z);
}

float hit(const Ray &line, Vec a, Vec b, Vec c)
{
    Vec e = b-a, f = c-a, h = line.direction.cross(f);
    float det = e.dot(h);
    if (std::abs(det) < 1e-7f) return View::farZ;
    Vec d = line.origin-a, q = d.cross(e);
    float u = d.dot(h)/det, v = line.direction.dot(q)/det;
    if (u < 0 || v < 0 || u+v > 1) return View::farZ;
    return f.dot(q)/det;
}
}

static void addBatch(const Mesh &mesh, std::vector<Batch> &batches, unsigned first,
                     Target target, bool cutaway)
{
    if (first == mesh.size()) return;
    Vec lo = mesh[first].pos, hi = lo;
    for (auto i = first; i < mesh.size(); ++i)
    {
        Vec p = mesh[i].pos;
        lo = {std::min(lo.x,p.x), std::min(lo.y,p.y), std::min(lo.z,p.z)};
        hi = {std::max(hi.x,p.x), std::max(hi.y,p.y), std::max(hi.z,p.z)};
    }
    batches.push_back({first, unsigned(mesh.size()-first), lo, hi, target, cutaway});
}

void Scene::finishActor(unsigned first, Target target)
{
    addBatch(moving,movingBatches,first,target,false);
}

Scene::Scene(const Snapshot &snapshot, bool live) : district(snapshot)
{
    mesh.reserve(1200000);
    unsigned first = 0;
    auto finish = [&](Target target, bool cutaway = false)
    {
        addBatch(mesh,batches,first,target,cutaway);
        first = unsigned(mesh.size());
    };
    environment(mesh, district);
    finish({Kind::Ground, 0, 0, {}});
    for (const auto &b : district.buildings)
    {
        for (bool upper : {false,true})
        {
            house(mesh,b,upper);
            finish({Kind::Building,b.x,b.y,b.id},upper);
        }
    }
    using enum StarterWorldExport::PlacementKind;
    for (const auto &item : district.placements)
    {
        if (live && (item.kind == NpcSpawn || item.kind == MonsterSpawn)) continue;
        const auto kind = item.kind == Resource ? Kind::Resource :
            item.kind == Station ? Kind::Station : item.kind == NpcSpawn ? Kind::Actor : Kind::Creature;
        Target target{kind, item.position.GetX(), item.position.GetY(), item.id};
        prop(mesh,item,false);
        finish(target);
        if (item.definitionId.ends_with("_tree"))
        {
            prop(mesh,item,true);
            finish(target,true);
        }
    }
}

void Scene::updateVisibility(const Camera &camera, Vec traveller)
{
    const auto eye = camera.view(1).eye;
    auto obscures = [&](const Batch &b, Vec target)
    {
        target.y += .85f;
        return intersects(b, {eye, target-eye}, 1.f);
    };
    for (auto &b : batches)
    {
        b.visible = !b.cutaway || (!obscures(b,camera.focus) &&
                    ((traveller-camera.focus).length() > 12 || !obscures(b,traveller)));
    }
}

std::optional<Target> Scene::pick(const View &view, float u, float v) const
{
    if (u < 0 || u >= 1 || v < 0 || v >= 1) return {};
    auto line = view.ray(u,v);
    auto point = view.ground(u,v,district.width,district.height);
    float nearest = point ? -line.origin.y/line.direction.y : View::farZ;
    std::optional<Target> result;
    if (point)
    {
        int x = int(point->x), y = int(point->z);
        result = Target{Kind::Ground,x,y,{}};
        for (const auto &b : district.buildings)
            if (b.IsDoor(x,y)) result = Target{Kind::Door,x,y,b.id};
    }
    auto test = [&](const Mesh &vertices, const std::vector<Batch> &objects)
    {
        for (const auto &b : objects)
        {
            if (!b.visible || b.target.kind == Kind::Ground || !intersects(b,line,nearest)) continue;
            for (unsigned i = b.first; i < b.first + b.count; i+=3)
            {
                float t = hit(line,vertices[i].pos,vertices[i+1].pos,vertices[i+2].pos);
                if (t >= View::nearZ && t < nearest)
                {
                    nearest = t;
                    result = b.target;
                }
            }
        }
    };
    test(mesh,batches);
    test(moving,movingBatches);
    return result;
}

bool Traveller::moveTo(Map &map, const Target &target)
{
    if ((target.kind != Kind::Ground && target.kind != Kind::Door) ||
        !map.IsValidPosition(target.x,target.y)) return false;
    int x = int(position.x), y = int(position.z);
    auto steps = Pathfinder().FindPath(map,x,y,target.x,target.y);
    if ((x != target.x || y != target.y) &&
        (steps.empty() || steps.back().x != target.x || steps.back().y != target.y)) return false;
    std::reverse(steps.begin(),steps.end());
    if ((position-center(x,y)).length() > .001f) steps.push_back({x,y});
    path = std::move(steps);
    return true;
}

void Traveller::advance(float dt)
{
    float remaining = dt * 3.8f;
    while (!path.empty() && remaining > 0)
    {
        auto [x,y] = path.back();
        Vec diff = center(x,y) - position;
        float distance = diff.length();
        float step = std::min(remaining,distance);
        if (distance > .001f) yaw = std::atan2(diff.x,diff.z);
        position = position + diff.unit() * step;
        stride += step * 5;
        remaining -= step;
        if (distance <= step) path.pop_back();
    }
    if (path.empty()) stride = 0;
}
}

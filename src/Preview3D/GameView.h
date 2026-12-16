#pragma once

#include "Graphics/Graphics.h"
#include "Renderer.h"
#include <map>

namespace preview
{
class GameView final : public Graphics::WorldView
{
    using Hit = Graphics::WorldHit;
    using Hover = Graphics::WorldHoverTarget;
    using Frame = Graphics::WorldFrame;
    Snapshot district;
    Scene scene;
    Renderer gpu;
    std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)> background{nullptr,SDL_DestroyTexture};
    Camera camera;
    View rendered{};
    bool ready = false, night = false;
    Vec previous{};
    float stride = 0, facing = pi/2, markerTime = 0;
    Vec destination{};
    std::map<std::pair<int,int>,Hover> objects;
    std::map<int,Hover> actors, loot;
    struct Motion
    {
        Vec pos;
        float heading = 0;
    };
    std::map<int, Motion> tracks;

    void updateModels(const Frame &frame, Vec player);
    void labels(SDL_Renderer *renderer, const Frame &frame, const std::optional<Hit> &hover);
public:
    explicit GameView(Snapshot snapshot);
    void Initialize(SDL_Renderer *renderer) override;
    void Draw(SDL_Renderer *renderer, const Frame &frame) override;
    std::optional<Hit> Pick(float x,float y) const override;
    void Orbit(float dx, float dy) override { camera.orbit(-dx*.006f,dy*.006f); }
    void Zoom(float steps) override { camera.zoom(steps); }
    void Key(SDL_Scancode code) override;
    void Follow(int x,int y) override;
    std::optional<Vec> project(Vec position) const { return rendered.project(position); }
};
}

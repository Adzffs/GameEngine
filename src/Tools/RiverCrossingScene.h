#pragma once

#include <SDL3/SDL.h>
#include <memory>

// One cached 320 x 180 pixel panorama. Only the water and fireflies change per frame.
class RiverCrossingScene
{
public:
    explicit RiverCrossingScene(SDL_Renderer *renderer);
    void Draw(SDL_Renderer *renderer, Uint64 now) const;
private:
    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> texture{nullptr, SDL_DestroyTexture};
};

#pragma once

#include "Scene.h"
#include <SDL3/SDL.h>

namespace preview
{
class Renderer
{
    SDL_Window *window{};
    SDL_GPUDevice *device{};
    bool borrowed = false;
    SDL_GPUGraphicsPipeline *mainPipeline{}, *shadowPipeline{};
    SDL_GPUTexture *depth{}, *shadow{}, *capture{}, *multisample{};
    SDL_GPUTextureFormat colorFormat{};
    SDL_GPUSampleCount samples = SDL_GPU_SAMPLECOUNT_1;
    SDL_GPUSampler *sampler{};
    SDL_GPUBuffer *terrain{}, *actors{};
    SDL_GPUTransferBuffer *upload{}, *download{};
    unsigned width{}, height{};
    static constexpr unsigned dynamicCapacity = 128000 * sizeof(Vertex);

    SDL_GPUTexture *texture(unsigned w, unsigned h, SDL_GPUTextureFormat format, SDL_GPUTextureUsageFlags usage,
                            SDL_GPUSampleCount count = SDL_GPU_SAMPLECOUNT_1);
    SDL_GPUGraphicsPipeline *pipeline(SDL_GPUTextureFormat format, bool shadowPass);
    void copy(SDL_GPUCommandBuffer *cmd, SDL_GPUBuffer *dest, SDL_GPUTransferBuffer *src, const Mesh &mesh);
    void save(const char *filename);
public:
    Renderer() = default;
    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;
    ~Renderer();
    void open(SDL_Window *native, const Scene &scene, SDL_GPUDevice *shared = nullptr);
    SDL_GPUTexture *image() const { return capture; }
    bool render(const Scene &scene, const Camera &camera, const Mesh &dynamic,
                unsigned actorCount, float time, bool night, const char *filename);
};
}

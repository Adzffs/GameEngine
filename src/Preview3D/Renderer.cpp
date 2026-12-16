#include "Renderer.h"
#include "Shaders.generated.h"
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace preview
{
namespace
{
constexpr auto depthFormat = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
constexpr auto captureFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

template<class T>
T check(T value, const char *label)
{
    if (!value) throw std::runtime_error(std::string(label) + " - " + SDL_GetError());
    return value;
}

struct Uniforms
{
    Vec eye; float time;
    Vec right; float horizontal;
    Vec up; float vertical;
    Vec forward; float unused;
    Vec focus; float night;
    float scale, bias, pad1, pad2;
};
static_assert(sizeof(Uniforms)==96 && sizeof(Vertex)==40);
}

Renderer::~Renderer()
{
    if (!device) return;
    SDL_WaitForGPUIdle(device);
    if (mainPipeline) SDL_ReleaseGPUGraphicsPipeline(device,mainPipeline);
    if (shadowPipeline) SDL_ReleaseGPUGraphicsPipeline(device,shadowPipeline);
    for (auto t : {depth,shadow,capture,multisample}) if (t) SDL_ReleaseGPUTexture(device,t);
    if (sampler) SDL_ReleaseGPUSampler(device,sampler);
    for (auto b : {terrain,actors}) if (b) SDL_ReleaseGPUBuffer(device,b);
    for (auto b : {upload,download}) if (b) SDL_ReleaseGPUTransferBuffer(device,b);
    if (window) SDL_ReleaseWindowFromGPUDevice(device,window);
    if (!borrowed) SDL_DestroyGPUDevice(device);
}

SDL_GPUTexture *Renderer::texture(unsigned w, unsigned h, SDL_GPUTextureFormat format,
                                  SDL_GPUTextureUsageFlags usage, SDL_GPUSampleCount count)
{
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = format;
    info.usage = usage;
    info.width = w;
    info.height = h;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.sample_count = count;
    return check(SDL_CreateGPUTexture(device,&info),"GPU texture");
}

SDL_GPUGraphicsPipeline *Renderer::pipeline(SDL_GPUTextureFormat format, bool shadowPass)
{
    SDL_GPUShaderCreateInfo vs{}, ps{};
    vs.code = shadowPass ? VSDepth : VSMain;
    vs.code_size = shadowPass ? sizeof(VSDepth) : sizeof(VSMain);
    vs.entrypoint = shadowPass ? "VSDepth" : "VSMain";
    vs.format = ps.format = SDL_GPU_SHADERFORMAT_DXBC;
    vs.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    vs.num_uniform_buffers = 1;
    ps.code = shadowPass ? PSDepth : PSMain;
    ps.code_size = shadowPass ? sizeof(PSDepth) : sizeof(PSMain);
    ps.entrypoint = shadowPass ? "PSDepth" : "PSMain";
    ps.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    ps.num_samplers = shadowPass ? 0 : 1;

    SDL_GPUGraphicsPipelineCreateInfo info{};
    SDL_GPUVertexBufferDescription buffer{0,sizeof(Vertex),SDL_GPU_VERTEXINPUTRATE_VERTEX,0};
    SDL_GPUVertexAttribute attributes[]{
        {0,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,offsetof(Vertex,pos)},
        {1,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,offsetof(Vertex,normal)},
        {2,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,offsetof(Vertex,tint)},
        {3,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT,offsetof(Vertex,material)}
    };
    info.vertex_input_state = {&buffer,1,attributes,4};
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.multisample_state.sample_count = shadowPass ? SDL_GPU_SAMPLECOUNT_1 : samples;
    info.rasterizer_state.enable_depth_clip = true;
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = true;
    info.target_info.has_depth_stencil_target = true;
    info.target_info.depth_stencil_format = depthFormat;
    SDL_GPUColorTargetDescription color{};
    color.format = format;
    if (!shadowPass)
    {
        info.target_info.color_target_descriptions = &color;
        info.target_info.num_color_targets = 1;
    }
    info.vertex_shader = check(SDL_CreateGPUShader(device,&vs),"Vertex shader");
    info.fragment_shader = SDL_CreateGPUShader(device,&ps);
    auto *result = info.fragment_shader ? SDL_CreateGPUGraphicsPipeline(device,&info) : nullptr;
    SDL_ReleaseGPUShader(device,info.vertex_shader);
    if (info.fragment_shader) SDL_ReleaseGPUShader(device,info.fragment_shader);
    return check(result,shadowPass ? "Shadow pipeline" : "Main pipeline");
}

void Renderer::copy(SDL_GPUCommandBuffer *cmd, SDL_GPUBuffer *dest,
                    SDL_GPUTransferBuffer *src, const Mesh &mesh)
{
    auto bytes = Uint32(mesh.size()*sizeof(Vertex));
    auto *data = check(SDL_MapGPUTransferBuffer(device,src,true),"Vertex upload map");
    std::memcpy(data,mesh.data(),bytes);
    SDL_UnmapGPUTransferBuffer(device,src);
    auto *pass = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation from{src,0};
    SDL_GPUBufferRegion to{dest,0,bytes};
    SDL_UploadToGPUBuffer(pass,&from,&to,true);
    SDL_EndGPUCopyPass(pass);
}

void Renderer::open(SDL_Window *native, const Scene &scene, SDL_GPUDevice *shared)
{
    borrowed = shared!=nullptr;
    device = shared ? shared : check(SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXBC,false,"direct3d12"),
                   "3D preview needs Direct3D 12. The 2D client remains available");
    std::cout << SDL_GetGPUDeviceDriver(device);
#if SDL_VERSION_ATLEAST(3,4,0)
    std::cout << " / " << SDL_GetStringProperty(SDL_GetGPUDeviceProperties(device),
        SDL_PROP_GPU_DEVICE_NAME_STRING,"unknown adapter");
#endif
    std::cout << " / " << scene.mesh.size()/3 << " static triangles" << std::endl;
    if (native)
    {
        check(SDL_ClaimWindowForGPUDevice(device,native),"Direct3D window");
        window = native;
    }
    colorFormat = window ? SDL_GetGPUSwapchainTextureFormat(device,window) : captureFormat;
    if (SDL_GPUTextureSupportsSampleCount(device,colorFormat,SDL_GPU_SAMPLECOUNT_4) &&
        SDL_GPUTextureSupportsSampleCount(device,depthFormat,SDL_GPU_SAMPLECOUNT_4))
        samples = SDL_GPU_SAMPLECOUNT_4;
    mainPipeline = pipeline(colorFormat,false);
    shadowPipeline = pipeline(colorFormat,true);
    shadow = texture(2048,2048,depthFormat,
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    SDL_GPUSamplerCreateInfo settings{};
    settings.address_mode_u = settings.address_mode_v = settings.address_mode_w =
        SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler = check(SDL_CreateGPUSampler(device,&settings),"Shadow sampler");
    const auto bytes = Uint32(scene.mesh.size()*sizeof(Vertex));
    SDL_GPUBufferCreateInfo vertex{SDL_GPU_BUFFERUSAGE_VERTEX,bytes};
    terrain = check(SDL_CreateGPUBuffer(device,&vertex),"District mesh");
    vertex.size = dynamicCapacity;
    actors = check(SDL_CreateGPUBuffer(device,&vertex),"Traveller mesh");
    SDL_GPUTransferBufferCreateInfo staging{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,bytes};
    upload = check(SDL_CreateGPUTransferBuffer(device,&staging),"District upload");
    auto *cmd = check(SDL_AcquireGPUCommandBuffer(device),"Upload command");
    copy(cmd,terrain,upload,scene.mesh);
    check(SDL_SubmitGPUCommandBuffer(cmd),"District upload submit");
    SDL_ReleaseGPUTransferBuffer(device,upload);
    staging.size = dynamicCapacity;
    upload = check(SDL_CreateGPUTransferBuffer(device,&staging),"Traveller upload");

    if (!window)
    {
        capture = texture(1280,720,captureFormat,SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
        if (borrowed) return;
        SDL_GPUTransferBufferCreateInfo readback{SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD,1280*720*4};
        download = check(SDL_CreateGPUTransferBuffer(device,&readback),"Frame download");
    }
}

bool Renderer::render(const Scene &scene, const Camera &camera, const Mesh &dynamic,
                      unsigned actorCount, float time, bool night, const char *filename)
{
    if (dynamic.size()*sizeof(Vertex) > dynamicCapacity)
        throw std::runtime_error("Preview vertex budget exceeded");
    auto *cmd = check(SDL_AcquireGPUCommandBuffer(device),"Frame command");
    SDL_GPUTexture *target = capture;
    Uint32 w = 1280, h = 720;
    if (window && !SDL_WaitAndAcquireGPUSwapchainTexture(cmd,window,&target,&w,&h))
    {
        SDL_CancelGPUCommandBuffer(cmd);
        throw std::runtime_error(SDL_GetError());
    }
    if (!target || !w || !h)
    {
        check(SDL_SubmitGPUCommandBuffer(cmd),"Empty frame");
        SDL_Delay(10);
        return false;
    }
    if (w!=width || h!=height)
    {
        if (samples!=SDL_GPU_SAMPLECOUNT_1)
        {
            auto *color = texture(w,h,colorFormat,SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,samples);
            if (multisample) SDL_ReleaseGPUTexture(device,multisample);
            multisample = color;
        }
        auto *next = texture(w,h,depthFormat,SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,samples);
        if (depth) SDL_ReleaseGPUTexture(device,depth);
        depth = next;
        width = w;
        height = h;
        std::cout << "Drawable " << w << " x " << h << std::endl;
    }
    copy(cmd,actors,upload,dynamic);
    View view = camera.view(float(w)/h);
    constexpr float k = View::farZ/(View::farZ-View::nearZ);
    Uniforms params{view.eye,time,view.right,view.halfWidth,view.up,view.halfHeight,
                     view.forward,0,camera.focus,float(night),k,View::nearZ*k,0,0};
    SDL_PushGPUVertexUniformData(cmd,0,&params,sizeof(params));
    for (bool sun : {true,false})
    {
        SDL_GPUDepthStencilTargetInfo z{};
        z.texture = sun ? shadow : depth;
        z.clear_depth = 1;
        z.load_op = SDL_GPU_LOADOP_CLEAR;
        z.store_op = sun ? SDL_GPU_STOREOP_STORE : SDL_GPU_STOREOP_DONT_CARE;
        z.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        z.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        z.cycle = true;
        SDL_GPUColorTargetInfo color{};
        color.texture = multisample ? multisample : target;
        color.load_op = SDL_GPU_LOADOP_CLEAR;
        color.store_op = multisample ? SDL_GPU_STOREOP_RESOLVE : SDL_GPU_STOREOP_STORE;
        color.resolve_texture = multisample ? target : nullptr;
        color.cycle = multisample!=nullptr;
        color.clear_color = night ? SDL_FColor{.10f,.17f,.32f,1} : SDL_FColor{.72f,.87f,1,1};
        auto *pass = SDL_BeginGPURenderPass(cmd,sun ? nullptr : &color,sun ? 0 : 1,&z);
        SDL_BindGPUGraphicsPipeline(pass,sun ? shadowPipeline : mainPipeline);
        if (!sun)
        {
            SDL_GPUTextureSamplerBinding binding{shadow,sampler};
            SDL_BindGPUFragmentSamplers(pass,0,&binding,1);
        }
        SDL_GPUBufferBinding vertices{terrain,0};
        SDL_BindGPUVertexBuffers(pass,0,&vertices,1);
        for (const auto &batch : scene.batches)
        {
            if (!batch.visible) continue;
            const Vec offset = (batch.low+batch.high)*.5f-camera.focus;
            if (sun && batch.target.kind!=Kind::Ground && offset.dot(offset)>55*55) continue;
            SDL_DrawGPUPrimitives(pass,batch.count,1,batch.first,0);
        }
        vertices.buffer = actors;
        SDL_BindGPUVertexBuffers(pass,0,&vertices,1);
        SDL_DrawGPUPrimitives(pass,sun ? actorCount : unsigned(dynamic.size()),1,0,0);
        SDL_EndGPURenderPass(pass);
    }
    if (filename)
    {
        SDL_GPUTextureRegion from{target,0,0,0,0,0,w,h,1};
        SDL_GPUTextureTransferInfo to{download,0,w,h};
        auto *pass = SDL_BeginGPUCopyPass(cmd);
        SDL_DownloadFromGPUTexture(pass,&from,&to);
        SDL_EndGPUCopyPass(pass);
    }
    check(SDL_SubmitGPUCommandBuffer(cmd),"Render submit");
    if (filename) save(filename);
    return true;
}

void Renderer::save(const char *filename)
{
    check(SDL_WaitForGPUIdle(device),"Readback sync");
    auto *data = check(SDL_MapGPUTransferBuffer(device,download,false),"Frame map");
    auto *frame = SDL_CreateSurfaceFrom(width,height,SDL_PIXELFORMAT_RGBA32,data,width*4);
    bool ok = frame && SDL_SavePNG(frame,filename);
    if (frame) SDL_DestroySurface(frame);
    SDL_UnmapGPUTransferBuffer(device,download);
    check(ok,"Save PNG");
}
}

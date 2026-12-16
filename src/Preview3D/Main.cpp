#include "Renderer.h"
#include "Content/Import/StarterWorldRuntimeInput.h"
#include "World/World.h"
#include "Overlay.h"
#include <cctype>
#include <iostream>
#include <stdexcept>
#include <memory>
#include <string_view>

using namespace preview;

namespace
{
struct Location
{
    int x,y;
    float yaw, pitch, distance;
    const char *name;
};

constexpr Location locations[]{
    {33,30,-29,22,12.2f,"RIVER CROSSING  /  BANK"},
    {50,30,-62,31,13,"RIVER CROSSING  /  BRIDGE"},
    {14,28,21,26,12,"VILLAGE HALL"},
    {69,51,26,24,12.5f,"WORKSHOP"},
    {87,61,-35,37,12,"QUARRY"},
    {5,28,58,32,10,"WEST ROAD"},
    {29,52,26,25,8,"WOODLANDS"},
    {84,84,-31,26,6,"ASHFANG"},
    {33,23,18,38,6.8f,"BANK INTERIOR"}
};

struct Preview
{
    Scene &scene;
    Map &map;
    Camera camera;
    Traveller player;
    std::string label;
    float labelTime{};
    bool dragging{}, help{}, night{};
    Mesh frame;
    std::optional<Target> selected;

    void notice(std::string message)
    {
        label = std::move(message);
        labelTime = 2.25f;
    }

    void visit(int index)
    {
        auto loc = locations[index];
        if (index==5)
        {
            loc.x = scene.district.playerSpawn.GetX();
            loc.y = scene.district.playerSpawn.GetY();
        }
        if (!map.IsValidPosition(loc.x,loc.y))
        {
            notice("VIEWPOINT BLOCKED");
            return;
        }
        player = Traveller{center(loc.x,loc.y)};
        camera = {player.position,loc.yaw*degree,loc.pitch*degree,loc.distance};
        selected.reset();
        notice(loc.name);
    }

    void click(float u,float v,float aspect)
    {
        Overlay hud(aspect);
        if (help || hud.helpButton(u,v))
        {
            help = !help;
            return;
        }
        if (hud.compass(u,v))
        {
            camera.yaw = 0;
            return;
        }
        if (labelTime>0 && std::abs(u-.5f)*hud.w<=label.size()*6+16 &&
            v*hud.h>=18 && v*hud.h<=58) return;
        scene.updateVisibility(camera,player.position);
        auto pick = scene.pick(camera.view(aspect),u,v);
        if (!pick) return;
        selected = pick;
        const auto &t = *pick;
        if (t.kind==Kind::Ground || t.kind==Kind::Door)
        {
            if (!player.moveTo(map,t)) notice("CANNOT WALK THERE");
            else
            {
                camera.following = true;
                labelTime = 0;
            }
            selected.reset();
            return;
        }
        auto name = t.id;
        for (const auto &item : scene.district.placements)
            if (item.id==t.id) name = item.definitionId;
        if (name=="npc.development_guide") name = "Mara Vale";
        else
        {
            auto from = name.find('.');
            if (from!=name.npos) name.erase(0,from+1);
            if (auto end = name.find('.'); end!=name.npos) name.resize(end);
        }
        for (char &c : name) c = c=='_' ? ' ' : char(std::toupper(static_cast<unsigned char>(c)));
        notice(name+"  /  "+std::to_string(t.x)+", "+std::to_string(t.y));
    }

    bool event(SDL_Window *window,const SDL_Event &e)
    {
        if (e.type==SDL_EVENT_QUIT || e.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED) return false;
        if (e.type==SDL_EVENT_WINDOW_FOCUS_LOST || e.type==SDL_EVENT_MOUSE_BUTTON_UP)
            dragging = false;
        if (e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat)
        {
            auto key = e.key.key;
            if (key==SDLK_ESCAPE && !help) return false;
            if (key==SDLK_H || key==SDLK_ESCAPE) { help = !help; dragging = false; }
            else if (!help)
            {
                if (key==SDLK_SPACE) camera.following = true;
                if (key==SDLK_N) night = !night;
                if (key>=SDLK_1 && key<=SDLK_9) visit(int(key-SDLK_1));
            }
        }
        if (e.type==SDL_EVENT_MOUSE_BUTTON_DOWN)
        {
            if (!help && e.button.button==SDL_BUTTON_RIGHT) dragging = true;
            if (!dragging && e.button.button==SDL_BUTTON_LEFT)
            {
                int w,h,pw,ph;
                if (SDL_GetWindowSize(window,&w,&h) && SDL_GetWindowSizeInPixels(window,&pw,&ph)
                    && w>0 && h>0 && pw>0 && ph>0)
                    click(e.button.x/w,e.button.y/h,float(pw)/ph);
            }
        }
        if (!help && e.type==SDL_EVENT_MOUSE_MOTION && dragging)
            camera.orbit(-e.motion.xrel*.006f,e.motion.yrel*.006f);
        if (!help && e.type==SDL_EVENT_MOUSE_WHEEL)
            camera.zoom(e.wheel.y*(e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED ? -1.f : 1.f));
        return true;
    }

    void update(float dt)
    {
        if (help) return;
        auto keys = SDL_GetKeyboardState(nullptr);
        camera.orbit((keys[SDL_SCANCODE_E]-keys[SDL_SCANCODE_Q])*dt*1.9f,0);
        camera.pan(keys[SDL_SCANCODE_D]-keys[SDL_SCANCODE_A],
                   keys[SDL_SCANCODE_W]-keys[SDL_SCANCODE_S],dt,map.GetWidth(),map.GetHeight());
        player.advance(dt);
        camera.follow(player.position,dt);
        labelTime -= dt;
        if (labelTime<=0) selected.reset();
    }

    // Exercise the same event handlers as the player. Catch any change to
    // overlay precedence or logical-pixel conversion on the native window.
    void checkInput(SDL_Window *window)
    {
        int w,h,pw,ph;
        if (!SDL_GetWindowSize(window,&w,&h) || !SDL_GetWindowSizeInPixels(window,&pw,&ph))
            throw std::runtime_error(SDL_GetError());
        float aspect = float(pw)/ph;
        Overlay hud(aspect);
        auto tap = [&](float u,float v)
        {
            SDL_Event input{};
            input.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            input.button.button = SDL_BUTTON_LEFT;
            input.button.x = u*w;
            input.button.y = v*h;
            event(window,input);
        };
        visit(0);
        tap(1-56/hud.w,56/hud.h);
        if (camera.yaw!=0 || !player.path.empty()) throw std::runtime_error("Compass input");
        auto target = camera.view(aspect).project(center(33,25));
        if (!target) throw std::runtime_error("Door projection");
        tap(60/hud.w,1-30/hud.h);
        if (!help) throw std::runtime_error("Controls input");
        tap(target->x,target->y);
        if (help || !player.path.empty()) throw std::runtime_error("Overlay input leaked");
        tap(target->x,target->y);
        if (player.path.empty() || player.path.front().x!=33 || player.path.front().y!=25)
            throw std::runtime_error("Door click did not route");
        SDL_Event wheel{};
        wheel.type = SDL_EVENT_MOUSE_WHEEL;
        wheel.wheel.y = 1;
        event(window,wheel);
        if (camera.distance>=locations[0].distance) throw std::runtime_error("Wheel input");
        SDL_Event drag{};
        drag.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        drag.button.button = SDL_BUTTON_RIGHT;
        event(window,drag);
        drag.type = SDL_EVENT_MOUSE_MOTION;
        drag.motion.xrel = 17;
        drag.motion.yrel = 8;
        event(window,drag);
        drag.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        event(window,drag);
        if (dragging || camera.yaw==0 || camera.pitch==locations[0].pitch*degree)
            throw std::runtime_error("Orbit or focus loss");
    }

    unsigned draw(float aspect)
    {
        scene.updateVisibility(camera,player.position);
        frame.clear();
        character(frame,player.position,player.yaw,player.stride,0x47853f,0);
        const unsigned count = unsigned(frame.size());
        if (!player.path.empty())
            marker(frame,center(player.path.front().x,player.path.front().y),0xffdb55);
        if (selected && selected->kind!=Kind::Building)
            marker(frame,center(selected->x,selected->y),0xffe770);
        Overlay(aspect).draw(frame,camera.yaw,help,labelTime>0 ? label : "");
        return count;
    }
};

int run(int argc,char **argv)
{
    const char *capture = nullptr;
    int location = 0;
    bool smoke = false, night = false;
    for (int i=1; i<argc; ++i)
    {
        std::string_view arg = argv[i];
        if (arg=="--capture" && i+1<argc) capture = argv[++i];
        else if (arg=="--smoke-test") smoke = true;
        else if (arg=="--night") night = true;
        else if (arg=="--view" && i+1<argc)
        {
            location = std::stoi(argv[++i])-1;
            if (location<0 || location>=int(std::size(locations))) throw std::runtime_error("View must be 1-9");
        }
        else throw std::runtime_error("Use --view 1-9, --night, --capture FILE or --smoke-test");
    }
    const auto start = SDL_GetTicks();
    if (capture && smoke) throw std::runtime_error("Choose capture or window test");
    const char *base = SDL_GetBasePath();
    if (!base) throw std::runtime_error(SDL_GetError());
    auto district = StarterWorldImport::LoadFile(
        std::filesystem::path(reinterpret_cast<const char8_t *>(base))/"river-crossing.districts.json");
    World world(district,1337U);
    Scene scene(district);
    Preview app{scene,world.GetMap()};
    if (smoke)
    {
        for (int i=0; i<int(std::size(locations)); ++i)
        {
            app.visit(i);
            if (app.label!=locations[i].name) throw std::runtime_error("Invalid camera preset");
        }
    }
    app.visit(location);
    app.night = night;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(nullptr,SDL_DestroyWindow);
    if (!capture)
    {
        window.reset(SDL_CreateWindow("Embervale  /  River Crossing    -    3D camera preview",
            1280,720,SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY));
        if (!window) throw std::runtime_error(SDL_GetError());
        SDL_SetWindowMinimumSize(window.get(),640,400);
    }
    Renderer gpu;
    gpu.open(window.get(),scene);
    auto last = SDL_GetTicksNS();
    int frames = 0;
    int firstWidth = 0;
    bool resized = false;
    while (true)
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (window && !app.event(window.get(),e)) return smoke ? 1 : 0;
        auto now = SDL_GetTicksNS();
        float dt = std::min(.05f,float(now-last)*1e-9f);
        last = now;
        if (!capture) app.update(smoke ? 1.f/30 : dt);
        if (smoke)
        {
            if (SDL_GetTicks()-start>15000) throw std::runtime_error("Window smoke test timed out");
            if (frames==1 || frames==32) app.checkInput(window.get());
            app.camera.orbit(.025f,0);
            if (frames==24) SDL_SetWindowSize(window.get(),960,640);
            if (frames==48) SDL_SetWindowSize(window.get(),1152,648);
            if (frames==72) app.help = true;
        }
        int w=1280,h=720;
        if (window) SDL_GetWindowSizeInPixels(window.get(),&w,&h);
        if (w<=0 || h<=0) { SDL_Delay(10); continue; }
        if (frames==0) firstWidth = w;
        else if (w!=firstWidth) resized = true;
        unsigned count = app.draw(float(w)/h);
        if (!gpu.render(scene,app.camera,app.frame,count,capture ? 0 : SDL_GetTicks()*.001f,app.night,capture))
            continue;
        if (++frames==1) std::cout << "First frame " << SDL_GetTicks()-start << " ms" << std::endl;
        if (capture || (smoke && frames>=96)) break;
        if (!smoke)
        {
            // Also limit idle power use on displays without a present throttle.
            const Uint64 interval = SDL_GetKeyboardFocus()==window.get() ? 6944444 : 33333333;
            auto elapsed = SDL_GetTicksNS()-now;
            if (elapsed<interval) SDL_DelayPrecise(interval-elapsed);
        }
    }
    if (smoke && (!resized || (app.player.position-center(33,25)).length()>.01f))
        throw std::runtime_error("Resize or approach not completed");
    std::cout << frames << " frames in " << SDL_GetTicks()-start << " ms including startup" << std::endl;
    return 0;
}
}

int main(int argc,char **argv)
{
    int result = 1;
    try
    {
        if (!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
        result = run(argc,argv);
    }
    catch (const std::exception &e)
    {
        std::cerr << "Embervale preview: " << e.what() << std::endl;
        if (argc==1) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Embervale 3D preview",e.what(),nullptr);
    }
    SDL_Quit();
    return result;
}

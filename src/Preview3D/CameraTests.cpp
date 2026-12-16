#include "Scene.h"
#include "World/World.h"
#include "Content/Import/StarterWorldRuntimeInput.h"
#include <iostream>
#include <stdexcept>

using namespace preview;

void require(bool ok, const char *label)
{
    if (!ok) throw std::runtime_error(label);
}

int main(int argc, char **argv)
try
{
    require(argc==2,"expected district filename");
    auto district = StarterWorldImport::LoadFile(argv[1]);
    World world(district,1337u);
    auto &map = world.GetMap();
    Scene scene(district);
    require(!scene.mesh.empty() && scene.mesh.size()%3==0,"triangle stream");
    for (auto &v : scene.mesh)
        require(std::isfinite(v.pos.length()+v.normal.length()+v.tint.length()),"finite vertices");
    Camera camera;
    camera.focus = center(33,30);
    camera.orbit(300,-100);
    require(camera.pitch==16*degree && std::abs(camera.yaw)<=pi,"orbit limits");
    require(!camera.view(1).ground(.5f,0,100,100),"sky");
    camera.orbit(0,100);
    require(camera.pitch==77*degree,"pitch cap");
    camera.pan(1,1,50,100,100);
    require(!camera.following && camera.focus.x>=.5f && camera.focus.z<=99.5f,"pan bounds");
    camera.following = true;
    camera.follow(center(33,30),2);
    require((camera.focus-center(33,30)).length()<.001f,"follow");
    require(!camera.view(1).ground(-.2f,.5f,100,100),"outside viewport");
    for (float aspect : {16.f/9, 4.f/3, .75f})
        for (float distance : {3.4f,30.f})
            for (int i=0; i<4; ++i)
            {
                camera.zoom(distance<10 ? 100 : -100);
                require(camera.distance==distance,"zoom clamp");
                camera.yaw = pi*i*.5f;
                camera.pitch = 50*degree;
                auto test = [&](int x,int y,float h,Kind kind)
                {
                    camera.focus = center(x,y);
                    scene.updateVisibility(camera,camera.focus);
                    auto view = camera.view(aspect);
                    auto screen = view.project(camera.focus+Vec{0,h,0});
                    require(screen && screen->x>=0 && screen->x<1 && screen->y>=0 && screen->y<1,"framing");
                    auto t = scene.pick(view,screen->x,screen->y);
                    if (!t || t->kind!=kind || t->x!=x || t->y!=y)
                    {
                        std::cerr << "heading " << i << " zoom " << distance << " target "
                                  << x << "," << y << " got " << (t ? t->id : "none") << '\n';
                        throw std::runtime_error("wrong pick");
                    }
                };
                test(33,30,0,Kind::Ground);
                test(14,25,.9f,Kind::Actor);
                test(33,25,0,Kind::Door);
                test(33,21,.61f,Kind::Station);
                auto view = camera.view(aspect);
                auto p = camera.focus+Vec{.24f,0,.35f};
                auto s = view.project(p);
                require(s.has_value(),"project");
                auto tile = view.ground(s->x,s->y,100,100);
                require(tile && (*tile-p).length()<.001f,"project / unproject");
            }
    // An uncut exterior must intercept a ray aimed through the building.
    camera = {center(33,30),28*degree,20*degree,11};
    scene.updateVisibility(camera,camera.focus);
    auto facade = camera.view(16.f/9);
    auto projected = facade.project(center(33,21)+Vec{0,.7f,0});
    require(projected.has_value(),"desk projection");
    auto blocked = scene.pick(facade,projected->x,projected->y);
    require(blocked && blocked->kind==Kind::Building,"pick through exterior");
    camera.focus = center(33,23);
    scene.updateVisibility(camera,camera.focus);
    auto inside = camera.view(16.f/9);
    auto floor = inside.project(center(33,22));
    require(floor.has_value(),"runner projection");
    auto picked = scene.pick(inside,floor->x,floor->y);
    require(picked && picked->kind==Kind::Ground && picked->x==33 && picked->y==22,"runner blocks walking");
    Traveller player{center(33,30)};
    require(!player.moveTo(map,{Kind::Ground,32,25,{}}),"wall");
    require(!player.moveTo(map,{Kind::Ground,48,27,{}}),"water");
    require(player.moveTo(map,{Kind::Ground,33,22,{}}),"bank approach");
    bool door = false;
    for (int i=0;i<500 && !player.path.empty();++i)
    {
        player.advance(.016f);
        int x = int(player.position.x), y = int(player.position.z);
        require(map.IsValidPosition(x,y),"crossed obstacle");
        door |= x==33 && y==25;
    }
    require(door && (player.position-center(33,22)).length()<.001f,"bank entrance");
    std::cout << "Camera, 96 district picks, collision and bank approach passed\n";
    return 0;
}
catch (const std::exception &e)
{
    std::cerr << e.what() << '\n';
    return 1;
}

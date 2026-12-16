#include "TestSupport.h"
#include "../src/Graphics/Graphics.h"
#include "../src/Graphics/DistrictLife.h"
#include "../src/Graphics/DistrictSprites.h"
#include <set>

struct GraphicsTestAccess
{
    static SDL_Renderer *Renderer(Graphics &g) { return g.renderer; }
    static ForestSprites &Sprites(Graphics &g) { return g.forestSprites; }
};

int main()
{
    TestContext test;
    Graphics graphics;
    if (!graphics.Initialize()) { test.Expect(false, "Renderer initializes"); return test.Finish(); }
    auto *r = GraphicsTestAccess::Renderer(graphics);
    auto pixels = [&](auto draw, SDL_Rect area = {0, 0, 128, 128}) {
        SDL_SetRenderDrawColor(r, 10, 20, 30, 255);
        SDL_RenderClear(r);
        draw();
        SDL_Surface *surface = SDL_RenderReadPixels(r, &area);
        test.Expect(surface != nullptr, "Pixels captured");
        if (!surface) return Uint64{0};
        Uint64 result = 14695981039346656037ULL;
        for (int j = 0; j < surface->h; ++j)
            for (int i = 0; i < surface->w; ++i)
            {
                Uint8 red, green, blue, alpha;
                SDL_ReadSurfacePixel(surface, i, j, &red, &green, &blue, &alpha);
                for (auto c : {red, green, blue, alpha}) result = (result ^ c) * 1099511628211ULL;
            }
        SDL_DestroySurface(surface);
        return result;
    };
    const SDL_FRect body{53, 53, 22, 22};
    const auto blank = pixels([] {});
    for (auto type : {NpcType::ELIA_REED, NpcType::SERA_FLINT, NpcType::TORREN_ASH,
                      NpcType::NESSA_THORNE, NpcType::BRANN_DEEPWELL})
    {
        auto pose = [&](Uint64 phase, SDL_Rect area = {0,0,128,128}) {
            return pixels([&] { DistrictSprites::Villager(r, body, type,
                1529600 + phase - static_cast<unsigned>(type) * 743u); }, area);
        };
        test.Expect(pose(0) != pose(160), "Eyes reopen");
        test.Expect(pose(160) != pose(2000), "Breathing changes upper body");
        const SDL_Rect boots{48, 70, 32, 8};
        test.Expect(pose(0, boots) == pose(2000, boots), "Boots stay planted");
    }
    auto &sprites = GraphicsTestAccess::Sprites(graphics);
    test.Expect(sprites.HitStation(StationType::BANK,2,2,80,58) &&
                sprites.HitStation(StationType::BANK,2,2,80,83) &&
                !sprites.HitStation(StationType::BANK,2,2,105,84),
                "Teller and desk point at the same bank without grabbing the next tile");
    test.Expect(pixels([&] { sprites.DrawMara(2, 2, 0); }) != pixels([&] { sprites.DrawMara(2, 2, 2500); }),
                "Mara lifts her shoulders");
    Map map(8, 8);
    for (int y=0; y<8; ++y) for (int x=0; x<8; ++x) map.SetTileType(x,y,TileType::GRASS);
    map.SetTileType(2,2,TileType::DIRT);
    const auto edge = [&] {
        sprites.PrepareWorld(map,{},{},{});
        return pixels([&] { sprites.DrawGround(map,2,2); });
    };
    const auto island = edge();
    test.Expect(island != blank && island == edge(), "A road end has stable pixels");
    map.SetTileType(3,2,TileType::DIRT);
    test.Expect(island != edge() && map.IsValidPosition(2,2), "Connecting a road changes the fringe only");
    map.SetTileType(2,2,TileType::STONE);
    const auto paving = edge();
    map.SetTileType(3,2,TileType::STONE);
    test.Expect(paving != edge(), "A stone-to-stone seam drops the exposed verge");
    map.SetTileType(0, 0, TileType::GRASS);
    auto nature = [&](int time) { return pixels([&] { DistrictLife::Nature(r, map, 0, 0, time); }); };
    test.Expect(nature(0) != nature(1970) && nature(0) == nature(6200), "Rabbit hops and returns");
    map.SetTileType(0, 0, TileType::WATER);
    test.Expect(nature(960) != blank && nature(2500) == blank, "Glints leave the water clear");
    const Building hall{"building.hall.001", 0, 0, 5, 4, 2};
    test.Expect(pixels([&] { DistrictLife::Room(r, hall, 0); }) != pixels([&] { DistrictLife::Room(r, hall, 160); }),
                "Candle changes in the smallest room");
    MeleeCombatFeedback result;
    auto effect = [&](int age) { return pixels([&] { DistrictLife::Impact(r, body, result, age); }); };
    std::set<Uint64> marks{blank, effect(100)};
    result.hit = true;
    marks.insert(effect(100));
    result.actualDamageApplied = 3;
    marks.insert(effect(100));
    test.Expect(marks.size() == 4, "Miss, block and damage are distinct");
    test.Expect(effect(0) != effect(200) && effect(360) == blank, "Impact expands and expires");
    return test.Finish();
}

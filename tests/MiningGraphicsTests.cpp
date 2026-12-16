#include "TestSupport.h"
#include "../src/Graphics/Graphics.h"
#include "../src/Player/Player.h"
#include "../src/World/Map.h"
#include "../src/World/Object/Resource/ResourceNode.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <set>

struct GraphicsTestAccess
{
    static ForestSprites &Sprites(Graphics &g) { return g.forestSprites; }
    static SDL_Renderer *Renderer(Graphics &g) { return g.renderer; }
    static const GatheringPresentationState &Mining(const Graphics &g) { return g.miningPresentation; }
    static void Delta(Graphics &g) { g.lastPresentationTick = 0; g.presentationDeltaSeconds = 0.1f; }
};

std::uint64_t Capture(SDL_Renderer *renderer)
{
    const SDL_Rect area{48,32,64,96};
    SDL_Surface *surface = SDL_RenderReadPixels(renderer,&area);
    if (!surface) return 0;
    std::uint64_t hash = 14695981039346656037ULL;
    for (int y = 0; y < surface->h; ++y) for (int x = 0; x < surface->w; ++x)
    {
        Uint8 r,g,b,a;
        SDL_ReadSurfacePixel(surface,x,y,&r,&g,&b,&a);
        for (const auto channel : {r,g,b,a}) hash = (hash ^ channel) * 1099511628211ULL;
    }
    SDL_DestroySurface(surface);
    return hash;
}

int main()
{
    TestContext test;
    Graphics graphics;
    if (!graphics.Initialize()) { test.Expect(false,"Mining renderer initializes"); return test.Finish(); }
    auto *renderer = GraphicsTestAccess::Renderer(graphics);
    auto &sprites = GraphicsTestAccess::Sprites(graphics);
    std::set<std::uint64_t> resourceImages;
    for (const auto type : {ResourceType::NORMAL_TREE, ResourceType::OAK_TREE, ResourceType::WILLOW_TREE,
                            ResourceType::COPPER_ROCK, ResourceType::TIN_ROCK, ResourceType::IRON_ROCK,
                            ResourceType::COAL_ROCK})
    {
        const ResourceNode node(1, type, 2, 2);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        test.Expect(IsTreeResource(type) ? sprites.DrawTree(node, {}) : sprites.DrawMining(node),
                    "All district resources use the sprite cache");
        resourceImages.insert(Capture(renderer));
        bool hit = false;
        for (int y = 32; y < 128 && !hit; ++y)
            for (int x = 48; x < 112 && !hit; ++x)
                hit = IsTreeResource(type) ? sprites.HitTree(2, 2, x, y) : sprites.HitMining(type, 2, 2, x, y);
        test.Expect(hit, "Each resource has a selectable sprite");
    }
    test.Expect(resourceImages.size() == 7, "All resource types look distinct on the same tile");
#if SDL_VERSION_ATLEAST(3,4,0)
    const auto pickaxePath = std::filesystem::path(reinterpret_cast<const char8_t *>(SDL_GetBasePath())) /
        "assets/embervale/mining-pilot/textures/pickaxes.png";
    const auto pickaxeUtf8 = pickaxePath.u8string();
    SDL_Surface *pickaxePixels = SDL_LoadPNG(reinterpret_cast<const char *>(pickaxeUtf8.c_str()));
    test.Expect(pickaxePixels != nullptr,"Packaged pickaxe pixels are available for blade-orientation checks");
    if (pickaxePixels)
    {
        const std::array<SDL_FPoint,8> cuts{{{0,1},{-1,0},{1,0},{0,-1},
            {-0.707f,0.707f},{0.707f,0.707f},{-0.707f,-0.707f},{0.707f,-0.707f}}};
        const std::array<std::array<Uint8,3>,3> shadows{{{132,98,44},{64,69,66},{55,97,125}}};
        const std::array<std::array<Uint8,3>,3> edges{{{227,192,115},{166,154,126},{239,224,183}}};
        for (int tier = 0; tier < 3; ++tier) for (int facing = 0; facing < 8; ++facing)
            for (int pose : {3,4})
            {
                float edgeX=0,edgeY=0,shadowX=0,shadowY=0;
                int edgeCount=0,shadowCount=0;
                for (int y=0; y<80; ++y) for (int x=0; x<64; ++x)
                {
                    Uint8 r,g,b,a;
                    SDL_ReadSurfacePixel(pickaxePixels,pose*64+x,(tier*8+facing)*80+y,&r,&g,&b,&a);
                    if (!a) continue;
                    const std::array<Uint8,3> rgb{r,g,b};
                    if (rgb==edges[tier]) { edgeX+=x; edgeY+=y; ++edgeCount; }
                    if (rgb==shadows[tier]) { shadowX+=x; shadowY+=y; ++shadowCount; }
                }
                test.Expect(edgeCount>0 && shadowCount>0,"Each striking pickaxe has a readable head and leading point");
                if (!edgeCount || !shadowCount) continue;
                const float towardRock=(edgeX/edgeCount-shadowX/shadowCount)*cuts[facing].x+
                    (edgeY/edgeCount-shadowY/shadowCount)*cuts[facing].y;
                test.Expect(towardRock>0.35f,"The leading point leads toward the rock on contact and follow-through");
            }
        SDL_DestroySurface(pickaxePixels);
    }
    std::set<std::uint64_t> directions;
    for (int facing = 0; facing < 8; ++facing)
    {
        std::set<std::uint64_t> tiers;
        for (int tier = 0; tier < 3; ++tier)
        {
            std::array<std::uint64_t,6> poses{};
            for (int pose = 0; pose < 6; ++pose)
            {
                SDL_SetRenderDrawColor(renderer,30,40,50,255); SDL_RenderClear(renderer);
                test.Expect(sprites.DrawMiningAction(2,2,facing,pose,tier),"Every action/tool cell renders through the cache");
                poses[pose] = Capture(renderer);
                test.Expect(poses[pose] != 0,"Rendered mining pixels can be captured");
            }
            test.Expect(poses[0] != poses[2] && poses[2] != poses[3] && poses[3] != poses[5],
                "Ready, wind-up, contact and recovery have distinct artwork");
            tiers.insert(poses[3]);
            if (tier == 0) directions.insert(poses[3]);
        }
        test.ExpectEqual(tiers.size(),std::size_t{3},"Bronze, iron and steel heads are visually distinct");
    }
    test.ExpectEqual(directions.size(),std::size_t{8},"All eight mining directions have distinct sprites");
    test.Expect(!sprites.DrawMiningAction(2,2,8,0,0),"Invalid action direction falls back safely");
    test.Expect(!sprites.DrawMiningAction(2,2,0,6,0),"Invalid action pose falls back safely");
#endif
    SDL_Texture *target = SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA8888,SDL_TEXTUREACCESS_TARGET,1280,720);
    test.Expect(target && SDL_SetRenderTarget(renderer,target),"Full scene renders to a readable target");
    Map map(100,100);
    Player player(1,PlayerInitializationMode::FRESH_START);
    player.GetPosition().SetPosition(2,2);
    player.GetEquipment().Equip(EquipmentSlotType::WEAPON,ItemType::BRONZE_PICKAXE);
    std::vector<ResourceNode> resources{ResourceNode(7,ResourceType::COPPER_ROCK,3,2)};
    Action action(ActionType::GATHERING,"Mining",5,1,7,true); action.Start(1);
    auto draw = [&](const Action *active) {
        GraphicsTestAccess::Delta(graphics);
        graphics.Render(map,{},resources,{},{},{},2,2,player.GetInventory(),player.GetEquipment(),player,active);
    };
    draw(&action);
    test.Expect(GraphicsTestAccess::Mining(graphics).GetAnimation().has_value(),"Live render selects the gathering animation");
    for (int frame = 0; frame < 7; ++frame) draw(&action);
    test.ExpectEqual(GraphicsTestAccess::Mining(graphics).GetPose(),3,"Real rendering advances to contact");
    graphics.SynchronizeGatheringRewards(1,{{1,7,6,ResourceType::COPPER_ROCK,3,2,2,2,ItemType::COPPER_ORE,1,18}});
    draw(nullptr);
    test.Expect(!GraphicsTestAccess::Mining(graphics).GetAnimation(),"Full renderer stops when the action ends");
    test.ExpectEqual(GraphicsTestAccess::Mining(graphics).GetRewards().size(),std::size_t{1},
        "Final-use reward remains visible after mining stops");
    SDL_SetRenderTarget(renderer,nullptr); SDL_DestroyTexture(target);
    return test.Finish();
}

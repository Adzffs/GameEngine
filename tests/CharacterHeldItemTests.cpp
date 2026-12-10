#include "TestSupport.h"
#include "../src/Animation/PlayerAnimationTiming.h"
#include "../src/Tools/CharacterFitPreview.h"
#include "Tools/CharacterMotion.h"
#include "Tools/CharacterPalette.h"
#include <set>
#include <vector>

namespace
{
    using Pixels = std::vector<Uint32>;
    bool SameShape(SDL_Surface *surface, const Pixels &bronze, const Pixels &variant, ItemType item)
    {
        const auto &items = CharacterEquipment::Items;
        const auto binding = std::ranges::find(items, item, &CharacterEquipment::Item::type);
        const auto material = std::ranges::find(items, ItemType::BRONZE_AXE, &CharacterEquipment::Item::type);
        const auto pixels = [&](int palette) {
            std::array<Uint32,3> result{};
            for (int i = 0; i < 3; ++i)
            {
                const auto rgb = CharacterEquipment::Palettes[palette][i];
                result[i] = SDL_MapSurfaceRGB(surface, Uint8(rgb >> 16), Uint8(rgb >> 8), Uint8(rgb));
            }
            return result;
        };
        const auto source = pixels(material->material), target = pixels(binding->material);
        for (std::size_t i = 0; i < bronze.size(); ++i)
        {
            if (bronze[i] == variant[i]) continue;
            const auto stop = std::ranges::find(source, bronze[i]);
            if (stop == source.end() || variant[i] != target[stop-source.begin()]) return false;
        }
        return true;
    }

    Pixels Capture(SDL_Renderer *renderer, SDL_Surface *surface, CharacterFitPreview &actor,
        const CharacterPose &pose, float advance = 0)
    {
        SDL_SetRenderDrawColor(renderer, 18, 15, 19, 255);
        SDL_RenderClear(renderer);
        actor.Draw(64, 92, pose, advance, 1000);
        if (!SDL_RenderPresent(renderer)) throw std::runtime_error(SDL_GetError());
        Pixels pixels;
        for (int y = 0; y < surface->h; ++y)
        {
            const auto *row = reinterpret_cast<const Uint32 *>(
                static_cast<const Uint8 *>(surface->pixels) + y * surface->pitch);
            pixels.insert(pixels.end(), row, row + surface->w);
        }
        return pixels;
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    TestContext test;
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
        SDL_CreateSurface(128,128,SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        surface ? SDL_CreateSoftwareRenderer(surface.get()) : nullptr, SDL_DestroyRenderer);
    if (!renderer) { test.Expect(false, SDL_GetError()); return test.Finish(); }
    test.Expect(CharacterPalette::SkinColour(0xe3e5dc,4) == 0xe3e5dc &&
        CharacterPalette::SkinColour(0x45484c,4) == 0x45484c &&
        CharacterPalette::SkinColour(0xeaaa76,4) != 0xeaaa76,
        "Body palette changes skin without tinting the eyes or neutral underlayer");
    CharacterFitPreview actor(renderer.get(), argv[1], false, true, true);
    using enum ItemType;
    for (int facing = 0; facing < 8; ++facing)
    {
        auto draw = [&](ItemType weapon, ItemType shield, CharacterAction action = CharacterAction::Carry, int phase = 0) {
            return Capture(renderer.get(), surface.get(), actor, {facing, weapon, shield, action, phase});
        };
        const auto view = std::to_string(facing);
        const auto bare = draw(NONE,NONE);
        const auto shield = draw(NONE,WOODEN_SHIELD);
        test.Expect(shield != bare, "Shield silhouette in view " + view);
        for (const auto &family : {std::array{BRONZE_AXE, IRON_AXE, STEEL_AXE},
                                   std::array{BRONZE_PICKAXE, IRON_PICKAXE, STEEL_PICKAXE}})
        {
            std::set<Pixels> metals;
            const auto bronze = draw(family.front(),NONE);
            for (auto item : family)
            {
                const auto tool = draw(item,NONE);
                const auto both = draw(item,WOODEN_SHIELD);
                test.Expect(tool != bare && both != tool && both != shield, "Both hands contribute in view " + view);
                test.Expect(SameShape(surface.get(), bronze, tool, item), "Only marked metal changes in view " + view);
                metals.insert(tool);
            }
            test.Expect(metals.size() == 3, "Three distinct head colours in view " + view);
        }
        test.Expect(draw(NONE,NONE) == bare, "Unequipping restores the same idle pixels in view " + view);
        for (auto action : {CharacterAction::Chop, CharacterAction::Mine, CharacterAction::Melee})
        {
            const bool mining = action == CharacterAction::Mine;
            const auto item = mining ? BRONZE_PICKAXE : action == CharacterAction::Chop ? BRONZE_AXE : BRONZE_SWORD;
            const auto phases = mining ? PlayerAnimationTiming::MiningPoses : PlayerAnimationTiming::MeleePoses;
            std::set<Pixels> motion;
            for (int phase = 0; phase < phases; ++phase)
            {
                const auto full = draw(item,WOODEN_SHIELD,action,phase);
                actor.ToggleTrousers();
                test.Expect(draw(item,WOODEN_SHIELD,action,phase) != full, "Trouser fit during action in view " + view);
                actor.ToggleTrousers();
                motion.insert(full);
            }
            test.Expect(motion.size() >= 5, "Visible windup, contact and recovery in view " + view);
        }
        test.Expect(draw(DEVELOPER_GODSWORD,WOODEN_SHIELD) != bare, "Heavy carry in view " + view);
        // Guard the underlying articulated poses, independently of the composite:
        // clipping a hand under a sprite must not count as fixing the grip.
        for (const auto item : {BRONZE_AXE, BRONZE_PICKAXE, BRONZE_SWORD, DEVELOPER_GODSWORD, NONE})
        {
            const auto action = item == BRONZE_AXE ? CharacterAction::Chop :
                item == BRONZE_PICKAXE ? CharacterAction::Mine : CharacterAction::Melee;
            const int phases = action == CharacterAction::Mine ? PlayerAnimationTiming::MiningPoses :
                action == CharacterAction::Chop ? PlayerAnimationTiming::ChoppingPoses : PlayerAnimationTiming::MeleePoses;
            for (int phase=0; phase<phases; ++phase)
                for (int step=0; step<=(phase==2 ? 3 : 0); ++step)
                {
                    const auto pose = CharacterMotion::Resolve({facing,item,NONE,action,phase,step},0);
                    if (pose.behind || item == NONE) continue;
                    // Test the unmasked projected line, before fingers and body
                    // overlap. A south-east intermediate used to cross the face.
                    const float angle = pose.angle*.0174532925f;
                    const float ux = std::sin(angle), uy = -std::cos(angle);
                    const float x = 40+pose.lean-pose.main.x, y = 18+pose.dip-pose.main.y;
                    const float reach = item == DEVELOPER_GODSWORD ? 35.0f : item == BRONZE_SWORD ? 24.0f : 22.0f;
                    const float closest = std::clamp(x*ux+y*uy,0.0f,reach);
                    test.Expect(std::hypot(x-closest*ux,y-closest*uy) >= 7.25f,
                        "Front-layer centreline clears face, view " + view + " phase " + std::to_string(phase) +
                        " item " + std::to_string(static_cast<int>(item)));
                }
            std::set<Pixels> approach;
            for (int step = 0; step <= 3; ++step)
            {
                const CharacterPose pose{facing,item,NONE,action,2,step};
                const auto frame = CharacterMotion::Resolve(pose,0);
                approach.insert(Capture(renderer.get(),surface.get(),actor,pose));
                test.Expect(frame.main.x > 3 && frame.main.x < 77 && frame.main.y > 3 && frame.main.y < 77,
                    "Projected hand stays in the body cell");
                if (item == DEVELOPER_GODSWORD)
                {
                    const float angle = frame.angle*.0174532925f;
                    test.ExpectNear(frame.main.x-frame.off.x,std::sin(angle)*6,.001f,"Second grip x");
                    test.ExpectNear(frame.off.y-frame.main.y,std::cos(angle)*6,.001f,"Second grip y");
                }
                CharacterCell body{};
                std::fill(body.begin()+55*80,body.end(),0xff112233u);
                const auto moving = CharacterMotion::Paint(frame,facing,body,{});
                test.Expect(std::equal(moving.begin()+55*80,moving.end(),body.begin()+55*80),
                    "Arm motion leaves feet exactly planted");
            }
            test.Expect(approach.size() == 4,"Motion travels towards contact in four distinct poses");
        }
        const CharacterAppearance variant{{4,2,3,1,4,1}};
        actor.Dress(variant);
        const auto clothed = draw(NONE,NONE);
        test.Expect(clothed != bare,"Fitted choice affects every direction");
        const auto armed = draw(STEEL_AXE,WOODEN_SHIELD,CharacterAction::Chop,2);
        test.Expect(armed != clothed && draw(NONE,NONE) == clothed,"Action restores selected body");
        actor.Dress({});
        test.Expect(draw(NONE,NONE) == bare,"Restoring defaults restores original pixels");
        test.Expect(draw(STEEL_AXE,WOODEN_SHIELD,CharacterAction::Chop,2) != armed,
            "Repeated action invalidates cached appearance");
        // Select the same walk phase with and without equipment. No title, HUD or scenery
        // is present in this capture, so a difference must come from the character.
        for (int stride = 0; stride < 8; ++stride)
        {
            const float distance = (stride+.5f)/8;
            auto walk = [&](ItemType weapon, ItemType off) {
                actor.ResetMotion();
                return Capture(renderer.get(), surface.get(), actor, {facing,weapon,off}, distance);
            };
            const auto empty = walk(NONE,NONE);
            test.Expect(walk(STEEL_AXE,WOODEN_SHIELD) != empty, "Equipped stride in view " + view);
        }
    }
    return test.Finish();
}

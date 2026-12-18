#include "../Tutorial/EmergencyToolRecovery.h"
#include "CharacterHeldItems.h"
#include "CharacterMotion.h"
#include "../Content/Assets/WorldArtResources.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace
{
    using namespace CharacterEquipment;
    using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

    void Check(bool ok)
    {
        if (!ok) throw std::runtime_error(SDL_GetError());
    }

    const Item *Visual(ItemType type)
    {
        const auto it = std::ranges::find(Items, EmergencyToolRecovery::VisualEquivalent(type), &Item::type);
        return it == Items.end() ? nullptr : &*it;
    }

}

CharacterHeldItems::CharacterHeldItems(SDL_Renderer *target, const std::filesystem::path &root)
    : renderer(target)
{
    using namespace CharacterEquipment;
    actionBody.reset(SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,
        CharacterFit::CellWidth,CharacterFit::CellHeight));
    Check(actionBody != nullptr);
    Check(SDL_SetTextureBlendMode(actionBody.get(), SDL_BLENDMODE_BLEND));
    Check(SDL_SetTextureScaleMode(actionBody.get(), SDL_SCALEMODE_NEAREST));
    const WorldArtResources::Image spec{"shapes.png", Width*Columns, Height*Rows, ""};
    const auto bytes = WorldArtResources::ReadPng(root / "held-items" / spec.filename, spec);
    auto *stream = SDL_IOFromConstMem(bytes.data(), bytes.size());
    Check(stream != nullptr);
    Surface original(SDL_LoadPNG_IO(stream, true), SDL_DestroySurface);
    Check(original != nullptr);
    for (unsigned ink = 0; ink < inks.size(); ++ink)
    {
        Surface sheet(SDL_ConvertSurface(original.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
        Check(sheet != nullptr);
        for (int y = 0; y < sheet->h; ++y)
        {
            auto *pixel = static_cast<Uint8 *>(sheet->pixels) + y*sheet->pitch;
            for (int x = 0; x < sheet->w; ++x, pixel += 4)
            {
                const unsigned stop = pixel[0] == 255 && pixel[1] == 0 && pixel[2] <= 3 ? pixel[2] : 0;
                if (ink == 0 && stop && pixel[3])
                    metalStops[(y/Height)*Columns + x/Width] |= 1U << stop;
                if (ink != stop) pixel[3] = 0;
                if (ink != 0) pixel[0] = pixel[1] = pixel[2] = 255;
            }
        }
        inks[ink].reset(SDL_CreateTextureFromSurface(renderer, sheet.get()));
        Check(inks[ink] != nullptr);
        Check(SDL_SetTextureScaleMode(inks[ink].get(), SDL_SCALEMODE_NEAREST));
        Check(SDL_SetTextureBlendMode(inks[ink].get(), SDL_BLENDMODE_BLEND));
    }
}

void CharacterHeldItems::Draw(const CharacterPose &pose, int column, const SDL_FRect &cell,
    SDL_Texture *outfit, const CharacterCell &standing, const CharacterAppearance &look)
{
    using namespace CharacterEquipment;
    using namespace CharacterFit;
    const auto frame = CharacterMotion::Resolve(pose, column);
    const auto *weapon = Visual(pose.mainHand);
    const auto *shield = Visual(pose.offHand);
    SDL_FRect source{static_cast<float>(column*CellWidth),0,CellWidth,CellHeight};
    if (frame.active)
    {
        if (!lastPose || *lastPose != pose || lastLook != look)
        {
            const auto pixels = CharacterMotion::Paint(frame,pose.facing,standing,look);
            Check(SDL_UpdateTexture(actionBody.get(),nullptr,pixels.data(),CellWidth*sizeof(Uint32)));
            lastPose = pose;
            lastLook = look;
        }
        source.x = 0;
        outfit = actionBody.get();
    }
    const float scale = cell.w/CellWidth;
    auto drawItem = [&](const Item &item, SDL_FPoint anchor, float angle) {
        const bool flip = item.shape.mirrorByFacing && frame.flip;
        const int image = item.shape.views[pose.facing];
        const float zoom = scale * 1.35f;
        const SDL_FPoint pivot{(flip ? Width-GripX : GripX)*zoom, GripY*zoom};
        const SDL_FRect src{static_cast<float>((image%Columns)*Width),static_cast<float>((image/Columns)*Height),
            Width,Height};
        const SDL_FRect dest{cell.x + scale*anchor.x - pivot.x, cell.y + scale*anchor.y - pivot.y,
            Width*zoom, Height*zoom};
        for (unsigned ink = 0; ink < inks.size(); ++ink)
        {
            auto *texture = inks[ink].get();
            if (ink > 0)
            {
                if (!(metalStops[image] & (1U << ink))) continue;
                const auto rgb = Palettes[item.material][ink-1];
                Check(SDL_SetTextureColorMod(texture, Uint8(rgb >> 16), Uint8(rgb >> 8), Uint8(rgb)));
            }
            Check(SDL_RenderTextureRotated(renderer, texture, &src, &dest, angle, &pivot,
                flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE));
        }
    };
    const auto drawShield = [&] {
        const SDL_FPoint anchor = frame.heavy ? SDL_FPoint{40.0f+frame.lean,36.0f+frame.dip}
                                              : SDL_FPoint{frame.off.x,frame.off.y-2};
        drawItem(*shield,anchor,frame.heavy ? -12.0f : 0.0f);
    };
    if (shield && frame.shieldBehind) drawShield();
    if (weapon && frame.behind) drawItem(*weapon,frame.main,frame.angle);
    Check(SDL_RenderTexture(renderer,outfit,&source,&cell));
    if (weapon && !frame.behind)
    {
        drawItem(*weapon,frame.main,frame.angle);
        const auto fingers = [&](SDL_FPoint grip) {
            const float x = std::floor(grip.x)-1, y = std::floor(grip.y)-1;
            const SDL_FRect src{source.x+x,y,3,2};
            const SDL_FRect dest{cell.x+x*scale,cell.y+y*scale,3*scale,2*scale};
            Check(SDL_RenderTexture(renderer,outfit,&src,&dest));
        };
        fingers(frame.main);
        if (frame.heavy && frame.active) fingers(frame.off);
    }
    if (shield && !frame.shieldBehind) drawShield();
}

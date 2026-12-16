#include "CharacterFitPreview.h"
#include "CharacterPalette.h"
#include "../Content/Assets/WorldArtResources.h"
#include <cmath>
#include <map>
#include <stdexcept>
#include <string>

namespace
{
    using namespace CharacterFit;
    using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
    using Look = CharacterAppearance;
    static_assert(CellWidth == 80 && CellHeight == 80 && ByFacing.size() == 8);

    Surface LoadLayer(const std::filesystem::path &path, int columns)
    {
        const WorldArtResources::Image spec{"layer.png", columns * CellWidth, CellHeight, ""};
        const auto bytes = WorldArtResources::ReadPng(path, spec);
        auto *stream = SDL_IOFromConstMem(bytes.data(), bytes.size());
        if (!stream) throw std::runtime_error(SDL_GetError());
        Surface decoded(SDL_LoadPNG_IO(stream, true), SDL_DestroySurface);
        if (!decoded || decoded->w != spec.width || decoded->h != spec.height)
            throw std::runtime_error("Cannot decode character layer " + path.string());
        Surface pixels(SDL_ConvertSurface(decoded.get(), SDL_PIXELFORMAT_ARGB8888), SDL_DestroySurface);
        if (!pixels) throw std::runtime_error(SDL_GetError());
        return pixels;
    }

    Uint32 *Row(SDL_Surface *s, int y)
    {
        return reinterpret_cast<Uint32 *>(static_cast<Uint8 *>(s->pixels) + s->pitch*y);
    }

    // Follow the actual crown of each pose. Each profile has its own fringe
    // and temple heights. Keep ears and eyes clear as the head bobs.
    void HairLayer(SDL_Surface *image, int start, int facing, const Look &look)
    {
        const int style = look.ids[Look::Hair];
        if (!style) return;
        const auto &ink = CharacterPalette::Hair[look.ids[Look::HairColour]];
        int top = 0, left = CellWidth, right = -1;
        for (; top < 20; ++top)
        {
            auto *row = Row(image, top) + start;
            for (int x = 18; x < 62; ++x)
                if (row[x] >> 24) { left = std::min(x,left); right = x; }
            if (right >= left) break;
        }
        if (top == 20 || top < 4) throw std::runtime_error("Invalid character crown");
        const int mid = (left + right)/2;
        constexpr int turn[]{0,-2,2,0,-1,1,-1,1};
        constexpr int depth[]{3,6,6,10,4,4,9,9};
        const int axis = turn[facing];
        constexpr int crest[]{0,1,0,1,2,3,2,1,2,2,1,0,1,0,0};
        constexpr int fringe[]{1,1,0,1,0,0,1,0,0,1,2,0,1,0,0};
        for (int x = -7; x <= 7; ++x)
        {
            const int edge = std::abs(x);
            const int lift = style == 2 ? crest[x+7] : 0;
            const int first = (edge <= 3 ? -1 : edge <= 5 ? 0 : edge == 6 ? 1 : 3) - lift;
            int last = depth[facing] - (axis*x)/2;
            if (axis == 0 && facing == 0 && edge >= 5) last += edge-4;
            if (axis != 0 && x*axis > 0) last = std::max(2,last);
            last = std::min(last, edge == 7 ? 6 : 10);
            if (style == 2 && edge < 6) last += fringe[x+7];
            for (int y = first; y <= last; ++y)
            {
                auto &pixel = Row(image, top+y)[start+mid+x];
                if (y >= 2 && !(pixel >> 24)) continue;
                // Shade in locks, keeping the outline a single clean contour.
                const bool lock = (x == -4 || x == 0 || x == 3) && y < first+4;
                const int shade = y == first || y == last || edge == 7 ? 0 :
                    y >= last-1 || edge == 6 ? 1 : y == first+1 ? (x < 2 ? 5 : 4) :
                    lock ? 4 : (x < 2 && y < 4 ? 3 : 2);
                pixel = 0xff000000u | ink[shade];
            }
        }
    }

    int ColumnAt(const CharacterFit::Clip &clip, int phase)
    {
        for (std::size_t i = 0; i < clip.columns.size(); ++i)
        {
            if (phase < clip.durations[i]) return clip.columns[i];
            phase -= clip.durations[i];
        }
        return clip.columns.front();
    }
}

struct CharacterFitPreview::Source
{
    struct Layers { Surface body, tunic, full, knee; };
    SDL_Renderer *renderer;
    CharacterHeldItems heldItems;
    std::map<decltype(CharacterAppearance::ids), std::shared_ptr<const Painted>> residents;
    std::array<std::optional<Layers>, ByFacing.size()> layers;
    Source(SDL_Renderer *target, const std::filesystem::path &root) : renderer(target), heldItems(target, root)
    {
        for (std::size_t i = 0; i < layers.size(); ++i)
        {
            const auto &dir = *ByFacing[i];
            const int columns = static_cast<int>(dir.hands.size());
            if (columns < 1 || columns > 12) throw std::runtime_error("Invalid character column count");
            layers[i].emplace(Layers{LoadLayer(root/dir.body, columns), LoadLayer(root/dir.tunic, columns),
                LoadLayer(root/dir.fullPants, columns), LoadLayer(root/dir.kneePants, columns)});
        }
    }
};

CharacterFitPreview::CharacterFitPreview(SDL_Renderer *target, const std::filesystem::path &root,
    bool kneePants, bool nativeSize, bool switchable)
    : source(std::make_shared<Source>(target, root)), scale(nativeSize ? 1.0f : 0.6f), canSwitchTrousers(switchable)
{
    Look initial;
    initial.ids[Look::Length] = kneePants;
    Dress(initial);
}

CharacterFitPreview::CharacterFitPreview(const CharacterFitPreview &actor, float displayScale)
    : source(actor.source), layers(actor.layers), look(actor.look), scale(displayScale), canSwitchTrousers(true) {}

void CharacterFitPreview::Dress(const Look &appearance)
{
    if (!appearance.Valid()) throw std::invalid_argument("Unknown appearance");
    if (layers.front() && look == appearance) return;
    decltype(layers) fresh;
    for (int i = 0; i < static_cast<int>(layers.size()); ++i)
        fresh[i] = PaintDirection(i, appearance);
    layers.swap(fresh);
    look = appearance;
}

std::shared_ptr<const CharacterFitPreview::Painted> CharacterFitPreview::PaintDirection(int i, const Look &appearance)
{
    using namespace CharacterPalette;
    const auto &ids = appearance.ids;
    const auto &base = *source->layers[i];
    auto *pants = ids[Look::Length] ? base.knee.get() : base.full.get();
    const int width = base.body->w;
    Surface composed(SDL_CreateSurface(width, CellHeight, SDL_PIXELFORMAT_ARGB8888), SDL_DestroySurface);
    if (!composed) throw std::runtime_error(SDL_GetError());
    for (int y = 0; y < CellHeight; ++y)
    {
        auto *out = Row(composed.get(), y);
        const auto *body = Row(base.body.get(),y), *legs = Row(pants,y), *top = Row(base.tunic.get(),y);
        for (int x = 0; x < width; ++x)
        {
            constexpr Uint32 mask = 0xffffff;
            if (top[x] >> 24) out[x] = 0xff000000u | Dye(top[x]&mask, Shirts[0], Shirts[ids[Look::Tunic]]);
            else if (legs[x] >> 24) out[x] = 0xff000000u | Dye(legs[x]&mask, Pants[0], Pants[ids[Look::Trousers]]);
            else out[x] = (body[x] & ~mask) | SkinColour(body[x]&mask, ids[Look::Skin]);
        }
    }
    for (int x = 0; x < width; x += CellWidth) HairLayer(composed.get(),x,i,appearance);
    auto painted = std::make_shared<Painted>();
    const int idle = ByFacing[i]->idle.columns.front();
    for (int y = 0; y < CellHeight; ++y)
        std::copy_n(Row(composed.get(),y) + idle*CellWidth, CellWidth, painted->standing.data()+y*CellWidth);
    painted->texture.reset(SDL_CreateTextureFromSurface(source->renderer,composed.get()), SDL_DestroyTexture);
    if (!painted->texture || !SDL_SetTextureScaleMode(painted->texture.get(),SDL_SCALEMODE_NEAREST) ||
        !SDL_SetTextureBlendMode(painted->texture.get(),SDL_BLENDMODE_BLEND))
        throw std::runtime_error(SDL_GetError());
    return painted;
}

bool CharacterFitPreview::DrawResident(float footX, float footY, const Look &appearance, Uint64 tick)
{
    if (!appearance.Valid()) return false;
    auto [it, inserted] = source->residents.try_emplace(appearance.ids);
    if (inserted)
    {
        try { it->second = PaintDirection(0, appearance); }
        catch (const std::exception &e) { SDL_Log("Resident art unavailable: %s", e.what()); }
    }
    if (!it->second) return false;
    const auto &idle = ByFacing[0]->idle;
    const int column = ColumnAt(idle, tick % idle.milliseconds);
    constexpr float size = 0.6f;
    const SDL_FRect src{float(column * CellWidth), 0, float(CellWidth), float(CellHeight)};
    const SDL_FRect dest{footX - PivotX * size, footY - PivotY * size, CellWidth * size, CellHeight * size};
    return SDL_RenderTexture(source->renderer, it->second->texture.get(), &src, &dest);
}

void CharacterFitPreview::Adopt(CharacterFitPreview &preview) noexcept
{
    layers.swap(preview.layers);
    std::swap(look, preview.look);
}

bool CharacterFitPreview::ToggleTrousers()
{
    if (!canSwitchTrousers) return false;
    auto choice = look;
    choice.ids[Look::Length] ^= 1;
    Dress(choice);
    return true;
}

bool CharacterFitPreview::SupportsFacing(int facing)
{
    return facing >= 0 && static_cast<std::size_t>(facing) < ByFacing.size() && ByFacing[facing] != nullptr;
}

void CharacterFitPreview::ResetMotion()
{
    started = false;
    wasWalking = false;
    walkDistance = 0.0f;
}

SDL_FRect CharacterFitPreview::OcclusionBounds(float groundX, float groundY, int facing) const
{
    const auto &direction = *ByFacing[facing];
    const float halfWidth = direction.halfWidth * scale;
    const float height = (direction.height + (look.ids[Look::Hair] ? 3 : 0)) * scale;
    return {groundX - halfWidth, groundY - height, 2 * halfWidth, height};
}

void CharacterFitPreview::Draw(float groundX, float groundY, const CharacterPose &pose, float travelled, Uint64 tick)
{
    if (!SupportsFacing(pose.facing)) return;
    const auto &direction = *ByFacing[pose.facing];
    const bool walking = travelled > 0.002f;
    int column;
    if (pose.action != CharacterAction::Carry)
    {
        ResetMotion();
        column = direction.idle.columns.front();
    }
    else if (walking)
    {
        walkDistance = std::fmod(walkDistance + travelled, 1.0f);
        column = ColumnAt(direction.walk, static_cast<int>(walkDistance * direction.walk.milliseconds));
    }
    else
    {
        if (!started || wasWalking) idleStart = tick;
        walkDistance = 0.0f;
        column = ColumnAt(direction.idle, static_cast<int>((tick - idleStart) % direction.idle.milliseconds));
    }
    started = pose.action == CharacterAction::Carry;
    wasWalking = walking && started;
    const SDL_FRect dest{groundX - PivotX * scale, groundY - PivotY * scale, CellWidth * scale, CellHeight * scale};
    const auto &outfit = *layers[pose.facing];
    source->heldItems.Draw(pose, column, dest, outfit.texture.get(), outfit.standing, look);
}

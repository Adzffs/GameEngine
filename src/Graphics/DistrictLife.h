#pragma once

#include "../World/Map.h"
#include "../Combat/MeleeCombatFeedback.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <algorithm>

namespace DistrictLife
{
struct Detail
{
    SDL_Renderer *r;
    float x, y;
    SDL_Color old{};
    Detail(SDL_Renderer *renderer, float left, float top) : r(renderer), x(left), y(top)
    {
        SDL_GetRenderDrawColor(r, &old.r, &old.g, &old.b, &old.a);
    }
    ~Detail() { SDL_SetRenderDrawColor(r, old.r, old.g, old.b, old.a); }
    void box(float dx, float dy, float w, float h, unsigned c) const
    {
        SDL_SetRenderDrawColor(r, c >> 16, (c >> 8) & 255, c & 255, 255);
        const SDL_FRect rect{std::round(x + dx), std::round(y + dy), w, h};
        SDL_RenderFillRect(r, &rect);
    }
};

// No world RNG, entity IDs or collision. Keep each flight inside its host tile.
inline void Nature(SDL_Renderer *r, Map &map, int x, int y, Uint64 tick)
{
    const unsigned hash = (x * 73856093u) ^ (y * 19349663u);
    const auto time = tick + hash;
    if (map.GetGroundType(x, y) == TileType::WATER)
    {
        if (hash % 3 || time % 3600 >= 1920) return;
        const int step = time % 3600 / 240;
        const Detail p(r, x * 32 + 12 + step, y * 32 + 10 + hash % 11);
        const unsigned color = step < 2 || step > 5 ? 0x51858c : 0x86bdba;
        p.box(-4, 0, 7, 1, color);
        p.box(3, -1, 3, 1, color);
        p.box(-1, 3, 4, 1, 0x55999d);
        if (hash % 15 == 0 && step == 4) p.box(0, -2, 1, 5, 0xe6f9d4);
        return;
    }
    if (hash % 29 || map.GetTileType(x, y) != TileType::GRASS) return;
    if (hash % 5 == 0)
    {
        // A rabbit crouches, springs forward, lands and turns for the return hop.
        const int phase = time % 6200;
        const int t = phase % 3100;
        const int side = phase < 3100 ? 1 : -1;
        const float f = std::clamp((t - 1760) / 420.f, 0.f, 1.f);
        const float cx = x * 32 + 16 + side * (14 * f - 7);
        const float cy = y * 32 + 24;
        const bool crouch = (t >= 1600 && t < 1760) || (t >= 2180 && t < 2320);
        Detail p(r, cx, cy);
        p.box(-6, 0, 12, 2, 0x39472a);
        p.y -= std::round(32 * f * (1 - f));
        p.box(-6, -6, 11, 6, 0x574032);
        p.box(-5, -7, 9, 6, 0xb99461);
        p.box(-4, -6, 5, 3, 0xe1c696);
        p.box(-side * 6 - 1, -5, 3, 3, 0xf4dfb7);
        const int h = crouch ? -7 : -10;
        p.box(side * 4 - 3, h, 6, 6, 0x64412f);
        p.box(side * 4 - 2, h, 5, 5, 0xdcb482);
        p.box(side * 4 - 2, h - 5, 2, 6, 0x996841);
        p.box(side * 4 + 1, h - 4, 2, 5, 0xf4d49c);
        p.box(side * 5, h + 1, 1, 2, 0x281f26);
        return;
    }
    const float a = (time % 5200) * 0.0012083f;
    Detail p(r, x * 32 + 16 + 8 * std::sin(a), y * 32 + 16 + 6 * std::sin(2 * a));
    const int wing = (time / 110) % 2 ? 3 : 1;
    p.box(-wing, -2, 2 * wing + 1, 3, hash % 2 ? 0xffbd50 : 0xaee6db);
    p.box(0, -1, 1, 4, 0x50332b);
    p.box(-wing, -3, 1, 2, 0xffefb8);
    p.box(wing, -3, 1, 2, 0xffefb8);
}

inline void Counter(SDL_Renderer *r, float x, float y, bool staffed)
{
    const Detail p(r,x,y);
    if (!staffed)
    {
        p.box(-7,-27,14,16,0x36557a);
        p.box(-5,-35,10,10,0xda995d);
        p.box(-5,-36,10,3,0x4c3635);
    }
    // Oak and brass teller window. The document and coins face the customer.
    for (int u : {-19,14})
    {
        p.box(u,-42,6,43,0x35252a);
        p.box(u+1,-41,3,39,0x915332);
        p.box(u+1,-36,1,30,0xe6a560);
        p.box(u,-20,6,3,0xe5b458);
    }
    p.box(-21,-46,42,7,0x40272a);
    p.box(-20,-45,40,2,0xf0bf66);
    p.box(-19,-42,38,2,0x935632);
    p.box(-21,-13,42,16,0x392329);
    p.box(-19,-8,38,9,0x93532f);
    for (int u : {-17,-5,7}) p.box(u,-7,10,6,0x632f24);
    p.box(-22,-15,44,6,0xbc773d);
    p.box(-22,-11,44,1,0xf3bf74);
    p.box(-12,-16,10,5,0xffdc90);
    p.box(-10,-14,5,1,0x8d5d47);
    for (int i : {3,8})
    {
        p.box(i,-16,4,4,0xa3572b);
        p.box(i,-17,4,2,0xffdc63);
    }
    p.box(-3,-8,6,7,0x294971);
    p.box(-1,-6,2,3,0xffcc66);
}

inline void Room(SDL_Renderer *r, const Building &b, Uint64 tick)
{
    if (b.width < 5 || b.height < 4) return;
    const bool smith = b.id == "building.workshop.001" || b.id == "building.depot.001";
    const bool bank = b.id == "building.countinghouse.001";
    const bool lodge = b.id == "building.forester.001" || b.id == "building.lodge.001";
    const bool hall = b.id == "building.hall.001" || b.id == "building.watch.001";
    const unsigned cloth = smith ? 0x984329 : bank ? 0x304d79 : lodge ? 0x276155 : hall ? 0x893748 : 0x695076;
    const Detail p(r, (b.x + 1) * 32, (b.y + 1) * 32);
    const int w = (b.width - 2) * 32, h = (b.height - 2) * 32;
    // Flat woven rug and floor inlay. The door approach stays open.
    p.box(12, 25, w - 24, h - 29, 0x452d30);
    p.box(14, 26, w - 28, h - 32, cloth);
    p.box(18, 29, w - 36, h - 38, 0xe3af67);
    p.box(20, 31, w - 40, h - 42, cloth);
    for (int i = -6; i <= 6; ++i)
    {
        const int span = 12 - 2 * std::abs(i);
        p.box(w / 2 - span, h / 2 + 10 + i, span * 2 + 2, 1, 0xffd487);
        if (span >= 5) p.box(w / 2 - span + 4, h / 2 + 10 + i, span * 2 - 6, 1, cloth);
    }
    for (int i = 18; i < w - 15; i += 8) p.box(i, h - 5, 3, 4, 0xf8d48a);
    // Back-wall bookcase and sideboard, kept shallow so feet always draw in front.
    p.box(0, -10, 34, 31, 0x38272a);
    for (int j : {-7, 5})
    {
        p.box(2, j + 9, 30, 2, 0xab6740);
        constexpr unsigned books[]{0x527571,0xc29d5a,0x98463b,0x50638a,0x7a9760};
        for (int i = 0; i < 7; ++i)
        {
            const int rise = (i * 7 + j + 9) % 3;
            p.box(4 + 4 * i, j + rise, 3, 9 - rise, books[(i + j + 10) % 5]);
            p.box(4 + 4 * i, j + 5, 3, 1, 0xf7cf80);
        }
    }
    p.box(0, -11, 34, 3, 0xca8750);
    p.box(w - 39, 1, 38, 19, 0x402830);
    p.box(w - 37, 8, 34, 10, 0x875033);
    p.box(w - 39, 0, 38, 7, 0xb37946);
    p.box(w - 39, 5, 38, 1, 0xf2bd72);
    for (int i : {11, 29}) p.box(w - i, 11, 3, 3, 0xffcd65);
    if (smith)
    {
        for (int i : {8, 14, 20})
        {
            p.box(w - 23, i - 10, 14, 4, 0x484556);
            p.box(w - 21, i - 11, 11, 2, 0xcbd1be);
        }
    }
    else if (bank)
    {
        for (int i : {10, 16, 22})
        {
            p.box(w - i, -i / 3, 5, i / 3 + 3, 0xb47322);
            p.box(w - i, -i / 3, 5, 2, 0xffdf65);
        }
    }
    else
    {
        p.box(w - 20, -5, 10, 9, 0x96442b);
        p.box(w - 22, -6, 14, 3, 0xf09756);
        p.box(w - 16, -17, 2, 11, 0x488352);
        p.box(w - 22, -14, 6, 4, 0x89b34c);
        p.box(w - 14, -11, 6, 3, 0x599741);
        p.box(w - 17, -19, 5, 5, 0xffcc72);
    }
    if (w >= 128 && !bank)
    {
        p.box(w / 2 - 22, 2, 44, 16, 0x482b29);
        p.box(w / 2 - 20, 0, 40, 13, 0xb56b3e);
        p.box(w / 2 - 18, 1, 36, 1, 0xe5974b);
        p.box(w / 2 - 12, 2, 20, 9, 0xf5d79b);
        p.box(w / 2 - 10, 4, 10, 1, 0x825032);
        p.box(w / 2 - 10, 7, 14, 1, 0x825032);
    }
    p.box(w - 33, -6, 4, 10, 0xffdfa1);
    p.box(w - 34, -11, 6, 6, 0xff8a31);
    p.box(w - 32, -13 - static_cast<int>((tick / 160) % 2), 2, 7, 0xfff392);
}

inline void Impact(SDL_Renderer *r, const SDL_FRect &body, const MeleeCombatFeedback &hit, Uint64 age)
{
    if (age >= 360) return;
    const Detail p(r, body.x + body.w / 2, body.y + body.h / 2);
    const float t = age / 360.f;
    if (!hit.hit)
    {
        for (int i = 0; i < 3; ++i)
            p.box(-17 + 26 * t + i * 2, -7 + 5 * i, 10 - i * 2, 1, 0xcce6f3);
        return;
    }
    const bool blocked = hit.actualDamageApplied <= 0;
    const float radius = 6 + 18 * t * (2 - t);
    for (int i = 0; i < 8; ++i)
    {
        const float a = i * 0.78539816f + 0.32f;
        const float dx = std::cos(a), dy = std::sin(a);
        const float range = radius * (i % 2 ? 1 : .78f);
        const float fall = blocked ? 0 : 9 * t * t;
        p.box(dx * range, dy * range + fall, age < 180 ? 3 : 2, 2, blocked ? 0x83cff4 : 0xff993d);
        if (age < 210) p.box(dx * (range - 3), dy * (range - 3) + fall, 2, 2, 0xfff3c2);
    }
}
}

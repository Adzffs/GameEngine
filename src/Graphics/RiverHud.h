#pragma once

#include <SDL3/SDL.h>
#include <array>
#include <algorithm>
#include <string_view>

// Logical screen pixels. Shared brass fittings, stained wood and dark teal enamel.
namespace RiverHud
{
constexpr unsigned ink = 0x15161c, enamel = 0x17282b, edge = 0x815638;
constexpr unsigned brass = 0xc38b51, gold = 0xffcf80, ivory = 0xffefd0, mint = 0xa8e5cc;
constexpr SDL_FRect objective{18, 84, 368, 70};
constexpr SDL_FRect vitals{18, 18, 274, 60};
constexpr SDL_FRect chart{1030, 12, 230, 194};
constexpr SDL_FRect mapArea{1040, 42, 210, 154};

inline void Tint(SDL_Renderer *r, unsigned c)
{
    SDL_SetRenderDrawColor(r, c >> 16, (c >> 8) & 255, c & 255, 255);
}

inline void Box(SDL_Renderer *r, float x, float y, float w, float h, unsigned c)
{
    Tint(r, c);
    const SDL_FRect b{x, y, w, h};
    SDL_RenderFillRect(r, &b);
}

inline void Frame(SDL_Renderer *r, SDL_FRect b, bool active = false)
{
    const auto [x,y,w,h] = b;
    Box(r,x+2,y+4,w-4,h-2,ink);
    Box(r,x,y+3,w,h-6,ink);
    Box(r,x+3,y,w-6,h,ink);
    Box(r,x+2,y+2,w-4,h-4,active ? gold : brass);
    Box(r,x+3,y+3,w-6,h-6,edge);
    Box(r,x+5,y+5,w-10,h-10,active ? 0x295051 : enamel);
    Box(r,x+6,y+5,w-12,1,active ? 0x56837a : 0x385051);
    for (float u : {x+2,x+w-7}) for (float v : {y+2,y+h-7})
    {
        Box(r,u,v,5,5,ink);
        Box(r,u+1,v+1,3,3,brass);
        Box(r,u+1,v+1,2,1,gold);
    }
}

// Original 5 x 7 capitals, one five-bit mask per row. Draw horizontal runs.
constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 /-.:!?%+[]'(),&";
constexpr std::array<std::array<unsigned,7>, alphabet.size()> glyphs{{
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
    {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},
    {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
    {6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
    {14,17,17,15,1,2,12},{},{1,1,2,4,8,16,16},{0,0,0,31,0,0,0},
    {0,0,0,0,0,6,6},{0,4,4,0,4,4,0},{4,4,4,4,4,0,4},{14,17,1,6,4,0,4},
    {25,26,2,4,8,11,19},{0,4,4,31,4,4,0},{14,8,8,8,8,8,14},{14,2,2,2,2,2,14},
    {4,4,8,0,0,0,0},{2,4,8,8,8,4,2},{8,4,2,2,2,4,8},{0,0,0,0,0,4,8},
    {12,18,20,8,21,18,13}
}};

inline void Text(SDL_Renderer *r, float x, float y, std::string_view label, unsigned color = ivory, int scale = 2)
{
    Tint(r, color);
    std::array<SDL_FRect, 256> strokes;
    int count = 0;
    for (char c : label)
    {
        const auto index = alphabet.find(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
        const auto &glyph = glyphs[index == alphabet.npos ? alphabet.find('?') : index];
        for (int row = 0; row < 7; ++row)
            for (int i = 0; i < 5; ++i)
            {
                if (!(glyph[row] & (16 >> i))) continue;
                const int start = i;
                while (i < 4 && (glyph[row] & (8 >> i))) ++i;
                strokes[count++] = {x + start * scale, y + row * scale, float((i - start + 1) * scale), float(scale)};
                if (count == int(strokes.size())) { SDL_RenderFillRects(r, strokes.data(), count); count = 0; }
            }
        x += scale * 6;
    }
    if (count) SDL_RenderFillRects(r, strokes.data(), count);
}

inline void Icon(SDL_Renderer *r, float x, float y, int which)
{
    // Star, scroll, pack, shield, open book, cog, heart, lightning, bank, compass.
    static constexpr unsigned shapes[][11]{
        {32,32,112,112,2047,1022,508,476,396,388,0},
        {1022,1543,1029,1028,1508,1028,1508,1028,2044,1028,1016},
        {248,136,508,1022,890,1018,1022,770,1018,1022,508},
        {32,248,2047,1057,1057,1057,546,546,292,168,112},
        {0,910,2039,1057,1773,1057,1773,1057,1057,2015,112},
        {112,634,1022,910,1799,1799,1799,910,1022,634,112},
        {0,396,990,2047,2047,1022,508,248,112,32,0},
        {60,120,240,480,1022,508,120,240,224,192,128},
        {32,248,1022,2047,0,682,682,682,682,1022,2047},
        {32,112,112,248,216,476,396,774,1026,0,0}
    };
    for (int j=0;j<11;++j) for (int i=0;i<11;++i)
        if (shapes[which][j] & (1024 >> i))
            Box(r,x+i*2,y+j*2,2,2,which==6 ? (j<5 ? 0xff7860 : 0xc53c46) :
                which==7 ? mint : j<5 ? gold : brass);
}

inline void Meter(SDL_Renderer *r, float x, float y, float w, float ratio, unsigned color, unsigned light)
{
    Box(r,x,y,w,12,ink);
    const int fill = static_cast<int>((w-4) * std::clamp(ratio,0.f,1.f));
    if (fill)
    {
        Box(r,x+2,y+2,fill,8,color);
        Box(r,x+2,y+2,fill,2,light);
    }
}

inline void Tool(SDL_Renderer *r, float x, float y, float size, unsigned metal, bool pick)
{
    // Common diagonal grip. The axe has one broad edge, the pick two narrow tips.
    const int scale = std::max(1, int(size / 18));
    const auto mark = [&](int u, int v, int w, int h, unsigned c) {
        Box(r,x+int(size/2)+(u-8)*scale,y+int(size/2)+(v-8)*scale,w*scale,h*scale,c);
    };
    for (int i=0;i<10;++i) mark(1+i,11-i,4,4,ink);
    if (pick)
    {
        for (int i=0;i<10;++i) mark(4+i,i*i/11,4,4,ink);
    }
    else for (int i=0;i<7;++i) mark(5+i,i/2,4,6+i/2,ink);
    for (int i=0;i<10;++i) mark(2+i,12-i,2,2,i%3 ? 0xb26c3c : 0xd49854);
    if (pick)
    {
        for (int i=0;i<10;++i)
        {
            const int u=5+i, v=1+i*i/11;
            mark(u,v,2,2,metal);
            mark(u,v,1,1,ivory);
        }
        mark(14,9,1,3,metal);
        mark(14,12,1,1,ivory);
    }
    else
    {
        for (int i=0;i<7;++i)
        {
            const int u=6+i, v=1+i/2;
            mark(u,v,2,4+i/2,metal);
            mark(u,v+3+i/2,1,1,ivory);
        }
        mark(12,4,2,5,0xffdc99);
    }
    mark(9,4,2,2,edge);
    mark(9,4,1,1,gold);
}
}

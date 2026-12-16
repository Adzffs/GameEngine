#pragma once

#include "../NPC/NpcType.h"
#include <SDL3/SDL.h>
#include <array>
#include <string_view>

namespace DistrictSprites
{
// Two screen pixels per cell. Art is anchored to the existing interaction
// rectangle so target rings, health bars and movement keep their old positions.
template <size_t N>
void Paint(SDL_Renderer *renderer, const SDL_FRect &bounds, const char *const (&rows)[N],
           const std::array<unsigned, 7> &palette, bool inhale = false, int blinkRow = -1)
{
    const float x = bounds.x + bounds.w / 2 - std::string_view(rows[0]).size();
    const float y = bounds.y + bounds.h + 2 - N * 2;
    SDL_Color previous{};
    SDL_GetRenderDrawColor(renderer, &previous.r, &previous.g, &previous.b, &previous.a);
    for (size_t row = 0; row < N; ++row)
    {
        const std::string_view line(rows[row]);
        for (size_t start = 0, end; start < line.size(); start = end)
        {
            end = start + 1;
            while (end < line.size() && line[start] == line[end]) ++end;
            if (line[start] == '.') continue;
            const bool eyelid = static_cast<int>(row) == blinkRow && line[start] == '0' && start >= 3 && end <= line.size() - 3;
            const unsigned rgb = palette[eyelid ? 4 : line[start] - '0'];
            SDL_SetRenderDrawColor(renderer, (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, 255);
            // Raise the head and shoulders one pixel, extending the tunic to keep the boots planted.
            const float lift = inhale && row <= 9 ? 1.0f : 0.0f;
            const SDL_FRect run{x + 2 * start, y + 2 * row - lift, 2.0f * (end - start), row == 9 ? 2 + lift : 2};
            SDL_RenderFillRect(renderer, &run);
        }
    }
    SDL_SetRenderDrawColor(renderer, previous.r, previous.g, previous.b, previous.a);
}

inline bool Villager(SDL_Renderer *renderer, const SDL_FRect &bounds, NpcType type, Uint64 tick)
{
    // Hair, cloth, light, skin, trim and leather.
    std::array<unsigned, 7> colors;
    switch (type)
    {
    case NpcType::ELIA_REED: colors = {0x211c28,0x61332a,0x254174,0x5182aa,0xf0b17c,0xf9d475,0x57312a}; break;
    case NpcType::NESSA_THORNE: colors = {0x201f21,0xad4925,0x254a32,0x67904a,0xf6bd89,0xe8cb68,0x553825}; break;
    case NpcType::SERA_FLINT: colors = {0x22192a,0xd9c6a0,0x543563,0x995477,0xb76d48,0xffce68,0x452634}; break;
    case NpcType::TORREN_ASH: colors = {0x241b23,0x432e29,0x713022,0xcb6037,0xba734d,0xffb343,0x503631}; break;
    case NpcType::BRANN_DEEPWELL: colors = {0x211c26,0x997054,0x38444f,0x879099,0xe9a871,0xffce5c,0x6d3921}; break;
    default: return false;
    }
    static constexpr const char *coat[]{
        "...00000...", "..0111110..", "..0115110..", "..0144410..",
        "..0104010..", "..0144410..", ".011242110.", ".033352220.",
        "03233522220", "02033222020", "04066566040", ".023333220.",
        ".023322220.", ".022222220.", "..0600060..", ".0660.0660.",
        ".0000.0000."};
    static constexpr const char *apron[]{
        "....0000....", "...033330...", "..03355320..", "..02255220..",
        "..01444410..", "..01044010..", "..01144110..", ".0331111220.",
        "033633326220", "020666666020", "040665566040", "040666666040",
        ".0066666600.", "..06666660..", "..02200220..", ".0660..0660.",
        ".0000..0000."};
    const Uint64 phase = tick + static_cast<unsigned>(type) * 743u;
    const bool inhale = phase % 3200 < 1240;
    const bool blink = phase % 4780 < 120;
    if (type == NpcType::TORREN_ASH || type == NpcType::BRANN_DEEPWELL)
        Paint(renderer, bounds, apron, colors, inhale, blink ? 5 : -1);
    else Paint(renderer, bounds, coat, colors, inhale, blink ? 4 : -1);
    return true;
}

inline bool Encounter(SDL_Renderer *renderer, const SDL_FRect &bounds, NpcType type)
{
    switch (type)
    {
    case NpcType::PASSIVE_DEVELOPMENT_MONSTER:
    {
        static constexpr const char *moss[]{
            "......00...", "..00.030...", "..03020....", "...02000...",
            "..0333320..", ".032222220.", "03201110220", "02015151020",
            "02111111120", ".022222220.", "..010.010..", "..000.000.."};
        Paint(renderer, bounds, moss, {0x1c2320,0x35422a,0x55883c,0xa8d653,0,0xffda73,0});
        return true;
    }
    case NpcType::AGGRESSIVE_DEVELOPMENT_MONSTER:
    {
        static constexpr const char *fang[]{
            "..0.......0..", "..30.....03..", "..230000032..", "..012333210..",
            ".01222122210.", "0125511155210", ".01114241110.", "..014111410..",
            ".02214441020.", "0122100012210", "0110.....0110", "0440.....0440"};
        Paint(renderer, bounds, fang, {0x261929,0x532733,0x9e3629,0xf66b31,0xe8ce9c,0xffdf57,0});
        return true;
    }
    case NpcType::DURABLE_DEVELOPMENT_MONSTER:
    {
        static constexpr const char *shell[]{
            "....00000....", "..003333200..", ".03220302220.", "0322202021320",
            "0200011100020", "0122111112210", ".01023320110.", "0201151511020",
            "0102111112010", "000.00000.000"};
        Paint(renderer, bounds, shell, {0x1b1e2c,0x364050,0x647380,0xb1b6ac,0,0xffc552,0});
        return true;
    }
    case NpcType::ELITE_DEVELOPMENT_MONSTER:
    {
        static constexpr const char *warden[]{
            "..3.........3..", "..43...5...34..", "..043.040.340..",
            "...042232240...", ".0002111112000.", "032215414512230",
            "022201111102220", ".0132045402310.", ".0112045402110.",
            "032102030201230", "022102212201220", ".00.0211120.00.",
            "...021101120...", "..02210.01220..", "..00000.00000.."};
        Paint(renderer, bounds, warden, {0x1d1624,0x392337,0x763951,0xd84b29,0xff8a31,0xffeb80,0});
        return true;
    }
    default: return false;
    }
}
}

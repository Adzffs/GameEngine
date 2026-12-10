#pragma once

#include "Player/CharacterAppearance.h"
#include <array>
#include <cstdint>

namespace CharacterPalette
{
    using Colour = std::uint32_t;
    using Ramp = std::array<Colour, 6>;
    using Look = CharacterAppearance;
    // Each of the six original cloth shades is mapped independently.
    inline constexpr std::array<Ramp, Look::Sizes[Look::Tunic]> Shirts{{
        {0x10292a,0x163c3c,0x20534f,0x2f6c61,0x488574,0x71a18a},
        {0x281421,0x492130,0x752e36,0xa3403d,0xc75948,0xee946b},
        {0x101b35,0x192e51,0x274775,0x376798,0x528abe,0x9ec8df},
        {0x382019,0x63351d,0x905223,0xc68332,0xeab451,0xf9d782},
        {0x22192e,0x39294d,0x563568,0x744a91,0x996bad,0xc29acc},
        {0x353235,0x63584e,0x8e8069,0xb4a385,0xd9c8a3,0xffefcf}
    }};
    inline constexpr std::array<Ramp, Look::Sizes[Look::Trousers]> Pants{{
        {0x241d23,0x352a2a,0x49382f,0x624a38,0x7c6247,0x97805a},
        {0x11101b,0x1f1d27,0x2a2934,0x3a3a46,0x515360,0x777986},
        {0x141c21,0x232f26,0x334831,0x49613e,0x667e4e,0x88a35f},
        {0x1a1526,0x232540,0x30375c,0x404c79,0x586c94,0x7c93af},
        {0x322120,0x563931,0x7c5740,0xa47d53,0xc7a06b,0xdec288}
    }};
    inline constexpr std::array<Ramp, Look::Sizes[Look::HairColour]> Hair{{
        {0x1b1016,0x371c19,0x542c20,0x743f29,0x975638,0xbb7650},
        {0x0d0b17,0x181524,0x252335,0x353247,0x4d485e,0x676178},
        {0x341514,0x63271c,0x993d21,0xbd5627,0xe37c3c,0xffb269},
        {0x4e2c1d,0x88562e,0xb47a3e,0xd69c4c,0xedc476,0xffe8ae},
        {0x2d2c39,0x505266,0x747d90,0x9ca8b5,0xc9d1d1,0xeff4e9}
    }};
    // Exact identifiers from the source body ramp. The near-black outlines,
    // eyes, highlights shared with eyes and neutral underlayer are excluded.
    inline constexpr std::array<Colour, 18> Body{
        0x5f1c27,0x7a262b,0x842f2e,0x8e3830,0x9a4231,0xa84f35,0xb25839,0xbe6641,0xca744a,
        0xd38052,0xda8d5d,0xe49c69,0xeaaa76,0xeeb683,0xf4ca9a,0xfcdcb2,0xfcebcf,0xd5bda1};
    inline constexpr std::array<Ramp, Look::Sizes[Look::Skin]> Skin{{
        {0x5f1c27,0x8e3830,0xb25839,0xd38052,0xeaaa76,0xf4ca9a},
        {0x763634,0xad5540,0xcb745a,0xe99872,0xffc897,0xffebc9},
        {0x4b1f20,0x7a3725,0x98512e,0xb77040,0xd99758,0xf4c688},
        {0x36171b,0x57291f,0x703b28,0x8d5236,0xae7350,0xda9f71},
        {0x23121a,0x391c20,0x512a23,0x6b3c2c,0x86513d,0xb37d59}
    }};
    inline constexpr std::array<int, Body.size()> SkinIndex{0,0,1,1,1,2,2,2,3,3,3,4,4,4,5,5,5,5};
    constexpr Colour Dye(Colour rgb, const Ramp &source, const Ramp &target)
    {
        for (unsigned i = 0; i < source.size(); ++i)
            if (rgb == source[i]) return target[i];
        return rgb;
    }
    constexpr Colour SkinColour(Colour rgb, int choice)
    {
        if (choice != 0)
            for (unsigned i = 0; i < Body.size(); ++i)
                if (rgb == Body[i]) return Skin[choice][SkinIndex[i]];
        return rgb;
    }
}

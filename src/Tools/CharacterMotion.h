#pragma once

#include "CharacterHeldItems.h"

namespace CharacterMotion
{
    // All coordinates are in the single native body cell. The same resolved
    // frame supplies the silhouette, both hands, depth and item transforms.
    struct Frame
    {
        SDL_FPoint main, off;
        float angle;
        int lean, dip;
        bool active, heavy, behind, shieldBehind, flip;
    };
    Frame Resolve(const CharacterPose &pose, int column);
    CharacterCell Paint(const Frame &frame, int facing, const CharacterCell &standing,
        const CharacterAppearance &look);
}

#include "../Tutorial/EmergencyToolRecovery.h"
#include "CharacterMotion.h"
#include "CharacterPalette.h"
#include "Animation/PlayerAnimationTiming.h"
#include <algorithm>
#include <cmath>

namespace
{
    using namespace CharacterEquipment;
    using namespace CharacterFit;
    using Point = SDL_FPoint;
    using Look = CharacterAppearance;
    using CharacterPalette::Ramp;
    struct View
    {
        Point shoulder, other, raised, contact;
        float carry, load, finish;
        int dx, dy;
        bool behind, shieldBehind, flip;
        // Silhouette retained between the sleeves and the belt.
        int left, right, waist;
    };
    constexpr std::array<View, 8> views{{
        {{29,29},{50,29},{23,20},{26,46},-28,-32,-140, 0,1,false,false,true,32,47,40},
        {{38,30},{42,30},{27,19},{18,38},-36,-12,-88,-1,0,true,false,true,34,44,40},
        {{38,30},{43,30},{53,19},{60,38}, 36, 12, 88, 1,0,false,true,false,35,44,40},
        {{49,31},{30,31},{56,21},{51,26}, 28, 49, 12, 0,-1,true,true,true,32,47,40},
        {{31,29},{48,30},{24,20},{17,45},-28,-15,-121,-1,1,true,false,true,33,46,38},
        {{31,30},{47,29},{24,21},{51,45},-22,-26,121,1,1,false,true,false,33,46,38},
        {{46,30},{35,31},{55,21},{27,27},27,35,-57,-1,-1,true,false,true,34,46,40},
        {{46,31},{34,30},{56,20},{62,29},29,14,57,1,-1,false,true,false,33,45,40}
    }};
    // Negative values load the motion. Phase 3 is the existing contact edge.
    constexpr std::array<float, PlayerAnimationTiming::ChoppingPoses> chop{0,-.53f,-1,1,1.09f,.71f,.31f,0};
    constexpr std::array<float, PlayerAnimationTiming::MiningPoses> mine{0,-.64f,-1,1,.67f,.16f};
    constexpr std::array<float, PlayerAnimationTiming::MeleePoses> strike{0,-.50f,-1,1,1.11f,.74f,.33f,0};

    Point Mix(Point a, Point b, float t) { return {std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t)}; }
    int Round(float x) { return static_cast<int>(std::lround(x)); }

    // The projected shoulder and wrist constrain the elbow. A bent elbow
    // shortens the projected arm during the raised pose without moving feet.
    void Arm(CharacterCell &pixels, Point shoulder, Point wrist, int side,
        const Ramp &skin, const Ramp &cloth, bool distant)
    {
        const auto delta = Point{wrist.x-shoulder.x,wrist.y-shoulder.y};
        const float distance = std::hypot(delta.x,delta.y);
        const float bend = std::clamp((23.0f-distance)*.48f,1.0f,7.0f);
        const float along = std::clamp(std::abs(delta.x)/14.0f,0.0f,1.0f);
        Point elbow = Mix(shoulder,wrist,.50f);
        elbow.x += side * bend * (1 - .70f*along);
        elbow.y += bend * (.45f + .55f*along);
        auto stroke = [&](Point a, Point b, float radius, const Ramp &ramp, bool outline) {
            const float dx = b.x-a.x, dy = b.y-a.y;
            const float length2 = std::max(.001f,dx*dx+dy*dy);
            const int left = std::max(0,Round(std::min(a.x,b.x))-6);
            const int right = std::min(CellWidth-1,Round(std::max(a.x,b.x))+6);
            const int top = std::max(0,Round(std::min(a.y,b.y))-6);
            const int bottom = std::min(CellHeight-1,Round(std::max(a.y,b.y))+6);
            const float r = radius+(outline ? 1 : 0);
            for (int y=top; y<=bottom; ++y)
                for (int x=left; x<=right; ++x)
                {
                    const float t = std::clamp(((x-a.x)*dx+(y-a.y)*dy)/length2,0.0f,1.0f);
                    const float u = x-a.x-t*dx, v = y-a.y-t*dy;
                    if (u*u+v*v > r*r) continue;
                    const float shadow = (.55f*u+.84f*v)/r;
                    const int shade = outline ? 0 : std::clamp((shadow<-.4f?5:shadow<.2f?4:shadow<.65f?3:2)
                        - (distant ? 1 : 0),1,5);
                    pixels[y*CellWidth+x] = 0xff000000u | ramp[shade];
                }
        };
        for (bool edge : {true,false})
        {
            stroke(shoulder,elbow,2.35f,skin,edge);
            stroke(elbow,wrist,1.85f,skin,edge);
            stroke(wrist,wrist,2.25f,skin,edge);
            stroke(shoulder,Mix(shoulder,elbow,.55f),3.25f,cloth,edge);
        }
    }
}

CharacterMotion::Frame CharacterMotion::Resolve(const CharacterPose &pose, int column)
{
    const auto &v = views[pose.facing];
    const auto &hands = ByFacing[pose.facing]->hands[column];
    const auto item = std::ranges::find(Items,EmergencyToolRecovery::VisualEquivalent(pose.mainHand),&Item::type);
    const bool heavy = item != Items.end() && item->shape.motion == Motion::Heavy;
    const bool slash = item != Items.end() && item->shape.motion == Motion::Slash;
    const bool active = pose.action != CharacterAction::Carry;
    const float t = pose.action == CharacterAction::Chop ? chop.at(pose.phase) :
        pose.action == CharacterAction::Mine ? mine.at(pose.phase) :
        pose.action == CharacterAction::Melee ? strike.at(pose.phase) : 0.0f;
    Frame frame{{hands.mainX+.5f,hands.mainY+.5f},{hands.offX+.5f,hands.offY+.5f},v.carry,
        0,0,active && (t != 0 || heavy),heavy,v.behind,heavy ? v.dy >= 0 : v.shieldBehind,v.flip};
    if (!frame.active) return frame;

    Point high = v.raised, low = v.contact;
    float load = v.load, finish = v.finish;
    if (pose.action == CharacterAction::Mine)
    {
        low.y += v.dy < 0 ? 2 : 4;
        finish += (v.dx < 0 || (v.dx == 0 && v.dy > 0)) ? -12 : 12;
    }
    if (slash)
    {
        high.y += 9; low.y -= 3;
        load += v.flip ? -20 : 20;
        finish += v.flip ? -12 : 12;
    }
    if (heavy)
    {
        // Both hands share the same centreline. Keep the heavier arc closer
        // to the torso, with the off hand just below the first grip.
        high = Mix(high, {40,28}, .36f);
        low = Mix(low, {40,38}, .28f);
        frame.main = {40.5f + 9*v.dx,39.5f + 4*v.dy};
        if (pose.facing == 5)
        {
            frame.main.x = 31.5f;
            high.x = 27.0f;
        }
    }
    const float weight = std::abs(t);
    frame.main = Mix(frame.main,t < 0 ? high : low,weight);
    frame.angle = std::lerp(v.carry,t < 0 ? load : finish,weight);
    frame.lean = Round(v.dx*t*(heavy?4.0f:3.0f));
    frame.dip = Round(t*(v.dy < 0 ? 1.0f : 2.0f));
    // The last part of anticipation travels along a short arc. It may
    // approach the target, but only the simulation can release phase 3.
    if (pose.phase == 2 && pose.transition)
    {
        const float u = std::clamp(pose.transition,0,3)*.25f;
        frame.main = Mix(high,low,u);
        // The south-east arm sweeps across the chest below the face.
        frame.main.y += 4*u*(1-u)*(pose.facing == 5 ? 6.0f : -4.0f);
        frame.angle = std::lerp(load,finish,u);
        if (pose.facing == 5)
        {
            // Lead the turn with the elbow, then pass below the chin. A
            // straight interpolation puts the tool across the eyes at 1/4.
            if (pose.transition == 1)
            {
                frame.main.x = 27.5f;
                frame.angle = -12;
            }
            else if (pose.transition == 2)
            {
                frame.main.y = std::max(39.0f,frame.main.y);
                frame.angle = 65;
            }
        }
        frame.lean = Round(v.dx*(u*6-3));
        frame.dip = Round(3*u-2);
    }
    // The long silhouette needs to finish the south-east follow-through
    // before the hands return to guard. Keep it clear throughout recovery.
    if (pose.facing == 5 && pose.phase == 6) frame.angle += 20;
    if (heavy)
    {
        const float angle = frame.angle*.0174532925f;
        frame.off = {frame.main.x-std::sin(angle)*6,frame.main.y+std::cos(angle)*6};
    }
    else
    {
        frame.off.x -= frame.lean*.7f;
        frame.off.y -= weight*3;
    }
    return frame;
}

CharacterCell CharacterMotion::Paint(const Frame &frame, int facing, const CharacterCell &standing,
    const Look &look)
{
    if (!frame.active) return standing;
    const auto &v = views[facing];
    CharacterCell result{};
    const auto &skin = CharacterPalette::Skin[look.ids[Look::Skin]];
    const auto &cloth = CharacterPalette::Shirts[look.ids[Look::Tunic]];
    const auto &pants = CharacterPalette::Pants[look.ids[Look::Trousers]];
    const auto arm = [&](bool main, bool far) {
        auto joint = main ? v.shoulder : v.other;
        joint.x += frame.lean;
        joint.y += frame.dip;
        const auto hand = main ? frame.main : frame.off;
        Arm(result,joint,{hand.x-.5f,hand.y-.5f},joint.x < 40+frame.lean ? -1 : 1,skin,cloth,far);
    };
    if (v.behind) arm(true,true);
    if (v.shieldBehind) arm(false,true);

    // Reconstruct only the occluded belt and sides under the original arms.
    // Copy head/neck as one rigid block and leave every pixel below the wrists fixed.
    for (int y=0; y<CellHeight; ++y)
    {
        const float amount = std::clamp((v.waist-y)/13.0f,0.0f,1.0f);
        const int offset = Round(amount*frame.lean);
        const int sourceY = std::clamp(y-Round(amount*frame.dip),0,CellHeight-1);
        for (int x=0; x<CellWidth; ++x)
        {
            auto ink = standing[sourceY*CellWidth+x];
            if (sourceY >= 26 && sourceY <= 54)
            {
                if (sourceY < v.waist)
                {
                    if (x < v.left || x > v.right) continue;
                    const bool tunic = std::ranges::find(cloth,ink & 0xffffffu) != cloth.end();
                    if (!tunic && (sourceY >= 30 || x < 35 || x > 44))
                        ink = 0xff000000u | cloth[(x == v.left || x == v.right)?0:x < 40?3:2];
                }
                else
                {
                    // A profile arm originally covers the middle of the trousers.
                    // Fill only that hidden fabric, including the centre two columns.
                    const bool profile = facing == 1 || facing == 2;
                    if (x < v.left-2 || x > v.right+2) continue;
                    if ((facing == 6 && x < 33 && sourceY <= 53) ||
                        (facing == 7 && x > 46 && sourceY <= 53)) continue;
                    const bool garment = std::ranges::find(pants,ink & 0xffffffu) != pants.end();
                    if (!garment && sourceY <= 52)
                    {
                        if (profile && x >= v.left && x <= v.right)
                            ink = 0xff000000u | pants[x == v.left || x == v.right ? 0 : x < 40 ? 3 : 2];
                        else if (x < v.left+2 || x > v.right-2)
                            ink = 0;
                    }
                }
            }
            if ((ink >> 24) && x+offset >= 0 && x+offset < CellWidth)
                result[y*CellWidth+x+offset] = ink;
        }
    }
    if (!v.shieldBehind) arm(false,false);
    if (!v.behind) arm(true,false);
    return result;
}

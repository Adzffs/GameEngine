#include "AppearancePanel.h"
#include "CharacterPalette.h"
#include "Animation/PlayerAnimationTiming.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <exception>

namespace
{
    using Look = CharacterAppearance;
    using namespace CharacterPalette;
    constexpr int order[]{0,4,1,6,3,7,2,5};
    constexpr const char *compass[]{"South","South-west","West","North-west","North","North-east","East","South-east"};
    constexpr const char *modes[]{"Idle","Walk","Chop","Mine","Melee"};
    constexpr const char *labels[]{"Skin","Hair","Hair dye","Tunic","Trousers","Length"};
    constexpr const char *names[Look::Count][6]{
        {"Warm","Light","Golden","Umber","Deep"},
        {"Shaved","Crop","Tousled"},
        {"Chestnut","Raven","Copper","Honey","Silver"},
        {"Pine","Rust","Lake","Amber","Heather","Linen"},
        {"Oak","Charcoal","Moss","Midnight","Sand"},
        {"Full","Knee"}
    };
    constexpr SDL_FRect ApplyBox{859,525,185,46}, CancelBox{702,525,145,46}, ResetBox{584,525,106,46};
    constexpr SDL_FRect RotateL{236,467,46,43}, RotateR{482,467,46,43}, Mode{236,520,292,51};
    constexpr SDL_FRect Row(int i) { return {584,152.0f+i*59,460,51}; }
    constexpr SDL_FRect Arrow(int i, bool forward) { return {forward?1000.0f:747.0f,Row(i).y+5,39,41}; }

    bool Inside(SDL_FRect box, float x, float y)
    {
        return x >= box.x && x < box.x+box.w && y >= box.y && y < box.y+box.h;
    }

    Colour Sample(int i,int id)
    {
        if (i == Look::Skin) return Skin[id][3];
        if (i == Look::HairColour) return Hair[id][3];
        if (i == Look::Tunic) return Shirts[id][3];
        if (i == Look::Trousers) return Pants[id][3];
        return 0;
    }

    CharacterPose Preview(int facing, int mode, Uint64 tick, ItemType weapon, ItemType shield)
    {
        using namespace PlayerAnimationTiming;
        using enum ItemType;
        if (mode < 2) return {facing,weapon,shield};
        // These props exist in the preview only. They never change inventory.
        const auto phase = [&](const auto &durations, int cycle) {
            int ms = static_cast<int>(tick%cycle);
            int index = 0;
            for (int duration : durations)
            {
                if (ms < duration) return std::pair{index,index == 2 ? std::clamp((100-duration+ms)/25,0,3) : 0};
                ms -= duration;
                ++index;
            }
            return std::pair{0,0};
        };
        if (mode == 2)
        {
            auto [p,t] = phase(ChoppingMilliseconds,1200);
            return {facing,STEEL_AXE,shield,CharacterAction::Chop,p,t};
        }
        if (mode == 3)
        {
            auto [p,t] = phase(MiningMilliseconds,1200);
            return {facing,IRON_PICKAXE,shield,CharacterAction::Mine,p,t};
        }
        constexpr std::array<int,8> display{350,170,150,100,90,120,120,100};
        auto [p,t] = phase(display,1200);
        return {facing,weapon == DEVELOPER_GODSWORD ? weapon : BRONZE_SWORD,shield,CharacterAction::Melee,p,t};
    }
}

void AppearancePanel::Open(const CharacterFitPreview &actor)
{
    if (suspended && draft && baseline == actor.Appearance())
    {
        suspended = false;
        previous = 0;
        error = "Interrupted draft resumed. Apply to save or Esc to discard.";
        return;
    }
    Cancel();
    baseline = actor.Appearance();
    draft.emplace(actor,3.0f);
    field = direction = animation = 0;
    previous = 0;
    error = nullptr;
}

void AppearancePanel::Change(int delta)
{
    if (field == Look::Count) { direction = (direction+delta+8)%8; return; }
    if (field == Look::Count+1) { animation = (animation+delta+5)%5; draft->ResetMotion(); return; }
    auto choice = draft->Appearance();
    if (delta == 0) choice = {};
    else choice.ids[field] = (choice.ids[field] + delta + Look::Sizes[field]) % Look::Sizes[field];
    draft->Dress(choice);
    error = nullptr;
}

void AppearancePanel::Apply(CharacterFitPreview &actor)
{
    if (!profile.Apply(draft->Appearance()))
    {
        error = "Cannot save this look. Check the profile or retry. Your last look is safe.";
        return;
    }
    actor.Adopt(*draft);
    Cancel();
}

void AppearancePanel::Input(const SDL_Event &event, CharacterFitPreview &actor)
{
    if (!IsOpen()) return;
    try
    {
        if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
        {
            switch (event.key.scancode)
            {
            case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_F4: Cancel(); break;
            case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: Apply(actor); break;
            case SDL_SCANCODE_TAB: field = (field+((event.key.mod & SDL_KMOD_SHIFT) ? 7 : 1))%8; break;
            case SDL_SCANCODE_UP: field = (field+7)%8; break;
            case SDL_SCANCODE_DOWN: field = (field+1)%8; break;
            case SDL_SCANCODE_LEFT: Change(-1); break;
            case SDL_SCANCODE_RIGHT: Change(1); break;
            case SDL_SCANCODE_Q: direction = (direction+7)%8; break;
            case SDL_SCANCODE_E: direction = (direction+1)%8; break;
            case SDL_SCANCODE_SPACE: animation = (animation+1)%5; draft->ResetMotion(); break;
            case SDL_SCANCODE_HOME: field = 0; Change(0); break;
            default: break;
            }
        }
        else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT)
        {
            const float x = event.button.x, y = event.button.y;
            if (Inside(ApplyBox,x,y)) Apply(actor);
            else if (Inside(CancelBox,x,y)) Cancel();
            else if (Inside(ResetBox,x,y)) { field = 0; Change(0); }
            else if (Inside(RotateL,x,y)) { field = 6; Change(-1); }
            else if (Inside(RotateR,x,y)) { field = 6; Change(1); }
            else if (Inside(Mode,x,y)) { field = 7; Change(1); }
            else for (int i = 0; i < Look::Count; ++i)
                if (Inside(Row(i),x,y))
                {
                    field = i;
                    if (Inside(Arrow(i,false),x,y)) Change(-1);
                    else if (Inside(Arrow(i,true),x,y)) Change(1);
                    break;
                }
        }
    }
    catch (const std::exception &) { error = "Preview unavailable. Try again or press Esc to keep your existing look."; }
}

void AppearancePanel::Draw(SDL_Renderer *r, Uint64 tick, float mouseX, float mouseY,
    ItemType equipped, ItemType shield)
{
    if (!IsOpen()) return;
    SDL_BlendMode old;
    SDL_GetRenderDrawBlendMode(r,&old);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    auto colour = [&](Colour rgb,Uint8 a=255) { SDL_SetRenderDrawColor(r,Uint8(rgb>>16),Uint8(rgb>>8),Uint8(rgb),a); };
    auto fill = [&](SDL_FRect b,Colour c,Uint8 a=255) { colour(c,a); SDL_RenderFillRect(r,&b); };
    auto edge = [&](SDL_FRect b,Colour c) { colour(c); SDL_RenderRect(r,&b); };
    auto text = [&](float x,float y,const char *value,Colour c,float scale=1) {
        colour(c);
        SDL_SetRenderScale(r,scale,scale);
        SDL_RenderDebugText(r,x/scale,y/scale,value);
        SDL_SetRenderScale(r,1,1);
    };
    auto centre = [&](SDL_FRect b,const char *value,Colour c,float size=1) {
        text(std::round(b.x+(b.w-8*size*std::strlen(value))*.5f),std::round(b.y+(b.h-8*size)*.5f),value,c,size);
    };
    constexpr Colour gold=0xeec278, ivory=0xf9ecd1, muted=0xa4b6b8, mint=0x90d6bd;
    auto button = [&](SDL_FRect b,const char *label,bool focused=false,bool primary=false) {
        const bool hover = Inside(b,mouseX,mouseY);
        fill(b,primary ? (hover?0x4d987b:0x316b58) : (hover?0x3b5057:0x24343b));
        edge(b,hover||focused?gold:primary?mint:0x53666a);
        centre(b,label,hover||focused?gold:ivory,2.0f);
    };
    fill({0,0,1280,720},0x050b10,190);
    fill({198,85,900,566},0x05090e,160);
    fill({190,76,900,566},0x141e25);
    edge({190,76,900,566},0xc79c5c);
    edge({196,82,888,554},0x50493a);
    text(236,106,"APPEARANCE",gold,2.0f);
    const bool saved = profile.Persistent();
    text(584,106,saved?"SAVED CHARACTER":"TEMPORARY CHARACTER",mint,2.0f);
    text(959,110,"F4 / ESC",muted);
    fill({236,140,808,1},0x485258);
    // Simple dusk landscape with a stone plinth behind the live preview.
    fill({236,152,292,304},0x203841);
    for (int y=0; y<24; ++y)
        fill({236,152.0f+y*12,292,12},0x1b303c+y*0x010201);
    for (int i=0; i<32; ++i)
        fill({248.0f+(i*71)%264,166.0f+(i*53)%120,2,2},0xa9c8c3,150);
    for (int j=0; j<2; ++j)
        for (int i=0; i<292; ++i)
        {
            const int y = 305+j*41 + static_cast<int>(19*std::sin(i*.032f+j*3)+10*std::cos(i*.066f+j));
            fill({236.f+i,float(y),1,456.f-y},j?0x193137:0x294548);
        }
    for (int y=-23; y<=23; ++y)
    {
        const float w = std::floor(99*std::sqrt(1-y*y/530.0f));
        fill({382-w,393.f+y,2*w,1},0x101f25);
        fill({382-w,385.f+y,2*w,1},y>19?0x506466:0x385054);
    }
    edge({236,152,292,304},0x506668);
    const float elapsed = previous && tick>=previous ? static_cast<float>(std::min<Uint64>(tick-previous,100)) : 16;
    previous = tick;
    draft->Draw(382,386,Preview(order[direction],animation,tick,equipped,shield),
        animation == 1 ? elapsed/600.0f : 0.0f,tick);
    centre({282,467,200,43},compass[direction],field==6?gold:ivory,2.0f);
    button(RotateL,"<",field==6); button(RotateR,">",field==6);
    char caption[40];
    SDL_snprintf(caption,sizeof(caption),animation >= 2 ? "Sample %s  >" : "Preview %s  >",modes[animation]);
    button(Mode,caption,field==7);
    for (int i=0; i<Look::Count; ++i)
    {
        const auto box = Row(i);
        const int selected = draft->Appearance().ids[i];
        fill(box,field==i?0x2d403f:0x1d2b32);
        if (field==i) { edge(box,0x927d54); fill({box.x,box.y,4,box.h},gold); }
        text(box.x+15,box.y+18,labels[i],field==i?gold:muted,2.0f);
        const auto sample = Sample(i,selected);
        if (sample)
        {
            fill({802,box.y+14,23,23},sample);
            edge({802,box.y+14,23,23},0xcbc5b5);
        }
        centre({sample?827.f:788.f,box.y,sample?169.f:208.f,box.h},names[i][selected],ivory,2.0f);
        button(Arrow(i,false),"<"); button(Arrow(i,true),">");
    }
    button(ResetBox,"Reset"); button(CancelBox,"Cancel"); button(ApplyBox,"Apply",false,true);
    const char *notice = profile.ReadOnly() ? "Look file unavailable. Existing data protected. Press Esc to close." : error;
    text(236,590,notice ? notice : "Arrow keys change options   Q/E turn   Space previews motion   Enter applies   Esc cancels",
        notice ? 0xffaa85 : muted);
    text(236,609,saved ? "Apply saves your look immediately. Game progress follows the normal save cycle." :
        "This session is temporary. Your character and progress will reset when you leave.",mint);
    SDL_SetRenderDrawBlendMode(r,old);
}

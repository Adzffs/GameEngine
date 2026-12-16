#include "GameView.h"
#include "Locations.h"
#include "Entity/Monster/Monster.h"
#include "NPC/NPC.h"
#include "NPC/NpcDefinitionDatabase.h"
#include "Graphics/RiverHud.h"
#include "Item/ItemDatabase.h"
#include "Player/Player.h"
#include "World/Map.h"
#include "World/Object/Resource/ResourceDatabase.h"
#include <algorithm>
#include <stdexcept>
#include <set>

namespace preview
{
using Type = Graphics::WorldHoverTargetType;

GameView::GameView(Snapshot snapshot) : district(std::move(snapshot)), scene(district,true)
{
    Key(SDL_SCANCODE_6);
    camera.following = true;
}

void GameView::Initialize(SDL_Renderer *renderer)
{
    auto *device = SDL_GetGPURendererDevice(renderer);
    if (!device || std::string_view(SDL_GetGPUDeviceDriver(device))!="direct3d12")
        throw std::runtime_error("Select the Direct3D 12 GPU backend to play in 3D.");
    // Both passes run on the same device. SDL draws its game panels directly
    // over this sampled texture, with no per-frame readback or CPU blit.
    gpu.open(nullptr,scene,device);
    auto props = SDL_CreateProperties();
    SDL_SetPointerProperty(props,SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER,gpu.image());
    SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER,SDL_PIXELFORMAT_RGBA32);
    SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER,1280);
    SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER,720);
    background.reset(SDL_CreateTextureWithProperties(renderer,props));
    SDL_DestroyProperties(props);
    if (!background) throw std::runtime_error(SDL_GetError());
    SDL_SetTextureBlendMode(background.get(),SDL_BLENDMODE_NONE);
    SDL_SetRenderVSync(renderer,1);
}

void GameView::Key(SDL_Scancode code)
{
    if (code==SDL_SCANCODE_SPACE) camera.following = true;
    if (code==SDL_SCANCODE_HOME) camera.yaw = 0;
    if (code==SDL_SCANCODE_N) night = !night;
    if (code<SDL_SCANCODE_1 || code>SDL_SCANCODE_9) return;
    auto loc = locations[code-SDL_SCANCODE_1];
    if (code==SDL_SCANCODE_6)
    {
        loc.x = district.playerSpawn.GetX();
        loc.y = district.playerSpawn.GetY();
    }
    // Survey only. The player must walk normally even after a camera jump.
    camera = {center(loc.x,loc.y),loc.yaw*degree,loc.pitch*degree,loc.distance,false};
}

void GameView::Follow(int x,int y)
{
    destination = center(x,y);
    markerTime = 1.4f;
    camera.following = true;
}

std::optional<GameView::Hit> GameView::Pick(float x,float y) const
{
    if (!ready) return {};
    auto hit = scene.pick(rendered,x/1280.f,y/720.f);
    if (!hit || hit->kind==Kind::Building) return {};
    const auto [kind,tx,ty,id,runtimeID] = *hit;
    if (kind==Kind::Actor || kind==Kind::Creature)
        return Hit{tx,ty,actors.at(runtimeID)};
    if (kind==Kind::Loot) return Hit{tx,ty,loot.at(runtimeID)};
    auto object = objects.find({tx,ty});
    if (object!=objects.end()) return Hit{tx,ty,object->second};
    if (district.terrainRows[ty][tx]=='W') return {};
    for (auto &b : district.buildings) if (b.IsWall(tx,ty)) return {};
    return Hit{tx,ty,{}};
}

void GameView::updateModels(const Frame &f, Vec player)
{
    objects.clear();
    for (const auto &r : f.resources)
        if (r.IsActive())
            objects[{r.GetX(),r.GetY()}] = {Type::RESOURCE,r.GetID(),{},
                ResourceDatabase::Get(r.GetResourceType()).GetName(),
                IsTreeResource(r.GetResourceType()) ? "Chop" : "Mine"};
    for (const auto &s : f.stations)
    {
        bool bank = s.GetStationType()==StationType::BANK;
        bool furnace = s.GetStationType()==StationType::FURNACE;
        objects[{s.GetX(),s.GetY()}] = {Type::STATION,s.GetID(),{},
            bank ? "Bank counter" : furnace ? "Furnace" : "Crafting table",
            bank ? "Bank" : furnace ? "Smelt" : "Craft"};
    }
    scene.updateVisibility(camera,player);
    auto &mesh = scene.moving;
    mesh.clear();
    scene.movingBatches.clear();
    for (auto &b : scene.batches)
    {
        const auto &target = b.target;
        if (target.kind!=Kind::Resource) continue;
        if (objects.contains({target.x,target.y}))
        {
            if (b.cutaway && !b.visible)
            {
                const auto first = unsigned(mesh.size());
                cutawayTrunk(mesh,center(target.x,target.y));
                scene.finishActor(first,target);
            }
            continue;
        }
        // Keep the short stump when the crown is depleted. Hide exhausted ore.
        b.visible = !b.cutaway && b.high.y<.6f;
    }

    // The counter and clerk share the same authoritative station and reach.
    // No extra NPC, spawn or walkable service tile is introduced.
    for (const auto &station : f.stations)
    {
        if (station.GetStationType()!=StationType::BANK) continue;
        const int x=station.GetX(), y=station.GetY();
        auto first = unsigned(mesh.size());
        character(mesh,center(x,y)+Vec{0,0,-.53f},0,0,0x354778,3);
        scene.finishActor(first,{Kind::Station,x,y,{},station.GetID()});
    }
    actors.clear();
    loot.clear();
    for (const auto &entity : f.entities)
    {
        const auto *npc = dynamic_cast<const NPC *>(entity.get());
        const auto *monster = dynamic_cast<const Monster *>(entity.get());
        if (!npc && (!monster || !monster->IsAlive())) continue;
        const int id = entity->GetID();
        const auto &p = entity->GetPosition();
        const int x = p.GetX(), y = p.GetY();
        const auto type = npc ? npc->GetNpcType() : monster->GetNpcType();
        const auto *definition = NpcDefinitionDatabase::TryGet(type);
        auto &track = tracks.try_emplace(id,Motion{center(x,y),npc ? -.55f : 0.f}).first->second;
        auto delta = center(x,y)-track.pos;
        if (delta.length()>2.5f) track.pos = center(x,y);
        else if (delta.length()>.001f)
        {
            track.heading = std::atan2(delta.x,delta.z);
            track.pos = track.pos + delta.unit()*std::min(delta.length(),f.dt/.6f);
        }
        if ((player-track.pos).length()<2.8f)
            track.heading = std::atan2(player.x-track.pos.x,player.z-track.pos.z);
        auto first = unsigned(mesh.size());
        if (npc)
        {
            unsigned coat = type==NpcType::DEVELOPMENT_GUIDE ? 0x256387 :
                type==NpcType::ELIA_REED ? 0xb23943 : type==NpcType::NESSA_THORNE ? 0x368557 : 0x715591;
            character(mesh,track.pos,track.heading,0,coat,1+id%3);
            actors[id] = {Type::FRIENDLY_NPC,id,{},definition ? definition->name : "Villager",
                          "Talk-to",definition ? definition->examineText : ""};
        }
        else
        {
            bool practice = monster->GetIntroductoryOwnerID().has_value();
            creature(mesh,track.pos,track.heading,practice);
            actors[id] = {Type::MONSTER,id,{},practice ? "Practice Mossling" :
                          definition ? definition->name : "Monster","Attack"};
        }
        scene.finishActor(first,{npc ? Kind::Actor : Kind::Creature,x,y,{},id});
    }
    std::erase_if(tracks,[&](const auto &entry){ return !actors.contains(entry.first); });
    // Stacks on one tile expose the same top item until that item is taken.
    std::set<std::pair<int,int>> occupied;
    for (auto &item : f.items)
    {
        int x = item.position.GetX(), y = item.position.GetY();
        if (!occupied.insert({x,y}).second) continue;
        auto first = unsigned(mesh.size());
        drop(mesh,center(x,y));
        loot[item.id] = {Type::GROUND_ITEM,item.id,{},ItemDatabase::Get(item.itemType).GetName(),"Take"};
        scene.finishActor(first,{Kind::Loot,x,y,{},item.id});
    }
}

void GameView::labels(SDL_Renderer *renderer, const Frame &f, const std::optional<Hit> &hover)
{
    using namespace RiverHud;
    auto label = [&](Vec p, const std::string &message, unsigned color)
    {
        const auto uv = rendered.project(p);
        if (!uv || uv->x<0 || uv->x>1 || uv->y<0 || uv->y>1) return;
        float width = 12.f*message.size()+22;
        float x = std::round(uv->x*1280-width/2), y = std::round(uv->y*720-25);
        Box(renderer,x,y,width,24,ink);
        Box(renderer,x,y+23,width,2,brass);
        Text(renderer,x+12,y+5,message,color);
    };
    if (f.hoverEnabled && (!hover || !hover->target.HasTarget()) &&
        !f.player.GetTutorialState().IsCompleted() && int(f.player.GetTutorialState().GetStep())==0)
    {
        for (auto &[id,actor] : actors)
            if (actor.type==Type::FRIENDLY_NPC && actor.name=="Mara Vale")
            {
                auto p = tracks.at(id).pos;
                auto uv = rendered.project(p+Vec{0,.86f,0});
                auto visible = uv ? Pick(uv->x*1280,uv->y*720) : std::nullopt;
                if (visible && visible->target.id==id && visible->target.type==actor.type)
                    label(p+Vec{0,1.9f,0},"Mara Vale",gold);
            }
    }
    if (f.hoverEnabled && hover && hover->target.HasTarget())
    {
        const auto &t = hover->target;
        Vec position = center(hover->x,hover->y);
        if (auto i=tracks.find(t.id); (t.type==Type::MONSTER || t.type==Type::FRIENDLY_NPC)
            && i!=tracks.end()) position = i->second.pos;
        label(position+Vec{0,1.94f,0},t.primaryAction+" "+t.name,ivory);
    }
    for (auto &[id,result] : f.feedback)
    {
        if (result.remainingTicks<=0) continue;
        auto hit = result.hit ? "-"+std::to_string(result.actualDamageApplied) : "Miss";
        label(center(result.defenderX,result.defenderY)+Vec{0,2.41f,0},hit,
              result.hit ? 0xff9368 : mint);
    }
    if (f.cameraEnabled)
    {
        std::string hint = camera.following ? "RMB DRAG  ORBIT   /   WHEEL  ZOOM" : "SPACE  FOLLOW PLAYER";
        Box(renderer,18,674,hint.size()*6.f+24,23,enamel);
        Text(renderer,30,682,hint,mint,1);
    }
}

void GameView::Draw(SDL_Renderer *renderer, const Frame &f)
{
    Vec player{f.position.x+.5f,0,f.position.y+.5f};
    if (f.cameraEnabled && SDL_GetKeyboardFocus())
    {
        auto keys = SDL_GetKeyboardState(nullptr);
        camera.orbit((keys[SDL_SCANCODE_E]-keys[SDL_SCANCODE_Q])*f.dt*1.9f,0);
        camera.pan(keys[SDL_SCANCODE_D]-keys[SDL_SCANCODE_A],
                   keys[SDL_SCANCODE_W]-keys[SDL_SCANCODE_S],f.dt,district.width,district.height);
    }
    auto delta = player-previous;
    if (camera.following && (!ready || (player-camera.focus).length()>12)) camera.focus = player;
    camera.follow(player,f.dt);
    rendered = camera.view(16.f/9);
    if (ready && delta.length()>.0001f && delta.length()<2.5f)
    {
        facing = std::atan2(delta.x,delta.z);
        stride = std::fmod(stride+std::max(std::abs(delta.x),std::abs(delta.z))*pi*2,pi*2);
    }
    else stride = 0;
    previous = player;
    updateModels(f,player);
    ready = true;
    auto &mesh = scene.moving;
    auto &equipment = f.player.GetEquipment();
    Outfit outfit{equipment.GetEquippedItem(EquipmentSlotType::WEAPON),
                  equipment.IsEquipped(ItemType::WOODEN_SHIELD)};
    constexpr float angles[]{0,-90,90,180,-45,45,-135,135};
    auto apply = [&](const auto &presentation)
    {
        if (const auto &animation = presentation.GetAnimation())
        {
            facing = angles[std::clamp(animation->facing,0,7)]*degree;
            outfit.pose = presentation.GetPose();
        }
    };
    apply(f.woodcutting);
    apply(f.mining);
    apply(f.melee);
    if (f.player.IsAlive()) character(mesh,player,facing,stride,0x47853f,0,outfit);
    else marker(mesh,player,0x903d3d);
    unsigned solid = unsigned(mesh.size());
    auto hover = f.hoverEnabled ? Pick(f.mouseX,f.mouseY) : std::nullopt;
    if (hover && hover->target.HasTarget())
        marker(mesh,center(hover->x,hover->y),0xffdc65);
    if (auto target = tracks.find(f.combatTarget); target!=tracks.end())
        marker(mesh,target->second.pos,0xff6345);
    if (markerTime>0) marker(mesh,destination,0xffdb55);
    markerTime -= f.dt;
    gpu.render(scene,camera,mesh,solid,SDL_GetTicks()*.001f,night,nullptr);
    SDL_SetRenderDrawColor(renderer,12,18,23,255);
    SDL_RenderClear(renderer);
    if (!SDL_RenderTexture(renderer,background.get(),nullptr,nullptr))
        throw std::runtime_error(SDL_GetError());
    labels(renderer,f,hover);
}
}

#pragma once

#include <optional>

#include "../Command/ServerCommand.h"
#include "../Graphics/Graphics.h"
#include "../Player/Player.h"
#include "../World/World.h"
#include "EngineWorldClickDecision.h"
#include "../Entity/Monster/Monster.h"
#include "../NPC/NPC.h"

namespace EngineClickRouting
{
    inline bool HandleWorldClick(
        Graphics &graphics,
        World &world,
        int playerID,
        int clickedTileX,
        int clickedTileY,
        int mouseX,
        int mouseY)
    {
        // Projected picks carry the entity/object identity from the last
        // displayed frame. Never retarget a delayed context action by tile.
        if (graphics.HasWorldView())
        {
            const auto &hit = graphics.ProjectedClick();
            if (!hit || hit->x != clickedTileX || hit->y != clickedTileY) return false;
            using Type = Graphics::WorldHoverTargetType;
            const auto type = hit->target.type;
            const int id = hit->target.id;
            if (type == Type::GROUND_ITEM)
            {
                const auto *item = world.GetGroundItemByID(id);
                if (!item || item->position.GetX()!=hit->x || item->position.GetY()!=hit->y) return false;
                world.EnqueueCommand(TakeGroundItemCommand{playerID,id});
                return true;
            }
            if (type == Type::MONSTER || type == Type::FRIENDLY_NPC)
            {
                auto *entity = world.GetEntityByID(id);
                if (!entity || entity->GetPosition().GetX()!=hit->x ||
                    entity->GetPosition().GetY()!=hit->y) return false;
                if (type == Type::MONSTER)
                {
                    const auto *monster = dynamic_cast<const Monster *>(entity);
                    if (!monster || !monster->IsAlive()) return false;
                }
                else if (!dynamic_cast<const NPC *>(entity)) return false;
            }
            const auto *resource = world.GetResourceAt(hit->x,hit->y);
            const auto *station = world.GetStationAt(hit->x,hit->y);
            if (type == Type::RESOURCE && (!resource || !resource->IsActive() || resource->GetID()!=id))
                return false;
            if (type == Type::STATION && (!station || station->GetID()!=id)) return false;
            if (type == Type::NONE)
            {
                if (!world.GetMap().IsValidPosition(hit->x,hit->y)) return false;
                world.EnqueueCommand(MoveCommand{playerID,Position(hit->x,hit->y)});
                return true;
            }
            return EngineWorldClickDecision::Route(world,playerID,hit->x,hit->y,
                type==Type::MONSTER ? std::optional<int>{id} : std::nullopt,
                type==Type::FRIENDLY_NPC ? std::optional<int>{id} : std::nullopt);
        }
        if (const GroundItem *groundItem =
                world.GetGroundItemAt(clickedTileX, clickedTileY);
            groundItem != nullptr)
        {
            world.EnqueueCommand(TakeGroundItemCommand{
                playerID, groundItem->id});
            return true;
        }

        std::optional<int> monsterID =
            graphics.GetMonsterAtScreenPosition(
                mouseX,
                mouseY,
                world.GetEntities());

        std::optional<int> friendlyNpcID =
            graphics.GetFriendlyNpcAtScreenPosition(
                mouseX,
                mouseY,
                world.GetEntities());

        return EngineWorldClickDecision::Route(
            world, playerID, clickedTileX, clickedTileY,
            monsterID, friendlyNpcID);
    }
}

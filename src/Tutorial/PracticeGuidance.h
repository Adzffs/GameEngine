#pragma once

#include "StarterJourney.h"
#include "../Combat/IntroductoryCombatAuthorization.h"
#include <memory>

namespace StarterJourney
{
    // Use the same live binding for the instruction and destination. A full
    // bag takes priority, even while the lesson target is already present.
    inline const Monster *SelectPracticeTarget(Guidance &guide, const Player &player,
        const std::vector<std::unique_ptr<Entity>> &entities)
    {
        if (guide.destination != Destination::MOSSLING) return nullptr;
        for (const auto &entity : entities)
        {
            const auto *monster = dynamic_cast<const Monster *>(entity.get());
            if (monster && monster->GetIntroductoryOwnerID() == player.GetID() &&
                AllowsIntroductoryCombat(&player, monster))
            {
                guide.progress = "Try the Practice Mossling marked V. Any kill counts.";
                return monster;
            }
        }
        return nullptr;
    }
}

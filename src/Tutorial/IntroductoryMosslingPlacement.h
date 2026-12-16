#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <queue>
#include <set>
#include <utility>

// Bounded, deterministic cardinal search from the player. The walkability
// predicate must match runtime terrain; the placement predicate additionally
// excludes occupied cells and buildings. No pathfinder partial-route fallback.
namespace IntroductoryMosslingPlacement
{
    using Tile = std::pair<int, int>;
    inline constexpr int AnchorRadius = 3;
    inline constexpr int ActivationRadius = 6;
    inline constexpr int SearchSteps = 12;

    inline std::int64_t AxisDistance(int a, int b)
    {
        const auto delta = static_cast<std::int64_t>(a) - b;
        return delta < 0 ? -delta : delta;
    }

    template <typename Walkable, typename CanPlace>
    std::optional<Tile> Find(Tile owner, Tile anchor, Walkable walkable, CanPlace canPlace)
    {
        const auto nearAnchor = [&](Tile tile, int radius) {
            return AxisDistance(tile.first, anchor.first) <= radius &&
                AxisDistance(tile.second, anchor.second) <= radius;
        };
        if (!nearAnchor(owner, ActivationRadius) || !walkable(owner) || !walkable(anchor))
            return std::nullopt;

        constexpr std::array<Tile, 4> directions{{{0, -1}, {1, 0}, {0, 1}, {-1, 0}}};
        std::queue<std::pair<Tile, int>> pending;
        std::set<Tile> visited{owner};
        pending.emplace(owner, 0);
        while (!pending.empty())
        {
            const auto [tile, steps] = pending.front();
            pending.pop();
            // Leave the authored respawn cell alone and don't spawn under
            // the owner or directly on their cardinal neighbour.
            if (steps >= 2 && tile != anchor && nearAnchor(tile, AnchorRadius) &&
                AxisDistance(tile.first, owner.first) + AxisDistance(tile.second, owner.second) >= 2 &&
                canPlace(tile))
                return tile;
            if (steps == SearchSteps) continue;
            for (const auto &direction : directions)
            {
                const auto x = static_cast<std::int64_t>(tile.first) + direction.first;
                const auto y = static_cast<std::int64_t>(tile.second) + direction.second;
                if (x < 0 || y < 0 || x > std::numeric_limits<int>::max() ||
                    y > std::numeric_limits<int>::max()) continue;
                const Tile next{static_cast<int>(x), static_cast<int>(y)};
                if (visited.contains(next) || !walkable(next)) continue;
                visited.insert(next);
                pending.emplace(next, steps + 1);
            }
        }
        return std::nullopt;
    }
}

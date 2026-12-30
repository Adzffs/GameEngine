#include "TestSupport.h"

#include "../src/World/Development/DevelopmentWorldContent.h"
#include "../src/World/World.h"

#include <array>
#include <limits>
#include <stdexcept>
#include <queue>
#include <set>
#include <utility>

namespace
{
    void CheckMapDimensions(TestContext &test)
    {
        const std::array<std::pair<int, int>, 8> invalid{{
            {0, 0}, {0, 1}, {1, 0}, {-1, -1}, {-1, 1}, {1, -1},
            {std::numeric_limits<int>::min(), 0}, {0, std::numeric_limits<int>::min()}}};
        for (const auto &[width, height] : invalid)
        {
            bool rejected = false;
            try { Map map(width, height); }
            catch (const std::invalid_argument &) { rejected = true; }
            catch (const std::exception &) {}
            test.Expect(rejected, "Nonpositive map dimensions are rejected before allocation");
        }

        // Exercise the capacity guard only when the dimensions exceed the
        // platform's vector limit; never attempt a giant allocation in a test.
        const int largest = std::numeric_limits<int>::max();
        const auto side = static_cast<std::size_t>(largest);
        if (side > std::vector<Tile>().max_size() / side)
        {
            bool rejected = false;
            try { Map map(largest, largest); }
            catch (const std::length_error &) { rejected = true; }
            test.Expect(rejected, "Unrepresentable tile count is rejected before multiplication");
        }

        for (const auto &[width, height] : std::array<std::pair<int, int>, 5>{{
                {1, 1}, {10, 11}, {11, 10}, {11, 11}, {100, 100}}})
        {
            Map map(width, height);
            test.Expect(map.GetWidth() == width && map.GetHeight() == height && map.GetRevision() == 0,
                "Valid dimensions preserve initial map identity");
            bool matches = true;
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x)
                    matches = matches && (map.IsValidPosition(x, y) ==
                        Map::IsInitialPositionWalkable(width, height, x, y));
            test.Expect(matches, "Valid map walkability matches initial position contract");
        }
    }

    void CheckMapTileBounds(TestContext &test)
    {
        Map map(4, 3);
        map.SetTileType(0, 1, TileType::DIRT);
        map.SetTileType(3, 0, TileType::STONE);
        const auto revision = map.GetRevision();
        const std::array<std::pair<int, int>, 8> invalid{{
            {4, 0}, {-1, 1}, {0, -1}, {0, 3},
            {std::numeric_limits<int>::min(), 1}, {std::numeric_limits<int>::max(), 1},
            {1, std::numeric_limits<int>::min()}, {1, std::numeric_limits<int>::max()}}};
        const auto rejects = [](auto operation)
        {
            try { operation(); }
            catch (const std::out_of_range &) { return true; }
            return false;
        };
        for (const auto &[x, y] : invalid)
        {
            test.Expect(!map.IsInBounds(x, y) && !map.IsValidPosition(x, y),
                "Invalid coordinates remain nonwalkable");
            test.Expect(rejects([&] { map.GetTileType(x, y); }), "Invalid tile read is rejected");
            test.Expect(rejects([&] { map.GetGroundType(x, y); }), "Invalid ground read is rejected");
            test.Expect(rejects([&] { map.SetTileType(x, y, TileType::WATER); }),
                "Invalid tile write is rejected");
        }
        test.ExpectEqual(map.GetRevision(), revision, "Rejected writes preserve map revision");
        for (int y = 0; y < map.GetHeight(); ++y)
            for (int x = 0; x < map.GetWidth(); ++x)
            {
                const auto expected = x == 0 && y == 1 ? TileType::DIRT :
                    x == 3 && y == 0 ? TileType::STONE : TileType::GRASS;
                test.Expect(map.GetTileType(x, y) == expected && map.GetGroundType(x, y) == expected &&
                    map.IsValidPosition(x, y), "Rejected writes preserve every valid tile");
            }
        map.SetTileType(3, 2, TileType::TREE);
        test.Expect(map.GetTileType(3, 2) == TileType::TREE &&
            map.GetGroundType(3, 2) == TileType::GRASS && !map.IsValidPosition(3, 2),
            "Valid corner write preserves authored ground and blocks movement");
        test.ExpectEqual(map.GetRevision(), revision + 1, "Valid write advances revision");
    }

    bool CanReachAdjacentTile(Map &map, int targetX, int targetY)
    {
        using Point = std::pair<int, int>;
        std::queue<Point> frontier;
        std::set<Point> visited;
        const Point start{DevelopmentWorldContent::PlayerSpawnX,
                          DevelopmentWorldContent::PlayerSpawnY};
        frontier.push(start);
        visited.insert(start);
        const std::array<Point, 4> directions{{
            {1, 0}, {-1, 0}, {0, 1}, {0, -1}}};

        while (!frontier.empty())
        {
            const auto [x, y] = frontier.front();
            frontier.pop();
            if (std::abs(x - targetX) + std::abs(y - targetY) == 1)
            {
                return true;
            }
            for (const auto [offsetX, offsetY] : directions)
            {
                const Point next{x + offsetX, y + offsetY};
                if (map.IsValidPosition(next.first, next.second) &&
                    !visited.contains(next))
                {
                    visited.insert(next);
                    frontier.push(next);
                }
            }
        }
        return false;
    }
}

int main()
{
    TestContext test;
    CheckMapDimensions(test);
    CheckMapTileBounds(test);
    World world;
    Map &map = world.GetMap();

    test.Expect(map.GetTileType(2, 2) == TileType::STONE,
        "Village square has its own stone material identity");
    test.Expect(map.GetTileType(4, 6) == TileType::DIRT,
        "Woodland route is marked by a dirt path");
    test.Expect(map.GetTileType(6, 10) == TileType::STONE,
        "Mine uses a distinct stone floor");
    test.Expect(map.GetTileType(15, 10) == TileType::STONE,
        "Workshop uses a distinct stone floor");
    test.Expect(map.GetTileType(10, 10) == TileType::WATER,
        "Existing pond remains a recognizable blocked landmark");

    for (const auto &resource :
         DevelopmentWorldContent::GetStarterResourcePlacements())
    {
        test.Expect(CanReachAdjacentTile(map, resource.x, resource.y),
            "Every starter resource has a reachable interaction tile");
    }
    for (const auto &station :
         DevelopmentWorldContent::GetStarterStationPlacements())
    {
        test.Expect(CanReachAdjacentTile(map, station.x, station.y),
            "Every starter service has a reachable interaction tile");
    }

    return test.Finish();
}

#pragma once

#include "Tile/Tile.h"
#include "Building.h"
#include <cstdint>
#include <vector>

class Map
{
public:
    // Dimensions must be positive and their product fit tile storage.
    Map(int width, int height);

    bool IsValidPosition(int x, int y);
    bool IsInBounds(int x, int y) const;
    // Walkability on a newly constructed map, without allocating its tiles.
    static bool IsInitialPositionWalkable(int width, int height, int x, int y);
    int GetWidth() const;
    int GetHeight() const;

    // Tile reads and writes require in-bounds coordinates; otherwise throw std::out_of_range.
    void SetTileType(int x, int y, TileType type);
    TileType GetTileType(int x, int y);
    // Objects retain their collision type while preserving the authored floor.
    TileType GetGroundType(int x, int y);
    void SetBuildings(std::vector<Building> layout);
    const std::vector<Building> &GetBuildings() const { return buildings; }
    const Building *GetBuildingAt(int x, int y) const;
    std::uint64_t GetRevision() const { return revision; }

private:
    static constexpr int InitialPondCoordinate = 10;
    int width;

    int height;

    std::vector<Tile> tiles;
    std::vector<Building> buildings;
    std::uint64_t revision = 0;

    Tile &GetTile(int x, int y);
};

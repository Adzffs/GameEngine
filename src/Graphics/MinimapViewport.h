#pragma once

#include <algorithm>

// The visible tile rectangle and its screen projection are shared by drawing,
// marker placement and navigation. Unused panel space is not a world tile.
struct MinimapViewport
{
    static constexpr int MaxColumns = 30;
    static constexpr int MaxRows = 22;
    static constexpr float ScreenX = 1040.0f;
    static constexpr float ScreenY = 42.0f;
    static constexpr float TileSize = 7.0f;

    int originX = 0;
    int originY = 0;
    int columns = 0;
    int rows = 0;

    void Reset(int width, int height, int playerX, int playerY)
    {
        columns = std::clamp(width, 0, MaxColumns);
        rows = std::clamp(height, 0, MaxRows);
        originX = std::clamp(std::max(0, playerX) - columns / 2,
            0, std::max(0, width) - columns);
        originY = std::clamp(std::max(0, playerY) - rows / 2,
            0, std::max(0, height) - rows);
    }

    bool ContainsTile(int x, int y) const
    {
        return x >= originX && y >= originY &&
            x - originX < columns && y - originY < rows;
    }

    bool ContainsPanelMap(float x, float y) const
    {
        return x >= ScreenX && x <= ScreenX + MaxColumns * TileSize &&
            y >= ScreenY && y <= ScreenY + MaxRows * TileSize;
    }

    bool TryScreenToTile(float x, float y, int &worldX, int &worldY) const
    {
        // Half-open pixel bounds avoid converting the far edge to a nonexistent tile.
        if (!(x >= ScreenX && x < ScreenX + columns * TileSize &&
              y >= ScreenY && y < ScreenY + rows * TileSize))
            return false;
        worldX = originX + static_cast<int>((x - ScreenX) / TileSize);
        worldY = originY + static_cast<int>((y - ScreenY) / TileSize);
        return true;
    }
};

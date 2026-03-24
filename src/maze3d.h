#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include "raylib.h"

struct GridPosition
{
    int x = 0;
    int y = 0;
    int z = 0;
};

inline bool operator==(const GridPosition& lhs, const GridPosition& rhs)
{
    return lhs.x == rhs.x && lhs.y == rhs.y && lhs.z == rhs.z;
}

inline bool operator!=(const GridPosition& lhs, const GridPosition& rhs)
{
    return !(lhs == rhs);
}

class Maze3D
{
public:
    Maze3D(int width, int height, int depth, float spacing, float wallSize);

    void Generate(std::uint32_t seed);

    bool InBounds(GridPosition position) const;
    bool IsWalkable(GridPosition position) const;
    bool IsWall(GridPosition position) const;

    int Index(GridPosition position) const;
    GridPosition PositionFromIndex(int index) const;
    std::vector<GridPosition> GetNeighbors(GridPosition position) const;

    Vector3 GetWorldPosition(GridPosition position) const;
    Vector3 GetCenterWorldPosition() const;

    int GetWidth() const;
    int GetHeight() const;
    int GetDepth() const;
    int GetCellCount() const;

    float GetSpacing() const;
    float GetWallSize() const;

    GridPosition GetStart() const;
    GridPosition GetGoal() const;
    std::uint32_t GetSeed() const;

private:
    int width_ = 0;
    int height_ = 0;
    int depth_ = 0;
    float spacing_ = 1.0f;
    float wallSize_ = 1.0f;
    std::uint32_t seed_ = 0;
    GridPosition start_{};
    GridPosition goal_{};
    std::vector<std::uint8_t> cells_;

    void SetWalkable(GridPosition position, bool walkable);
    std::vector<GridPosition> CollectAdjacent(GridPosition position) const;
    std::vector<GridPosition> BuildGuaranteedPath(std::mt19937& rng) const;
};

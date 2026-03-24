#include "maze3d.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>

namespace
{
constexpr std::array<GridPosition, 6> kDirections = {
    GridPosition{ 1, 0, 0 },
    GridPosition{ -1, 0, 0 },
    GridPosition{ 0, 1, 0 },
    GridPosition{ 0, -1, 0 },
    GridPosition{ 0, 0, 1 },
    GridPosition{ 0, 0, -1 },
};

int ManhattanDistance(const GridPosition& lhs, const GridPosition& rhs)
{
    return std::abs(lhs.x - rhs.x) + std::abs(lhs.y - rhs.y) + std::abs(lhs.z - rhs.z);
}
}

Maze3D::Maze3D(int width, int height, int depth, float spacing, float wallSize)
    : width_(width),
      height_(height),
      depth_(depth),
      spacing_(spacing),
      wallSize_(wallSize),
      cells_(static_cast<std::size_t>(width * height * depth), 1)
{
    start_ = { 0, 0, 0 };
    goal_ = { width_ - 1, height_ - 1, depth_ - 1 };
}

void Maze3D::Generate(std::uint32_t seed)
{
    seed_ = seed;
    std::fill(cells_.begin(), cells_.end(), static_cast<std::uint8_t>(1));

    std::mt19937 rng(seed_);
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);

    const std::vector<GridPosition> guaranteedPath = BuildGuaranteedPath(rng);

    for (const GridPosition& position : guaranteedPath)
    {
        SetWalkable(position, true);
    }

    for (const GridPosition& position : guaranteedPath)
    {
        std::vector<GridPosition> adjacent = CollectAdjacent(position);
        std::shuffle(adjacent.begin(), adjacent.end(), rng);

        int branchBudget = 1 + static_cast<int>(rng() % 3);
        for (const GridPosition& neighbor : adjacent)
        {
            if (branchBudget <= 0)
            {
                break;
            }

            if (IsWall(neighbor) && chance(rng) < 0.55f)
            {
                SetWalkable(neighbor, true);
                --branchBudget;
            }
        }
    }

    const int branchCount = 12 + width_ + depth_;
    for (int branch = 0; branch < branchCount; ++branch)
    {
        GridPosition current = guaranteedPath[static_cast<std::size_t>(rng() % guaranteedPath.size())];
        const int branchLength = 2 + static_cast<int>(rng() % 6);

        for (int step = 0; step < branchLength; ++step)
        {
            std::vector<GridPosition> adjacent = CollectAdjacent(current);

            adjacent.erase(
                std::remove_if(
                    adjacent.begin(),
                    adjacent.end(),
                    [this](const GridPosition& position)
                    {
                        return !IsWall(position);
                    }),
                adjacent.end());

            if (adjacent.empty())
            {
                break;
            }

            std::shuffle(adjacent.begin(), adjacent.end(), rng);
            std::stable_sort(
                adjacent.begin(),
                adjacent.end(),
                [this](const GridPosition& lhs, const GridPosition& rhs)
                {
                    return ManhattanDistance(lhs, goal_) < ManhattanDistance(rhs, goal_);
                });

            current = adjacent.front();
            SetWalkable(current, true);

            if (chance(rng) < 0.28f)
            {
                const std::vector<GridPosition> sideNeighbors = CollectAdjacent(current);
                for (const GridPosition& sideNeighbor : sideNeighbors)
                {
                    if (IsWall(sideNeighbor) && chance(rng) < 0.45f)
                    {
                        SetWalkable(sideNeighbor, true);
                        break;
                    }
                }
            }
        }
    }

    SetWalkable(start_, true);
    SetWalkable(goal_, true);
}

bool Maze3D::InBounds(GridPosition position) const
{
    return position.x >= 0 && position.x < width_
        && position.y >= 0 && position.y < height_
        && position.z >= 0 && position.z < depth_;
}

bool Maze3D::IsWalkable(GridPosition position) const
{
    return InBounds(position) && cells_[static_cast<std::size_t>(Index(position))] == 0;
}

bool Maze3D::IsWall(GridPosition position) const
{
    return !IsWalkable(position);
}

int Maze3D::Index(GridPosition position) const
{
    return position.x + position.z * width_ + position.y * width_ * depth_;
}

GridPosition Maze3D::PositionFromIndex(int index) const
{
    const int layerArea = width_ * depth_;
    const int y = index / layerArea;
    const int remainder = index % layerArea;
    const int z = remainder / width_;
    const int x = remainder % width_;
    return { x, y, z };
}

std::vector<GridPosition> Maze3D::GetNeighbors(GridPosition position) const
{
    std::vector<GridPosition> neighbors;
    const std::vector<GridPosition> adjacent = CollectAdjacent(position);
    neighbors.reserve(adjacent.size());

    for (const GridPosition& candidate : adjacent)
    {
        if (IsWalkable(candidate))
        {
            neighbors.push_back(candidate);
        }
    }

    return neighbors;
}

Vector3 Maze3D::GetWorldPosition(GridPosition position) const
{
    const float offsetX = (static_cast<float>(width_ - 1) * spacing_) * 0.5f;
    const float offsetZ = (static_cast<float>(depth_ - 1) * spacing_) * 0.5f;

    return Vector3{
        static_cast<float>(position.x) * spacing_ - offsetX,
        static_cast<float>(position.y) * spacing_ + wallSize_ * 0.5f,
        static_cast<float>(position.z) * spacing_ - offsetZ,
    };
}

Vector3 Maze3D::GetCenterWorldPosition() const
{
    return Vector3{
        0.0f,
        (static_cast<float>(height_ - 1) * spacing_) * 0.5f + wallSize_ * 0.5f,
        0.0f,
    };
}

int Maze3D::GetWidth() const
{
    return width_;
}

int Maze3D::GetHeight() const
{
    return height_;
}

int Maze3D::GetDepth() const
{
    return depth_;
}

int Maze3D::GetCellCount() const
{
    return static_cast<int>(cells_.size());
}

float Maze3D::GetSpacing() const
{
    return spacing_;
}

float Maze3D::GetWallSize() const
{
    return wallSize_;
}

GridPosition Maze3D::GetStart() const
{
    return start_;
}

GridPosition Maze3D::GetGoal() const
{
    return goal_;
}

std::uint32_t Maze3D::GetSeed() const
{
    return seed_;
}

void Maze3D::SetWalkable(GridPosition position, bool walkable)
{
    if (!InBounds(position))
    {
        return;
    }

    cells_[static_cast<std::size_t>(Index(position))] = walkable ? 0 : 1;
}

std::vector<GridPosition> Maze3D::CollectAdjacent(GridPosition position) const
{
    std::vector<GridPosition> adjacent;
    adjacent.reserve(kDirections.size());

    for (const GridPosition& direction : kDirections)
    {
        GridPosition candidate{
            position.x + direction.x,
            position.y + direction.y,
            position.z + direction.z,
        };

        if (InBounds(candidate))
        {
            adjacent.push_back(candidate);
        }
    }

    return adjacent;
}

std::vector<GridPosition> Maze3D::BuildGuaranteedPath(std::mt19937& rng) const
{
    const int totalCells = GetCellCount();
    const int startIndex = Index(start_);
    const int goalIndex = Index(goal_);

    std::vector<int> stack;
    stack.reserve(static_cast<std::size_t>(totalCells));
    stack.push_back(startIndex);

    std::vector<std::uint8_t> visited(static_cast<std::size_t>(totalCells), 0);
    visited[static_cast<std::size_t>(startIndex)] = 1;

    while (!stack.empty())
    {
        const int currentIndex = stack.back();
        if (currentIndex == goalIndex)
        {
            break;
        }

        const GridPosition current = PositionFromIndex(currentIndex);
        std::vector<GridPosition> adjacent = CollectAdjacent(current);

        adjacent.erase(
            std::remove_if(
                adjacent.begin(),
                adjacent.end(),
                [this, &visited](const GridPosition& position)
                {
                    return visited[static_cast<std::size_t>(Index(position))] != 0;
                }),
            adjacent.end());

        if (adjacent.empty())
        {
            stack.pop_back();
            continue;
        }

        std::shuffle(adjacent.begin(), adjacent.end(), rng);
        std::stable_sort(
            adjacent.begin(),
            adjacent.end(),
            [this](const GridPosition& lhs, const GridPosition& rhs)
            {
                return ManhattanDistance(lhs, goal_) < ManhattanDistance(rhs, goal_);
            });

        const std::size_t candidateCount = std::min<std::size_t>(adjacent.size(), 3);
        const GridPosition next = adjacent[static_cast<std::size_t>(rng() % candidateCount)];
        const int nextIndex = Index(next);

        visited[static_cast<std::size_t>(nextIndex)] = 1;
        stack.push_back(nextIndex);
    }

    if (stack.empty() || stack.back() != goalIndex)
    {
        std::vector<GridPosition> fallback;
        fallback.reserve(static_cast<std::size_t>(width_ + height_ + depth_));

        GridPosition current = start_;
        fallback.push_back(current);

        while (current.x != goal_.x)
        {
            ++current.x;
            fallback.push_back(current);
        }

        while (current.z != goal_.z)
        {
            ++current.z;
            fallback.push_back(current);
        }

        while (current.y != goal_.y)
        {
            ++current.y;
            fallback.push_back(current);
        }

        return fallback;
    }

    std::vector<GridPosition> path;
    path.reserve(stack.size());
    for (const int index : stack)
    {
        path.push_back(PositionFromIndex(index));
    }

    return path;
}

#include "astar3d.h"

#include <algorithm>
#include <cmath>
#include <limits>

void AStar3D::Begin(const Maze3D& maze)
{
    Reset();

    const int cellCount = maze.GetCellCount();
    gScores_.assign(static_cast<std::size_t>(cellCount), std::numeric_limits<float>::infinity());
    parents_.assign(static_cast<std::size_t>(cellCount), -1);
    states_.assign(static_cast<std::size_t>(cellCount), NodeState::Unvisited);

    startIndex_ = maze.Index(maze.GetStart());
    goalIndex_ = maze.Index(maze.GetGoal());

    gScores_[static_cast<std::size_t>(startIndex_)] = 0.0f;
    states_[static_cast<std::size_t>(startIndex_)] = NodeState::Open;
    openSet_.push(QueueEntry{
        startIndex_,
        static_cast<float>(Heuristic(maze.GetStart(), maze.GetGoal())),
        0.0f,
    });

    phase_ = SearchPhase::Running;
}

void AStar3D::Update(const Maze3D& maze, int maxIterations)
{
    if (phase_ != SearchPhase::Running || maxIterations <= 0)
    {
        return;
    }

    int iterations = 0;

    while (iterations < maxIterations && !openSet_.empty())
    {
        const QueueEntry currentEntry = openSet_.top();
        openSet_.pop();

        if (currentEntry.gScore > gScores_[static_cast<std::size_t>(currentEntry.index)])
        {
            continue;
        }

        if (states_[static_cast<std::size_t>(currentEntry.index)] == NodeState::Closed)
        {
            continue;
        }

        if (currentEntry.index == goalIndex_)
        {
            phase_ = SearchPhase::Success;
            BuildPath(maze);
            return;
        }

        states_[static_cast<std::size_t>(currentEntry.index)] = NodeState::Closed;
        ++expansionCount_;

        const GridPosition currentPosition = maze.PositionFromIndex(currentEntry.index);
        const std::vector<GridPosition> neighbors = maze.GetNeighbors(currentPosition);

        for (const GridPosition& neighbor : neighbors)
        {
            const int neighborIndex = maze.Index(neighbor);
            if (states_[static_cast<std::size_t>(neighborIndex)] == NodeState::Closed)
            {
                continue;
            }

            const float tentativeG = gScores_[static_cast<std::size_t>(currentEntry.index)] + 1.0f;
            if (tentativeG >= gScores_[static_cast<std::size_t>(neighborIndex)])
            {
                continue;
            }

            gScores_[static_cast<std::size_t>(neighborIndex)] = tentativeG;
            parents_[static_cast<std::size_t>(neighborIndex)] = currentEntry.index;
            states_[static_cast<std::size_t>(neighborIndex)] = NodeState::Open;

            openSet_.push(QueueEntry{
                neighborIndex,
                tentativeG + static_cast<float>(Heuristic(neighbor, maze.GetGoal())),
                tentativeG,
            });
        }

        ++iterations;
    }

    if (openSet_.empty())
    {
        phase_ = SearchPhase::Failure;
    }
}

void AStar3D::Reset()
{
    phase_ = SearchPhase::Idle;
    openSet_ = {};
    gScores_.clear();
    parents_.clear();
    states_.clear();
    path_.clear();
    startIndex_ = -1;
    goalIndex_ = -1;
    expansionCount_ = 0;
}

SearchPhase AStar3D::GetPhase() const
{
    return phase_;
}

bool AStar3D::IsFinished() const
{
    return phase_ == SearchPhase::Success || phase_ == SearchPhase::Failure;
}

NodeState AStar3D::GetNodeState(int index) const
{
    if (index < 0 || index >= static_cast<int>(states_.size()))
    {
        return NodeState::Unvisited;
    }

    return states_[static_cast<std::size_t>(index)];
}

const std::vector<GridPosition>& AStar3D::GetPath() const
{
    return path_;
}

int AStar3D::GetOpenCount() const
{
    return static_cast<int>(std::count(states_.begin(), states_.end(), NodeState::Open));
}

int AStar3D::GetClosedCount() const
{
    return static_cast<int>(std::count(states_.begin(), states_.end(), NodeState::Closed));
}

int AStar3D::GetPathCount() const
{
    return static_cast<int>(path_.size());
}

int AStar3D::GetExpansionCount() const
{
    return expansionCount_;
}

int AStar3D::Heuristic(const GridPosition& lhs, const GridPosition& rhs)
{
    return std::abs(lhs.x - rhs.x) + std::abs(lhs.y - rhs.y) + std::abs(lhs.z - rhs.z);
}

void AStar3D::BuildPath(const Maze3D& maze)
{
    path_.clear();

    int currentIndex = goalIndex_;
    while (currentIndex >= 0)
    {
        path_.push_back(maze.PositionFromIndex(currentIndex));
        if (currentIndex == startIndex_)
        {
            break;
        }

        currentIndex = parents_[static_cast<std::size_t>(currentIndex)];
    }

    std::reverse(path_.begin(), path_.end());

    for (const GridPosition& position : path_)
    {
        const int index = maze.Index(position);
        states_[static_cast<std::size_t>(index)] = NodeState::Path;
    }
}

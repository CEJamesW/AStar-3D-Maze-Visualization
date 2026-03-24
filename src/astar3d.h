#pragma once

#include <queue>
#include <vector>

#include "maze3d.h"

enum class SearchPhase
{
    Idle,
    Running,
    Success,
    Failure,
};

enum class NodeState : unsigned char
{
    Unvisited,
    Open,
    Closed,
    Path,
};

class AStar3D
{
public:
    void Begin(const Maze3D& maze);
    void Update(const Maze3D& maze, int maxIterations);
    void Reset();

    SearchPhase GetPhase() const;
    bool IsFinished() const;

    NodeState GetNodeState(int index) const;
    const std::vector<GridPosition>& GetPath() const;

    int GetOpenCount() const;
    int GetClosedCount() const;
    int GetPathCount() const;
    int GetExpansionCount() const;

private:
    struct QueueEntry
    {
        int index = -1;
        float fScore = 0.0f;
        float gScore = 0.0f;
    };

    struct QueueEntryCompare
    {
        bool operator()(const QueueEntry& lhs, const QueueEntry& rhs) const
        {
            return lhs.fScore > rhs.fScore;
        }
    };

    SearchPhase phase_ = SearchPhase::Idle;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, QueueEntryCompare> openSet_;
    std::vector<float> gScores_;
    std::vector<int> parents_;
    std::vector<NodeState> states_;
    std::vector<GridPosition> path_;
    int startIndex_ = -1;
    int goalIndex_ = -1;
    int expansionCount_ = 0;

    static int Heuristic(const GridPosition& lhs, const GridPosition& rhs);
    void BuildPath(const Maze3D& maze);
};

#pragma once

#include "AirportGraph.h"
#include <vector>

class PathFinder {
public:
    PathFinder() = default;
    ~PathFinder() = default;

    // Unweighted shortest path using Breadth-First Search (fewest taxiway hops)
    static std::vector<int> findPathBFS(const AirportGraph& graph, int startNodeId, int targetNodeId);

    // Weighted shortest path using Dijkstra's Algorithm (lowest distance/cost)
    static std::vector<int> findPathDijkstra(const AirportGraph& graph, int startNodeId, int targetNodeId);

private:
    // Helper function to reconstruct path vector from start to target using parent map
    static std::vector<int> reconstructPath(int startNodeId, int targetNodeId, const std::unordered_map<int, int>& parentMap);
};

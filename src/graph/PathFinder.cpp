#include "PathFinder.h"
#include <queue>
#include <unordered_set>
#include <unordered_map>
#include <limits>
#include <algorithm>

std::vector<int> PathFinder::reconstructPath(int startNodeId, int targetNodeId, const std::unordered_map<int, int>& parentMap) {
    std::vector<int> path;
    int current = targetNodeId;

    while (current != -1) {
        path.push_back(current);
        if (current == startNodeId) {
            break;
        }
        auto it = parentMap.find(current);
        if (it != parentMap.end()) {
            current = it->second;
        } else {
            // Broken parent link / unreachable
            return {};
        }
    }

    std::reverse(path.begin(), path.end());
    return path;
}

std::vector<int> PathFinder::findPathBFS(const AirportGraph& graph, int startNodeId, int targetNodeId) {
    // 1. Validation & Safety Checks
    if (!graph.hasNode(startNodeId) || !graph.hasNode(targetNodeId)) {
        return {}; // Invalid start or target
    }

    if (startNodeId == targetNodeId) {
        return {startNodeId};
    }

    // 2. Data Structures
    std::queue<int> searchQueue;
    std::unordered_set<int> visited;
    std::unordered_map<int, int> parentMap; // child -> parent

    // 3. Initialization
    searchQueue.push(startNodeId);
    visited.insert(startNodeId);
    parentMap[startNodeId] = -1; // Start node has no parent

    bool found = false;

    // 4. Queue Processing Loop
    while (!searchQueue.empty()) {
        int currentId = searchQueue.front();
        searchQueue.pop();

        if (currentId == targetNodeId) {
            found = true;
            break;
        }

        // Inspect neighbors
        for (const auto& edge : graph.getNeighbors(currentId)) {
            int neighborId = edge.toNodeId;
            if (visited.find(neighborId) == visited.end()) {
                visited.insert(neighborId);
                parentMap[neighborId] = currentId;
                searchQueue.push(neighborId);

                if (neighborId == targetNodeId) {
                    found = true;
                    break;
                }
            }
        }

        if (found) break;
    }

    // 5. Return Path
    if (!found) {
        return {}; // Unreachable target
    }

    return reconstructPath(startNodeId, targetNodeId, parentMap);
}

std::vector<int> PathFinder::findPathDijkstra(const AirportGraph& graph, int startNodeId, int targetNodeId) {
    // 1. Validation & Safety Checks
    if (!graph.hasNode(startNodeId) || !graph.hasNode(targetNodeId)) {
        return {};
    }

    if (startNodeId == targetNodeId) {
        return {startNodeId};
    }

    // Priority Queue Element: std::pair<double, int> representing <distance, nodeId>
    // Min-heap order: smallest distance has highest priority
    using DistancePair = std::pair<double, int>;
    std::priority_queue<DistancePair, std::vector<DistancePair>, std::greater<DistancePair>> pq;

    std::unordered_map<int, double> distances;
    std::unordered_map<int, int> parentMap;

    // Initialize distances for all nodes to infinity
    for (const auto& node : graph.getAllNodes()) {
        distances[node.id] = std::numeric_limits<double>::infinity();
    }

    distances[startNodeId] = 0.0;
    parentMap[startNodeId] = -1;
    pq.push({0.0, startNodeId});

    while (!pq.empty()) {
        auto [currentDist, currentId] = pq.top();
        pq.pop();

        // Early termination if target is reached
        if (currentId == targetNodeId) {
            break;
        }

        // Skip outdated distance entry in min-heap
        if (currentDist > distances[currentId]) {
            continue;
        }

        // Relaxation step for all outgoing edges
        for (const auto& edge : graph.getNeighbors(currentId)) {
            int neighborId = edge.toNodeId;
            double weight = edge.weight;

            if (distances[currentId] + weight < distances[neighborId]) {
                distances[neighborId] = distances[currentId] + weight;
                parentMap[neighborId] = currentId;
                pq.push({distances[neighborId], neighborId});
            }
        }
    }

    // If distance to target is still infinity, it is disconnected/unreachable
    if (distances[targetNodeId] == std::numeric_limits<double>::infinity()) {
        return {};
    }

    return reconstructPath(startNodeId, targetNodeId, parentMap);
}